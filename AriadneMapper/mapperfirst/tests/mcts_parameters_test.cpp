#include "../auto_b.h"
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
void near(double actual, double expected, const char* message) {
    require(std::abs(actual - expected) < 1e-10, message);
}

void reward_weights() {
    MctsParameters defaults;
    require(defaults.gama == std::sqrt(2.0) / 2.0 &&
            defaults.theta == std::sqrt(2.0) && defaults.lambda == defaults.gama &&
            defaults.route_barrier_eta == 1.0, "legacy parameter defaults changed");
    // Same evaluation order and result as the original reward expression.
    for (int progress : {0, 1, 37}) for (int delta : {-7, 0, 13}) {
        const float variance = 12.345f;
        const double old = progress - std::sqrt(2.0)/2 * delta * delta
            - std::sqrt(2.0) * variance - double(173) / 36 * (std::sqrt(2.0)/2);
        require(defaults.highq_reward(progress, delta, variance, 173, 36) == old,
                "default reward arithmetic changed");
    }
    MctsParameters custom;
    custom.gama = 0; custom.theta = 0; custom.lambda = 0;
    near(custom.highq_reward(10, 3, 4, 20, 4), 10, "zero weights must remove penalties");
    custom.gama = 2;
    near(custom.highq_reward(10, 3, 4, 20, 4), -8, "GAMA did not scale delta penalty");
    custom.gama = 0; custom.theta = 3;
    near(custom.highq_reward(10, 3, 4, 20, 4), -2, "THETA did not scale variance penalty");
    custom.theta = 0; custom.lambda = 4;
    near(custom.highq_reward(10, 3, 4, 20, 4), -10, "LAMBDA did not scale load penalty");
}

void clone_and_auto_b() {
    std::unique_ptr<Env> env(new Env());
    env->cgra_len = 36; env->upper = 16; env->num_nodes = 321;
    env->high_quality = true; env->remainestimate = true; env->autoB = true;
    env->pe_mapping_list.assign(36, std::vector<int>{-1});
    env->op_mapping_list.assign(321, std::vector<int>{-1, -1});
    for (int i = 0; i < 321; ++i) {
        TaskNode* task = new TaskNode();
        task->op_num = i; task->inner = 1; task->level = i % 6; task->depth = 0;
        task->clusterWeight = 1;
        env->opnodes_list.push_back(task);
    }
    env->task_graph = std::make_shared<TaskGraphStorage>(env->opnodes_list);
    MonteCarloTreeSearch legacy(new Node(env->envCopy()));
    near(legacy.exploration_scalar(), 7372, "default NW autoB changed");
    env->parameters.lambda *= 2;
    env->parameters.route_barrier_eta = 3.5;
    std::unique_ptr<Env> copy(env->envCopy());
    require(copy->parameters == env->parameters && env->envCompare(copy.get()),
            "Env clone lost per-run parameters");
    copy->parameters.gama += 0.25;
    require(!env->envCompare(copy.get()), "Env equality ignored GAMA");
    copy->parameters = env->parameters; copy->parameters.theta += 0.25;
    require(!env->envCompare(copy.get()), "Env equality ignored THETA");
    copy->parameters = env->parameters; copy->parameters.lambda += 0.25;
    require(!env->envCompare(copy.get()), "Env equality ignored LAMBDA");
    copy->parameters = env->parameters; copy->parameters.route_barrier_eta += 0.25;
    require(!env->envCompare(copy.get()), "Env equality ignored eta");
    MonteCarloTreeSearch custom(new Node(env.release()));
    near(custom.exploration_scalar(), 7553, "custom LAMBDA not used by autoB");
    near(legacy.exploration_scalar(), 7372, "custom weights leaked into another search");
}

void routing_eta() {
    Env env;
    env.cgra_len = 4; env.upper = 16; env.num_nodes = 1;
    env.high_quality = true; env.route_cost_mode = RouteCostMode::Smooth;
    env.pe_mapping_list = {{-1}, {7}, {-1}, {-1}};
    env.cgra_type.assign(4, std::vector<int>(4, MAXPENALTY));
    env.cgra_type[0][1] = env.cgra_type[1][3] = env.cgra_type[2][3] = 1;
    env.cgra_type[0][2] = 3;
    require(env.try_dijkstra(0, 3, 1).path == std::vector<int>({0, 2, 3}),
            "default barrier path changed");
    env.parameters.route_barrier_eta = 0;
    const auto no_barrier = env.try_dijkstra(0, 3, 1);
    require(no_barrier.path == std::vector<int>({0, 1, 3}),
            "eta=0 must affect actual Dijkstra path selection");
    near(no_barrier.distance, 3.0625, "eta=0 must retain marginal-load penalty");
    env.parameters.route_barrier_eta = 2;
    std::unique_ptr<Env> copy(env.envCopy());
    require(copy->try_dijkstra(0, 3, 1).path == std::vector<int>({0, 2, 3}),
            "Env clone lost route barrier setting");
    env.high_quality = false;
    near(env.try_dijkstra(0, 3, 1).distance, 2, "eta must not change LOWQ routing");
    env.high_quality = true; env.route_cost_mode = RouteCostMode::Piecewise;
    const double piecewise = env.try_dijkstra(0, 3, 1).distance;
    env.parameters.route_barrier_eta = 0;
    near(env.try_dijkstra(0, 3, 1).distance, piecewise, "eta must not change piecewise cost");
    env.route_cost_mode = RouteCostMode::Smooth;
    env.pe_mapping_list[1][0] = env.upper - 1;
    require(env.try_dijkstra(0, 3, 1).path == std::vector<int>({0, 2, 3}),
            "eta=0 must not remove hard PE capacity checks");
}
}

int main() {
    try {
        reward_weights(); clone_and_auto_b(); routing_eta();
        std::cout << "MCTS runtime weights, cloning, autoB and routing: PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "MCTS parameters: FAIL: " << e.what() << '\n';
        return 1;
    }
}
