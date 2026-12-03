#pragma once

#include "montecarlo.h"
#include "remain_estimate.h"
#include "router_routing.h"
#include <string>
#include <stdexcept>

namespace ariadne {
namespace frontier {

enum class Status { Pass, DeadEnd, Unsupported };
enum class Reason { None, TotalCapacity, MemoryCapacity, EmptyDomain, InvalidState, BottleneckCapacity };

struct Result {
    Status status = Status::Pass;
    Reason reason = Reason::None;
    int blocked_op = -1;
    std::vector<int> parents;
    std::vector<int> children;
    std::string error;
    std::size_t frontier_nodes = 0;
    std::size_t bfs_queries = 0;
    std::size_t cache_hits = 0;
    long long remaining_ops = 0;
    long long free_slots = 0;
    long long remaining_memory_ops = 0;
    long long memory_free_slots = 0;
    remain::Result remainder;
};

inline const char* reason_name(Reason reason) {
    switch (reason) {
    case Reason::TotalCapacity: return "total-capacity";
    case Reason::MemoryCapacity: return "memory-capacity";
    case Reason::EmptyDomain: return "empty-domain";
    case Reason::BottleneckCapacity: return "bottleneck-capacity";
    case Reason::InvalidState: return "invalid-state";
    default: return "none";
    }
}

// Called once after parsing, also used by the standalone read-only checker.
inline std::string configuration_error(const Env& state) {
    if (state.useCluster != 0 || state.II != 1 || state.cgra_len <= 0 || state.upper <= 0)
        return "requires ordinary mapping, II=1 and positive PE capacity";
    const std::size_t p = static_cast<std::size_t>(state.cgra_len);
    if (state.use_router) {
        if (!router::valid_slots(state.router_slots) || state.router_entries.size() != p ||
            state.router_link_load.size() != p || !state.alias.empty())
            return "inconsistent router capacity or state";
        for (int entries : state.router_entries)
            if (entries < 0 || entries > state.router_slots) return "invalid router occupancy";
        for (const auto& tree : state.router_alias)
            for (int r : tree.second)
                if (r < 0 || r >= state.cgra_len) return "invalid router alias";
    }
    if (state.num_nodes < 0 || state.opnodes_list.size() != static_cast<std::size_t>(state.num_nodes) ||
        state.op_mapping_list.size() != state.opnodes_list.size() || state.pe_mapping_list.size() != p ||
        state.lspe.size() != p || state.connectionPEs.size() != p || state.cgra_type.size() != p)
        return "inconsistent graph or topology dimensions";
    std::vector<bool> seen(state.opnodes_list.size(), false);
    for (const TaskNode* op : state.opnodes_list) {
        if (!op || op->clusterWeight != 1) return "requires unit instruction weights";
        if (op->op_num < 0 || op->op_num >= state.num_nodes || seen[op->op_num])
            return "invalid or duplicate operation number";
        seen[op->op_num] = true;
    }
    for (std::size_t pe = 0; pe < p; ++pe) {
        if (state.pe_mapping_list[pe].size() != 1 || state.cgra_type[pe].size() != p)
            return "inconsistent PE state dimensions";
        for (int next : state.connectionPEs[pe])
            if (next < 0 || next >= state.cgra_len || state.cgra_type[pe][next] >= MAXPENALTY)
                return "invalid physical adjacency";
    }
    return {};
}

// Optimistic necessary conditions for extending a fixed prefix. No routing,
// RNG draws, alias updates, or changes to any Env/TaskNode fields occur here.
inline Result check(const Env& state) {
    Result result;
    const auto unsupported = [&](const std::string& error) {
        result.status = Status::Unsupported;
        result.reason = Reason::InvalidState;
        result.error = error;
        return result;
    };
    const std::string error = configuration_error(state);
    if (!error.empty()) return unsupported(error);
    const int p = state.cgra_len;
    std::vector<int> free(p);
    PeMask free_mask(p), memory_mask(p);
    std::vector<std::vector<int>> incoming(p);
    for (int pe = 0; pe < p; ++pe) {
        const int used = state.pe_mapping_list[pe][0] + 1;
        if (used < 0 || used > state.upper) return unsupported("invalid PE occupancy");
        free[pe] = state.upper - used;
        result.free_slots += free[pe];
        if (state.lspe[pe]) result.memory_free_slots += free[pe];
        if (free[pe]) {
            free_mask.set(pe);
            if (state.lspe[pe]) memory_mask.set(pe);
        }
        for (int next : state.connectionPEs[pe]) incoming[next].push_back(pe);
    }
    const auto position = [&](int op) {
        return state.op_mapping_list[op][1];
    };
    for (const auto& placement : state.op_mapping_list) {
        if (placement.size() != 2 || placement[1] < -1 || placement[1] >= p)
            return unsupported("invalid operation placement");
    }
    for (const auto& aliases : state.alias) {
        if (aliases.first < 0 || aliases.first >= state.num_nodes || position(aliases.first) < 0)
            return unsupported("alias without a placed source");
        for (int pe : aliases.second)
            if (pe < 0 || pe >= p) return unsupported("invalid alias PE");
    }
    for (const TaskNode* op : state.opnodes_list) {
        if (position(op->op_num) >= 0) continue;
        ++result.remaining_ops;
        if (op->node_type == 24 || op->node_type == 25) ++result.remaining_memory_ops;
    }
    if (result.remaining_ops > result.free_slots) {
        result.status = Status::DeadEnd;
        result.reason = Reason::TotalCapacity;
        return result;
    }
    if (result.remaining_memory_ops > result.memory_free_slots) {
        result.status = Status::DeadEnd;
        result.reason = Reason::MemoryCapacity;
        return result;
    }

    const auto reachable = [&](const std::vector<int>& seeds, const std::vector<std::vector<int>>& edges) {
        ++result.bfs_queries;
        PeMask visited(p);
        std::vector<int> queue;
        for (int seed : seeds) {
            if (!visited.contains(seed)) { visited.set(seed); queue.push_back(seed); }
        }
        for (std::size_t i = 0; i < queue.size(); ++i) {
            for (int next : edges[queue[i]]) {
                if (free[next] > 0 && !visited.contains(next)) {
                    visited.set(next);
                    queue.push_back(next);
                }
            }
        }
        visited.intersect_with(free_mask);
        return visited;
    };
    std::map<int, PeMask> from_source, to_target;
    for (const TaskNode* op : state.opnodes_list) {
        if (position(op->op_num) >= 0) continue;
        PeMask domain = (op->node_type == 24 || op->node_type == 25) ? memory_mask : free_mask;
        std::vector<int> parents, children;
        for (const TaskNode* a : op->parent_nodes) {
            if (!a || a->op_num < 0 || a->op_num >= state.num_nodes)
                return unsupported("invalid parent operation");
            if (position(a->op_num) < 0) continue;
            parents.push_back(a->op_num);
            auto cached = from_source.find(a->op_num);
            if (cached == from_source.end()) {
                if (state.use_router) {
                    ++result.bfs_queries;
                    PeMask reached = router::reachable_from(state, a->op_num, position(a->op_num));
                    reached.intersect_with(free_mask);
                    cached = from_source.emplace(a->op_num, std::move(reached)).first;
                } else {
                std::vector<int> seeds{position(a->op_num)};
                auto aliases = state.alias.find(a->op_num);
                if (aliases != state.alias.end()) seeds.insert(seeds.end(), aliases->second.begin(), aliases->second.end());
                cached = from_source.emplace(a->op_num, reachable(seeds, state.connectionPEs)).first;
                }
            } else ++result.cache_hits;
            domain.intersect_with(cached->second);
        }
        for (const TaskNode* b : op->child_nodes) {
            if (!b || b->op_num < 0 || b->op_num >= state.num_nodes)
                return unsupported("invalid child operation");
            const int target = position(b->op_num);
            if (target < 0) continue;
            children.push_back(b->op_num);
            auto cached = to_target.find(target);
            if (cached == to_target.end() && state.use_router) {
                ++result.bfs_queries;
                PeMask reached = router::reachable_to(state, target, incoming);
                reached.intersect_with(free_mask);
                cached = to_target.emplace(target, std::move(reached)).first;
            }
            else if (cached == to_target.end())
                cached = to_target.emplace(target, reachable({target}, incoming)).first;
            else ++result.cache_hits;
            domain.intersect_with(cached->second);
        }
        if (parents.empty() && children.empty()) continue;
        ++result.frontier_nodes;
        if (!domain.any()) {
            result.status = Status::DeadEnd;
            result.reason = Reason::EmptyDomain;
            result.blocked_op = op->op_num;
            result.parents = std::move(parents);
            result.children = std::move(children);
            return result;
        }
    }
    if (state.remainestimate) {
        result.remainder = remain::estimate(state);
        if (result.remainder.insufficient) {
            result.status = Status::DeadEnd;
            result.reason = Reason::BottleneckCapacity;
        }
    }
    return result;
}

} // namespace frontier
} // namespace ariadne
