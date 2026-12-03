#include "ILPRouterMapper.h"
#include "gurobi_c++.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <set>
#include <stdexcept>

namespace ariadne { namespace ilp {
namespace {
using Clock = std::chrono::steady_clock;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
std::string name(const char* kind, int u, int p) {
    return std::string(kind) + "[" + std::to_string(u) + "," + std::to_string(p) + "]";
}
struct Arc { int from, to; };
}

Result solveRouter(const mapping::Graph& graph, const mapping::Topology& topology, const Options& options) {
    const auto start = Clock::now();
    const int nodes = static_cast<int>(graph.nodes.size()), pes = static_cast<int>(topology.links.size());
    require(options.router, "This ILP entry point requires --router 1; the legacy mesh ILP remains in CNF.cpp");
    require(pes > 0 && topology.ls_pe.size() == static_cast<std::size_t>(pes), "Invalid topology size");
    for (const auto& row : topology.links) require(row.size() == static_cast<std::size_t>(pes), "Non-square topology");
    require(options.upper >= 0 && options.max_route >= 1, "Invalid PE capacity or hop bound");
    require(options.router_slots > 1 && (options.router_slots & (options.router_slots - 1)) == 0,
            "router-slots must be a power of two greater than one");
    require(std::isfinite(options.time_limit_seconds) && options.time_limit_seconds >= 0, "Invalid time limit");
    require(options.threads >= 1, "threads must be positive");
    require(options.fixed_placement.empty() || options.fixed_placement.size() == graph.nodes.size(), "Invalid pinned placement size");
    for (int p : options.fixed_placement) require(p >= -1 && p < pes, "Invalid pinned PE");
    std::vector<std::vector<int>> targets(nodes);
    for (const auto& edge : graph.edges) {
        require(edge.source >= 0 && edge.source < nodes && edge.target >= 0 && edge.target < nodes, "Invalid edge");
        targets[edge.source].push_back(edge.target);
    }
    Result answer;
    auto& result = answer.mapping;
    result.router = true;
    const int hops = std::min(options.max_route, pes - 1);
    std::vector<Arc> links;
    std::vector<std::vector<int>> incoming(pes), outgoing(pes);
    for (int p = 0; p < pes; ++p) for (int q = 0; q < pes; ++q)
        if (p != q && topology.links[p][q] == 1) {
            incoming[q].push_back(static_cast<int>(links.size()));
            outgoing[p].push_back(static_cast<int>(links.size()));
            links.push_back({p,q});
        }
    GRBEnv env(true);
    env.set(GRB_IntParam_OutputFlag, options.verbose ? 1 : 0);
    env.start();
    GRBModel model(env);
    model.set(GRB_IntParam_Threads, options.threads);
    model.set(GRB_IntParam_Seed, 20261011);
    model.set(GRB_IntParam_MIPFocus, 1);
    model.set(GRB_IntParam_SolutionLimit, 1);
    // Feasibility only: no warm start and no objective from another mapper.
    model.setObjective(GRBLinExpr(0.0));
    std::vector<std::vector<GRBVar>> x(nodes, std::vector<GRBVar>(pes));
    std::vector<std::vector<GRBVar>> tag(nodes, std::vector<GRBVar>(pes));
    std::vector<std::vector<GRBVar>> depth(nodes, std::vector<GRBVar>(pes));
    std::vector<std::vector<GRBVar>> arcs(nodes);
    std::vector<std::vector<GRBVar>> delivery(graph.edges.size(), std::vector<GRBVar>(pes));
    std::vector<std::vector<GRBLinExpr>> demands(nodes, std::vector<GRBLinExpr>(pes));
    for (int u = 0; u < nodes; ++u) {
        const bool source = !targets[u].empty();
        for (int p = 0; p < pes; ++p) {
            const bool allowed = !graph.nodes[u].isMemory() || topology.ls_pe[p];
            const bool fixed = !options.fixed_placement.empty() && options.fixed_placement[u] >= 0;
            x[u][p] = model.addVar(fixed && options.fixed_placement[u] == p ? 1 : 0,
                allowed && (!fixed || options.fixed_placement[u] == p) ? 1 : 0, 0, GRB_BINARY, name("x",u,p));
            tag[u][p] = model.addVar(0, source ? 1 : 0, 0, GRB_BINARY, name("r",u,p));
            depth[u][p] = model.addVar(0, source ? hops : 0, 0, GRB_INTEGER, name("d",u,p));
        }
        for (const auto& a : links) arcs[u].push_back(model.addVar(0, source ? 1 : 0, 0, GRB_BINARY,
            "a[" + std::to_string(u) + "," + std::to_string(a.from) + "," + std::to_string(a.to) + "]"));
    }
    for (std::size_t e = 0; e < graph.edges.size(); ++e) for (int q = 0; q < pes; ++q) {
        delivery[e][q] = model.addVar(0,1,0,GRB_BINARY,name("b",static_cast<int>(e),q));
        demands[graph.edges[e].source][q] += delivery[e][q];
    }
    model.update();
    for (int u = 0; u < nodes; ++u) {
        GRBLinExpr placed = 0;
        for (int p = 0; p < pes; ++p) placed += x[u][p];
        model.addConstr(placed == 1);
    }
    for (int p = 0; p < pes; ++p) {
        GRBLinExpr ops = 0, tags = 0;
        for (int u = 0; u < nodes; ++u) { ops += x[u][p]; tags += tag[u][p]; }
        model.addConstr(ops <= options.upper);
        model.addConstr(tags <= options.router_slots);
    }
    for (std::size_t e = 0; e < graph.edges.size(); ++e) {
        const auto& edge = graph.edges[e];
        for (int q = 0; q < pes; ++q) {
            GRBLinExpr direct = 0;
            for (int p = 0; p < pes; ++p) if (topology.links[p][q] == 1) direct += x[edge.source][p];
            const auto b = delivery[e][q];
            // b = placed(target,q) AND NOT fixed_PE_link(source,q).
            model.addConstr(b <= x[edge.target][q]);
            model.addConstr(b + direct <= 1);
            model.addConstr(b >= x[edge.target][q] - direct);
            model.addConstr(b <= tag[edge.source][q]);
        }
    }
    for (int u = 0; u < nodes; ++u) {
        if (targets[u].empty()) continue;
        for (int p = 0; p < pes; ++p) {
            GRBLinExpr parents = 0, children = 0;
            for (int i : incoming[p]) parents += arcs[u][i];
            for (int i : outgoing[p]) children += arcs[u][i];
            // Root has no parent. Every other active tag has exactly one.
            model.addConstr(parents <= tag[u][p]);
            model.addConstr(parents <= 1 - x[u][p]);
            model.addConstr(parents >= tag[u][p] - x[u][p]);
            model.addConstr(tag[u][p] <= children + demands[u][p]);
            // Inactive tags and the injection root have depth zero.
            model.addConstr(depth[u][p] <= hops * tag[u][p]);
            model.addConstr(depth[u][p] <= hops * (1 - x[u][p]));
            model.addConstr(depth[u][p] >= tag[u][p] - x[u][p]);
        }
        for (std::size_t i = 0; i < links.size(); ++i) {
            const auto a = links[i]; const auto selected = arcs[u][i];
            model.addConstr(selected <= tag[u][a.from]);
            model.addConstr(selected <= tag[u][a.to]);
            const GRBLinExpr delta = depth[u][a.to] - depth[u][a.from];
            // Selected arcs increase depth by exactly one: no cycles/grafts,
            // bounded complete paths rather than independent short segments.
            model.addConstr(delta >= 1 - (hops + 1) * (1 - selected));
            model.addConstr(delta <= 1 + hops * (1 - selected));
        }
    }
    model.update();
    result.variables = model.get(GRB_IntAttr_NumVars);
    answer.binary_variables = model.get(GRB_IntAttr_NumBinVars);
    answer.integer_variables = model.get(GRB_IntAttr_NumIntVars) - answer.binary_variables;
    answer.constraints = model.get(GRB_IntAttr_NumConstrs);
    if (!options.model_path.empty()) model.write(options.model_path);
    result.encode_seconds = elapsed(start);
    if (options.time_limit_seconds > 0 && result.encode_seconds >= options.time_limit_seconds) return answer;
    if (options.time_limit_seconds > 0)
        model.set(GRB_DoubleParam_TimeLimit, options.time_limit_seconds - result.encode_seconds);
    const auto solve_start = Clock::now();
    model.optimize();
    result.solve_seconds = elapsed(solve_start);
    answer.solver_status = model.get(GRB_IntAttr_Status);
    answer.branch_nodes = model.get(GRB_DoubleAttr_NodeCount);
    if (model.get(GRB_IntAttr_SolCount) == 0) {
        result.status = answer.solver_status == GRB_INFEASIBLE ? mapping::Status::unsat : mapping::Status::unknown;
        return answer;
    }
    result.status = mapping::Status::sat;
    result.placement.assign(nodes,-1);
    result.operation_load.assign(pes,0);
    result.resource_load.assign(pes,0);
    result.forwarding.assign(nodes,std::vector<unsigned char>(pes,0));
    result.router_forwarding.assign(nodes,std::vector<unsigned char>(pes,0));
    result.router_load.assign(pes,0);
    result.paths.resize(graph.edges.size());
    std::vector<std::vector<int>> parent(nodes,std::vector<int>(pes,-1));
    for (int u = 0; u < nodes; ++u) {
        for (int p = 0; p < pes; ++p) {
            if (x[u][p].get(GRB_DoubleAttr_X) > 0.5) {
                require(result.placement[u] == -1, "ILP placed an operation twice");
                result.placement[u] = p; ++result.operation_load[p]; ++result.resource_load[p];
            }
            if (tag[u][p].get(GRB_DoubleAttr_X) > 0.5) {
                result.router_forwarding[u][p] = 1; ++result.router_load[p]; ++result.routing_cost;
            }
        }
        for (std::size_t i = 0; i < links.size(); ++i) if (arcs[u][i].get(GRB_DoubleAttr_X) > 0.5) {
            const auto a = links[i];
            require(parent[u][a.to] == -1, "ILP gave a source tag two parents");
            parent[u][a.to] = a.from;
        }
    }
    for (std::size_t e = 0; e < graph.edges.size(); ++e) {
        const auto edge = graph.edges[e];
        const int from = result.placement[edge.source], to = result.placement[edge.target];
        require(from >= 0 && to >= 0, "ILP left an operation unplaced");
        if (topology.links[from][to] == 1) { result.paths[e] = {from,to}; continue; }
        std::vector<int> branch; std::set<int> seen;
        for (int p = to;; p = parent[edge.source][p]) {
            require(p >= 0 && seen.insert(p).second, "ILP tree is disconnected or cyclic");
            branch.push_back(p + pes);
            if (p == from) break;
        }
        result.paths[e].push_back(from);
        result.paths[e].insert(result.paths[e].end(),branch.rbegin(),branch.rend());
        result.paths[e].push_back(to);
    }
    mapping::validateMapping(graph,topology,options,result);
    if (!options.assignment_path.empty()) {
        std::ofstream output(options.assignment_path);
        require(output.is_open(), "Cannot write ILP assignment");
        output << "s " << mapping::statusName(result.status) << "\n# Gurobi binary/integer assignment\n";
        int count = model.get(GRB_IntAttr_NumVars);
        GRBVar* variables = model.getVars();
        for (int i = 0; i < count; ++i) output << variables[i].get(GRB_StringAttr_VarName) << '='
            << std::llround(variables[i].get(GRB_DoubleAttr_X)) << '\n';
        delete[] variables;
        require(static_cast<bool>(output), "Failed writing ILP assignment");
    }
    return answer;
}

} }
