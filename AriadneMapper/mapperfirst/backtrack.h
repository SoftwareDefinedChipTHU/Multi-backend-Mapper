#pragma once

#include "commit_fallback.h"
#include <deque>

namespace ariadne {
namespace backtrack {

// Snapshots share immutable ProblemData and route-node objects. This estimates
// per-snapshot container payload, excluding allocator/map-tree overhead and
// shared node objects; it is not RSS or a bound on total process memory.
inline std::size_t container_bytes(const Env& state) {
    std::size_t bytes = sizeof(Env);
    const auto rows = [&](const std::vector<std::vector<int>>& values) {
        std::size_t total = values.capacity() * sizeof(std::vector<int>);
        for (const auto& row : values) total += row.capacity() * sizeof(int);
        return total;
    };
    bytes += rows(state.op_mapping_list) + rows(state.pe_mapping_list) + rows(state.resolvedPair);
    bytes += rows(state.current_routepair) + rows(state.routingPath) + rows(state.routingNodePair);
    bytes += rows(state.route_mapping_list) + state.current_routepe.capacity() * sizeof(int);
    bytes += state.addedRoute.capacity() * sizeof(std::shared_ptr<TaskNode>);
    for (const auto& item : state.alias)
        bytes += sizeof(item) + item.second.capacity() * sizeof(int);
    bytes += state.router_entries.capacity() * sizeof(int) + rows(state.router_link_load);
    for (const auto& item : state.router_alias)
        bytes += sizeof(item) + item.second.capacity() * sizeof(int);
    for (const auto& item : state.router_parent)
        bytes += sizeof(item) + item.second.size() * sizeof(std::pair<const int, int>);
    return bytes;
}

class History {
    struct Checkpoint {
        std::unique_ptr<Env> state;
        std::vector<commit::AttemptedAction> tried;
    };
    std::size_t limit_;
    int stride_;
    int origin_node_ = -1;
    std::deque<Checkpoint> checkpoints_;
    std::vector<commit::AttemptedAction> tried_;
public:
    std::size_t saved = 0, restores = 0, skipped_exhausted = 0, evicted = 0;
    std::size_t peak_snapshots = 0, peak_container_bytes = 0, max_rewind = 0;
    std::size_t skipped_commits = 0;
    explicit History(int limit, int stride = 1)
        : limit_(static_cast<std::size_t>(limit)), stride_(stride) {
        if (limit < 0) throw std::invalid_argument("backtrack depth must be nonnegative");
        if (stride < 1) throw std::invalid_argument("backtrack stride must be positive");
    }
    bool enabled() const { return limit_ != 0; }
    std::size_t size() const { return checkpoints_.size(); }
    std::vector<commit::AttemptedAction>* tried() { return enabled() ? &tried_ : nullptr; }
    const std::vector<commit::AttemptedAction>& attempts() const { return tried_; }
    bool remaining(Env& state, PlacementMode mode) const {
        for (int pe : state.legal_actions(mode).actions)
            if (!commit::was_tried(tried_, pe, mode)) return true;
        return false;
    }
    void exclude_into(std::array<std::vector<int>, 2>& excluded) const {
        for (auto& values : excluded) values.clear();
        for (const auto& item : tried_)
            excluded[item.mode == PlacementMode::Routed ? 1 : 0].push_back(item.action);
    }
    // Called after a successful trial and before replacing the real Env.
    void remember(Env& before) {
        if (!enabled()) return;
        // Anchor at this search's initial prefix. Retrying a branch does not
        // move the checkpoint grid or carry a skipped node's actions forward.
        if (origin_node_ < 0) origin_node_ = before.current_node;
        if ((before.current_node - origin_node_) % stride_ != 0) {
            tried_.clear();
            ++skipped_commits;
            return;
        }
        if (checkpoints_.size() == limit_) { checkpoints_.pop_front(); ++evicted; }
        Checkpoint point{std::unique_ptr<Env>(before.envCopy()), std::move(tried_)};
        tried_.clear();
        point.state->invalidate_legal_actions();
        checkpoints_.push_back(std::move(point));
        ++saved;
        peak_snapshots = (std::max)(peak_snapshots, checkpoints_.size());
        std::size_t bytes = 0;
        for (const auto& checkpoint : checkpoints_)
            bytes += container_bytes(*checkpoint.state) + checkpoint.tried.capacity() * sizeof(commit::AttemptedAction);
        peak_container_bytes = (std::max)(peak_container_bytes, bytes);
    }
    std::unique_ptr<Env> restore(int failed_node) {
        if (!enabled()) return nullptr;
        while (!checkpoints_.empty()) {
            Checkpoint point = std::move(checkpoints_.back());
            checkpoints_.pop_back();
            tried_ = std::move(point.tried);
            point.state->invalidate_legal_actions();
            ++restores;
            max_rewind = (std::max)(max_rewind, static_cast<std::size_t>(failed_node - point.state->current_node));
            if (!remaining(*point.state, PlacementMode::Direct) &&
                !remaining(*point.state, PlacementMode::Routed)) { ++skipped_exhausted; continue; }
            std::cout << "[backtrack] from=" << failed_node << " to=" << point.state->current_node
                      << " tried=" << tried_.size() << " snapshots=" << size() << " limit=" << limit_
                      << " stride=" << stride_ << std::endl;
            return std::move(point.state);
        }
        std::cout << "[backtrack] window exhausted at=" << failed_node << " limit=" << limit_
                  << " stride=" << stride_ << std::endl;
        return nullptr;
    }
    void print() const {
        if (!enabled()) return;
        std::cout << "[backtrack] limit=" << limit_ << " saved=" << saved << " restores=" << restores
                  << " skipped_exhausted=" << skipped_exhausted << " evicted=" << evicted
                  << " peak_snapshots=" << peak_snapshots << " max_rewind=" << max_rewind
                  << " peak_container_bytes=" << peak_container_bytes
                  << " stride=" << stride_ << " mode=" << (stride_ == 1 ? "backtrack" : "stridedback")
                  << " skipped_commits=" << skipped_commits << std::endl;
    }
};

} // namespace backtrack
} // namespace ariadne
