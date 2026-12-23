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
##  @file Layout.cpp

File Description:
##  Tree of splits: cut, close, focus, resize, places on screen
\**************************************************************/

#include "xtty/core/layout/Layout.hpp"
#include <x/term/grid/Grid.hpp>
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <vector>

namespace xtty::layout { // namespace start

static xtty::layout::Node* leaf_of(xtty::layout::Node* node, const xtty::layout::PaneId pane)
{
    if (node == nullptr) return nullptr;
    if (!node->first) return node->pane == pane ? node : nullptr;
    if (xtty::layout::Node* found = leaf_of(node->first.get(), pane)) return found;
    return leaf_of(node->second.get(), pane);
}

static bool remove_(std::unique_ptr<xtty::layout::Node>& node, const xtty::layout::PaneId pane)
{
    if (!node->first) {
        if (node->pane != pane) return false;
        node.reset();
        return true;
    }
    for (const bool left: {true, false}) {
        std::unique_ptr<xtty::layout::Node>& child = left ? node->first : node->second;
        if (!remove_(child, pane)) continue;
        if (child == nullptr) {
            std::unique_ptr<xtty::layout::Node> other = std::move(left ? node->second : node->first);
            node = std::move(other);
        }
        return true;
    }
    return false;
}

static void collect(const xtty::layout::Node* node, std::vector<xtty::layout::PaneId>& panes)
{
    if (node == nullptr) return;
    if (!node->first) {
        panes.push_back(node->pane);
        return;
    }
    collect(node->first.get(), panes);
    collect(node->second.get(), panes);
}

static void place(const xtty::layout::Node* node, const x::term::Rect& area, xtty::layout::Arrangement& result)
{
    if (!node->first) {
        result.panes.push_back({node->pane, area});
        return;
    }

    const bool columns = node->split == xtty::layout::Split::Columns;
    const int total = columns ? area.w : area.h;
    const int first = std::clamp((total - 1) * node->share / 100, 0, std::max(total - 1, 0));
    const int second = std::max(total - 1 - first, 0);
    x::term::Rect a = area;
    x::term::Rect b = area;
    x::term::Rect border = area;

    if (columns) {
        a.w = first;
        border.x = area.x + first;
        border.w = 1;
        b.x = area.x + first + 1;
        b.w = second;
    } else {
        a.h = first;
        border.y = area.y + first;
        border.h = 1;
        b.y = area.y + first + 1;
        b.h = second;
    }
    result.borders.push_back({node->split, border});
    place(node->first.get(), a, result);
    place(node->second.get(), b, result);
}

// The deepest split in the asked axis above the pane
static xtty::layout::Node* owner_of(xtty::layout::Node* node, const xtty::layout::PaneId pane, const xtty::layout::Split axis)
{
    if (node == nullptr || !node->first) return nullptr;

    const bool inFirst = leaf_of(node->first.get(), pane) != nullptr;
    if (!inFirst && leaf_of(node->second.get(), pane) == nullptr) return nullptr;
    if (xtty::layout::Node* deeper = owner_of((inFirst ? node->first : node->second).get(), pane, axis)) return deeper;
    return node->split == axis ? node : nullptr;
}

Layout::Layout(const xtty::layout::PaneId pane)
: _root{std::make_unique<xtty::layout::Node>()}, _focus{pane}
{
    this->_root->pane = pane;
}

void Layout::split(const xtty::layout::PaneId pane, const xtty::layout::Split split)
{
    xtty::layout::Node* leaf = leaf_of(this->_root.get(), this->_focus);

    if (leaf == nullptr) {
        this->_root = std::make_unique<xtty::layout::Node>();
        this->_root->pane = pane;
    } else {
        leaf->first = std::make_unique<xtty::layout::Node>();
        leaf->first->pane = leaf->pane;
        leaf->second = std::make_unique<xtty::layout::Node>();
        leaf->second->pane = pane;
        leaf->split = split;
        leaf->share = 50;
        leaf->pane = 0;
    }
    this->_focus = pane;
}

bool Layout::remove(const xtty::layout::PaneId pane)
{
    const std::vector<xtty::layout::PaneId> before = this->panes();
    const auto it = std::ranges::find(before, pane);

    if (it == before.end()) return false;
    (void)remove_(this->_root, pane);
    if (this->_focus == pane) {
        const std::vector<xtty::layout::PaneId> after = this->panes();
        const std::size_t index = static_cast<std::size_t>(it - before.begin());
        this->_focus = after.empty() ? 0 : after[index == 0 ? 0 : index - 1];
    }
    return true;
}

bool Layout::focus(const xtty::layout::PaneId pane)
{
    if (leaf_of(this->_root.get(), pane) == nullptr) return false;
    this->_focus = pane;
    return true;
}

void Layout::focusNext(void)
{
    const std::vector<xtty::layout::PaneId> all = this->panes();
    const auto it = std::ranges::find(all, this->_focus);

    if (it == all.end()) return;
    this->_focus = (it + 1 == all.end()) ? all.front() : *(it + 1);
}

void Layout::focusToward(const xtty::layout::Direction direction, const x::term::Rect& area)
{
    const xtty::layout::Arrangement arrangement = this->arrange(area);
    const auto current = std::ranges::find(arrangement.panes, this->_focus, &xtty::layout::Place::pane);

    if (current == arrangement.panes.end()) return;

    const bool horizontal = direction == xtty::layout::Direction::Left || direction == xtty::layout::Direction::Right;
    const int sign = (direction == xtty::layout::Direction::Right || direction == xtty::layout::Direction::Down) ? 1 : -1;
    const x::term::Rect from = current->area;
    xtty::layout::PaneId best = 0;
    int bestScore = 0;

    for (const xtty::layout::Place& other: arrangement.panes) {
        if (other.pane == this->_focus) continue;
        const x::term::Rect to = other.area;
        const int gap = horizontal ? (sign > 0 ? to.x - (from.x + from.w) : from.x - (to.x + to.w))
            : (sign > 0 ? to.y - (from.y + from.h) : from.y - (to.y + to.h));
        if (gap < 0) continue;
        // Then the pane whose middle is the closest on the other axis
        const int aside = horizontal ? std::abs((to.y * 2 + to.h) - (from.y * 2 + from.h)) : std::abs((to.x * 2 + to.w) - (from.x * 2 + from.w));
        const int score = gap * 10000 + aside;
        if (best == 0 || score < bestScore) {
            best = other.pane;
            bestScore = score;
        }
    }
    if (best != 0) this->_focus = best;
}

void Layout::resize(const xtty::layout::Direction direction)
{
    const bool horizontal = direction == xtty::layout::Direction::Left || direction == xtty::layout::Direction::Right;
    const xtty::layout::Split axis = horizontal ? xtty::layout::Split::Columns : xtty::layout::Split::Rows;
    xtty::layout::Node* owner = owner_of(this->_root.get(), this->_focus, axis);

    if (owner == nullptr) return;

    const bool forward = direction == xtty::layout::Direction::Right || direction == xtty::layout::Direction::Down;
    owner->share = std::clamp(owner->share + (forward ? Layout::STEP : -Layout::STEP), 10, 90);
}

std::vector<xtty::layout::PaneId> Layout::panes(void) const
{
    std::vector<xtty::layout::PaneId> panes;

    collect(this->_root.get(), panes);
    return panes;
}

xtty::layout::Arrangement Layout::arrange(const x::term::Rect& area) const
{
    xtty::layout::Arrangement result;

    if (this->_root) place(this->_root.get(), area, result);
    return result;
}

} // namespace end
