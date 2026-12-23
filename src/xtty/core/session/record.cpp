/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file record.cpp

File Description:
##  Recordings of terminal sessions in the asciinema v2 format
\**************************************************************/
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/record.hpp"
#include <x/app/settings/access.hpp>
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <charconv>
#include <optional>
#include <format>
#include <string>
#include <vector>

namespace xtty::session { // namespace start

static constexpr std::size_t MAX_LINE = 4 * 1024 * 1024;

static std::string json_line(const x::app::Value& value)
{
    return value.dump(-1, ' ', false, x::app::Value::error_handler_t::replace) + "\n";
}

std::size_t whole_utf8(std::string_view text)
{
    const std::size_t size = text.size();

    // The lead byte of the last character is at most 3 bytes before the end
    for (std::size_t back = 1; back <= std::min<std::size_t>(size, 4); ++back) {
        const unsigned char byte = static_cast<unsigned char>(text[size - back]);

        if ((byte & 0xC0) == 0x80) continue;

        const std::size_t length = byte >= 0xF0 ? 4 : byte >= 0xE0 ? 3 : byte >= 0xC0 ? 2 : 1;

        return length > back ? size - back : size;
    }
    return size;
}

Tape::Tape(std::shared_ptr<x::term::Session> session, std::filesystem::path file, std::string_view title)
: _session{std::move(session)}, _file{std::move(file)}, _start{std::chrono::steady_clock::now()}
{
    const std::filesystem::path folder = this->_file.parent_path();
    std::error_code error;

    // A folder of the user keeps its rights, only one made here becomes private
    if (!folder.empty() && !std::filesystem::exists(folder, error)) x::app::make_private_folder(folder);
    if (std::filesystem::exists(this->_file, error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, this->_file.string() + " already exists");
    this->_stream.open(this->_file, std::ios::binary);
    // Made private while still empty
    std::filesystem::permissions(this->_file, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write, error);
    if (!this->_stream || error)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "cannot record to " + this->_file.string());

    const x::term::SessionOutput screen = this->_session->attach();

    this->_session->inspect([this](const x::term::Vt& vt) {this->_size = vt.size();});
    this->_next = screen.next;
    this->_stream << json_line({
        {"version", 2}, {"width", this->_size.cols}, {"height", this->_size.rows},
        {"timestamp", std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count()},
        {"title", std::string(title)},
    });
    this->output_(screen.data);
}

void Tape::event_(const char kind, std::string_view data)
{
    const double time = std::chrono::duration<double>(std::chrono::steady_clock::now() - this->_start).count();

    this->_stream << json_line(x::app::Value::array({time, std::string(1, kind), std::string(data)})) << std::flush;
}

void Tape::output_(std::string_view bytes)
{
    this->_pending.append(bytes);

    const std::size_t whole = xtty::session::whole_utf8(this->_pending);

    if (whole == 0) return;
    this->event_('o', std::string_view(this->_pending).substr(0, whole));
    this->_pending.erase(0, whole);
}

void Tape::pull(void)
{
    const x::term::SessionOutput output = this->_session->read(this->_next);
    x::term::Size size;

    this->_session->inspect([&size](const x::term::Vt& vt) {size = vt.size();});
    if (size != this->_size) {
        this->_size = size;
        this->event_('r', std::to_string(size.cols) + "x" + std::to_string(size.rows));
    }
    // Output lost: what was cut cannot be completed
    if (output.from > this->_next) this->_pending.clear();
    this->_next = output.next;
    if (!output.data.empty()) this->output_(output.data);
}

std::filesystem::path cast_file(const std::filesystem::path& folder, std::string_view name)
{
    const std::chrono::sys_seconds now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    const std::string stem = std::string(name) + std::format("-{:%Y%m%d-%H%M%S}", now);
    std::filesystem::path file = folder / (stem + ".cast");
    std::error_code error;

    for (int i = 2; std::filesystem::exists(file, error); ++i)
        file = folder / (stem + "-" + std::to_string(i) + ".cast");
    return file;
}

// An event of the file, nullopt: not one (the header, a line cut)
static std::optional<xtty::session::CastEvent> event_of(const x::app::Value& value)
{
    if (!value.is_array() || value.size() != 3 || !value[0].is_number() || !value[1].is_string() || !value[2].is_string()) return std::nullopt;

    const std::string kind = value[1].get<std::string>();

    if (kind != "o" && kind != "r") return std::nullopt;
    return xtty::session::CastEvent{value[0].get<double>(), kind.front(), value[2].get<std::string>()};
}

xtty::session::Cast load_cast(const std::filesystem::path& file)
{
    const std::optional<std::string> content = x::app::read_file(file);
    xtty::session::Cast cast;
    bool header = false;

    if (!content.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "no recording " + file.string());
    for (std::size_t at = 0; at < content->size();) {
        const std::size_t end = std::min(content->find('\n', at), content->size());
        const std::string_view line = std::string_view(*content).substr(at, end - at);
        const x::app::Value value = x::app::Value::parse(line.substr(0, MAX_LINE), nullptr, false);

        at = end + 1;
        if (!header) {
            if (!value.is_object() || value.value("version", 0) != 2)
                throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, file.string() + " is not an asciinema v2 recording");
            header = true;
            cast.cols = value.value("width", 80);
            cast.rows = value.value("height", 24);
            cast.created = value.value("timestamp", std::int64_t{0});
            cast.title = value.value("title", std::string());
        } else if (std::optional<xtty::session::CastEvent> event = event_of(value)) {
            cast.events.push_back(std::move(*event));
        }
    }
    if (!header) throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, file.string() + " is empty");
    return cast;
}

std::size_t prune_casts(const std::filesystem::path& folder, const int days, const std::filesystem::file_time_type now)
{
    std::vector<std::filesystem::path> old;
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(folder, error)) {
        if (entry.path().extension() != ".cast" || !entry.is_regular_file(error)) continue;
        if (now - entry.last_write_time(error) > std::chrono::days(days) && !error) old.push_back(entry.path());
    }
    return static_cast<std::size_t>(std::ranges::count_if(old,
        [](const std::filesystem::path& file) {std::error_code failed; return std::filesystem::remove(file, failed);}));
}

} // namespace end
