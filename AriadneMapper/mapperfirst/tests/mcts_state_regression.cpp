#include "../montecarlo.h"

#include <algorithm>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>

namespace {

void require(bool condition, const char* message) {
	if (!condition) {
		throw std::runtime_error(message);
	}
}

Env* makeIndependentNodeEnv(int node_count, int pe_count) {
	std::unique_ptr<Env> env(new Env());
	env->II = 1;
	env->current_II = 0;
	env->current_node = 0;
	env->num_nodes = node_count;
	env->cgra_len = pe_count;
	env->upper = 4;
	env->should_route = 0;
	env->cgra_type.assign(
		static_cast<std::size_t>(pe_count),
		std::vector<int>(static_cast<std::size_t>(pe_count), 1));
	env->connectionPEs.assign(static_cast<std::size_t>(pe_count), {});
	for (int from = 0; from < pe_count; ++from) {
		for (int to = 0; to < pe_count; ++to) {
			env->connectionPEs[from].push_back(to);
		}
	}
	env->lspe.assign(static_cast<std::size_t>(pe_count), 1);
	env->pe_mapping_list.assign(
		static_cast<std::size_t>(pe_count), std::vector<int>{ -1 });
	env->op_mapping_list.assign(
		static_cast<std::size_t>(node_count), std::vector<int>{ -1, -1 });

	std::vector<TaskNode*> nodes;
	nodes.reserve(static_cast<std::size_t>(node_count));
	for (int index = 0; index < node_count; ++index) {
		TaskNode* node = new TaskNode();
		node->name = index;
		node->op_num = index;
		node->node_type = 2;
		nodes.push_back(node);
		env->finalop.push_back(index);
	}
	env->opnodes_list = nodes;
	env->task_graph = std::make_shared<TaskGraphStorage>(nodes);
	return env.release();
}

void testSharedProblemAndIsolatedState() {
	std::unique_ptr<Env> base(makeIndependentNodeEnv(1, 3));
	const AvailableActions& base_actions =
		base->legal_actions(PlacementMode::Direct);
	require(base_actions.status == MappingStatus::Running,
		"fresh state must have direct actions");
	require(base_actions.actions == std::vector<int>({ 0, 1, 2 }),
		"candidate actions must be PE ids");
	require(&base->legal_actions(PlacementMode::Direct) == &base_actions,
		"legal action cache must be reused for an unchanged state");

	std::unique_ptr<Env> clone(base->envCopy());
	require(&clone->cgra_type == &base->cgra_type,
		"CGRA topology must be shared by Env clones");
	require(&clone->connectionPEs == &base->connectionPEs,
		"connection cache must be shared by Env clones");
	require(&clone->opnodes_list == &base->opnodes_list,
		"task order must be shared by Env clones");
	require(&clone->myutil == &base->myutil,
		"opcode helper must not be reconstructed per clone");
	require(&clone->sc == &base->sc,
		"cluster metadata must not be reconstructed per clone");

	clone->op_mapping_list[0][1] = 2;
	clone->pe_mapping_list[2][0] = 0;
	require(base->op_mapping_list[0][1] == -1,
		"placement state must remain private to each clone");
	require(base->pe_mapping_list[2][0] == -1,
		"PE occupancy must remain private to each clone");
}

void testExpandWithoutReplacement() {
	Node* root = new Node(makeIndependentNodeEnv(1, 3));
	MonteCarloTreeSearch search(root);
	std::set<int> expanded_actions;

	for (int expansion = 0; expansion < 3; ++expansion) {
		Node* child = search.EXPAND(root, PlacementMode::Direct);
		require(child != nullptr, "EXPAND must return a new child");
		const int action = root->action.back();
		expanded_actions.insert(action);
		require(child == root->children.back(),
			"action and child vectors must stay aligned");
		require(child->state->op_mapping_list[0][1] == action,
			"expanded action must be the actual PE id");
		require(child->state->_done_mapping() ==
			static_cast<int>(MappingStatus::Complete),
			"one-node child must be terminal");
		require(&child->state->cgra_type == &root->state->cgra_type,
			"expanded child must share static problem data");
	}

	require(expanded_actions == std::set<int>({ 0, 1, 2 }),
		"EXPAND must sample every legal PE exactly once");
	require(root->action.size() == root->children.size(),
		"action and child counts must match");
	require(root->fully_expanded(PlacementMode::Direct) == 1,
		"node must report fully expanded after all actions are used");
	require(search.EXPAND(root, PlacementMode::Direct) == nullptr,
		"EXPAND must not revisit an already-expanded action");
	require(root->state->op_mapping_list[0][1] == -1,
		"expanding children must not mutate the parent state");
}

} // namespace

int main() {
	try {
		testSharedProblemAndIsolatedState();
		testExpandWithoutReplacement();
		std::cout << "mcts state regression: PASS\n";
		return 0;
	}
	catch (const std::exception& error) {
		std::cerr << "mcts state regression: FAIL: " << error.what() << '\n';
		return 1;
	}
}
