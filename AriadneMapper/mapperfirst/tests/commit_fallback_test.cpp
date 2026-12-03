#include "commit_fallback.h"
#include <iostream>
#include <stdexcept>

namespace {
using namespace ariadne::commit;
void require(bool ok, const char* reason) { if (!ok) throw std::runtime_error(reason); }

struct Fixture {
    Env env;
    std::vector<std::unique_ptr<TaskNode>> nodes;
    explicit Fixture(int count = 3, int pes = 36) {
        env.cgra_len = pes;
        env.num_nodes = count;
        env.commit_fallback = true;
        env.route_cost_mode = RouteCostMode::Smooth;
        env.cgra_type.assign(pes, std::vector<int>(pes, MAXPENALTY));
        env.lspe.assign(pes, 0);
        env.pe_mapping_list.assign(pes, std::vector<int>(1, 15));
        env.op_mapping_list.assign(count, std::vector<int>(2, -1));
        env.maxInst = 15;
        for (int pe = 0; pe < pes; ++pe) env.cgra_type[pe][pe] = 1;
        for (int index = 0; index < count; ++index) {
            auto node = std::make_unique<TaskNode>();
            node->name = node->op_num = index;
            node->node_type = 0;
            node->clusterWeight = 1;
            env.opnodes_list.push_back(node.get());
            nodes.push_back(std::move(node));
        }
    }
    void edge(int a, int b) {
        nodes[a]->child_nodes.push_back(nodes[b].get());
        nodes[b]->parent_nodes.push_back(nodes[a].get());
    }
    void link(int a, int b) { env.cgra_type[a][b] = 1; }
    void free(int pe, int slots = 1) { env.pe_mapping_list[pe][0] = 15 - slots; }
    void ready() { env.constructConnectionPE(); }
    void routing_choices() {
        edge(0, 2); edge(1, 2);
        env.op_mapping_list[0] = {0, 0};
        env.op_mapping_list[1] = {0, 1};
        env.current_node = 2;
        free(2); free(3); free(4);
        link(0, 2); link(2, 3); link(0, 4); link(1, 4);
        ready();
    }
};

void unchanged(const Env& a, const Env& b) {
    require(a.current_node == b.current_node && a.routing_penalty == b.routing_penalty && a.maxInst == b.maxInst,
            "Failed trial changed source progress/penalty/capacity");
    require(a.pe_mapping_list == b.pe_mapping_list && a.op_mapping_list == b.op_mapping_list,
            "Failed trial changed source placement/load");
    require(a.alias == b.alias && a.current_routepe == b.current_routepe &&
            a.current_routepair == b.current_routepair && a.resolvedPair == b.resolvedPair &&
            a.routingPath == b.routingPath && a.routingNodePair == b.routingNodePair,
            "Failed trial leaked forwarding, aliases or paths");
}

void second_score_recovers_partial_route() {
    Fixture f; f.routing_choices();
    std::unique_ptr<Env> before(f.env.envCopy());
    std::unique_ptr<Env> failed(f.env.envCopy());
    failed->test_step_mul(3, 0);
    require(failed->routing_penalty < 0 && !failed->current_routepe.empty() && !failed->alias.empty(),
            "Fixture must fail after a partial route with an alias");
    std::mt19937 random(1);
    const auto result = try_actions(f.env, 3, PlacementMode::Routed,
        {{3, PlacementMode::Routed, 100}, {4, PlacementMode::Routed, 90}, {2, PlacementMode::Routed, 10}}, true, random);
    require(result.state && result.action == 4 && result.attempts == 3 && result.rejected == 2,
            "Second-ranked feasible PE was not committed");
    require(result.direct_checks == 2 && result.routing_attempts == 2 && result.mode == PlacementMode::Routed,
            "Each PE must check direct placement before Dijkstra");
    require(result.state->current_routepe.empty() && result.state->alias.empty(), "Discarded partial route leaked into success");
    require(result.state->routingPath == std::vector<std::vector<int>>{{0, 4}, {1, 4}}, "Successful routes were not preserved");
    unchanged(f.env, *before);
}

void unexpanded_candidate_is_tried() {
    Fixture f; f.routing_choices(); std::mt19937 random(8);
    const auto result = try_actions(f.env, 3, PlacementMode::Routed, {{3, PlacementMode::Routed, 100}}, true, random);
    require(result.state && result.action == 4 && result.rejected > 0, "Unexpanded legal PE was omitted");
}

void exhaustion_preserves_prefix() {
    Fixture f; f.routing_choices(); f.env.pe_mapping_list[4][0] = 15; f.env.invalidate_legal_actions();
    std::unique_ptr<Env> before(f.env.envCopy()); std::mt19937 random(1);
    const auto result = try_actions(f.env, 3, PlacementMode::Routed, {}, true, random);
    require(!result.state && result.attempts == 2 && result.rejected == 2, "Failure did not exhaust both legal PEs");
    unchanged(f.env, *before);
}

void preference_does_not_remove_candidates() {
    AvailableActions legal; legal.actions = {2, 3, 4, 5}; legal.preferred_actions = {3};
    std::mt19937 random(1);
    const auto order = ranked_actions(legal, PlacementMode::Routed, 3,
        {{4, PlacementMode::Routed, 90}, {2, PlacementMode::Routed, 10}}, random);
    require(order == std::vector<int>{3, 4, 2, 5}, "Preference hid scored/unexpanded alternatives or changed score order");
}

void routing_after_empty_direct_set() {
    Fixture f(2); f.edge(0, 1); f.env.op_mapping_list[0] = {0, 0}; f.env.current_node = 1;
    f.nodes[1]->node_type = 24; f.env.lspe[12] = 1; f.free(6); f.free(12);
    f.link(0, 6); f.link(6, 12); f.ready(); std::mt19937 random(1);
    require(f.env.legal_actions(PlacementMode::Direct).actions.empty(), "Fixture must have no direct candidate");
    const auto result = try_actions(f.env, -1, PlacementMode::Direct, {}, true, random);
    require(result.state && result.action == 12 && result.mode == PlacementMode::Routed,
            "Empty direct set did not fall back to routed candidates");
    require(result.state->current_routepe == std::vector<int>{6}, "Successful forwarding was not committed");
}

void each_pe_routes_before_next_pe() {
    Fixture f(2); f.edge(0, 1); f.env.op_mapping_list[0] = {0, 0}; f.env.current_node = 1;
    f.nodes[1]->node_type = 24; f.env.lspe[3] = f.env.lspe[4] = 1;
    f.free(2); f.free(3); f.free(4); f.link(0, 2); f.link(2, 3); f.link(0, 4); f.ready();
    std::mt19937 random(1);
    const auto result = try_actions(f.env, 3, PlacementMode::Direct,
        {{3, PlacementMode::Direct, 100}, {4, PlacementMode::Direct, 90}}, true, random);
    require(result.state && result.action == 3 && result.mode == PlacementMode::Routed,
            "Non-direct first candidate was skipped in favor of a lower-ranked direct PE");
    require(result.direct_checks == 1 && result.routing_attempts == 1 && result.attempts == 1,
            "First candidate must be routed before trying the next PE");
    require(result.state->routingPath == std::vector<std::vector<int>>{{0, 2, 3}}, "Expected actual Dijkstra path");
}

void routed_search_checks_direct_first() {
    Fixture f; f.routing_choices(); f.link(4, 0); f.link(4, 1); f.ready(); std::mt19937 random(1);
    const auto result = try_actions(f.env, 4, PlacementMode::Routed, {}, true, random);
    require(result.state && result.action == 4 && result.mode == PlacementMode::Direct &&
            result.direct_checks == 1 && result.routing_attempts == 0,
            "Routed search winner unnecessarily called Dijkstra for a direct connection");
}

void failed_direct_routes_the_same_pe_from_original_state() {
    Fixture f; f.routing_choices(); std::unique_ptr<Env> before(f.env.envCopy()); std::mt19937 random(1);
    const auto result = try_actions(f.env, 4, PlacementMode::Direct, {}, true, random);
    require(result.state && result.action == 4 && result.mode == PlacementMode::Routed &&
            result.attempts == 2 && result.rejected == 1 && result.direct_checks == 1 && result.routing_attempts == 1,
            "Failed direct commit did not retry Dijkstra on the same PE");
    require(result.state->routingPath == std::vector<std::vector<int>>{{0, 4}, {1, 4}} &&
            result.state->routingNodePair == std::vector<std::vector<int>>{{0, 2}, {1, 2}},
            "Failed direct attempt leaked/missed dependency records");
    unchanged(f.env, *before);
}

void next_direct_block_is_not_commit_failure() {
    Fixture f(2); f.edge(0, 1); f.nodes[1]->node_type = 24; f.env.lspe[12] = 1;
    f.free(0); f.free(6); f.free(12); f.link(0, 6); f.link(6, 12); f.ready();
    std::mt19937 random(1);
    const auto result = try_actions(f.env, 0, PlacementMode::Direct, {}, true, random);
    require(result.state && result.action == 0 && result.attempts == 1 && result.state->current_node == 1,
            "Real direct commit incorrectly used rollout early-block semantics");
    require(result.state->legal_actions(PlacementMode::Direct).status == MappingStatus::Blocked &&
            result.state->legal_actions(PlacementMode::Routed).status == MappingStatus::Running,
            "Next node must be routable despite direct blocking");
}

void flag_copy_and_default() {
    Env default_env; require(!default_env.commit_fallback, "Switch must default off");
    Fixture f; f.routing_choices(); std::unique_ptr<Env> copy(f.env.envCopy());
    require(copy->commit_fallback && f.env.envCompare(copy.get()), "Clone lost commit option");
    copy->commit_fallback = false; require(!f.env.envCompare(copy.get()), "Environment comparison ignored option");
}

void expansion_never_retries() {
    Fixture f; f.routing_choices();
    MonteCarloTreeSearch search(new Node(f.env.envCopy()));
    search.root->add_child(f.env.envCopy(), 2); search.root->add_child(f.env.envCopy(), 4);
    const auto child = search.EXPAND(search.root, PlacementMode::Routed);
    require(child && search.root->action.back() == 3 && child->state->routing_penalty < 0,
            "Expansion retried a failed action despite real-commit-only switch");
    require(search.root->children.size() == 3, "Expansion performed more than one action");
}

void rollout_never_retries() {
    Fixture f; f.routing_choices(); f.env.rollout_routing = true;
    f.nodes[2]->node_type = 24; f.env.lspe[3] = 1; f.env.invalidate_legal_actions();
    MonteCarloTreeSearch search(new Node(new Env()));
    const auto result = search.DEFAULTPOLICY(&f.env, 0, 0);
    require(result.status == MappingStatus::Blocked && result.penalty < 0 && f.env.current_node == 3,
            "Rollout did not stop after its single failing choice");
    require(f.env.op_mapping_list[2][1] == 3, "Rollout retried a different PE");
}

void no_additional_pe_limit() {
    Fixture f(1, 144); f.free(130); f.ready(); std::mt19937 random(1);
    const auto result = try_actions(f.env, 130, PlacementMode::Direct, {}, true, random);
    require(result.state && result.action == 130, "Commit fallback introduced a PE count limit");
}
} // namespace

int main() {
    int passed = 0, failed = 0;
    auto check = [&](const char* name, auto test) {
        try { test(); ++passed; std::cout << "PASS " << name << '\n'; }
        catch (const std::exception& e) { ++failed; std::cout << "FAIL " << name << ": " << e.what() << '\n'; }
    };
    check("second-ranked PE and transactional partial routing", second_score_recovers_partial_route);
    check("unexpanded candidate", unexpanded_candidate_is_tried);
    check("all candidates exhausted; prefix preserved", exhaustion_preserves_prefix);
    check("preferred candidates remain soft", preference_does_not_remove_candidates);
    check("routing after empty direct set", routing_after_empty_direct_set);
    check("each PE routes before trying the next PE", each_pe_routes_before_next_pe);
    check("routed winner checks direct first", routed_search_checks_direct_first);
    check("failed direct retries Dijkstra on same PE transactionally", failed_direct_routes_the_same_pe_from_original_state);
    check("next direct blocking permits routing", next_direct_block_is_not_commit_failure);
    check("default off, clone and equality", flag_copy_and_default);
    check("no retry during expansion", expansion_never_retries);
    check("no retry during rollout", rollout_never_retries);
    check("144 PE support", no_additional_pe_limit);
    std::cout << "RESULT passed=" << passed << " failed=" << failed << '\n';
    return failed ? 1 : 0;
}
