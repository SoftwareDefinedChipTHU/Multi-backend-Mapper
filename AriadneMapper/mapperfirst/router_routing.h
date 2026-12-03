#pragma once

#include "montecarlo.h"
#include <limits>

namespace ariadne {
namespace router {

inline bool valid_slots(int slots) {
    return slots > 1 && (slots & (slots - 1)) == 0;
}

// Optimistic routing domains for frontier checks. PE occupancy constrains
// endpoints only; a full compute PE's router can still forward tokens.
inline PeMask reachable_from(const Env& env, int source, int source_pe) {
    const int p = env.cgra_len;
    PeMask domain(p), seen(p);
    for (int pe : env.connectionPEs[source_pe]) domain.set(pe);
    std::vector<int> queue;
    const auto tree = env.router_alias.find(source);
    if (tree != env.router_alias.end() && !tree->second.empty()) queue = tree->second;
    else if (env.router_entries[source_pe] < env.router_slots) queue.push_back(source_pe);
    for (int r : queue) { seen.set(r); domain.set(r); }
    for (std::size_t i = 0; i < queue.size(); ++i)
        for (int next : env.connectionPEs[queue[i]])
            if (!seen.contains(next) && env.router_entries[next] < env.router_slots) {
                seen.set(next); domain.set(next); queue.push_back(next);
            }
    return domain;
}

inline PeMask reachable_to(const Env& env, int target_pe,
    const std::vector<std::vector<int>>& incoming) {
    const int p = env.cgra_len;
    PeMask domain(p), seen(p);
    for (int pe : incoming[target_pe]) domain.set(pe);
    std::vector<int> queue;
    if (env.router_entries[target_pe] < env.router_slots) queue.push_back(target_pe);
    for (int r : queue) { seen.set(r); domain.set(r); }
    for (std::size_t i = 0; i < queue.size(); ++i)
        for (int next : incoming[queue[i]])
            if (!seen.contains(next) && env.router_entries[next] < env.router_slots) {
                seen.set(next); domain.set(next); queue.push_back(next);
            }
    return domain;
}

// Search only routers. Existing nodes of this source's tree are seeds,
// never transit nodes: an extension cannot give a router a second parent.
inline RouteResult find_route(const Env& env, int source, int source_pe, int target_pe) {
    RouteResult result;
    const int p = env.cgra_len;
    if (!env.use_router || env.II != 1 || env.useCluster || !valid_slots(env.router_slots) ||
        source_pe < 0 || source_pe >= p || target_pe < 0 || target_pe >= p ||
        env.router_entries.size() != static_cast<std::size_t>(p) ||
        env.router_link_load.size() != static_cast<std::size_t>(p) ||
        env.cgra_type[source_pe][target_pe] < MAXPENALTY) return result;

    std::vector<bool> covered(p, false);
    const auto tree = env.router_alias.find(source);
    const bool fresh = tree == env.router_alias.end() || tree->second.empty();
    if (!fresh) {
        for (int r : tree->second) covered[r] = true;
        if (covered[target_pe]) {
            result.distance = 0;
            result.path = {target_pe + p, target_pe};
            return result;
        }
    }
    if (fresh && env.router_entries[source_pe] >= env.router_slots) return result;

    const auto entry_cost = [&](int r) {
        const double used = static_cast<double>(env.router_entries[r]) / env.router_slots;
        if (env.route_cost_mode == RouteCostMode::Piecewise)
            return (used < 0.5 ? 1.0 : used < 0.75 ? 2.0 : 4.0) / env.router_slots;
        const double free = 1.0 - used;
        return (1.0 + env.parameters.route_barrier_eta * used * used / (free * free)) /
            env.router_slots;
    };
    const double infinity = std::numeric_limits<double>::infinity();
    std::vector<double> distance(p, infinity);
    std::vector<int> parent(p, -1);
    std::vector<bool> visited(p, false);
    if (fresh) distance[source_pe] = entry_cost(source_pe);
    else for (int r : tree->second) distance[r] = 0;

    for (int iteration = 0; iteration < p; ++iteration) {
        int from = -1;
        for (int r = 0; r < p; ++r)
            if (!visited[r] && (from < 0 || distance[r] < distance[from])) from = r;
        if (from < 0 || !std::isfinite(distance[from])) break;
        if (from == target_pe) break;
        visited[from] = true;
        for (int to : env.connectionPEs[from]) {
            if (to == from || visited[to] || covered[to] ||
                env.router_entries[to] >= env.router_slots) continue;
            const double cost = distance[from] + 1.0 + entry_cost(to) +
                0.25 * env.router_link_load[from][to];
            if (cost < distance[to]) {
                distance[to] = cost;
                parent[to] = from;
            }
        }
    }
    if (!std::isfinite(distance[target_pe])) return result;
    std::vector<int> routers;
    for (int r = target_pe; r >= 0; r = parent[r]) routers.push_back(r + p);
    std::reverse(routers.begin(), routers.end());
    if (fresh) result.path.push_back(source_pe);
    result.path.insert(result.path.end(), routers.begin(), routers.end());
    result.path.push_back(target_pe);
    result.distance = distance[target_pe];
    return result;
}

inline void append_hops(Env& env, int source, const RouteResult& route) {
    const std::size_t first = route.path.front() < env.cgra_len ? 1 : 0;
    auto& parents = env.router_parent[source];
    auto& aliases = env.router_alias[source];
    int previous = -1;
    for (std::size_t i = first; i + 1 < route.path.size(); ++i) {
        const int r = route.path[i] - env.cgra_len;
        if (parents.find(r) == parents.end()) {
            parents[r] = previous;
            aliases.push_back(r);
            ++env.router_entries[r];
            if (previous >= 0) ++env.router_link_load[previous][r];
        }
        previous = r;
    }
    env.router_route_cost += route.distance;
}

inline bool connect(Env& env, int source, int target, int source_pe, int target_pe) {
    const std::vector<int> pair{source, target};
    if (std::find(env.routingNodePair.begin(), env.routingNodePair.end(), pair) !=
        env.routingNodePair.end()) return true;
    const RouteResult route = find_route(env, source, source_pe, target_pe);
    if (route.path.empty()) return false;
    append_hops(env, source, route);
    env.routingNodePair.push_back(pair);
    env.routingPath.push_back(route.path);
    const std::vector<int> pe_pair{source_pe, target_pe};
    if (std::find(env.resolvedPair.begin(), env.resolvedPair.end(), pe_pair) ==
        env.resolvedPair.end()) env.resolvedPair.push_back(pe_pair);
    return true;
}

} // namespace router
} // namespace ariadne
