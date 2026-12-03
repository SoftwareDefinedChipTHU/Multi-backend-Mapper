#pragma once

#include "router_routing.h"
#include <set>

namespace ariadne {
namespace router {

struct Validation {
    std::vector<std::string> errors;
    std::vector<int> entries;
    std::vector<std::vector<int>> links;
    std::map<int, std::map<int, int>> parents;
};

// Reconstruct from serialized paths rather than trusting the mutable ledgers.
inline Validation validate(const Env& env) {
    Validation out;
    const int p = env.cgra_len;
    const auto fail = [&](const std::string& message) { out.errors.push_back(message); };
    if (!env.use_router) return out;
    if (env.II != 1 || env.useCluster || !valid_slots(env.router_slots))
        fail("router mapping requires II=1, no clusters and power-of-two slots > 1");
    if (!env.alias.empty() || !env.addedRoute.empty() || !env.route_mapping_list.empty() ||
        !env.current_routepe.empty() || !env.current_routepair.empty())
        fail("router mapping contains fixed-network PE forwarding state");
    if (!std::isfinite(env.router_route_cost) || env.router_route_cost < 0)
        fail("invalid accumulated router cost");
    if (p <= 0 || env.cgra_type.size() != static_cast<std::size_t>(p)) {
        fail("invalid router topology"); return out;
    }
    for (const auto& row : env.cgra_type) if (row.size() != static_cast<std::size_t>(p)) {
        fail("invalid router topology row"); return out;
    }
    out.entries.assign(p, 0);
    out.links.assign(p, std::vector<int>(p, 0));
    std::map<int, std::set<int>> vertices;
    std::map<int, int> roots;
    std::map<int, std::set<int>> deliveries;
    const auto pe = [p](int r) { return r >= 0 && r < p; };
    const auto router = [p](int r) { return r >= p && r < 2 * p; };
    for (std::size_t i = 0; i < env.routingPath.size() && i < env.routingNodePair.size(); ++i) {
        const auto& pair = env.routingNodePair[i];
        const auto& path = env.routingPath[i];
        if (pair.size() != 2 || path.size() < 2) { fail("malformed router route record"); continue; }
        if (pair[0] < 0 || pair[1] < 0 || pair[0] >= static_cast<int>(env.op_mapping_list.size()) ||
            pair[1] >= static_cast<int>(env.op_mapping_list.size()) ||
            env.op_mapping_list[pair[0]].size() < 2 || env.op_mapping_list[pair[1]].size() < 2) {
            fail("invalid router edge endpoints"); continue;
        }
        const int source = pair[0], ps = env.op_mapping_list[source][1], pd = env.op_mapping_list[pair[1]][1];
        if (!pe(ps) || !pe(pd)) { fail("router edge has invalid PE placement"); continue; }
        const bool routed = std::any_of(path.begin(), path.end(), [&](int r) { return !pe(r); });
        if (!routed) {
            if (path.size() != 2 || path.front() != ps || path.back() != pd || env.cgra_type[ps][pd] >= MAXPENALTY)
                fail("router mode fixed path must be a direct source-to-neighbour delivery");
            continue;
        }
        if (env.cgra_type[ps][pd] < MAXPENALTY) fail("router delivery to source's fixed-network neighbour");
        const std::size_t first = pe(path.front()) ? 1 : 0;
        if (path.back() != pd || path[path.size()-2] != pd+p || first+1 >= path.size() ||
            (first == 1 && (path.front() != ps || path[1] != ps+p))) {
            fail("router injection or local delivery differs from placement"); continue;
        }
        bool valid = true;
        std::set<int> seen;
        for (std::size_t h = first; h+1 < path.size(); ++h) {
            if (!router(path[h]) || !seen.insert(path[h]).second) valid = false;
            if (h > first && router(path[h-1]) && router(path[h]) &&
                env.cgra_type[path[h-1]-p][path[h]-p] >= MAXPENALTY) valid = false;
        }
        if (!valid) { fail("mixed PE/router path, invalid router, cycle or disconnected router hop"); continue; }
        roots[source] = ps;
        deliveries[source].insert(pd);
        auto& parents = out.parents[source];
        if (first == 1) {
            const auto root = parents.emplace(ps, -1);
            if (!root.second && root.first->second != -1) fail("router root has an incoming parent");
        }
        for (std::size_t h = first; h+1 < path.size(); ++h) {
            const int r = path[h]-p;
            vertices[source].insert(r);
            if (h > first) {
                const int parent = path[h-1]-p;
                const auto entry = parents.emplace(r, parent);
                if (!entry.second && entry.first->second != parent) fail("source router has two parents (assembler graft)");
            }
        }
    }
    for (const auto& tree : vertices) {
        const int source = tree.first, root = roots[source];
        const auto& parents = out.parents[source];
        const auto root_entry = parents.find(root);
        if (root_entry == parents.end() || root_entry->second != -1) fail("router tree has no source injection");
        for (int r : tree.second) {
            std::set<int> visited;
            int cursor = r;
            while (cursor != root && visited.insert(cursor).second) {
                const auto parent = parents.find(cursor);
                if (parent == parents.end()) break;
                cursor = parent->second;
            }
            if (cursor != root) fail("router branch is disconnected from its source tree");
            ++out.entries[r];
            const auto parent = parents.find(r);
            if (parent != parents.end() && pe(parent->second)) ++out.links[parent->second][r];
        }
        const auto aliases = env.router_alias.find(source);
        if (aliases == env.router_alias.end() || aliases->second.empty() || aliases->second.front() != root ||
            std::set<int>(aliases->second.begin(), aliases->second.end()) != tree.second ||
            aliases->second.size() != tree.second.size()) fail("router alias ledger differs from serialized tree");
    }
    if (out.parents != env.router_parent || env.router_alias.size() != vertices.size())
        fail("router source/parent ledger differs from serialized trees");
    if (out.entries != env.router_entries) fail("router entry counts differ from source tags in paths");
    if (out.links != env.router_link_load) fail("router link loads differ from source trees");
    for (int count : out.entries) if (count > env.router_slots) fail("router table capacity exceeded");
    return out;
}

} // namespace router
} // namespace ariadne
