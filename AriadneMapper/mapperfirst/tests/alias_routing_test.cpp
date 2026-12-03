#include "montecarlo.h"
#include <functional>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>

namespace {
void require(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

struct Fixture {
    Env env;
    std::vector<std::unique_ptr<TaskNode>> nodes;
    explicit Fixture(int count, int capacity = 16) {
        env.cgra_len = 8;
        env.upper = capacity;
        env.num_nodes = count;
        env.route_cost_mode = RouteCostMode::Smooth;
        env.cgra_type.assign(8, std::vector<int>(8, MAXPENALTY));
        env.lspe.assign(8, 1);
        env.pe_mapping_list.assign(8, std::vector<int>(1, -1));
        env.op_mapping_list.assign(count, std::vector<int>(2, -1));
        for (int pe = 0; pe < 8; ++pe) env.cgra_type[pe][pe] = 1;
        for (int i = 0; i < count; ++i) {
            auto node = std::make_unique<TaskNode>();
            node->op_num = node->name = i;
            node->node_type = 2;
            node->clusterWeight = 1;
            env.opnodes_list.push_back(node.get());
            nodes.push_back(std::move(node));
        }
    }
    void edge(int source, int target) {
        nodes[source]->child_nodes.push_back(nodes[target].get());
        nodes[target]->parent_nodes.push_back(nodes[source].get());
    }
    void link(int source, int target) {
        env.cgra_type[source][target] = env.cgra_type[target][source] = 1;
    }
    void ready() { env.constructConnectionPE(); }
    void step(int pe) {
        env.test_step_mul(pe, 0);
        require(env.routing_penalty > 0, "Routed step incorrectly failed");
    }
    void preplace(int op, int pe) {
        env.op_mapping_list[op] = {0, pe};
        env.pe_mapping_list[pe][0] += nodes[op]->clusterWeight;
        env.maxInst = (std::max)(env.maxInst, env.pe_mapping_list[pe][0]);
    }
    void consistent() const {
        require(env.current_routepe.size() == env.addedRoute.size() &&
                env.current_routepair.size() == env.addedRoute.size() &&
                env.route_mapping_list.size() == env.addedRoute.size(), "Route ledgers differ");
        std::vector<int> used(8, 0);
        for (const auto& node : nodes) {
            const int pe = env.op_mapping_list[node->op_num][1];
            if (pe >= 0) used[pe] += node->clusterWeight;
        }
        for (std::size_t i = 0; i < env.addedRoute.size(); ++i) {
            const int pe = env.route_mapping_list[i][1];
            require(env.current_routepe[i] == pe, "Route PE differs between ledgers");
            require(env.addedRoute[i]->op_num == env.num_nodes + static_cast<int>(i), "Route ID changed");
            used[pe] += env.addedRoute[i]->clusterWeight;
        }
        int peak = 0;
        for (int pe = 0; pe < 8; ++pe) {
            require(env.pe_mapping_list[pe][0] + 1 == used[pe], "Capacity differs from actual nodes");
            require(used[pe] <= env.upper, "Forwarding exceeded PE capacity");
            peak = (std::max)(peak, used[pe]);
        }
        require(env.maxInst == (peak == 0 ? 0 : peak - 1), "Peak capacity is inconsistent");
        if (!env.useCluster) for (const auto& entry : env.alias) {
            const std::set<int> unique(entry.second.begin(), entry.second.end());
            require(unique.size() == entry.second.size(), "Same-source alias was inserted twice");
        }
    }
};

void original_path() {
    Fixture f(2);
    f.edge(0, 1); f.link(0, 1); f.link(1, 2); f.ready();
    f.step(0); f.step(2);
    require(f.env.current_routepe == std::vector<int>{1}, "Original route lost its intermediate PE");
    require(f.env.routingPath.back() == std::vector<int>({0, 1, 2}), "Original path changed");
    f.consistent();
}

void parent_alias_full() {
    Fixture f(4, 2);
    f.edge(0, 1); f.edge(0, 3); f.link(0, 1); f.link(1, 2); f.link(1, 3); f.ready();
    f.step(0); f.step(2); f.step(1);
    require(f.env.pe_mapping_list[1][0] == 1, "Alias PE must be full before reuse");
    f.step(3);
    require(f.env.current_routepe == std::vector<int>{1}, "Full alias was charged again");
    require(f.env.routingPath.back() == std::vector<int>({1, 3}), "Alias path origin was lost");
    f.consistent();
}

void parent_alias_extension() {
    Fixture f(3);
    f.edge(0, 1); f.edge(0, 2); f.link(0, 1); f.link(1, 2); f.link(1, 4); f.link(4, 5); f.ready();
    f.step(0); f.step(2); f.step(5);
    require(f.env.current_routepe == std::vector<int>({1, 4}), "Extension must create only PE4");
    require(f.env.alias[0] == std::vector<int>({1, 4}), "Extension duplicated the alias origin");
    require(f.env.routingPath.back() == std::vector<int>({1, 4, 5}), "Extension path changed");
    f.consistent();
}

void destination_already_alias() {
    Fixture f(3);
    f.edge(0, 1); f.edge(0, 2); f.link(0, 1); f.link(1, 2); f.link(2, 3); f.ready();
    f.step(0); f.step(3); f.step(2);
    require(f.env.current_routepe == std::vector<int>({1, 2}), "Existing destination inserted a route");
    require(f.env.routingPath.back() == std::vector<int>({2, 2}), "Local alias route was not preserved");
    f.consistent();
}

void child_alias(bool extension) {
    Fixture f(3);
    f.edge(0, 1); f.edge(0, 2); f.link(0, 1); f.link(1, 2);
    if (extension) { f.link(1, 4); f.link(4, 5); }
    else f.link(1, 3);
    f.preplace(1, 2); f.preplace(2, extension ? 5 : 3); f.ready();
    f.step(0);
    const std::vector<int> expected = extension ? std::vector<int>{1, 4} : std::vector<int>{1};
    require(f.env.current_routepe == expected, "Child routing charged an existing alias");
    require(f.env.routingPath.size() == 2, "Child dependency path was lost");
    f.consistent();
}

void different_sources() {
    Fixture f(4);
    f.edge(0, 1); f.edge(2, 3); f.link(0, 1); f.link(1, 2); f.link(6, 1); f.link(1, 7); f.ready();
    f.step(0); f.step(2); f.step(6); f.step(7);
    require(f.env.current_routepe == std::vector<int>({1, 1}), "Different source values were incorrectly merged");
    require(f.env.alias[0] == std::vector<int>{1} && f.env.alias[2] == std::vector<int>{1}, "Alias ownership differs");
    require(f.env.pe_mapping_list[1][0] == 1, "Different source values must each occupy a slot");
    f.consistent();
}

void repeated_dependency() {
    Fixture f(2);
    f.edge(0, 1); f.edge(0, 1); f.link(0, 1); f.link(1, 2); f.preplace(1, 2); f.ready();
    f.step(0);
    require(f.env.current_routepe == std::vector<int>{1}, "Repeated dependency duplicated forwarding");
    require(f.env.routingNodePair.size() == 1 && f.env.routingPath.size() == 1, "Repeated edge created duplicate paths");
    f.consistent();
}

void clone_isolation() {
    Fixture f(3);
    f.edge(0, 1); f.edge(0, 2); f.link(0, 1); f.link(1, 2); f.link(1, 4); f.link(4, 5); f.ready();
    f.step(0); f.step(2);
    const auto occupancy = f.env.pe_mapping_list;
    std::unique_ptr<Env> copy(f.env.envCopy());
    copy->test_step_mul(5, 0);
    require(copy->routing_penalty > 0 && copy->current_routepe == std::vector<int>({1, 4}), "Clone extension was incorrect");
    require(f.env.pe_mapping_list == occupancy && f.env.alias[0] == std::vector<int>{1} &&
            f.env.addedRoute.size() == 1 && f.env.current_node == 2, "Clone routing changed its source state");
    f.consistent();
}

void cluster_weights() {
    Fixture f(3);
    f.env.useCluster = 1;
    f.edge(0, 1); f.edge(0, 2);
    f.nodes[0]->child_insts = {{f.nodes[1].get(), f.nodes[1].get()},
                               {f.nodes[2].get(), f.nodes[2].get(), f.nodes[2].get()}};
    f.link(0, 1); f.link(1, 2); f.link(1, 3);
    f.preplace(1, 2); f.preplace(2, 3); f.ready(); f.step(0);
    require(f.env.current_routepe == std::vector<int>({1, 1}), "Cluster bundles were incorrectly merged");
    require(f.env.addedRoute[0]->clusterWeight == 2 && f.env.addedRoute[1]->clusterWeight == 3,
            "Cluster forwarding weights changed");
    f.consistent();
}

void fanout_reuses_full_alias() {
    Fixture f(6, 2);
    f.edge(0, 1); f.edge(0, 3); f.edge(0, 4); f.edge(0, 5);
    f.link(0, 1); f.link(1, 2); f.link(1, 3); f.link(1, 4); f.link(1, 5); f.ready();
    f.step(0); f.step(2); f.step(1); f.step(3); f.step(4); f.step(5);
    require(f.env.current_routepe == std::vector<int>{1}, "Fanout repeatedly charged its full alias");
    require(f.env.routingPath.size() == 4, "Fanout lost a consumer route");
    f.consistent();
}

void forwarding_metadata(bool outsider) {
    Fixture f(3);
    f.edge(0, 1); f.link(0, 1); f.link(1, 2);
    TaskNode& task = *f.nodes[1];
    task.level = 7; task.inner = 1; task.depth = 3; task.canParallel = {2, 4};
    if (outsider) {
        task.node_type = f.env.myutil.dic_task_ch["loopout"];
        f.edge(1, 2); f.nodes[2]->level = 8;
    }
    f.ready(); f.step(0); f.step(2);
    require(f.env.addedRoute.size() == 1, "Metadata fixture must create one forwarder");
    const TaskNode& route = *f.env.addedRoute[0];
    require(route.level == (outsider ? 0 : 7) && route.inner == (outsider ? 0 : 1) &&
            route.depth == (outsider ? 0 : 3) && route.canParallel == task.canParallel,
            "Forwarding metadata changed during insertion refactor");
    f.consistent();
}
}

int main() {
    int failed = 0;
    int passed = 0;
    const auto run = [&](const char* name, const std::function<void()>& test) {
        try { test(); ++passed; std::cout << "PASS " << name << '\n'; }
        catch (const std::exception& error) { ++failed; std::cout << "FAIL " << name << ": " << error.what() << '\n'; }
    };
    run("original path", original_path);
    run("parent alias on full PE", parent_alias_full);
    run("parent alias extension", parent_alias_extension);
    run("destination already alias", destination_already_alias);
    run("child alias direct", [] { child_alias(false); });
    run("child alias extension", [] { child_alias(true); });
    run("different sources share a PE", different_sources);
    run("repeated dependency", repeated_dependency);
    run("clone isolation", clone_isolation);
    run("cluster bundle weights", cluster_weights);
    run("fanout reuses full alias", fanout_reuses_full_alias);
    run("forwarding metadata", [] { forwarding_metadata(false); });
    run("loopout crossing a level", [] { forwarding_metadata(true); });
    std::cout << "alias routing checks: " << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
