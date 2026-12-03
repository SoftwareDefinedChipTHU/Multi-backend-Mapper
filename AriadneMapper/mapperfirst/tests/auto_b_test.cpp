#include "../auto_b.h"
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::unique_ptr<Env> graph(int nodes, int groups, int pes = 36) {
    std::unique_ptr<Env> env(new Env());
    env->num_nodes = nodes;
    env->cgra_len = pes;
    env->upper = 16;
    env->high_quality = true;
    env->pe_mapping_list.assign(pes, std::vector<int>{-1});
    env->op_mapping_list.assign(nodes, std::vector<int>{-1, -1});
    for (int i = 0; i < nodes; ++i) {
        TaskNode* task = new TaskNode();
        task->op_num = i;
        task->clusterWeight = 1;
        task->inner = groups ? 1 : 0;
        task->level = groups ? i % groups : 0;
        task->depth = 0;
        env->opnodes_list.push_back(task);
    }
    env->task_graph = std::make_shared<TaskGraphStorage>(env->opnodes_list);
    return env;
}

ariadne::reward_b::RewardBounds bounds(const Env& state) {
    return ariadne::reward_b::conservative_bounds(
        state, std::sqrt(2.0) / 2, std::sqrt(2.0), std::sqrt(2.0) / 2);
}

void checkRangesAndModes() {
    auto kmp = graph(285, 2);
    const auto k = bounds(*kmp);
    require(k.lower == -1087 && k.upper == 285 && k.width == 1372,
            "KMP complete-graph conservative range changed");
    auto nw = graph(326, 6);
    require(bounds(*nw).width == 7376, "NW conservative width changed");
    kmp->route_cost_mode = RouteCostMode::Smooth;
    require(bounds(*kmp).width == k.width, "smooth must not change reward bounds");
    kmp->high_quality = false;
    const auto low = bounds(*kmp);
    require(low.lower == 0 && low.width == 285, "LOWQ must use progress-only range");
    auto large = graph(285, 2, 144);
    require(bounds(*large).width == 1372, "autoB must support arrays above 64 PE");
    auto no_group = graph(1, 0);
    require(bounds(*no_group).width == 183, "occupancy penalty must remain without quality groups");
}

void checkCloneAndIsolation() {
    auto original = graph(285, 2);
    require(!original->autoB, "autoB must default off");
    original->autoB = true;
    std::unique_ptr<Env> copy(original->envCopy());
    require(copy->autoB && original->envCompare(copy.get()), "clone lost autoB configuration");
    copy->autoB = false;
    require(!original->envCompare(copy.get()), "envCompare must distinguish autoB");
    MonteCarloTreeSearch automatic(new Node(original.release()));
    const double chosen = automatic.exploration_scalar();
    require(chosen == 1372 * ariadne::reward_b::kExplorationScale,
            "serial UCT coefficient does not use graph B");
    // No process-global SCALAR mutation: another tree retains legacy behavior.
    MonteCarloTreeSearch legacy(new Node(copy.release()));
    require(std::abs(legacy.exploration_scalar() - 2 * std::sqrt(2.0)) < 1e-12,
            "autoB leaked into a tree with the flag off");
    require(automatic.exploration_scalar() == chosen, "per-search coefficient must stay fixed");
}

void checkUctEffect() {
    auto env = graph(285, 2);
    env->autoB = true;
    MonteCarloTreeSearch search(new Node(env.release()));
    Node* root = search.root;
    Node* popular = new Node(root->state->envCopy());
    Node* sparse = new Node(root->state->envCopy());
    root->children = {popular, sparse};
    root->action = {0, 1};
    root->visits = 101;
    popular->visits = 100;
    popular->reward = 1000;
    sparse->visits = 1;
    sparse->reward = 0;
    require(search.BESTCHILD(root, 2 * std::sqrt(2.0)).child == popular,
            "legacy UCT fixture should favor its sampled branch");
    require(search.BESTCHILD(root, search.exploration_scalar()).child == sparse,
            "autoB must affect UCT selection, not only its log");
    require(search.BESTCHILD(root, 0).child == popular,
            "real commit ranking must retain exploitation-only behavior");
}

void checkUnsupportedInputs() {
    auto env = graph(1, 1);
    auto rejected = [&]() {
        try { bounds(*env); return false; }
        catch (const std::invalid_argument&) { return true; }
    };
    env->useCluster = 1;
    require(rejected(), "cluster reward cannot use ordinary B");
    env->useCluster = 0;
    env->II = 2;
    require(rejected(), "II>1 must be rejected");
    env->II = 1;
    env->opnodes_list[0]->clusterWeight = 2;
    require(rejected(), "weighted tasks must be rejected");
    env->opnodes_list[0]->clusterWeight = 1;
    env->num_nodes = 577;
    require(rejected(), "over-capacity graph must be rejected");
    env->num_nodes = 1;
    bool invalid_weight = false;
    try { ariadne::reward_b::conservative_bounds(*env,
            std::numeric_limits<double>::quiet_NaN(), 1, 1); }
    catch (const std::invalid_argument&) { invalid_weight = true; }
    require(invalid_weight, "invalid numeric weights must be rejected");
}
} // namespace

int main() {
    try {
        checkRangesAndModes();
        checkCloneAndIsolation();
        checkUctEffect();
        checkUnsupportedInputs();
        std::cout << "autoB range, cloning, isolation, UCT and input checks: PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "autoB: FAIL: " << error.what() << '\n';
        return 1;
    }
}
