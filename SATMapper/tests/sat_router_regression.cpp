#include "../SATMapper.h"
#include "../SATModel.h"
#include "cadical.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

using namespace ariadne::sat;
namespace {
void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
Graph graphOf(int count, std::vector<Edge> edges) {
    Graph g;
    for (int i = 0; i < count; ++i) {
        Node n; n.original_id = i; n.opcode = "add"; n.name = "add" + std::to_string(i);
        g.nodes.push_back(n); g.original_ops.push_back(i);
    }
    g.edges = std::move(edges);
    return g;
}
Topology line(int count) {
    Topology t; t.links.assign(count, std::vector<int>(count)); t.ls_pe.assign(count, 1);
    for (int p = 0; p < count; ++p) for (int q = 0; q < count; ++q)
        if (p == q || p + 1 == q || q + 1 == p) t.links[p][q] = 1;
    return t;
}
MappingResult pinned(const Graph& g, const Topology& t, Options o, const std::vector<int>& placement) {
    o.cnf_path = "build/sat_router/pinned.cnf";
    SATModel model(g, t, o);
    std::ifstream index(o.cnf_path + ".vars");
    std::string text;
    while (std::getline(index, text)) {
        std::istringstream fields(text); int id, u, p; std::string kind;
        if (fields >> id >> kind >> u >> p && kind == "X" && placement[u] == p) model.solver().assume(id);
    }
    return model.decode(model.solve(10));
}

// Independent reference enumerates placements and bounded physical walks,
// then counts source tags and checks a unique parent across the chosen paths.
bool reference(const Graph& g, const Topology& t, const Options& o) {
    const int pes = static_cast<int>(t.links.size());
    std::vector<int> placement(g.nodes.size()), operations(pes);
    std::vector<std::vector<int>> selected(g.edges.size());
    std::function<bool(std::size_t)> routes;
    routes = [&](std::size_t e) {
        if (e == g.edges.size()) {
            std::vector<std::map<int, int>> parents(g.nodes.size());
            std::vector<std::set<int>> tags(pes);
            for (std::size_t j = 0; j < g.edges.size(); ++j) {
                const auto& edge = g.edges[j];
                if (t.links[placement[edge.source]][placement[edge.target]] == 1) continue;
                for (std::size_t k = 0; k < selected[j].size(); ++k) {
                    const int r = selected[j][k], parent = k ? selected[j][k - 1] : -1;
                    const auto inserted = parents[edge.source].emplace(r, parent);
                    if (!inserted.second && inserted.first->second != parent) return false;
                    tags[r].insert(edge.source);
                }
            }
            return std::all_of(tags.begin(), tags.end(), [&](const std::set<int>& s) {
                return s.size() <= static_cast<std::size_t>(o.router_slots);
            });
        }
        const auto& edge = g.edges[e];
        const int start = placement[edge.source], target = placement[edge.target];
        if (t.links[start][target] == 1) return routes(e + 1);
        std::vector<int> path{start}; std::set<int> visited{start};
        std::function<bool(int)> walk = [&](int p) {
            if (p == target) { selected[e] = path; return routes(e + 1); }
            if (path.size() - 1 == static_cast<std::size_t>(o.max_route)) return false;
            for (int q = 0; q < pes; ++q) if (t.links[p][q] == 1 && !visited.count(q)) {
                visited.insert(q); path.push_back(q);
                if (walk(q)) return true;
                path.pop_back(); visited.erase(q);
            }
            return false;
        };
        return walk(start);
    };
    std::function<bool(std::size_t)> place = [&](std::size_t u) {
        if (u == g.nodes.size()) return routes(0);
        for (int p = 0; p < pes; ++p) if (operations[p] < o.upper && (!g.nodes[u].isMemory() || t.ls_pe[p])) {
            ++operations[p]; placement[u] = p;
            if (place(u + 1)) return true;
            --operations[p];
        }
        return false;
    };
    return place(0);
}
}

int main() {
    try {
        std::filesystem::create_directories("build/sat_router");
        Options o; o.router = true; o.router_slots = 2; o.upper = 2; o.max_route = 3;
        auto t = line(4);
        const auto g = graphOf(8, {{0, 1, 0}});
        const std::vector<int> fixed{0, 3, 0, 1, 1, 2, 2, 3};
        auto r = pinned(g, t, o, fixed);
        check(r.status == Status::sat, "Full intermediate PEs must still support router forwarding");
        check(r.paths[0] == std::vector<int>({0, 4, 5, 6, 7, 3}), "Injection/ejection ABI mismatch");
        check(r.resource_load == std::vector<int>({2, 2, 2, 2}), "Router consumed a PE instruction");
        check(r.router_load == std::vector<int>({1, 1, 1, 1}), "Endpoint routers must consume tags");
        o.max_route = 2;
        check(pinned(g, t, o, fixed).status == Status::unsat, "Depth bound must reject three router hops");
        o.max_route = 3; o.upper = 3;
        check(pinned(graphOf(6, {{0, 3, 0}, {1, 4, 0}, {2, 5, 0}}), t, o,
                     {0, 0, 0, 3, 3, 3}).status == Status::unsat, "Distinct source tags exceed router capacity");
        r = pinned(graphOf(4, {{0, 1, 0}, {0, 2, 0}, {0, 3, 0}}), t, o, {0, 3, 3, 2});
        check(r.status == Status::sat && r.router_load == std::vector<int>({1, 1, 1, 1}),
              "Multicast consumers must share one source entry per router");
        writeMapping("build/sat_router/router_multicast.map", graphOf(4, {{0, 1, 0}, {0, 2, 0}, {0, 3, 0}}), r);
        std::ifstream serialized("build/sat_router/router_multicast.map");
        const std::string map_text((std::istreambuf_iterator<char>(serialized)), {});
        check(map_text.rfind(']') < map_text.find("mapping dumped over!"),
              "Router statistics must not be mistaken for paths by the legacy assembler");

        const auto forged_graph = graphOf(3, {{0, 1, 0}, {0, 2, 0}});
        t.links = {{1,1,1,0},{0,1,0,1},{0,0,1,1},{0,0,0,1}};
        auto forged = pinned(forged_graph, t, o, {0,3,3});
        check(forged.status == Status::sat, "Diamond tree should be feasible");
        forged.paths = {{0,4,5,7,3},{0,4,6,7,3}};
        bool rejected = false;
        try { validateMapping(forged_graph, t, o, forged); }
        catch (const std::runtime_error& error) { rejected = std::string(error.what()).find("two parents") != std::string::npos; }
        check(rejected, "Validator must reject assembler grafts");

        int cases = 0; o.upper = 1;
        for (int mask = 0; mask < 64; ++mask) {
            Topology small; small.links.assign(3, std::vector<int>(3)); small.ls_pe.assign(3, 1);
            int bit = 0;
            for (int p = 0; p < 3; ++p) for (int q = 0; q < 3; ++q)
                small.links[p][q] = p == q ? 1 : ((mask >> bit++) & 1);
            for (const auto& edges : std::vector<std::vector<Edge>>{
                    {{0,1,0},{0,2,0}}, {{0,1,0},{1,2,0},{2,0,0}}, {{0,2,0},{1,2,0}}}) {
                for (int hops : {1,2}) {
                    o.max_route = hops; const auto problem = graphOf(3, edges);
                    check((solve(problem, small, o).status == Status::sat) == reference(problem, small, o),
                          "Router SAT differs from exhaustive physical routing reference");
                    ++cases;
                }
            }
        }
        const auto four = makeRouterTopology(36, 12, 2), eight = makeRouterTopology(36, 12, 1);
        for (int p = 0; p < 36; ++p) {
            check(std::count(four.links[p].begin(), four.links[p].end(), 1) == 5, "Four-neighbour topology mismatch");
            check(std::count(eight.links[p].begin(), eight.links[p].end(), 1) == 9, "Eight-neighbour topology mismatch");
        }
        std::cout << "PASS: independent PE/router capacities, hop bound, multicast, injection/ejection, graft rejection\n"
                  << "PASS: " << cases << " exhaustive directed topology/DFG cases, four/eight topologies\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n'; return 1;
    }
}
