#include "../SATMapper.h"
#include "cadical.hpp"

#include <algorithm>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {

using namespace ariadne::sat;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int population(unsigned bits) {
    int count = 0;
    while (bits) { count += bits & 1U; bits >>= 1; }
    return count;
}

void cardinalityTests() {
    // Check every input assignment against arithmetic counting. Assumptions
    // also verify repeated solve calls and model reconstruction by CaDiCaL.
    for (int n = 0; n <= 7; ++n) {
        for (int bound = -1; bound <= n + 1; ++bound) {
            CaDiCaL::Solver solver;
            solver.set("quiet", 1);
            CNFEncoder cnf(solver);
            std::vector<int> variables(n);
            for (int& v : variables) v = cnf.newVariable();
            cnf.atMost(variables, bound);
            for (unsigned mask = 0; mask < (1U << n); ++mask) {
                for (int i = 0; i < n; ++i)
                    solver.assume(mask & (1U << i) ? variables[i] : -variables[i]);
                check((solver.solve() == 10) == (population(mask) <= bound),
                      "AtMostK differs from arithmetic counting");
            }
        }
    }
    for (int n = 0; n <= 10; ++n) {
        CaDiCaL::Solver solver;
        solver.set("quiet", 1);
        CNFEncoder cnf(solver);
        std::vector<int> variables(n);
        for (int& v : variables) v = cnf.newVariable();
        cnf.exactlyOne(variables);
        for (unsigned mask = 0; mask < (1U << n); ++mask) {
            for (int i = 0; i < n; ++i)
                solver.assume(mask & (1U << i) ? variables[i] : -variables[i]);
            check((solver.solve() == 10) == (population(mask) == 1),
                  "ExactlyOne differs from arithmetic counting");
        }
    }
    CaDiCaL::Solver solver;
    solver.set("quiet", 1);
    CNFEncoder cnf(solver, true);
    const int a = cnf.newVariable(), b = cnf.newVariable();
    cnf.exactlyOne({a, b});
    cnf.addClause({-a});
    cnf.writeDimacs("build/sat/cardinality_test.cnf");
    CaDiCaL::Solver reloaded;
    reloaded.set("quiet", 1);
    int variables = 0;
    check(!reloaded.read_dimacs("build/sat/cardinality_test.cnf", variables), "Cannot reload DIMACS");
    check(reloaded.solve() == 10 && reloaded.val(a) < 0 && reloaded.val(b) > 0,
          "DIMACS reload changes the model");
}

Graph graphOf(const std::vector<std::string>& opcodes, const std::vector<Edge>& edges) {
    Graph graph;
    for (std::size_t u = 0; u < opcodes.size(); ++u) {
        Node node;
        node.original_id = static_cast<int>(u);
        node.name = opcodes[u] + std::to_string(u);
        node.opcode = opcodes[u];
        graph.nodes.push_back(node);
        graph.original_ops.push_back(node.original_id);
    }
    graph.edges = edges;
    return graph;
}

// Independent reference: enumerate placements and physical walks, then count
// each (source, middle PE) once. It does not use the SAT candidate generator.
bool bruteForce(const Graph& graph, const Topology& topology, int upper, int max_route) {
    const int n = static_cast<int>(graph.nodes.size()), pes = static_cast<int>(topology.links.size());
    std::vector<int> placement(n, -1), load(pes, 0);
    std::vector<std::set<int>> used(n);
    std::function<bool(std::size_t)> chooseRoute;
    chooseRoute = [&](std::size_t e) {
        if (e == graph.edges.size()) return true;
        const Edge& edge = graph.edges[e];
        const int start = placement[edge.source], finish = placement[edge.target];
        std::vector<std::vector<int>> paths;
        if (topology.links[start][finish] == 1) paths.push_back({start, finish});
        std::vector<int> path{start};
        std::set<int> visited{start};
        std::function<void(int)> walk = [&](int current) {
            if (path.size() - 1 >= static_cast<std::size_t>(max_route)) return;
            for (int p = 0; p < pes; ++p) {
                if (topology.links[current][p] != 1 || visited.count(p)) continue;
                visited.insert(p);
                path.push_back(p);
                if (p == finish) paths.push_back(path);
                else walk(p);
                path.pop_back();
                visited.erase(p);
            }
        };
        walk(start);
        for (const auto& route : paths) {
            std::vector<int> added;
            bool fits = true;
            for (std::size_t k = 1; k + 1 < route.size(); ++k) {
                const int p = route[k];
                if (used[edge.source].insert(p).second) {
                    added.push_back(p);
                    if (++load[p] > upper) fits = false;
                }
            }
            if (fits && chooseRoute(e + 1)) return true;
            for (int p : added) { --load[p]; used[edge.source].erase(p); }
        }
        return false;
    };
    std::function<bool(int)> place = [&](int u) {
        if (u == n) return chooseRoute(0);
        for (int p = 0; p < pes; ++p) {
            if (load[p] >= upper || (graph.nodes[u].isMemory() && !topology.ls_pe[p])) continue;
            placement[u] = p;
            ++load[p];
            if (place(u + 1)) return true;
            --load[p];
        }
        return false;
    };
    return place(0);
}

MappingResult compare(const Graph& graph, const Topology& topology, int upper, int hops) {
    Options options;
    options.upper = upper;
    options.max_route = hops;
    options.time_limit_seconds = 0;
    const auto result = solve(graph, topology, options);
    check(result.status != Status::unknown, "Tiny graph unexpectedly returned UNKNOWN");
    check((result.status == Status::sat) == bruteForce(graph, topology, upper, hops),
          "SAT feasibility differs from independent enumeration");
    if (result.status == Status::sat) validateMapping(graph, topology, options, result);
    return result;
}

void graphTests() {
    const Topology directed{{{1,1,0},{0,1,1},{0,0,1}}, {1,0,1}};
    const Graph chain = graphOf({"loadi", "storei"}, {{0,1,0}});
    check(compare(chain, directed, 1, 1).status == Status::unsat, "Missing route should be UNSAT");
    const auto routed = compare(chain, directed, 1, 2);
    check(routed.status == Status::sat && routed.paths[0] == std::vector<int>({0,1,2}),
          "Directed two-hop path was not selected");
    check(routed.resource_load == std::vector<int>({1,1,1}), "Routing resource not counted");

    const Topology multicast{{{1,1,0,0},{0,1,1,1},{0,0,1,0},{0,0,0,1}}, {1,0,1,1}};
    const Graph fanout = graphOf({"loadi", "storei", "storei"}, {{0,1,0},{0,2,1}});
    const auto shared = compare(fanout, multicast, 1, 2);
    check(shared.status == Status::sat && shared.resource_load == std::vector<int>({1,1,1,1}),
          "Same-source multicast forwarding should be counted once");

    const Topology contention{{{1,0,1,0,0},{0,1,1,0,0},{0,0,1,1,1},{0,0,0,1,0},{0,0,0,0,1}}, {1,1,0,1,1}};
    const Graph two_sources = graphOf({"loadi","loadi","storei","storei"}, {{0,2,0},{1,3,0}});
    check(compare(two_sources, contention, 1, 2).status == Status::unsat,
          "Different sources must not share a single forwarding slot");

    const std::vector<Graph> graphs{
        graphOf({}, {}), graphOf({"add"}, {}), graphOf({"loadi"}, {{0,0,0}}),
        graphOf({"add","add"}, {{0,1,0},{1,0,0}}),
        graphOf({"loadi","add","storei"}, {{0,1,0},{1,2,0},{0,2,1}})
    };
    for (int mask = 0; mask < 16; ++mask) {
        Topology topology;
        topology.links.assign(2, std::vector<int>(2));
        for (int i = 0; i < 4; ++i) topology.links[i/2][i%2] = (mask >> i) & 1;
        for (int memory_mask = 0; memory_mask < 4; ++memory_mask) {
            topology.ls_pe = {memory_mask & 1, (memory_mask >> 1) & 1};
            for (const auto& graph : graphs)
                for (int upper = 0; upper <= 3; ++upper) compare(graph, topology, upper, 2);
        }
    }

    Options options;
    options.upper = 1;
    options.max_route = 2;
    auto invalid = routed;
    invalid.forwarding[0][1] = 0;
    bool rejected = false;
    try { validateMapping(chain, directed, options, invalid); }
    catch (const std::runtime_error&) { rejected = true; }
    check(rejected, "Validator failed to detect a missing forwarding operation");
}

void parserTests() {
    std::istringstream input(
        "digraph test {\n"
        "const99[opcode=const][data=1];\n"
        "loadi10[opcode=loadi][level=2][inner=1][depth=3][canParallel=10,30];\n"
        "add30[opcode=add];\nadd40[opcode=add];\nadd50[opcode=add];\nadd60[opcode=add];\n"
        "const99 -> loadi10[operand=0];\n"
        "loadi10 -> add30[operand=0];\nloadi10 -> add40[operand=1];\n"
        "loadi10 -> add50[operand=2];\nloadi10 -> add60[operand=3];\n}\n");
    const Graph graph = readDot(input, 2);
    check(graph.original_ops == std::vector<int>({10,30,40,50,60}), "Constant elimination changed IDs");
    check(graph.nodes.size() == 7 && graph.edges.size() == 6, "Fanout route chain has wrong size");
    check(graph.nodes[1].generated && graph.nodes[2].generated, "Route nodes have wrong order");
    for (const auto& node : graph.nodes) {
        if (node.generated)
            check(node.level == 2 && node.inner == 1 && node.depth == 3 &&
                  node.can_parallel == std::vector<int>({10,30}), "Route metadata was not preserved");
    }
    std::vector<int> fanout(graph.nodes.size(), 0);
    for (const Edge& edge : graph.edges) ++fanout[edge.source];
    check(*std::max_element(fanout.begin(), fanout.end()) <= 2, "Fanout remains above its limit");
    for (const char* text : {
        "add1[opcode=add];\nadd1 -> missing2[operand=0];\n",
        "add1[opcode=add];\nmul1[opcode=mul];\n"}) {
        bool rejected = false;
        std::istringstream bad(text);
        try { readDot(bad, 3); } catch (const std::runtime_error&) { rejected = true; }
        check(rejected, "Malformed DOT was accepted");
    }
    const auto topology = makeDefaultTopology(36, 12);
    check(topology.ls_pe[23] == 0 && topology.ls_pe[24] == 1, "Default LS rows are wrong");
    check(topology.links[0][35] == 1 && topology.links[0][2] == 0, "Toroidal topology is wrong");
}

} // namespace

int main() {
    try {
        cardinalityTests();
        std::cout << "PASS: cardinality arithmetic and DIMACS round trip\n";
        parserTests();
        std::cout << "PASS: constants, fanout, metadata, malformed DOT and 6x6 topology\n";
        graphTests();
        std::cout << "PASS: directed routing, multicast, contention, validator and 1280 exhaustive graph cases\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
