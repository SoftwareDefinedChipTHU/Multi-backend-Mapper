#include "montecarlo.h"
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Fixture {
    Env env;
    std::vector<std::unique_ptr<TaskNode>> nodes;

    explicit Fixture(int count) {
        env.cgra_len = 36;
        env.num_nodes = count;
        env.route_cost_mode = RouteCostMode::Smooth;
        env.rollout_routing = true;
        env.cgra_type.assign(36, std::vector<int>(36, MAXPENALTY));
        env.lspe.assign(36, 0);
        env.pe_mapping_list.assign(36, std::vector<int>(1, 15));
        env.op_mapping_list.assign(count, std::vector<int>(2, -1));
        env.maxInst = 15;
        for (int pe = 0; pe < 36; ++pe) {
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (std::abs(dx) + std::abs(dy) > 1) continue;
                    const int target = ((pe / 6 + dy + 6) % 6) * 6
                        + (pe % 6 + dx + 6) % 6;
                    env.cgra_type[pe][target] = 1;
                }
            }
        }
        env.constructConnectionPE();
        for (int index = 0; index < count; ++index) {
            auto node = std::make_unique<TaskNode>();
            node->name = index;
            node->op_num = index;
            node->node_type = 0;
            node->clusterWeight = 1;
            env.opnodes_list.push_back(node.get());
            nodes.push_back(std::move(node));
        }
    }

    void edge(int source, int target) {
        nodes[source]->child_nodes.push_back(nodes[target].get());
        nodes[target]->parent_nodes.push_back(nodes[source].get());
    }
    void place(int node, int pe) { env.op_mapping_list[node] = {0, pe}; }
    void free_slots(int pe, int count) { env.pe_mapping_list[pe][0] = 15 - count; }
    RolloutResult run() {
        MonteCarloTreeSearch search(new Node(new Env()));
        return search.DEFAULTPOLICY(&env, 0, 0);
    }
    void check_capacity() {
        for (const auto& pe : env.pe_mapping_list) {
            require(pe[0] <= 15, "Routing exceeded PE capacity");
        }
    }
};

void direct_expansion_can_be_followed_by_routing() {
    Fixture fixture(2);
    fixture.edge(0, 1);
    fixture.nodes[1]->node_type = 24;
    fixture.env.lspe[12] = 1;
    fixture.free_slots(0, 1);
    fixture.free_slots(6, 1);
    fixture.free_slots(12, 1);
    fixture.env.test_stepNew(0, 0, 0);
    require(fixture.env.legal_actions(PlacementMode::Direct).status == MappingStatus::Blocked,
            "Fixture must block direct placement after expansion");
    require(fixture.env.routing_penalty > 0, "Direct blocking incorrectly poisoned routable state");
    const auto result = fixture.run();
    require(result.status == MappingStatus::Complete && result.penalty > 0,
            "Rollout did not route beyond a direct-only dead end");
    require(fixture.env.current_node == 2, "Rollout did not finish all operations");
    require(fixture.env.current_routepe == std::vector<int>{6}, "Expected forwarding on PE 6");
    require(fixture.env.routingPath == std::vector<std::vector<int>>{{0, 6, 12}},
            "Expected the actual multi-hop path, not a routing estimate");
    fixture.check_capacity();
}

void rollout_continues_after_routing() {
    Fixture fixture(3);
    fixture.edge(0, 1);
    fixture.edge(1, 2);
    fixture.place(0, 0);
    fixture.env.current_node = 1;
    fixture.nodes[1]->node_type = 24;
    fixture.nodes[2]->node_type = 24;
    fixture.env.lspe[12] = 1;
    fixture.free_slots(6, 1);
    fixture.free_slots(12, 2);
    const auto result = fixture.run();
    require(result.status == MappingStatus::Complete && result.penalty > 0,
            "Rollout must continue after inserting a route");
    require(fixture.env.routingPath == std::vector<std::vector<int>>{{0, 6, 12}, {12, 12}},
            "Expected both the routed edge and the following local edge");
    fixture.check_capacity();
}

void direct_edge_needs_no_forwarding() {
    Fixture fixture(2);
    fixture.edge(0, 1);
    fixture.place(0, 0);
    fixture.env.current_node = 1;
    fixture.free_slots(1, 1);
    const auto result = fixture.run();
    require(result.status == MappingStatus::Complete && result.penalty > 0,
            "Direct edge should remain valid in routed rollout");
    require(fixture.env.current_routepe.empty(), "Direct edge inserted unnecessary forwarding");
    fixture.check_capacity();
}

void route_failure_stops_immediately(int count) {
    Fixture fixture(count);
    fixture.edge(0, 1);
    fixture.place(0, 0);
    fixture.env.current_node = 1;
    fixture.free_slots(14, 16);
    const auto result = fixture.run();
    require(result.status == MappingStatus::Blocked && result.penalty == -1,
            "An unreachable route must not be reported as Complete");
    require(fixture.env.current_node == 2, "Failed routing must not simulate another operation");
    const auto second = fixture.run();
    require(second.status == MappingStatus::Blocked && fixture.env.current_node == 2,
            "A failed incoming state must not advance");
    fixture.check_capacity();
}

void no_capacity_stops_without_placement() {
    Fixture fixture(1);
    const auto result = fixture.run();
    require(result.status == MappingStatus::Blocked && result.penalty == -1,
            "Full array must block rollout");
    require(fixture.env.current_node == 0, "Full array must not advance");
}

void default_policy_remains_direct() {
    Env defaults;
    require(!defaults.rollout_routing, "Exact rollout routing must be off by default");
    Fixture fixture(2);
    fixture.env.rollout_routing = false;
    fixture.edge(0, 1);
    fixture.place(0, 0);
    fixture.env.current_node = 1;
    fixture.nodes[1]->node_type = 24;
    fixture.env.lspe[12] = 1;
    fixture.free_slots(6, 1);
    fixture.free_slots(12, 1);
    const auto result = fixture.run();
    require(result.status == MappingStatus::Blocked && fixture.env.current_node == 1,
            "Default rollout must keep the original direct-only policy");
    require(fixture.env.current_routepe.empty(), "Default rollout inserted forwarding");
}

void option_survives_cloning() {
    Fixture fixture(1);
    std::unique_ptr<Env> enabled(fixture.env.envCopy());
    require(enabled->rollout_routing, "Enabled option was lost when cloning Env");
    fixture.env.rollout_routing = false;
    std::unique_ptr<Env> disabled(fixture.env.envCopy());
    require(!disabled->rollout_routing, "Disabled option was lost when cloning Env");
}

void first_search_routing_is_preserved() {
    Fixture fixture(3);
    fixture.env.rollout_routing = false;
    fixture.edge(0, 1);
    fixture.edge(1, 2);
    fixture.place(0, 0);
    fixture.env.current_node = 1;
    fixture.nodes[1]->node_type = 24;
    fixture.nodes[2]->node_type = 24;
    fixture.env.lspe[12] = 1;
    fixture.free_slots(6, 1);
    fixture.free_slots(12, 2);
    MonteCarloTreeSearch search(new Node(new Env()));
    const auto result = search.DEFAULTPOLICY(&fixture.env, 0, 1);
    require(result.status == MappingStatus::Complete && result.penalty > 0,
            "Original first_search routing must still work with the option disabled");
    fixture.check_capacity();
}

void overflowing_direct_step_is_failure() {
    Fixture fixture(2);
    fixture.env.test_stepNew(0, 0, 0); // Deliberately invalid action on a full PE.
    require(fixture.env.routing_penalty == -1, "Routing option must not mask capacity overflow");
    const auto result = fixture.run();
    require(result.status == MappingStatus::Blocked && fixture.env.current_node == 1,
            "An overflowing incoming state must not advance");
}
} // namespace

int main() {
    int passed = 0, failed = 0;
    const auto check = [&](const char* name, const auto& test) {
        try {
            test();
            ++passed;
            std::cout << "PASS " << name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "FAIL " << name << ": " << error.what() << '\n';
        }
    };
    check("direct expansion followed by multi-hop routing", direct_expansion_can_be_followed_by_routing);
    check("continue rollout after routing", rollout_continues_after_routing);
    check("direct edge without forwarding", direct_edge_needs_no_forwarding);
    check("stop failure before remaining operation", [] { route_failure_stops_immediately(3); });
    check("last-operation routing failure is Blocked", [] { route_failure_stops_immediately(2); });
    check("full array stops without placement", no_capacity_stops_without_placement);
    check("default keeps fast direct-only policy", default_policy_remains_direct);
    check("option survives Env cloning", option_survives_cloning);
    check("legacy first_search routing preserved", first_search_routing_is_preserved);
    check("overflowing direct step remains failure", overflowing_direct_step_is_failure);
    std::cout << "RESULT passed=" << passed << " failed=" << failed << '\n';
    return failed == 0 ? 0 : 1;
}
