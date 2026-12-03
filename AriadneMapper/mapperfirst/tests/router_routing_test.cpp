#include "../router_validation.h"
#include "../dynamic_mapping_validator.h"
#include "../frontier_guard.h"
#include "../backtrack.h"
#include "../auto_b.h"
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
struct Fixture {
    Env env;
    std::vector<std::unique_ptr<TaskNode>> nodes;
    explicit Fixture(int n, int p = 8, int slots = 16) {
        env.use_router = true; env.router_slots = slots;
        env.cgra_len = p; env.num_nodes = n; env.upper = 16;
        env.cgra_type.assign(p, std::vector<int>(p, MAXPENALTY));
        env.pe_mapping_list.assign(p, std::vector<int>{-1});
        env.op_mapping_list.assign(n, std::vector<int>{-1,-1});
        env.lspe.assign(p, 1); env.reset_router_state();
        for (int r = 0; r < p; ++r) env.cgra_type[r][r] = 1;
        for (int i = 0; i < n; ++i) {
            auto node = std::make_unique<TaskNode>();
            node->name = node->op_num = i; node->node_type = 2; node->clusterWeight = 1;
            env.opnodes_list.push_back(node.get()); nodes.push_back(std::move(node));
            env.finalop.push_back(i); env.immop.push_back(i); env.oriop.push_back(i);
        }
    }
    void edge(int s, int t) {
        nodes[s]->child_nodes.push_back(nodes[t].get()); nodes[t]->parent_nodes.push_back(nodes[s].get());
        std::set<std::pair<int,int>> pairs;
        for (const auto& node : nodes) for (const auto* child : node->child_nodes) pairs.emplace(node->op_num, child->op_num);
        for (const auto& node : nodes) node->total_unique_edges = static_cast<int>(pairs.size());
    }
    void link(int s, int t) { env.cgra_type[s][t] = env.cgra_type[t][s] = 1; }
    void ready() { env.constructConnectionPE(); }
    void step(int pe) { env.test_step_mul(pe, 0); require(env.routing_penalty > 0, "router step failed"); }
    void placed(int op, int pe) { env.op_mapping_list[op] = {0,pe}; env.pe_mapping_list[pe][0]++; }
    void check() {
        const auto report = validateDynamicMapping(env);
        if (!report.ok()) printDynamicValidationReport(report, std::cerr);
        require(report.ok(), "native router validator rejected valid mapping");
        require(env.alias.empty() && env.addedRoute.empty(), "router forwarding used PE instructions");
    }
};

void paths_and_multicast() {
    Fixture f(5); for (int t = 1; t < 5; ++t) f.edge(0,t);
    f.link(0,1); f.link(1,2); f.link(2,4); f.link(2,5); f.ready();
    f.step(0); f.step(4);
    require(f.env.routingPath.back() == std::vector<int>({0,8,9,10,12,4}), "full path/node ABI differs");
    require(f.env.router_entries[0] == 1 && f.env.router_parent[0][0] == -1, "root table entry missing");
    f.step(5);
    require(f.env.routingPath.back() == std::vector<int>({10,13,5}), "branch did not reuse middle router");
    const auto entries = f.env.router_entries;
    const double cost = f.env.router_route_cost;
    f.step(2);
    require(f.env.routingPath.back() == std::vector<int>({10,2}) && f.env.router_entries == entries &&
        f.env.router_route_cost == cost, "local branch consumed another source entry");
    f.step(1);
    require(f.env.routingPath.back() == std::vector<int>({0,1}), "neighbour delivery left fixed network");
    require(f.env.router_link_load[0][1] == 1 && f.env.router_link_load[2][5] == 1, "fanout duplicated link loads");
    f.check();
}

void capacity_and_cost() {
    Fixture f(2,8,2); f.edge(0,1); f.link(0,1); f.link(1,4); f.link(0,3); f.link(3,2); f.link(2,4); f.ready();
    f.env.router_entries[1] = 2;
    const auto route = ariadne::router::find_route(f.env,0,0,4);
    require(route.path == std::vector<int>({0,8,11,10,12,4}), "full router was not bypassed");
    const auto original = f.env.router_entries;
    f.env.router_entries[0] = 2;
    require(ariadne::router::find_route(f.env,0,0,4).path.empty(), "full source router allowed injection");
    require(!ariadne::router::connect(f.env,0,1,0,4) && f.env.routingPath.empty(), "failed route changed paths");
    f.env.router_entries = original; f.env.router_entries[1] = 0;
    f.env.route_cost_mode = RouteCostMode::Smooth;
    const auto empty = ariadne::router::find_route(f.env,0,0,4);
    f.env.router_link_load[0][1] = 20;
    const auto busy = ariadne::router::find_route(f.env,0,0,4);
    require(busy.path != empty.path, "link congestion did not change route selection");
    f.env.router_link_load[0][1] = 0; f.env.router_entries[1] = 1;
    const double smooth = ariadne::router::find_route(f.env,0,0,4).distance;
    f.env.parameters.route_barrier_eta = 3;
    const double smooth_busy = ariadne::router::find_route(f.env,0,0,4).distance;
    f.env.route_cost_mode = RouteCostMode::Piecewise;
    const double piecewise = ariadne::router::find_route(f.env,0,0,4).distance;
    require(smooth_busy > smooth && piecewise < smooth_busy, "router cost modes or barrier weight were ignored");
    f.env.alias[0] = {4}; f.env.router_entries[0] = 2;
    require(ariadne::router::find_route(f.env,0,0,4).path.empty(), "PE alias became a router seed");
    require(ariadne::router::find_route(f.env,0,0,1).path.empty(), "router delivered to a fixed neighbour");
}

void independent_sources_and_duplicate_edges() {
    Fixture f(4); f.edge(0,1); f.edge(0,1); f.edge(2,3);
    f.link(0,1); f.link(1,4); f.link(6,1); f.link(1,7); f.ready();
    f.step(0); f.step(4); f.step(6); f.step(7);
    require(f.env.routingPath.size() == 2 && f.env.router_entries[1] == 2, "source tags or duplicate dependencies were conflated");
    f.check();
}

void full_compute_transit_and_child_direction() {
    Fixture f(2); f.env.upper = 1; f.edge(0,1); f.link(0,1); f.link(1,4); f.ready();
    f.env.pe_mapping_list[1][0] = 0;
    f.step(0); f.step(4);
    require(f.env.router_entries[1] == 1 && f.env.pe_mapping_list[1][0] == 0 && f.env.maxInst == 0,
        "router charged a full transit PE");
    Fixture child(2); child.edge(0,1); child.link(0,1); child.link(1,4); child.ready();
    child.placed(1,4); child.placed(0,0);
    require(child.env._get_reward_mul(child.nodes[0].get(),0,0) > 0 &&
        child.env.routingPath == std::vector<std::vector<int>>{{0,8,9,12,4}}, "child routing direction failed");
}

void clone_rollback_and_reward() {
    Fixture f(3); f.edge(0,1); f.edge(0,2); f.link(0,1); f.link(1,4); f.link(1,5); f.ready();
    f.step(0); f.step(4);
    std::unique_ptr<Env> copy(f.env.envCopy());
    require(f.env.envCompare(copy.get()), "clone lost router state");
    copy->test_step_mul(5,0);
    require(copy->router_entries[5] == 1 && f.env.router_entries[5] == 0 && !f.env.envCompare(copy.get()), "clone leaked router mutations");
    ariadne::backtrack::History history(2,1); history.remember(f.env);
    f.step(5);
    std::unique_ptr<Env> restored(history.restore(f.env.current_node));
    require(restored && restored->router_entries[5] == 0 && restored->router_alias[0].size() == 3,
        "backtrack did not restore router tables");
    require(copy->router_reward(4,0) < 4, "MCTS did not charge router cost");
    copy->use_router = false; require(copy->router_reward(4,0) == 4, "mesh reward changed");
    copy->use_router = true; copy->reset_router_state();
    require(copy->router_parent.empty() && copy->router_route_cost == 0 && copy->router_entries == std::vector<int>(8,0), "router reset left source tables");
    f.env.high_quality = true;
    const auto bound = ariadne::reward_b::conservative_bounds(f.env,0,0,1);
    require(bound.theoretical_lower <= f.env.router_reward(0,0), "autoB bound omitted router penalty");
}

void direct_mode_preserved() {
    Fixture f(2); f.edge(0,1); f.link(0,1); f.link(1,4); f.ready();
    std::unique_ptr<Env> old(f.env.envCopy()); old->use_router = false; old->reset_router_state();
    f.env.test_stepNew(0,0,0); old->test_stepNew(0,0,0);
    f.env.test_stepNew(4,0,0); old->test_stepNew(4,0,0);
    require(f.env.routing_penalty == -1 && old->routing_penalty == -1 && f.env.routingPath == old->routingPath &&
        f.env.pe_mapping_list == old->pe_mapping_list && f.env.router_alias.empty(), "Direct mode began routing");
}

void validator_rejections() {
    Fixture f(3); f.edge(0,1); f.edge(0,2); f.link(0,1); f.link(1,4); f.link(1,5); f.ready();
    f.step(0); f.step(4); f.step(5); f.check();
    const std::vector<std::function<void(Env&)>> invalid = {
        [](Env& e){e.routingPath[0][1] = 9;},
        [](Env& e){e.routingPath[0][2] = 1;},
        [](Env& e){e.routingPath[0][2] = 15;},
        [](Env& e){e.routingPath[0][3] = 13;},
        [](Env& e){e.routingPath[1][0] = 14;},
        [](Env& e){e.router_entries[0]++;},
        [](Env& e){e.router_link_load[0][1]++;},
        [](Env& e){e.router_parent[0][1] = 4;},
        [](Env& e){e.router_alias[0].push_back(1);},
        [](Env& e){e.router_slots = 1;},
        [](Env& e){e.alias[0] = {1};},
        [](Env& e){e.routingPath[0] = {0,1,4};},
        [](Env& e){e.routingPath[0] = {0,8,9,1};},
        [](Env& e){e.routingPath[1] = {12,9,13,5};}
    };
    for (const auto& corrupt : invalid) {
        std::unique_ptr<Env> copy(f.env.envCopy()); corrupt(*copy);
        require(!validateDynamicMapping(*copy).ok(), "validator accepted an invalid router interface/ledger");
    }
}

void guard_uses_router_capacity() {
    Fixture f(2); f.edge(0,1); f.link(0,1); f.link(1,4); f.ready();
    f.placed(0,0); for (int r = 0; r < 8; ++r) f.env.pe_mapping_list[r][0] = 15;
    f.env.pe_mapping_list[4][0] = 14;
    const auto before = f.env.router_entries;
    require(ariadne::frontier::check(f.env).status == ariadne::frontier::Status::Pass, "guard required free compute transit slots");
    f.env.router_entries[1] = 16;
    require(ariadne::frontier::check(f.env).reason == ariadne::frontier::Reason::EmptyDomain, "guard traversed a full router");
    f.env.router_alias[0] = {0,1}; f.env.router_parent[0] = {{0,-1},{1,0}};
    require(ariadne::frontier::check(f.env).status == ariadne::frontier::Status::Pass, "guard rejected existing entry at a full router");
    require(before[1] == 0 && f.env.router_entries[4] == 0, "guard mutated router state");
    Fixture reverse(2); reverse.edge(0,1); reverse.link(0,1); reverse.link(1,4); reverse.ready(); reverse.placed(1,4);
    for (int r = 0; r < 8; ++r) reverse.env.pe_mapping_list[r][0] = 15;
    reverse.env.pe_mapping_list[0][0] = 14;
    require(ariadne::frontier::check(reverse.env).status == ariadne::frontier::Status::Pass, "reverse guard required free compute transit slots");
    reverse.env.router_entries[4] = 16;
    require(ariadne::frontier::check(reverse.env).reason == ariadne::frontier::Reason::EmptyDomain, "reverse guard allowed a full destination router");
}

void remain_table_budget_and_fanout() {
    Fixture f(4,8,2); f.edge(0,2); f.edge(1,3); f.link(0,1); f.link(1,4); f.ready();
    f.placed(0,0); f.placed(1,0);
    for (int r = 0; r < 8; ++r) f.env.pe_mapping_list[r][0] = 15;
    f.env.pe_mapping_list[4][0] = 13; f.env.router_entries[0] = 1;
    require(ariadne::frontier::check(f.env).status == ariadne::frontier::Status::Pass, "individual domains should pass joint table contention");
    f.env.remainestimate = true;
    const auto r = ariadne::remain::estimate(f.env);
    require(r.insufficient && r.router_gate && r.demand == 2 && r.capacity == 1,
        "remainestimate missed independent sources competing for a root table");
    require(ariadne::frontier::check(f.env).reason == ariadne::frontier::Reason::BottleneckCapacity,
        "guard ignored router remainestimate");
    Fixture shared(3,8,2); shared.edge(0,1); shared.edge(0,2); shared.link(0,1); shared.link(1,4); shared.ready(); shared.placed(0,0);
    for (int pe = 0; pe < 8; ++pe) shared.env.pe_mapping_list[pe][0] = 15;
    shared.env.pe_mapping_list[4][0] = 13; shared.env.router_entries[0] = 1; shared.env.router_entries[1] = 1;
    const auto fanout = ariadne::remain::estimate(shared.env);
    require(!fanout.insufficient && fanout.remaining_router_entries == 3, "fanout demand did not share source table entries");
    shared.env.router_entries[4] = 2;
    require(ariadne::remain::estimate(shared.env).insufficient, "remainestimate missed a full destination table");
}

void topology_matches_hardware() {
    Utils utils;
    for (int kind = 0; kind < 3; ++kind) {
        const auto matrix = utils.generate_CGRA(36,kind,0,0);
        const int expected = kind == 0 ? 13 : kind == 1 ? 9 : 5;
        for (int r = 0; r < 36; ++r)
            require(std::count(matrix[r].begin(), matrix[r].end(), 1) == expected, "hardware topology degree differs");
        require(matrix[0][5] == 1 && matrix[0][30] == 1, "torus wrap disappeared");
        require((matrix[0][7] == 1) == (kind != 2), "four-neighbour mode kept diagonals");
    }
}

void remain_soundness_small_arrays() {
    // Exhaust every 4-router occupancy vector and free-compute mask. If a
    // concrete completion exists, the optimistic capacity bound must pass.
    for (bool future_sources : {false,true}) {
        for (int mask = 0; mask < 16; ++mask) for (int occupancy = 0; occupancy < 81; ++occupancy) {
            Fixture f(4,4,2); f.edge(0,2); f.edge(1,3); f.link(0,1); f.link(1,2); f.link(2,3); f.ready();
            if (future_sources) { f.placed(2,3); f.placed(3,3); }
            else { f.placed(0,0); f.placed(1,0); }
            int digits = occupancy;
            for (int r = 0; r < 4; ++r) {
                f.env.router_entries[r] = digits%3; digits /= 3;
                f.env.pe_mapping_list[r][0] = 15-((mask>>r)&1);
            }
            const auto estimate = ariadne::remain::estimate(f.env);
            if (!estimate.insufficient) continue;
            bool possible = false;
            for (int a = 0; a < 4 && !possible; ++a) for (int b = 0; b < 4 && !possible; ++b) {
                if (a == b || !((mask>>a)&1) || !((mask>>b)&1)) continue;
                std::unique_ptr<Env> copy(f.env.envCopy());
                const auto route = [&](int source, int target, int ps, int pd) {
                    return copy->cgra_type[ps][pd] < MAXPENALTY || ariadne::router::connect(*copy,source,target,ps,pd);
                };
                if (future_sources) possible = route(0,2,a,3) && route(1,3,b,3);
                else possible = route(0,2,0,a) && route(1,3,0,b);
            }
            require(!possible, "router remainestimate falsely rejected a concrete completion");
        }
    }
}
}

int main() {
    try {
        paths_and_multicast(); capacity_and_cost(); independent_sources_and_duplicate_edges();
        full_compute_transit_and_child_direction(); clone_rollback_and_reward(); direct_mode_preserved();
        validator_rejections(); guard_uses_router_capacity(); remain_table_budget_and_fanout(); topology_matches_hardware();
        remain_soundness_small_arrays();
        std::cout << "router routing, frontier and remainestimate regression: PASS\n"; return 0;
    } catch (const std::exception& e) { std::cerr << "router regression: FAIL: " << e.what() << '\n'; return 1; }
}
