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
##  @file reports.cpp

File Description:
##  Removes the queries of a program before its output reaches a real terminal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/reports.hpp"
#include <string>

namespace xtty::session { // namespace start

static constexpr std::size_t LONGEST = 32; // a longer sequence is no query

// DSR "CSI 5 n" / "CSI 6 n" (with '?'), DA "CSI c" / "CSI > c" / "CSI = c"
static bool is_query(std::string_view parameters, const char final)
{
    if (final == 'n') return parameters == "5" || parameters == "6" || parameters == "?6";
    if (final != 'c') return false;
    if (!parameters.empty() && (parameters.front() == '>' || parameters.front() == '=')) parameters.remove_prefix(1);
    return parameters.empty() || parameters == "0";
}

std::string ReportFilter::filter(std::string_view bytes)
{
    const std::string input = this->_held + std::string(bytes);
    std::string out;

    this->_held.clear();
    out.reserve(input.size());
    for (std::size_t at = 0; at < input.size();) {
        if (input[at] != '\x1b') {
            out.push_back(input[at++]);
            continue;
        }

        std::size_t end = at + 2;

        if (at + 1 < input.size() && input[at + 1] != '[') {
            out.push_back(input[at++]);
            continue;
        }
        // Parameter and intermediate bytes, up to the final one
        while (end < input.size() && input[end] >= 0x20 && input[end] < 0x40) ++end;
        if (at + 1 >= input.size() || end >= input.size()) {
            if (input.size() - at > LONGEST) out.append(input, at);
            else this->_held = input.substr(at);
            break;
        }
        if (!is_query(std::string_view(input).substr(at + 2, end - at - 2), input[end]))
            out.append(input, at, end - at + 1);
        at = end + 1;
    }
    return out;
}

} // namespace end
