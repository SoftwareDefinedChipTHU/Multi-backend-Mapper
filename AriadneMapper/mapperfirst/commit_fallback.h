#pragma once

#include "montecarlo.h"
#include "frontier_guard.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

namespace ariadne {
namespace commit {

struct AttemptedAction {
    int action;
    PlacementMode mode;
};

inline bool was_tried(const std::vector<AttemptedAction>& tried, int action, PlacementMode mode) {
    for (const auto& item : tried) if (item.action == action && item.mode == mode) return true;
    return false;
}

struct ScoredAction {
    int action;
    PlacementMode mode;
    double score;
};

struct CommitResult {
    std::unique_ptr<Env> state;
    int action = -1;
    PlacementMode mode = PlacementMode::Direct;
    std::size_t attempts = 0;
    std::size_t rejected = 0;
    std::size_t direct_checks = 0;
    std::size_t routing_attempts = 0;
    std::size_t guard_checks = 0, guard_rejected = 0;
    std::size_t guard_empty_domains = 0, guard_capacity = 0, guard_memory = 0;
    std::size_t guard_bottleneck = 0;
    std::size_t guard_frontier_nodes = 0, guard_bfs_queries = 0, guard_cache_hits = 0;
    double guard_seconds = 0, guard_max_seconds = 0;
};

struct CommitCounters {
    std::size_t decisions = 0;
    std::size_t attempts = 0;
    std::size_t rejected = 0;
    std::size_t recovered = 0;
    std::size_t exhausted = 0;
    std::size_t direct_checks = 0;
    std::size_t routing_attempts = 0;
    std::size_t guard_checks = 0, guard_rejected = 0;
    std::size_t guard_empty_domains = 0, guard_capacity = 0, guard_memory = 0;
    std::size_t guard_bottleneck = 0;
    std::size_t guard_frontier_nodes = 0, guard_bfs_queries = 0, guard_cache_hits = 0;
    double guard_seconds = 0, guard_max_seconds = 0;

    void record(const CommitResult& result) {
        ++decisions;
        attempts += result.attempts;
        rejected += result.rejected;
        direct_checks += result.direct_checks;
        routing_attempts += result.routing_attempts;
        guard_checks += result.guard_checks;
        guard_rejected += result.guard_rejected;
        guard_empty_domains += result.guard_empty_domains;
        guard_capacity += result.guard_capacity;
        guard_memory += result.guard_memory;
        guard_bottleneck += result.guard_bottleneck;
        guard_frontier_nodes += result.guard_frontier_nodes;
        guard_bfs_queries += result.guard_bfs_queries;
        guard_cache_hits += result.guard_cache_hits;
        guard_seconds += result.guard_seconds;
        guard_max_seconds = (std::max)(guard_max_seconds, result.guard_max_seconds);
        if (!result.state) ++exhausted;
        else if (result.rejected != 0) ++recovered;
    }

    void print() const {
        std::cout << "[commit-fallback] decisions=" << decisions
                  << " attempts=" << attempts << " rejected=" << rejected
                  << " recovered=" << recovered << " exhausted=" << exhausted
                  << " direct_checks=" << direct_checks << " routing_attempts=" << routing_attempts
                  << std::endl;
        if (guard_checks) {
            std::cout << "[frontier-guard] checks=" << guard_checks << " rejected=" << guard_rejected
                      << " empty_domain=" << guard_empty_domains << " total_capacity=" << guard_capacity
                      << " memory_capacity=" << guard_memory << " frontier_nodes=" << guard_frontier_nodes
                      << " bfs_queries=" << guard_bfs_queries << " cache_hits=" << guard_cache_hits
                      << " seconds=" << guard_seconds << " max_seconds=" << guard_max_seconds << std::endl;
            if (guard_bottleneck)
                std::cout << "[remainestimate] bottleneck_capacity_rejections=" << guard_bottleneck << std::endl;
        }
    }
};

// Keep the original winner first. Rank the remaining expanded actions by
// their final-selection mean reward; preferences only break score ties.
// Unexpanded and nonpreferred legal actions must also be tried before failure.
template <typename Generator>
std::vector<int> ranked_actions(const AvailableActions& legal,
    PlacementMode mode, int first_action,
    const std::vector<ScoredAction>& scores, Generator& generator) {
    struct Candidate { int action; bool scored; double score; bool preferred; };
    std::vector<Candidate> candidates;
    for (int action : legal.actions) {
        Candidate candidate{action, false, 0.0,
            std::find(legal.preferred_actions.begin(), legal.preferred_actions.end(),
                      action) != legal.preferred_actions.end()};
        for (const auto& scored : scores) {
            if (scored.action == action && scored.mode == mode && std::isfinite(scored.score)) {
                candidate.scored = true;
                candidate.score = scored.score;
                break;
            }
        }
        candidates.push_back(candidate);
    }
    std::shuffle(candidates.begin(), candidates.end(), generator);
    std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
        if (a.scored != b.scored) return a.scored;
        if (a.scored && a.score != b.score) return a.score > b.score;
        return a.preferred && !b.preferred;
    });
    std::vector<int> actions;
    if (std::find(legal.actions.begin(), legal.actions.end(), first_action) != legal.actions.end()) {
        actions.push_back(first_action);
    }
    for (const auto& candidate : candidates) {
        if (candidate.action != first_action) actions.push_back(candidate.action);
    }
    return actions;
}

// Rank all eligible PEs, including those outside the direct neighborhood.
// For EACH PE first check direct legality, then run Dijkstra when direct is
// unavailable or fails. Every mutating attempt clones the original prefix.
// j=1 preserves real direct-commit semantics; no rollout calls this code.
template <typename Generator>
CommitResult try_actions(Env& before, int first_action, PlacementMode first_mode,
    const std::vector<ScoredAction>& scores, bool allow_routing, Generator& generator,
    std::vector<AttemptedAction>* tried = nullptr) {
    CommitResult result;
    if (before.routing_penalty < 0 || before.current_node >= before.num_nodes) return result;
    const int node_index = before.current_node;
    const int op_index = before.opnodes_list[node_index]->op_num;
    const auto& direct = before.legal_actions(PlacementMode::Direct);
    AvailableActions eligible = before.legal_actions(allow_routing ? PlacementMode::Routed : PlacementMode::Direct);
    eligible.preferred_actions = direct.preferred_actions;
    const auto actions = ranked_actions(eligible, first_mode, first_action, scores, generator);
    const auto attempt = [&](int action, PlacementMode mode) {
            std::unique_ptr<Env> trial(before.envCopy());
            if (tried) tried->push_back({action, mode});
            ++result.attempts;
            if (mode == PlacementMode::Routed) trial->test_step_mul(action, 0);
            else trial->test_stepNew(action, 0, 1);
            bool capacity_ok = trial->maxInst <= trial->upper - 1;
            for (const auto& pe : trial->pe_mapping_list) {
                for (int slot : pe) capacity_ok = capacity_ok && slot <= trial->upper - 1;
            }
            if (trial->routing_penalty >= 0 && capacity_ok &&
                trial->current_node > node_index && trial->op_mapping_list[op_index][1] == action) {
                if (before.frontier_guard) {
                    const auto started = std::chrono::steady_clock::now();
                    const auto checked = ariadne::frontier::check(*trial);
                    const double elapsed = std::chrono::duration<double>(
                        std::chrono::steady_clock::now() - started).count();
                    ++result.guard_checks;
                    result.guard_seconds += elapsed;
                    result.guard_max_seconds = (std::max)(result.guard_max_seconds, elapsed);
                    result.guard_frontier_nodes += checked.frontier_nodes;
                    result.guard_bfs_queries += checked.bfs_queries;
                    result.guard_cache_hits += checked.cache_hits;
                    if (checked.status == ariadne::frontier::Status::Unsupported)
                        throw std::logic_error("frontier-guard: " + checked.error);
                    if (checked.status == ariadne::frontier::Status::DeadEnd) {
                        ++result.rejected;
                        ++result.guard_rejected;
                        result.guard_empty_domains += checked.reason == ariadne::frontier::Reason::EmptyDomain;
                        result.guard_capacity += checked.reason == ariadne::frontier::Reason::TotalCapacity;
                        result.guard_memory += checked.reason == ariadne::frontier::Reason::MemoryCapacity;
                        result.guard_bottleneck += checked.reason == ariadne::frontier::Reason::BottleneckCapacity;
                        std::cout << "[frontier-guard] node=" << node_index << " rejected PE=" << action
                                  << " mode=" << (mode == PlacementMode::Routed ? "routed" : "direct")
                                  << " reason=" << ariadne::frontier::reason_name(checked.reason)
                                  << " blocked_op=" << checked.blocked_op << " parents=";
                        for (int parent : checked.parents) std::cout << parent << '@' << trial->op_mapping_list[parent][1] << ',';
                        std::cout << " children=";
                        for (int child : checked.children) std::cout << child << '@' << trial->op_mapping_list[child][1] << ',';
                        if (checked.reason == ariadne::frontier::Reason::BottleneckCapacity) {
                            std::cout << " gate=";
                            for (int pe : checked.remainder.gate) std::cout << pe << ',';
                            std::cout << " capacity=" << checked.remainder.capacity
                                      << " demand_lb=" << checked.remainder.demand
                                      << " slack=" << checked.remainder.slack;
                        }
                        std::cout << " free_slots=" << checked.free_slots << " remaining=" << checked.remaining_ops
                                  << " ls_free=" << checked.memory_free_slots << " ls_remaining=" << checked.remaining_memory_ops
                                  << " forwarding=" << trial->current_routepe.size() << " loads=";
                        for (int pe = 0; pe < trial->cgra_len; ++pe)
                            std::cout << (pe ? "," : "") << trial->pe_mapping_list[pe][0] + 1;
                        std::cout << std::endl;
                        return false;
                    }
                }
                result.action = action;
                result.mode = mode;
                result.state = std::move(trial);
                if (result.rejected != 0) {
                    std::cout << "[commit-fallback] node=" << node_index
                              << " accepted PE=" << action
                              << " mode=" << (mode == PlacementMode::Routed ? "routed" : "direct")
                              << " attempts=" << result.attempts << std::endl;
                }
                return true;
            }
            ++result.rejected;
            std::cout << "[commit-fallback] node=" << node_index
                      << " rejected PE=" << action
                      << " mode=" << (mode == PlacementMode::Routed ? "routed" : "direct")
                      << " penalty=" << trial->routing_penalty
                      << " maxInst=" << trial->maxInst << std::endl;
            return false;
    };
    for (int action : actions) {
        const bool direct_legal = std::find(direct.actions.begin(), direct.actions.end(), action) != direct.actions.end();
        const bool direct_new = direct_legal && (!tried || !was_tried(*tried, action, PlacementMode::Direct));
        const bool routed_new = allow_routing && (!tried || !was_tried(*tried, action, PlacementMode::Routed));
        if (!direct_new && !routed_new) continue;
        ++result.direct_checks;
        if (direct_new && attempt(action, PlacementMode::Direct)) return result;
        if (routed_new) {
            std::cout << "[commit-fallback] node=" << node_index << " PE=" << action
                      << " direct=" << (direct_legal ? "failed" : "unavailable")
                      << "; trying Dijkstra" << std::endl;
            ++result.routing_attempts;
            if (attempt(action, PlacementMode::Routed)) return result;
        }
    }
    std::cout << "[commit-fallback] node=" << node_index
              << " all legal candidates exhausted; attempts=" << result.attempts << std::endl;
    return result;
}

} // namespace commit
} // namespace ariadne
