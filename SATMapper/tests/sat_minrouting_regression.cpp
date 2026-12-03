#include "SATMapperMinRouting.h"
#include "cadical.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <thread>

using namespace ariadne::sat;
namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
Graph graphOf(const std::vector<std::string>& opcodes, const std::vector<Edge>& edges) {
    Graph graph;
    for (std::size_t i = 0; i < opcodes.size(); ++i) {
        Node node;
        node.original_id = static_cast<int>(i);
        node.name = opcodes[i] + std::to_string(i);
        node.opcode = opcodes[i];
        graph.nodes.push_back(node);
        graph.original_ops.push_back(static_cast<int>(i));
    }
    graph.edges = edges;
    return graph;
}

// Independent exhaustive placement and physical-path search, including multicast.
int bruteMinimum(const Graph& graph, const Topology& topology, int upper, int hops) {
    const int n = static_cast<int>(graph.nodes.size());
    const int pes = static_cast<int>(topology.links.size());
    int best = -1;
    std::vector<int> placement(n), load(pes);
    std::vector<std::set<int>> used(n);
    std::function<void(int, int)> route = [&](int e, int cost) {
        if (best >= 0 && cost >= best) return;
        if (e == static_cast<int>(graph.edges.size())) { best = cost; return; }
        const auto& edge = graph.edges[e];
        const int start = placement[edge.source], finish = placement[edge.target];
        std::vector<std::vector<int>> paths;
        if (topology.links[start][finish] == 1) paths.push_back({start, finish});
        else {
            std::vector<int> path{start};
            std::set<int> visited{start};
            std::function<void(int)> walk = [&](int p) {
                if (path.size() - 1 >= static_cast<std::size_t>(hops)) return;
                for (int q = 0; q < pes; ++q) {
                    if (topology.links[p][q] != 1 || visited.count(q)) continue;
                    visited.insert(q); path.push_back(q);
                    if (q == finish) paths.push_back(path); else walk(q);
                    path.pop_back(); visited.erase(q);
                }
            };
            walk(start);
        }
        for (const auto& path : paths) {
            std::vector<int> added;
            bool fits = true;
            for (std::size_t k = 1; k + 1 < path.size(); ++k) {
                const int p = path[k];
                if (used[edge.source].insert(p).second) {
                    added.push_back(p);
                    if (++load[p] > upper) fits = false;
                }
            }
            if (fits) route(e + 1, cost + static_cast<int>(added.size()));
            for (int p : added) { --load[p]; used[edge.source].erase(p); }
        }
    };
    std::function<void(int)> place = [&](int u) {
        if (u == n) { route(0, 0); return; }
        for (int p = 0; p < pes; ++p) {
            if (load[p] >= upper || (graph.nodes[u].isMemory() && !topology.ls_pe[p])) continue;
            placement[u] = p; ++load[p]; place(u + 1); --load[p];
        }
    };
    place(0);
    return best;
}

void totalizerTests() {
    for (int n = 0; n <= 7; ++n) {
        for (int bound = 0; bound <= n; ++bound) {
            CaDiCaL::Solver solver;
            solver.set("quiet", 1);
            CNFEncoder cnf(solver);
            std::vector<int> inputs;
            for (int i = 0; i < n; ++i) inputs.push_back(cnf.newVariable());
            const auto thresholds = encodeRoutingTotalizer(cnf, inputs, bound + 1);
            for (int mask = 0; mask < (1 << n); ++mask) {
                int count = 0;
                for (int i = 0; i < n; ++i) {
                    const bool enabled = (mask >> i) & 1;
                    count += enabled;
                    solver.assume(enabled ? inputs[i] : -inputs[i]);
                }
                if (bound < static_cast<int>(thresholds.size())) solver.assume(-thresholds[bound]);
                check((solver.solve() == 10) == (count <= bound), "Totalizer arithmetic incorrect");
            }
        }
    }
}

MappingResult compare(const Graph& graph, const Topology& topology, int upper) {
    Options options;
    options.upper = upper; options.max_route = 2; options.time_limit_seconds = 0;
    const auto result = solveMinRouting(graph, topology, options);
    const int expected = bruteMinimum(graph, topology, upper, 2);
    check((result.status == Status::sat) == (expected >= 0), "Optimization feasibility differs");
    if (expected >= 0) {
        validateMapping(graph, topology, options, result);
        check(result.routing_optimal && result.routing_cost == expected &&
              result.routing_lower_bound == expected, "Optimal cost differs from enumeration");
    }
    return result;
}

void optimizationTests() {
    const Graph chain = graphOf({"loadi", "storei"}, {{0,1,0}});
    const Topology line{{{1,1,0},{0,1,1},{0,0,1}}, {1,0,1}};
    check(compare(chain, line, 1).routing_cost == 1, "Forced forwarding cost incorrect");
    const Topology multicast{{{1,1,0,0},{0,1,1,1},{0,0,1,0},{0,0,0,1}}, {1,0,1,1}};
    const Graph fanout = graphOf({"loadi", "storei", "storei"}, {{0,1,0},{0,2,1}});
    check(compare(fanout, multicast, 1).routing_cost == 1, "Multicast counted twice");
    const std::vector<Graph> graphs{graphOf({}, {}), graphOf({"loadi"}, {{0,0,0}}),
        graphOf({"add","add"}, {{0,1,0},{1,0,0}}),
        graphOf({"loadi","add","storei"}, {{0,1,0},{1,2,0},{0,2,1}})};
    for (int mask = 0; mask < 16; ++mask) {
        Topology topology;
        topology.links.assign(2, std::vector<int>(2));
        for (int i = 0; i < 4; ++i) topology.links[i/2][i%2] = (mask >> i) & 1;
        for (int memory = 0; memory < 4; ++memory) {
            topology.ls_pe = {memory & 1, (memory >> 1) & 1};
            for (const auto& graph : graphs)
                for (int upper = 0; upper <= 3; ++upper) compare(graph, topology, upper);
        }
    }
    // Last optimization solve is UNSAT: the saved feasible model must survive.
    Options options;
    options.upper = 1; options.time_limit_seconds = 0;
    options.assignment_path = "build/sat/minrouting_assignment_test.txt";
    options.cnf_path = "build/sat/minrouting_bound_test.cnf";
    const auto result = solveMinRouting(chain, line, options);
    check(result.routing_optimal && result.optimization_calls == 2, "Missing optimality proof");
    std::ifstream assignment(options.assignment_path);
    std::string contents((std::istreambuf_iterator<char>(assignment)), {});
    check(contents.find("SATISFIABLE") != std::string::npos && contents.find("z[1]=1") != std::string::npos,
          "Saved assignment lost after UNSAT");
    CaDiCaL::Solver reload;
    reload.set("quiet", 1);
    int variables = 0;
    check(!reload.read_dimacs(options.cnf_path.c_str(), variables) && reload.solve() == 10,
          "Best-bound DIMACS must remain satisfiable");
    // Force expiration after a feasible checkpoint, before optimization.
    options.cnf_path.clear(); options.assignment_path.clear(); options.time_limit_seconds = 0.2;
    int snapshots = 0;
    options.on_incumbent = [&](const MappingResult& best) {
        validateMapping(chain, line, options, best);
        if (++snapshots == 1) std::this_thread::sleep_for(std::chrono::milliseconds(250));
    };
    const auto timed = solveMinRouting(chain, line, options);
    check(timed.status == Status::sat && timed.routing_cost == 1 && !timed.routing_optimal &&
          timed.routing_lower_bound == 0 && snapshots >= 1, "Timeout discarded the best feasible map");
}
} // namespace
int main() {
    try {
        totalizerTests();
        std::cout << "PASS: totalizer bounds for every Boolean assignment up to 7 inputs\n";
        optimizationTests();
        std::cout << "PASS: exhaustive minimum costs, multicast, UNSAT model retention and timeout checkpoints\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
