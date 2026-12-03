#pragma once

#include "montecarlo.h"
#include "router_routing.h"
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>

namespace ariadne {
namespace remain {

// One progress unit at most. Keep this in sync with the autoB lower bound.
constexpr double kRewardWeight = 1.0;

struct Result {
    bool insufficient = false;
    double risk = 0.0;
    std::size_t gates_checked = 0;
    std::vector<int> gate;
    long long capacity = 0;
    long long demand = 0;
    long long slack = 0;
    bool router_gate = false;
    long long remaining_router_entries = 0;
    long long free_router_entries = 0;
};

// C(op) means computing op in the gate; F(op) means forwarding op's value
// there. An edge needs at least one of its two alternatives. Pairwise
// disjoint alternative sets require distinct NEW instructions. In particular,
// fanout can share F(source), and different inputs can share C(consumer).
using Instruction = std::pair<int, bool>; // false: compute, true: forward
using Demand = std::pair<Instruction, Instruction>;

inline Demand alternatives(int source, int future, bool source_placed) {
    Instruction a(source, true);
    Instruction b(source_placed ? future : source, false);
    if (b < a) std::swap(a, b);
    return {a, b};
}

inline long long independent_demand(std::vector<Demand> demands) {
    std::sort(demands.begin(), demands.end());
    demands.erase(std::unique(demands.begin(), demands.end()), demands.end());
    std::set<Instruction> claimed;
    long long lower_bound = 0;
    for (const auto& demand : demands) {
        if (claimed.count(demand.first) || claimed.count(demand.second)) continue;
        claimed.insert(demand.first);
        claimed.insert(demand.second);
        ++lower_bound;
    }
    return lower_bound;
}

// In router mode compute instructions and source-tag entries have separate
// budgets. Domain gates give necessary capacity bounds for computations;
// disjoint requirements of one producer require distinct router entries.
// Shared fanout and existing source trees are counted only once.
inline Result estimate_router(const Env& state, const std::vector<int>& free) {
    Result result;
    const int p = state.cgra_len;
    if (!router::valid_slots(state.router_slots) || state.router_entries.size() != static_cast<std::size_t>(p))
        throw std::invalid_argument("remainestimate requires consistent router capacity");
    std::vector<std::vector<int>> incoming(p);
    std::vector<int> router_free(p), all_routers, all_compute;
    PeMask compute(p), memory(p);
    for (int r = 0; r < p; ++r) {
        router_free[r] = state.router_slots - state.router_entries[r];
        if (router_free[r] < 0 || router_free[r] > state.router_slots) {
            result.risk = 1; return result;
        }
        result.free_router_entries += router_free[r];
        if (router_free[r]) all_routers.push_back(r);
        if (free[r]) { compute.set(r); all_compute.push_back(r); if (state.lspe[r]) memory.set(r); }
        for (int next : state.connectionPEs[r]) incoming[next].push_back(r);
    }
    std::vector<std::vector<int>> domains(state.num_nodes);
    std::map<int, PeMask> from_source, to_target;
    std::set<std::vector<int>> compute_gates{all_compute};
    const auto position = [&](int op) { return state.op_mapping_list[op][1]; };
    for (const TaskNode* node : state.opnodes_list) {
        if (position(node->op_num) >= 0) continue;
        PeMask domain = (node->node_type == 24 || node->node_type == 25) ? memory : compute;
        for (const TaskNode* parent : node->parent_nodes) {
            const int ps = position(parent->op_num);
            if (ps < 0) continue;
            auto found = from_source.find(parent->op_num);
            if (found == from_source.end()) found = from_source.emplace(parent->op_num,
                router::reachable_from(state, parent->op_num, ps)).first;
            domain.intersect_with(found->second);
        }
        for (const TaskNode* child : node->child_nodes) {
            const int pd = position(child->op_num);
            if (pd < 0) continue;
            auto found = to_target.find(pd);
            if (found == to_target.end()) found = to_target.emplace(pd,
                router::reachable_to(state, pd, incoming)).first;
            domain.intersect_with(found->second);
        }
        auto& choices = domains[node->op_num];
        for (int r = 0; r < p; ++r) if (domain.contains(r)) choices.push_back(r);
        compute_gates.insert(choices);
    }
    const auto record = [&](const std::vector<int>& gate, long long capacity, long long demand, bool routers) {
        if (!demand) return;
        ++result.gates_checked;
        const long long slack = capacity - demand;
        const double risk = 1.0 / (1.0 + static_cast<double>((std::max)(0LL, slack)));
        if (risk > result.risk || (slack < 0 && !result.insufficient)) {
            result.risk = risk; result.gate = gate; result.capacity = capacity;
            result.demand = demand; result.slack = slack; result.router_gate = routers;
        }
        result.insufficient = result.insufficient || slack < 0;
    };
    for (const auto& gate : compute_gates) {
        long long capacity = 0, demand = 0;
        for (int r : gate) capacity += free[r];
        for (const TaskNode* node : state.opnodes_list)
            if (position(node->op_num) < 0 && std::includes(gate.begin(), gate.end(),
                domains[node->op_num].begin(), domains[node->op_num].end())) ++demand;
        record(gate, capacity, demand, false);
    }

    std::map<int, std::vector<std::vector<int>>> requirements;
    std::map<int, int> mandatory_hops;
    const auto covered = [&](int source, int r) {
        const auto tree = state.router_parent.find(source);
        return tree != state.router_parent.end() && tree->second.count(r);
    };
    for (const TaskNode* source : state.opnodes_list) {
        const int s = source->op_num, ps = position(s);
        int longest_minimum = 0;
        std::vector<int> distances(p, p+1), queue;
        if (ps >= 0) {
            const auto tree = state.router_alias.find(s);
            if (tree != state.router_alias.end() && !tree->second.empty()) {
                for (int r : tree->second) { distances[r] = 0; queue.push_back(r); }
            } else if (router_free[ps]) { distances[ps] = 1; queue.push_back(ps); }
            for (std::size_t i = 0; i < queue.size(); ++i)
                for (int r : state.connectionPEs[queue[i]])
                    if (router_free[r] && distances[r] > distances[queue[i]]+1) {
                        distances[r] = distances[queue[i]]+1; queue.push_back(r);
                    }
        }
        for (const TaskNode* target : source->child_nodes) {
            const int t = target->op_num, pd = position(t);
            if (ps >= 0 && pd < 0) {
                bool bypass = false;
                int minimum = p+1;
                for (int r : domains[t]) {
                    bypass = bypass || state.cgra_type[ps][r] < MAXPENALTY || covered(s, r);
                    minimum = (std::min)(minimum, distances[r]);
                }
                if (bypass) continue;
                if (!covered(s, ps)) requirements[s].push_back({ps});
                requirements[s].push_back(domains[t]);
                longest_minimum = (std::max)(longest_minimum, minimum);
            } else if (ps < 0 && pd >= 0) {
                bool direct = false;
                for (int r : domains[s]) direct = direct || state.cgra_type[r][pd] < MAXPENALTY;
                if (direct) continue;
                requirements[s].push_back(domains[s]);
                requirements[s].push_back({pd});
                longest_minimum = (std::max)(longest_minimum, 2);
            }
        }
        mandatory_hops[s] = longest_minimum;
        result.remaining_router_entries += longest_minimum;
    }
    std::set<std::vector<int>> gates{all_routers};
    for (auto& source : requirements) {
        auto& needs = source.second;
        std::sort(needs.begin(), needs.end());
        needs.erase(std::unique(needs.begin(), needs.end()), needs.end());
        std::vector<int> combined;
        for (const auto& need : needs) {
            gates.insert(need); combined.insert(combined.end(), need.begin(), need.end());
        }
        std::sort(combined.begin(), combined.end());
        combined.erase(std::unique(combined.begin(), combined.end()), combined.end());
        gates.insert(combined);
    }
    for (const auto& gate : gates) {
        long long capacity = 0, demand = 0;
        for (int r : gate) capacity += router_free[r];
        for (const auto& source : requirements) {
            std::set<int> claimed;
            for (const auto& need : source.second) {
                if (!std::includes(gate.begin(), gate.end(), need.begin(), need.end())) continue;
                bool overlap = false;
                for (int r : need) overlap = overlap || claimed.count(r);
                if (!overlap) { ++demand; claimed.insert(need.begin(), need.end()); }
            }
        }
        record(gate, capacity, demand, true);
    }
    record(all_routers, result.free_router_entries, result.remaining_router_entries, true);
    return result;
}

// Necessary conditions only, for ordinary II=1, unit-weight mapping. A full
// source without another copy must leave through a free outgoing neighbor;
// an unplaced producer feeding a full consumer must enter through a free
// incoming neighbor. The compute endpoint itself may occupy that neighbor.
// Existing aliases away from the source are optimistically treated as a
// bypass, even if that copy is itself trapped. This can miss a conflict but
// cannot create an additional mandatory demand. No BFS, Dijkstra, RNG or Env
// mutation. Arbitrarily many PEs and directed topologies are supported.
inline Result estimate(const Env& state) {
    Result result;
    const int p = state.cgra_len;
    if (state.useCluster != 0 || state.II != 1 || p <= 0 || state.upper <= 0 ||
        state.pe_mapping_list.size() != static_cast<std::size_t>(p) ||
        state.connectionPEs.size() != static_cast<std::size_t>(p) ||
        state.op_mapping_list.size() != state.opnodes_list.size() ||
        state.opnodes_list.size() != static_cast<std::size_t>(state.num_nodes))
        throw std::invalid_argument("remainestimate requires ordinary mapping, II=1 and consistent dimensions");
    std::vector<int> free(p);
    bool has_full_pe = false;
    for (int pe = 0; pe < p; ++pe) {
        if (state.pe_mapping_list[pe].size() != 1)
            throw std::invalid_argument("remainestimate requires a single II slot");
        const int used = state.pe_mapping_list[pe][0] + 1;
        if (used < 0 || used > state.upper) {
            // A failed rollout may already have exceeded capacity. It gets the
            // maximum soft risk; the real-commit capacity check rejects it.
            result.risk = 1.0;
            return result;
        }
        free[pe] = state.upper - used;
        has_full_pe = has_full_pe || free[pe] == 0;
    }
    if (state.use_router) return estimate_router(state, free);
    if (!has_full_pe) return result;

    std::vector<std::vector<Demand>> outgoing(p), incoming(p);
    for (const TaskNode* source : state.opnodes_list) {
        if (!source || source->clusterWeight != 1 || source->op_num < 0 ||
            source->op_num >= state.num_nodes)
            throw std::invalid_argument("remainestimate requires valid unit-weight operations");
        const int s = source->op_num;
        const int source_pe = state.op_mapping_list[s][1];
        bool other_copy = false;
        const auto copies = state.alias.find(s);
        if (copies != state.alias.end())
            for (int pe : copies->second) other_copy = other_copy || pe != source_pe;
        for (const TaskNode* target : source->child_nodes) {
            if (!target || target->op_num < 0 || target->op_num >= state.num_nodes)
                throw std::invalid_argument("remainestimate encountered an invalid dependency");
            const int t = target->op_num;
            const int target_pe = state.op_mapping_list[t][1];
            if (source_pe >= 0 && target_pe < 0 && free[source_pe] == 0 && !other_copy)
                outgoing[source_pe].push_back(alternatives(s, t, true));
            else if (source_pe < 0 && target_pe >= 0 && free[target_pe] == 0)
                incoming[target_pe].push_back(alternatives(s, t, false));
        }
    }

    std::vector<std::vector<int>> reverse(p);
    for (int pe = 0; pe < p; ++pe)
        for (int next : state.connectionPEs[pe]) reverse[next].push_back(pe);
    std::map<std::vector<int>, std::vector<Demand>> groups;
    std::set<std::vector<int>> gates;
    const auto neighbors = [&](const std::vector<int>& adjacent) {
        std::vector<int> gate;
        for (int pe : adjacent) if (free[pe] > 0) gate.push_back(pe);
        std::sort(gate.begin(), gate.end());
        gate.erase(std::unique(gate.begin(), gate.end()), gate.end());
        return gate;
    };
    for (int pe = 0; pe < p; ++pe) {
        if (outgoing[pe].empty() && incoming[pe].empty()) continue;
        std::vector<int> both;
        const auto add = [&](const std::vector<int>& gate, const std::vector<Demand>& demands) {
            if (demands.empty()) return;
            auto& group = groups[gate];
            group.insert(group.end(), demands.begin(), demands.end());
            gates.insert(gate);
            both.insert(both.end(), gate.begin(), gate.end());
        };
        add(neighbors(state.connectionPEs[pe]), outgoing[pe]);
        add(neighbors(reverse[pe]), incoming[pe]);
        std::sort(both.begin(), both.end());
        both.erase(std::unique(both.begin(), both.end()), both.end());
        gates.insert(both);
    }
    for (const auto& gate : gates) {
        std::vector<Demand> demands;
        for (const auto& group : groups) {
            // Different full endpoints may compete for the very same gate.
            if (std::includes(gate.begin(), gate.end(), group.first.begin(), group.first.end()))
                demands.insert(demands.end(), group.second.begin(), group.second.end());
        }
        const long long demand = independent_demand(std::move(demands));
        if (!demand) continue;
        ++result.gates_checked;
        long long capacity = 0;
        for (int pe : gate) capacity += free[pe];
        const long long slack = capacity - demand;
        const double risk = 1.0 / (1.0 + static_cast<double>((std::max)(0LL, slack)));
        if (risk > result.risk || (slack < 0 && !result.insufficient)) {
            result.risk = risk;
            result.gate = gate;
            result.capacity = capacity;
            result.demand = demand;
            result.slack = slack;
        }
        result.insufficient = result.insufficient || slack < 0;
    }
    return result;
}

inline double adjust_reward(const Env& state, double reward) {
    return state.remainestimate ? reward - kRewardWeight * estimate(state).risk : reward;
}

} // namespace remain
} // namespace ariadne
