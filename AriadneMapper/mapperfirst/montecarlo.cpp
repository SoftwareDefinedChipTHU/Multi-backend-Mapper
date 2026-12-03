#include "montecarlo.h"
#include "commit_fallback.h"
#include "backtrack.h"
#include "auto_b.h"
#include "cluster_mapping_validator.h"
#include "dynamic_mapping_validator.h"
#include<Windows.h>
#include <random>
#define DEBU 1

namespace {
	std::mt19937& mcts_random_engine() {
		thread_local std::mt19937 engine(std::random_device{}());
		return engine;
	}

	bool mcts_sample_probability(double probability) {
		std::bernoulli_distribution distribution(probability);
		return distribution(mcts_random_engine());
	}

	bool finalize_dynamic_mapping(Env* state, double total_time) {
		assert(state != nullptr);
		ClusterMappingValue decoded_cluster_mapping;
		if (state->useCluster == 1) {
			ClusterMappingValidationResult validation =
				validateClusterMapping(*state);
			printDynamicValidationReport(validation.report, std::cout);
			if (!validation.report.ok()) {
				std::cout
					<< "[mapper] clustered mapping attempt rejected by validator."
					<< std::endl;
				return false;
			}
			decoded_cluster_mapping = std::move(validation.mapping);
			if (!state->dumpMapping()) {
				std::cout
					<< "[mapper] clustered mapping attempt could not write aggregate output."
					<< std::endl;
				return false;
			}
			std::string write_error;
			if (!writeClusterMapping(
					*state,
					decoded_cluster_mapping,
					&write_error)) {
				std::cout
					<< "[mapper] clustered mapping attempt could not write decoded output: "
					<< write_error << std::endl;
				return false;
			}
		}
		else {
			const DynamicValidationReport validation =
				validateDynamicMapping(*state);
			printDynamicValidationReport(validation, std::cout);
			if (!validation.ok()) {
				std::cout
					<< "[mapper] mapping attempt rejected by validator."
					<< std::endl;
				return false;
			}
			if (!state->dumpMapping()) {
				std::cout
					<< "[mapper] mapping attempt could not write output."
					<< std::endl;
				return false;
			}
		}
		state->qualityEstimate(1);

		if (state->useCluster == 1) {
			for (const auto& mapping : decoded_cluster_mapping.placements) {
				std::cout << "[" << mapping[0] << ", " << mapping[1] << "] ";
			}
		}
		else {
			for (const auto& mapping : state->op_mapping_list) {
				std::cout << "[" << mapping[0] << ", " << mapping[1] << "] ";
			}
		}
		std::cout << std::endl;
		std::cout << "validation success!" << std::endl;
		std::cout << "Successfully mapped!" << std::endl;
		std::printf("max Inst per PE is %d\n", state->maxInst);
		std::cout << "How many routing pe added: " << state->current_routepe.size() << std::endl;
		std::printf("Routing penalty: %d\n", state->routing_penalty);
		std::printf("Total nodes num: %d\n", state->num_nodes);
		std::printf("Total running time : %lf MilliSeconds\n", total_time);
		return true;
	}
}

int TOPK = 0;
double SCALAR =  (2.0 * std::sqrt(2.0));
double MonteCarloTreeSearch::exploration_scalar() {
	if (!root->state->autoB) return SCALAR;
	if (!auto_b_initialized_) {
		auto_b_scalar_ = ariadne::reward_b::configure(
			*root->state, root->state->parameters.gama, root->state->parameters.theta,
			root->state->parameters.lambda, "serial");
		auto_b_initialized_ = true;
	}
	return auto_b_scalar_;
}
SearchResult MonteCarloTreeSearch::best_action(int sim_num, int should_route, int done2) {
	int first_search = 0;
	if (done2 == 2) {
		first_search = 1;
		std::cout << "meant to be routed\n";
	}
	
	return this->UCTSEARCH(sim_num, this->root, should_route, first_search);
}

Node* MonteCarloTreeSearch::EXPAND(Node* node, PlacementMode mode) {
	assert(node != nullptr);
	assert(node->action.size() == node->children.size());
	const AvailableActions& available = node->state->legal_actions(mode);
	if (available.status != MappingStatus::Running) {
		return nullptr;
	}

	std::vector<int> untried_actions;
	untried_actions.reserve(available.actions.size());
    for (int candidate : available.actions) {
        const auto& excluded = excluded_actions[mode == PlacementMode::Routed ? 1 : 0];
        if ((node != this->root || std::find(excluded.begin(), excluded.end(), candidate) == excluded.end()) &&
            std::find(node->action.begin(), node->action.end(), candidate) == node->action.end()) {
			untried_actions.push_back(candidate);
		}
	}
	if (untried_actions.empty()) {
		return nullptr;
	}
	std::vector<int> preferred_untried;
	for (int candidate : available.preferred_actions) {
		if (std::find(untried_actions.begin(), untried_actions.end(), candidate) != untried_actions.end()) {
			preferred_untried.push_back(candidate);
		}
	}
	const std::vector<int>& selection = preferred_untried.empty() ? untried_actions : preferred_untried;

	std::uniform_int_distribution<std::size_t> distribution(0, selection.size() - 1);
	const int action = selection[distribution(mcts_random_engine())];
	Env* child_state = node->state->envCopy();
	if (mode == PlacementMode::Routed) {
		child_state->test_step_mul(action, 0);
	}
	else {
		child_state->test_stepNew(action, 0, 0);
	}

	if (node->add_child(child_state, action) == 0) {
		delete child_state;
		assert(false && "EXPAND selected an already-tried action");
		return nullptr;
	}
	return node->children.back();
}

ChildChoice MonteCarloTreeSearch::BESTCHILD(Node* node, double myscalar,
	const std::vector<int>* preferred_actions) {
	double bestscore = -10000000000.00;
	//std::cout << "get child\n";
	std::vector<Node*> bestchildren;
	std::vector<int> bestact;
	Node* c = nullptr;
	double exploit = 0.0;
	double explore = 0.0;
	double score = 0.0;
	assert(node->children.size() > 0);
	assert(node->action.size() == node->children.size());
	bool has_preferred_child = false;
	if (preferred_actions != nullptr) {
		for (int action : node->action) {
			if (std::find(preferred_actions->begin(), preferred_actions->end(), action) != preferred_actions->end()) {
				has_preferred_child = true;
				break;
			}
		}
	}
	for (int i = 0; i < node->children.size(); i++) {
		if (has_preferred_child && std::find(preferred_actions->begin(), preferred_actions->end(),
			node->action[i]) == preferred_actions->end()) continue;
		c = node->children[i];
		exploit = double(c->reward) / double(c->visits);
		//std::cout << "reward is " << exploit << " visit " << double(c->visits) << "\n";
		explore = std::sqrt(2.0 * std::log(node->visits) / double(c->visits));
		score = exploit + myscalar * explore;
		if (score == bestscore){
			bestchildren.push_back(c);
			bestact.push_back(node->action[i]);
		}
		if (score > bestscore) {
			bestchildren.clear();
			bestchildren.push_back(c);
			bestact.clear();
			bestact.push_back(node->action[i]);
			bestscore = score;
		}
	}
	assert(bestchildren.size() > 0);
	std::uniform_int_distribution<std::size_t> distribution(0, bestchildren.size() - 1);
	std::size_t randomNum = distribution(mcts_random_engine());
	//if (myscalar == 0) {
	//	std::vector<int> pe_list = node->state->_find_available_pe();
	//	int num = 0;
	//	for (int i = 0; i < pe_list.size(); i++) {
	//		if (pe_list[i] == 1) {
	//			num++;
	//		}
	//	}
	//	//action_list.size();
	//	std::cout << "\n children size " << node->children.size() << " total size is " << num << "\n";
	//}
	return { bestchildren[randomNum], bestact[randomNum] };
}

RolloutResult MonteCarloTreeSearch::DEFAULTPOLICY(Env* s, int should_route, int first_search) {
	const bool route_every_step = s->rollout_routing;
	PlacementMode mode = (route_every_step || first_search == 1 || should_route == 1)
		? PlacementMode::Routed : PlacementMode::Direct;
	MappingStatus status = s->routing_penalty < 0
		? MappingStatus::Blocked : s->legal_actions(mode).status;
	while (status == MappingStatus::Running) {
		s->next_state(mode);
		mode = (route_every_step || should_route == 1)
			? PlacementMode::Routed : PlacementMode::Direct;
		status = s->routing_penalty < 0
			? MappingStatus::Blocked : s->legal_actions(mode).status;
	}
	if (status == MappingStatus::Blocked) {
		s->routing_penalty = -1;
	}
	return { s->routing_penalty, status };
}

SearchResult MonteCarloTreeSearch::UCTSEARCH(int budget, Node* root, int should_route, int first_search) {
	clock_t start, end;
	//start = clock();
	int searchBegin = first_search;
	Node* front=nullptr;
	int current_node = 0;
	int this_node = 0;
	Env* s = nullptr;
	//front = new Node(root->state->envCopy());
	for (int i = 0; i < budget; i++) {
		
		front = this->TREEPOLICY(root, 0, should_route, searchBegin);
		assert(front != nullptr);
		if (front->choose_child == 1)
			searchBegin = 0;
		searchBegin = 0;
		s = front->state->envCopy();
		int pre = 0;
		if (s->high_quality && s->II == 1) {
			const std::vector<std::vector<float>> before = s->qualityEstimateFast();
			for (const std::vector<float>& quality : before) {
				pre += quality[0];
			}
		}
		current_node = s->current_node;
		const RolloutResult rollout = this->DEFAULTPOLICY(s, should_route, searchBegin);
		this_node = s->current_node;
		if (rollout.penalty > 0 && this->successFind == 0 &&
			rollout.status == MappingStatus::Complete) {
			this->successFind = this->successFind + 1;
			this->map = s->envCopy();
			delete s;
			return { true, {} };
		}
		else {
			double reward = this_node - current_node;
			if (s->high_quality && s->II == 1) {
				int sums = 0;
				float overallVer = 0;
				const std::vector<std::vector<float>> quality = s->qualityEstimateFast();
				for (const std::vector<float>& item : quality) {
					sums += item[0];
					overallVer += item[1];
				}

				const int average = this_node / static_cast<int>(s->pe_mapping_list.size());
				int distribution_penalty = 0;
				for (const std::vector<int>& pe_mapping : s->pe_mapping_list) {
					distribution_penalty += static_cast<int>(
						std::pow(pe_mapping[s->current_II] + 1 - average, 2));
				}
				reward = s->parameters.highq_reward(this_node - current_node, pre - sums,
					overallVer, distribution_penalty, static_cast<int>(s->pe_mapping_list.size()));
			}
			reward = s->router_reward(reward, root->state->router_route_cost);
			reward = ariadne::remain::adjust_reward(*s, reward);
			this->BACKUP(front, reward);
			searchBegin = first_search;
		}
		delete s;
		//delete front;
	}
	//end = clock();
	//double total_time = double(end - start) / CLOCKS_PER_SEC * 1000;//ms
	//std::cout << "1 iter consums " << total_time << "ms\n";
	const PlacementMode initial_mode = (first_search == 1 || should_route == 1)
		? PlacementMode::Routed : PlacementMode::Direct;
	const auto& preferred = root->state->legal_actions(initial_mode).preferred_actions;
	return { false, this->BESTCHILD(root, 0, &preferred) };
}

Node* MonteCarloTreeSearch::TREEPOLICY(Node* node, int num_moves_lambda, int should_route, int first_search) {
	(void)num_moves_lambda;
	const double scalar = exploration_scalar();
	int searchBegin = first_search;
	PlacementMode mode = (searchBegin == 1 || should_route == 1)
		? PlacementMode::Routed
		: PlacementMode::Direct;
	MappingStatus status = node->state->legal_actions(mode).status;
	node->choose_child = 0;
	while (status == MappingStatus::Running) {
		if ((node->children).size() == 0) {
			return this->EXPAND(node, mode);
		}
		else if (mcts_sample_probability(0.15)) {
			const ChildChoice choice = this->BESTCHILD(node, scalar);
			node = choice.child;
			node->choose_child = 1;
		}
		else {
            if (node->fully_expanded(mode, node == this->root ?
                &excluded_actions[mode == PlacementMode::Routed ? 1 : 0] : nullptr) == 0)
				return this->EXPAND(node, mode);
			else {
				const ChildChoice choice = this->BESTCHILD(node, scalar);
				node = choice.child;
				node->choose_child = 1;
			}
				
		}
		searchBegin = 0;
		mode = should_route == 1 ? PlacementMode::Routed : PlacementMode::Direct;
		status = node->state->legal_actions(mode).status;
	}
	return node;
}

void freeNodes(Node* m) {
	if (m == nullptr) {
		return;
	}
	if (m->children.size() > 0) {
		for (int i = 0; i < m->children.size(); i++) {
			freeNodes(m->children[i]);
		}
	}
	delete m;
}

MonteCarloTreeSearch::~MonteCarloTreeSearch() {
	freeNodes(this->root);
	this->root = nullptr;
	delete this->map;
	this->map = nullptr;
}

int MonteCarloTreeSearch::find_solution(int simulations_number, int CGRA_size, int should_route, int forget) {
	if (root->state->autoB) (void)exploration_scalar();
	if (this->root->state->num_nodes > this->root->state->II* CGRA_size* this->root->state->upper){
		std::printf("Nodes too much-- %d, with II %d\n", (this->root->state->num_nodes), this->root->state->II);
		return 0;
	}
	else {
		std::cout << "Start solutions, total nodes "<< this->root->state->num_nodes << " II is " << this->root->state->II << std::endl;
	}
	clock_t start, end;
	start = clock();
	int i = 0;
	Env* s = this->root->state;
	int lastRouted = (s->current_routepe.size());
	signed int lastPenalty = 0;
	int dumped = 0;
	int done = 0;
	if (should_route == 1)
		done = this->root->state->_done_mapping_route();
	else
		done = this->root->state->_done_mapping();
	int done2 = this->root->state->_done_mapping();
	/*s = this->root->state;
	s->test_stepNew(CGRA_size - 1, 1,1);
	this->root->state = (s->envCopy());
	i = i + 1;*/
	done = this->root->state->_done_mapping();
	if (s->commit_fallback && done == 2 && s->II == 1) done = s->_done_mapping_route();
	
	SearchResult search_result;
	Node* tNode = nullptr;
	if (ALWAYSROUTE) {
		done2 = 2;
	}
    int forgetcount = 0;
    ariadne::commit::CommitCounters commit_counters;
    ariadne::backtrack::History history(s->backtrack_depth, s->backtrack_stride);
    const auto restore_prefix = [&]() {
        auto restored = history.restore(this->root->state->current_node);
        if (!restored) return false;
        Node* old_root = this->root;
        this->root = new Node(restored.release());
        freeNodes(old_root);
        history.exclude_into(excluded_actions);
        s = this->root->state;
        i = s->current_node;
        dumped = 0;
        forgetcount = 0;
        lastRouted = static_cast<int>(s->current_routepe.size());
        lastPenalty = 0;
        done = s->_done_mapping_route();
        done2 = s->_done_mapping();
        if (ALWAYSROUTE || !history.remaining(*s, PlacementMode::Direct)) done2 = 2;
        return true;
    };
    while (done == 0) {
        s = this->root->state;
        if (history.enabled()) {
            if (!history.remaining(*s, PlacementMode::Routed)) {
                if (restore_prefix()) continue;
                dumped = 1; done = 1; break;
            }
            if (!history.remaining(*s, PlacementMode::Direct)) done2 = 2;
        }
		int percentage = (i / s->num_nodes * 100);
		printf("\rmapping[%d/%d]:", i, s->num_nodes);
		i = i + 1;
		//done2 = 2;
		//done2 = 1;
		const AvailableActions& direct_actions = s->legal_actions(PlacementMode::Direct);
		search_result = this->best_action(simulations_number, should_route, done2);
		if (search_result.solution_found) {
			if (this->successFind > 0) {
				done = 2;
				break;
			}
		}
		assert(search_result.choice.child != nullptr || s->commit_fallback);
		int selected_action = search_result.choice.action;
		bool commit_recovered = false;
		if (s->commit_fallback) {
			const PlacementMode mode = (should_route == 1 || done2 == 2)
				? PlacementMode::Routed : PlacementMode::Direct;
			std::vector<ariadne::commit::ScoredAction> scores;
			for (std::size_t child = 0; child < this->root->children.size(); ++child) {
				const Node* candidate = this->root->children[child];
				if (candidate->visits > 0) scores.push_back({this->root->action[child], mode,
					double(candidate->reward) / double(candidate->visits)});
			}
            auto committed = ariadne::commit::try_actions(*s, selected_action, mode,
                scores, s->II == 1, mcts_random_engine(), history.tried());
			commit_counters.record(committed);
            if (!committed.state) {
                if (restore_prefix()) continue;
                dumped = 1;
				done = 1;
				break;
			}
			commit_recovered = committed.rejected != 0 || search_result.choice.child == nullptr ||
				committed.action != selected_action || committed.mode != mode;
            selected_action = committed.action;
            history.remember(*s);
            if (history.enabled()) history.exclude_into(excluded_actions);
            delete this->root->state;
			this->root->state = committed.state.release();
			s = this->root->state;
		}
		else if (should_route == 1 || done2 == 2) {
			//std::cout << "\n start to route\n";
			s->test_step_mul(selected_action, 1);
		}
		else {
			const bool action_is_legal = std::find(
				direct_actions.actions.begin(),
				direct_actions.actions.end(),
				selected_action) != direct_actions.actions.end();
			assert(action_is_legal);
			s->test_stepNew(selected_action, 1, 1);
		}
			

		if (s->routing_penalty < lastPenalty)
			dumped = 1;
		if ((s->current_routepe.size()) > lastRouted)
			lastRouted = (s->current_routepe.size());
		if (commit_recovered) {
			// A different real placement/routing state invalidates the old subtree.
			tNode = this->root;
			this->root = new Node(s->envCopy());
			freeNodes(tNode);
			forgetcount = 0;
		}
		else if (forget == 1) {
			//
			if (forgetcount >= FORGETBUDGET) {
				tNode = this->root;
				this->root = new Node(s->envCopy());
				//delete s;
				Node* iters = nullptr;
				freeNodes(tNode);
				forgetcount = 0;
			}
			else {
				tNode = this->root;
				const auto selected = std::find(
					tNode->children.begin(), tNode->children.end(), search_result.choice.child);
				assert(selected != tNode->children.end());
				const int see = static_cast<int>(selected - tNode->children.begin());
				this->root = tNode->children[see];
				delete tNode->children[see]->state;
				this->root->state = s->envCopy();
				
				this->root->parent = nullptr;
				for (int m = 0; m < tNode->children.size(); m++) {
					if (m != see) {
						/*delete tNode->children[m]->state;
						delete tNode->children[m];*/
						freeNodes(tNode->children[m]);
					}
				}
				//delete tNode->children[see]->state;
				delete tNode;
				forgetcount++;
			}
		}
		else {
			tNode = this->root;
			const auto selected = std::find(
				tNode->children.begin(), tNode->children.end(), search_result.choice.child);
			assert(selected != tNode->children.end());
			const int see = static_cast<int>(selected - tNode->children.begin());
			this->root = tNode->children[see];
			this->root->parent = nullptr;
			delete tNode->children[see]->state;
			this->root->state = s->envCopy();
			//delete tNode->children[see]->state;
			for (int m = 0; m < tNode->children.size(); m++) {
				if (m != see) {
					/*delete tNode->children[m]->state;
					delete tNode->children[m];*/
					freeNodes(tNode->children[m]);
				}
			}
			delete tNode;
			std::cout << "\n No forget\n";
		}
		lastPenalty = this->root->state->routing_penalty * 0;
		if (should_route == 1)
			done = this->root->state->_done_mapping_route();
		else
			done = this->root->state->_done_mapping();
		done2 = this->root->state->_done_mapping();
		if (ALWAYSROUTE) {
			done2 = 2;
		}
		if (done2 == 2 && dumped == 0 && this->root->state->II == 1) {
			done = this->root->state->_done_mapping_route();
			if (this->root->state->routing_penalty == -1) {
				//this->root->state->routing_penalty = 1;
			}
		}
		if (this->successFind > 0)
			done = 2;
        if (dumped == 1)
            done = 1;
        if (history.enabled() && this->successFind == 0 &&
            (dumped != 0 || done == 2) && restore_prefix()) continue;
		//if(s!=nullptr)
			//delete s;
	}
	end = clock();
	double total_time = double(end - start) / CLOCKS_PER_SEC * 1000;//ms
	s = this->root->state;
	std::printf("\n");
    if (s->commit_fallback) commit_counters.print();
    history.print();

	Env* successful_state = nullptr;
	if (done == 1 && dumped == 0 && this->root->state->routing_penalty > 0) {
		successful_state = this->root->state;
	}
	else if (this->successFind == 1) {
		successful_state = this->map;
	}

	if (successful_state != nullptr) {
		return finalize_dynamic_mapping(successful_state, total_time) ? 1 : 0;
	}

	if (done != 1) {
		std::cout << "done by 2" << std::endl;
	}
	for (const auto& mapping : this->root->state->op_mapping_list) {
		if (mapping.size() >= 2) {
			std::cout << "[" << mapping[0] << ", " << mapping[1] << "] ";
		}
	}
	std::cout << std::endl;
	std::cout << "[mapper] mapping attempt failed" << std::endl;
	std::printf("max Inst per PE is %d\n", this->root->state->maxInst);
	std::cout << "How many routing pe added: " << s->current_routepe.size() << std::endl;
	std::printf("Routing penalty: %d\n", s->routing_penalty);
	std::printf("Total nodes num: %d\n", s->num_nodes);
	std::printf("Total running time : %lf MilliSeconds\n", total_time);
	return 0;
}

int Utils::splitLong(int num, int opstart, std::vector<int> opnum, std::vector<int> Srcs, std::vector<int> Dsts) {
	return 0;
}
int Utils::reduceLongOut(std::vector<int>& tasks, std::vector<int>& opnum, std::vector<int>& Srcs, std::vector<int>& Dsts, std::vector<int>& levels, std::vector<int>& inners, std::vector<int>& depths, std::vector<std::vector<int>>& canParallel, int maxFanOut) {
	int maxNum = 0;
	for (int i = 0; i < opnum.size(); i++) {
		if (maxNum < opnum[i]) {
			maxNum = opnum[i];
		}
	}
	int changed = 0;
	int opnumStart = maxNum + 1;
	int	iter = 0;

	int iterLen = opnum.size();
	std::vector<int> index;
	int startBK = opnumStart;
	int splits = 0;
	while (iter < iterLen) {
		//get opnum[iter]'s src num
		int srcNum = 0;
		int allNum = 0;
		allNum = Srcs.size();
		index.clear();
		for (int i = 0; i < allNum; i++) {
			if (Srcs[i] == opnum[iter]) {
				srcNum++;
				index.push_back(i);
			}
		}
		int getExtras = 0;
		int outsider = 0;
		int newlevels = 0;
		int newInners = 0;
		int newdepth = 0;
		if (tasks[iter] == dic_task_ch["loopout"]) {
			for (int v = 0; v < index.size(); v++) {
				if (levels[Dsts[v]] != levels[iter]) {
					newlevels = 0;

					assert(tasks[iter] == dic_task_ch["loopout"]);
					outsider = 1;
				}
			}
		}
		std::vector<int> originalDsts;
		for (int i = 0; i < index.size(); i++) {
			originalDsts.push_back(Dsts[index[i]]);
		}
		for (int i = 0; i < index.size(); i++) {
			int xiabiao = 0;
			for (int j = 0; j < opnum.size(); j++) {
				if (opnum[j] == originalDsts[i]) {
					xiabiao = j;
					break;
				}
			}
			if (std::abs(this->currentOrder[xiabiao] - this->currentOrder[iter]) > maxFanOut) {
				
				
				if (splits > TOPK) {
					break;
				}
				splits++;
				changed = 1;
				int shouldAdd = std::abs(this->currentOrder[xiabiao] - this->currentOrder[iter]) / (maxFanOut);
				if (std::abs(this->currentOrder[xiabiao] - this->currentOrder[iter]) % (maxFanOut) != 0) {
					//shouldAdd++;
				}
				//std::cout << "split at iter " << iter << " with adding nodes " << shouldAdd << " with dist " << std::abs(this->currentOrder[xiabiao] - this->currentOrder[iter]) << std::endl;
				int startEdgeNum = maxFanOut - 1;
				std::vector<int> numbers;
				for (int k = 0; k < shouldAdd; k++) {
					if (this->currentOrder[xiabiao] - this->currentOrder[iter] > 0) {
						numbers.push_back(std::abs(this->currentOrder[xiabiao] - this->currentOrder[iter]) / (shouldAdd + 1) * (k + 1) + this->currentOrder[iter]);
					}
					else {
						numbers.push_back(std::abs(this->currentOrder[xiabiao] - this->currentOrder[iter]) / (shouldAdd + 1) * (k + 1) + this->currentOrder[xiabiao]);

					}
					//std::cout << "split at iter " << iter << " order " << numbers.back() << std::endl;
				}
				int	lastEdge = opnum[iter];
				for (int k = 0; k < shouldAdd; k++) {
					if (iter == iterLen - 1) {
						opnum.push_back(opnumStart);
						assert(this->dic_task_ch.find("route") != this->dic_task_ch.end());
						tasks.push_back(this->dic_task_ch["route"]);
						for (int m = 0; m < this->currentOrder.size(); m++) {
							if (this->currentOrder[m] >= numbers[k]) {
								this->currentOrder[m]++;
							}
						}
						this->currentOrder.push_back(numbers[k]);
						if (outsider == 0) {
							levels.push_back(levels[iter]);
							inners.push_back(inners[iter]);
							depths.push_back(depths[iter]);
							canParallel.push_back(canParallel[iter]);
						}
						else {
							std::vector<int> zeroptr;
							levels.push_back(0);
							inners.push_back(0);
							depths.push_back(0);
							canParallel.push_back(zeroptr);
						}
					}
					else {
						opnum.insert(opnum.begin() + iter + 1 + k, opnumStart);
						assert(this->dic_task_ch.find("route") != this->dic_task_ch.end());
						tasks.insert(tasks.begin() + iter + 1 + k, this->dic_task_ch["route"]);
						for (int m = 0; m < this->currentOrder.size(); m++) {
							if (this->currentOrder[m] >= numbers[k]) {
								this->currentOrder[m]++;
							}
						}
						this->currentOrder.insert(this->currentOrder.begin() + iter + 1 + k, numbers[k]);
						if (outsider == 0) {
							levels.insert(levels.begin() + iter + 1 + k, levels[iter]);
							inners.insert(inners.begin() + iter + 1 + k, inners[iter]);
							depths.insert(depths.begin() + iter + 1 + k, depths[iter]);
							canParallel.insert(canParallel.begin() + iter + 1 + k, canParallel[iter]);
						}
						else {
							std::vector<int> zeroptr;
							levels.insert(levels.begin() + iter + 1 + k, 0);
							inners.insert(inners.begin() + iter + 1 + k, 0);
							depths.insert(depths.begin() + iter + 1 + k, 0);
							canParallel.insert(canParallel.begin() + iter + 1 + k, zeroptr);
						}
					}
					
					
					Srcs[index[i]] = opnumStart;
					
					Srcs.push_back(lastEdge);
					lastEdge = opnumStart;
					Dsts.push_back(opnumStart);
					//startEdgeNum = startEdgeNum + maxFanOut - 1;
					
					
					opnumStart = opnumStart + 1;
				}
			}
		}
		iter++;
		iterLen = opnum.size();
	}
	std::cout << "split edges " << splits << std::endl;
	return changed;
}


void Utils::reduceFanOut(std::vector<int>& tasks, std::vector<int>& opnum, std::vector<int>& Srcs, std::vector<int>& Dsts, std::vector<int> &levels, std::vector<int>& inners, std::vector<int>& depths, std::vector<std::vector<int>>& canParallel, int maxFanOut) {
	// Zero preserves the original fan-out instead of adding splitter nodes.
	if (maxFanOut == 0) return;
	int maxNum = 0;
	for (int i = 0; i < opnum.size(); i++) {
		if (maxNum < opnum[i]) {
			maxNum = opnum[i];
		}
	}
	int opnumStart = maxNum + 1;
	int	iter = 0;
		
	int iterLen = opnum.size();
	std::vector<int> index;
	int startBK = opnumStart;
	while (iter < iterLen) {
		//get opnum[iter]'s src num
		int srcNum = 0;
		int allNum = 0;
		allNum = Srcs.size();
		index.clear();
		for (int i = 0; i < allNum; i++) {
			if (Srcs[i] == opnum[iter]) {
				srcNum++;
				index.push_back(i);
			}
		}
		int outsider = 0;
		int newlevels = 0;
		int newInners = 0;
		int newdepth = 0;
		if (tasks[iter] == dic_task_ch["loopout"]) {
			for (int v = 0; v < index.size(); v++) {
				if (levels[Dsts[v]] != levels[iter]) {
					newlevels = 0;
					
					assert(tasks[iter] == dic_task_ch["loopout"]);
					outsider = 1;
				}
			}
		}
		if (srcNum > maxFanOut) {
			int shouldAdd = splitNodes(srcNum, maxFanOut);
			int startEdgeNum = maxFanOut - 1;
			int	lastEdge = opnum[iter];
			for (int k = 0; k < shouldAdd; k++) {
				if (iter == iterLen - 1) {
					opnum.push_back(opnumStart);
					assert(this->dic_task_ch.find("route") != this->dic_task_ch.end());
					tasks.push_back(this->dic_task_ch["route"]);

					if (outsider == 0) {
						levels.push_back(levels[iter]);
						inners.push_back(inners[iter]);
						depths.push_back(depths[iter]);
						canParallel.push_back(canParallel[iter]);
					}
					else {
						std::vector<int> zeroptr;
						levels.push_back(0);
						inners.push_back(0);
						depths.push_back(0);
						canParallel.push_back(zeroptr);
					}
				}
				else {
					opnum.insert(opnum.begin() + iter + 1 + k, opnumStart);
					assert(this->dic_task_ch.find("route") != this->dic_task_ch.end());
					tasks.insert(tasks.begin() + iter + 1 + k, this->dic_task_ch["route"]);
					if (outsider == 0) {
						levels.insert(levels.begin() + iter + 1 + k,levels[iter]);
						inners.insert(inners.begin() + iter + 1 + k, inners[iter]);
						depths.insert(depths.begin() + iter + 1 + k, depths[iter]);
						canParallel.insert(canParallel.begin() + iter + 1 + k, canParallel[iter]);
					}
					else {
						std::vector<int> zeroptr;
						levels.insert(levels.begin() + iter + 1 + k, 0);
						inners.insert(inners.begin() + iter + 1 + k, 0);
						depths.insert(depths.begin() + iter + 1 + k, 0);
						canParallel.insert(canParallel.begin() + iter + 1 + k, zeroptr);
					}
				}
				if (k < shouldAdd - 1) {
					for (int m = 0; m < maxFanOut - 1; m++) {
						Srcs[index[startEdgeNum + m]] = opnumStart;
					}
					Srcs.push_back(lastEdge);
					lastEdge = opnumStart;
					Dsts.push_back(opnumStart);
					startEdgeNum = startEdgeNum + maxFanOut - 1;
				}
				else {
					for (int m = 0; m < srcNum-startEdgeNum; m++) {
						Srcs[index[startEdgeNum + m]] = opnumStart;
					}
					Srcs.push_back(lastEdge);
					lastEdge = opnumStart;
					Dsts.push_back(opnumStart);
					//startEdgeNum = startEdgeNum + maxFanOut - 1;
				}
				opnumStart = opnumStart + 1;
			}
		}
		iter++;
		iterLen= opnum.size();
	}

}

std::vector<TaskNode*> Utils::parsedot_new(std::string parse_file, int maxFanOut, std::vector<int> &oriop, std::vector<int> &immop, std::vector<int> &finalop, int II, bool longcut) {
	std::vector<TaskNode*> tasks;
	std::ifstream fs(parse_file);
	if (fs.is_open() == 0) {
		std::cout << "Cannot Open File " << parse_file << std::endl;
		return tasks;
	}
	//read the file
	std::string s;
	std::regex pattern0("([a-zA-Z]+)(\\d+)\\[opcode=[a-zA-Z]+\\].*\\[level=(\\d+)\\]");
	std::smatch matches0;
	std::regex pattern1("([a-zA-Z]+)(\\d+)\\s*->\\s*([a-zA-Z]+)(\\d+)\\[operand=(\\d+)\\]");
	std::smatch matches1;
	std::string myType;
	std::string myNum;
	std::vector<std::string> taskstr;
	std::vector<int> taskint;
	std::vector<int> opnum;

	std::vector<int> edgeSrc;
	std::vector<int> edgeDst;

	oriop.clear();
	immop.clear();

	std::vector<int> levels;
	std::vector<int> inners;
	std::vector<int> depths;
	std::vector<std::vector<int>> canParallels;
	std::vector<int> tParallel;

	while (std::getline(fs, s))	//1024是单次读取的最大字符数量
	{
		if (std::regex_search(s, matches0, pattern0)) {//search is a node
			myType.clear();
			int i = 0;
			while (i < s.size()) {
				if (s[i] >= 48 && s[i] <= 57) {
					break;
				}
				myType = myType + s[i];
				i++;
			}
			myNum.clear();
			while (i < s.size()) {
				if (s[i] == '[') {
					break;
				}
				myNum = myNum + s[i];
				i++;
			}

			//get level,inner,depth if exist
			int mk = 0;
			int haveLevel = 0;
			for (mk = 0; mk < s.size() - 5; mk++) {
				if (s.substr(mk, 5) == "level") {
					haveLevel = 1;
					break;
				}
			}
			if (haveLevel) {
				int u = 0;
				for (u = mk; u < s.size(); u++) {
					if (s[u] >= 48 && s[u] <= 57) {
						break;
					}
				}
				std::string level;
				level.clear();
				while (u < s.size()) {
					if (s[u] == ']') {
						break;
					}
					level = level + s[u];
					u++;
				}
				levels.push_back(std::stoi(level));
			}
			else {
				levels.push_back(0);
			}
			mk = 0;
			haveLevel = 0;
			for (mk = 0; mk < s.size() - 5; mk++) {
				if (s.substr(mk, 5) == "inner") {
					haveLevel = 1;
					break;
				}
			}
			if (haveLevel) {
				int u = 0;
				for (u = mk; u < s.size(); u++) {
					if (s[u] >= 48 && s[u] <= 57) {
						break;
					}
				}
				std::string level;
				level.clear();
				while (u < s.size()) {
					if (s[u] == ']') {
						break;
					}
					level = level + s[u];
					u++;
				}
				inners.push_back(std::stoi(level));
			}
			else {
				inners.push_back(0);
			}

			mk = 0;
			haveLevel = 0;
			for (mk = 0; mk < s.size() - 5; mk++) {
				if (s.substr(mk, 5) == "depth") {
					haveLevel = 1;
					break;
				}
			}
			if (haveLevel) {
				int u = 0;
				for (u = mk; u < s.size(); u++) {
					if (s[u] >= 48 && s[u] <= 57) {
						break;
					}
				}
				std::string level;
				level.clear();
				while (u < s.size()) {
					if (s[u] == ']') {
						break;
					}
					level = level + s[u];
					u++;
				}
				depths.push_back(std::stoi(level));
			}
			else {
				depths.push_back(0);
			}

			mk = 0;
			haveLevel = 0;
			for (mk = 0; mk < s.size() - 11; mk++) {
				if (s.substr(mk, 11) == "canParallel") {
					haveLevel = 1;
					break;
				}
			}
			if (haveLevel) {
				int u = 0;
				for (u = mk; u < s.size(); u++) {
					if (s[u] >= 48 && s[u] <= 57) {
						break;
					}
				}
				std::string level;
				level.clear();
				tParallel.clear();
				while (u < s.size() && s[u]!=']') {
					level.clear();
					while (u < s.size()) {
						if (s[u] == ',' || s[u] == ']') {
							break;
						}
						level = level + s[u];
						if(level!="null")
							tParallel.push_back(std::stoi(level));
						u++;
					}
					while (u < s.size() && (s[u] == ','||s[u]==' ')) {
						u++;
					}
				}
				canParallels.push_back(tParallel);
			}
			else {
				tParallel.clear();
				canParallels.push_back(tParallel);
			}
			if (this->dic_task_ch.find(myType) == this->dic_task_ch.end()) {
				std::cout << "Wrong type " << myType << std::endl;
			}
			assert(this->dic_task_ch.find(myType) != this->dic_task_ch.end());
			taskint.push_back(this->dic_task_ch[myType]);
			opnum.push_back(std::stoi(myNum));
		}
		if (std::regex_search(s, matches1, pattern1)) {//search is a edge
			int i = 0;
			myType.clear();
			
			while (i < s.size()) {
				if (s[i] >= 48 && s[i] <= 57) {
					break;
				}
				myType = myType + s[i];
				i++;
			}
			myNum.clear();
			while (i < s.size()) {
				if (s[i] == '-') {
					break;
				}
				myNum = myNum + s[i];
				i++;
			}
			assert(this->dic_task_ch.find(myType) != this->dic_task_ch.end());
			
			edgeSrc.push_back(std::stoi(myNum));

			myType.clear();

			while (i < s.size()) {
				if (s[i] >= 48 && s[i] <= 57) {
					break;
				}
				myType = myType + s[i];
				i++;
			}
			myNum.clear();
			while (i < s.size()) {
				if (s[i] == '-') {
					break;
				}
				myNum = myNum + s[i];
				i++;
			}
			//assert(dic_task_ch.find(myType) != dic_task_ch.end());

			edgeDst.push_back(std::stoi(myNum));
		}
	}
	//all is good
	//if (DEBU) {
		/*std::ofstream of("edges.txt");
		
		of << "Get edges: [";
		for (int m = 0; m < edgeSrc.size(); m++) {
			of << "(" << edgeSrc[m] << ", " << edgeDst[m] << ")\n ";
		}
		of << "];\n";*/
		
	//}
	std::cout << "Get edges: [";
	for (int m = 0; m < edgeSrc.size(); m++) {
		std::cout << "(" << edgeSrc[m] << ", " << edgeDst[m] << ") ";
	}
	std::cout << "];\n";
	std::cout << "Get tasks: [";
	for (int m = 0; m < taskint.size(); m++) {
		std::cout << taskint[m] << " ";
	}
	std::cout<<"];\n";
	std::cout << "Get OpNum: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << opnum[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Levels: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << levels[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get inners: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << inners[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get depths: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << depths[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Parallel: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << "(";
		for(int ny=0;ny<canParallels[m].size();ny++)
			std::cout << canParallels[m][ny] << " ";
		std::cout << ")";
	}
	std::cout << "];\n";
	//now eliminate the const
	std::vector<int> tmpTask;
	std::vector<int> tmpNum;
	std::vector<int> tmpSrc;
	std::vector<int> tmpDst;
	std::vector<int> toRemove;

	std::vector<int> tmplevels;
	std::vector<int> tmpinners;
	std::vector<int> tmpdepths;
	std::vector<std::vector<int>> tmpcanParallels;
	for (int i = 0; i < taskint.size(); i++) {
		if (taskint[i] == 0) {
			//const to remove, const can only be src
			toRemove.push_back(opnum[i]);
			//of << "\ntoremove" << opnum[i] << "\n";
		}
		else {
			tmpTask.push_back(taskint[i]);
			tmplevels.push_back(levels[i]);
			tmpinners.push_back(inners[i]);
			tmpdepths.push_back(depths[i]);
			tmpcanParallels.push_back(canParallels[i]);
			tmpNum.push_back(opnum[i]);
		}
	}
	for (int i = 0; i < edgeSrc.size(); i++) {
		int findk = 0;
		for (int j = 0; j < toRemove.size(); j++) {
			if (toRemove[j] == edgeSrc[i]) {
				findk = 1;
				break;
			}
		}
		if (!findk) {
			tmpSrc.push_back(edgeSrc[i]);
			tmpDst.push_back(edgeDst[i]);
		}
	}
	/*of << "Get after edges: [";
	for (int m = 0; m < tmpDst.size(); m++) {
		of << "(" << tmpSrc[m] << ", " << tmpDst[m] << ")\n ";
	}
	of << "];\n";*/
	std::cout << "Get Non-const tasks: [";
	for (int m = 0; m < tmpTask.size(); m++) {
		std::cout << tmpTask[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Non-const OpNum: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << tmpNum[m] << " ";
	}
	std::cout << "];\n";

	std::cout << "Get Non-const Levels: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << tmplevels[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Non-const inners: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << tmpinners[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Non-const depths: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << tmpdepths[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Non-const Parallel: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << "(";
		for (int ny = 0; ny < tmpcanParallels[m].size(); ny++)
			std::cout << tmpcanParallels[m][ny] << " ";
		std::cout << ")";
	}
	std::cout << "];\n";

	std::cout << "Get Non-const edges: [";
	for (int m = 0; m < tmpSrc.size(); m++) {
		std::cout << "(" << tmpSrc[m] << ", " << tmpDst[m] << ") ";
	}
	std::cout << "];\n";
	//first add the map distance
	this->currentOrder.clear();
	

	//now should reduce fanout
	oriop = tmpNum;
	if(II == 1)
	this->reduceFanOut(tmpTask, tmpNum, tmpSrc, tmpDst, tmplevels, tmpinners, tmpdepths, tmpcanParallels, maxFanOut);
	
	//eliminate the redundant edges
	/*for (int k = 0; k < tmpSrc.size(); k++) {
		for (int k0 = k + 1; k0 < tmpSrc.size(); k0++) {
			if (tmpSrc[k0] == tmpSrc[k] && tmpDst[k0] == tmpDst[k]) {
				tmpSrc.erase(tmpSrc.begin() + k0);
				tmpDst.erase(tmpDst.begin() + k0);
				k0--;
			}
		}
	}*/

	//finally get the tasks
	int min = tmpNum[0];
	/*of << "Get final edges: [";
	for (int m = 0; m < tmpDst.size(); m++) {
		of << "(" << tmpSrc[m] << ", " << tmpDst[m] << ")\n ";
	}
	of << "];\n";*/
	for (int k = 0; k < tmpNum.size(); k++) {
		this->currentOrder.push_back(k);
	}
	int longdist = tmpNum.size() * 0.5;//MAXNODEDIST;
	TOPK = tmpNum.size() * 0.1;
	//make long cut here, note that longcut influence no max fanout
	if (longcut && SPLITLONGDIST && UPPEROUT != maxFanOut) {
		int maxNum = 0;
		int maxE = 0;
		int maxEs = 0;
		int nums = 0;
		int maxNodeConnections = longdist;
		for (int m = 0; m < tmpSrc.size(); m++) {
			int sn = 0;
			int dn = 0;
			for (int n = 0; n < tmpNum.size(); n++) {
				if (tmpNum[n] == tmpDst[m]) {
					sn = n;
					break;
				}
			}
			for (int n = 0; n < tmpNum.size(); n++) {
				if (tmpNum[n] == tmpSrc[m]) {
					dn = n;
					break;
				}
			}
			if (std::abs(this->currentOrder[dn] - this->currentOrder[sn]) > maxNum) {
				maxE = tmpDst[m];
				maxEs = tmpSrc[m];
				maxNum = std::abs(this->currentOrder[dn] - this->currentOrder[sn]);
			}
			if (std::abs(this->currentOrder[dn] - this->currentOrder[sn]) > maxNodeConnections) {
				nums++;
			}
		}
		std::cout << "Edges before opt exceed " << maxNodeConnections << " has " << nums << std::endl;
		std::cout << "Longest edge is at node " << maxE << " to node " << maxEs << ", whose dist is " << maxNum << std::endl;
		std::cout << "Nodes before opt has " << tmpNum.size() << std::endl;

		int chan = 1;
		int longnums = 0;
		while (chan && longnums < LONGDISTITER) {
			if (II == 1)
			chan = this->reduceLongOut(tmpTask, tmpNum, tmpSrc, tmpDst, tmplevels, tmpinners, tmpdepths, tmpcanParallels, maxNodeConnections);
			longnums++;
		}

		std::cout << "Nodes after opt has " << tmpNum.size() << std::endl;

		for (int k = 0; k < tmpNum.size(); k++) {
			int number = 0;
			int flags = 0;
			for (int m = 0; m < tmpNum.size(); m++) {
				if (this->currentOrder[m] == k) {
					number = m;
					flags = 1;
					break;
				}
			}
			assert(flags == 1);
		}
		/*maxNum = 0;
		nums = 0;
		maxE = 0;
		maxEs = 0;
		for (int m = 0; m < tmpSrc.size(); m++) {
			int sn = 0;
			int dn = 0;
			for (int n = 0; n < tmpNum.size(); n++) {
				if (tmpNum[n] == tmpDst[m]) {
					sn = n;
					break;
				}
			}
			for (int n = 0; n < tmpNum.size(); n++) {
				if (tmpNum[n] == tmpSrc[m]) {
					dn = n;
					break;
				}
			}
			if (std::abs(this->currentOrder[dn] - this->currentOrder[sn]) > maxNum) {
				maxE = tmpDst[m];
				maxEs = tmpSrc[m];
				maxNum = std::abs(this->currentOrder[dn] - this->currentOrder[sn]);
			}
			if (std::abs(this->currentOrder[dn] - this->currentOrder[sn]) > maxNodeConnections) {
				nums++;
			}
		}
		std::cout << "Edges after opt exceed " << maxNodeConnections << " has " << nums << std::endl;
		std::cout << "Longest edge is at node " << maxE << " to node " << maxEs << ", whose dist is " << maxNum << std::endl;*/
		//std::cout << "Nodes before opt has " << tmpNum.size() << std::endl;
	}
	//
	
	if (!(longcut && SPLITLONGDIST && UPPEROUT != maxFanOut)) {
		// Keep the preprocessing boundary visible to map/routing audits.
		std::cout << "Nodes before opt has " << tmpNum.size() << std::endl;
		std::cout << "Nodes after opt has " << tmpNum.size() << std::endl;
	}
	assert(this->currentOrder.size() == tmpNum.size());
	//this->currentOrder.clear();
	for (int k = 0; k < tmpNum.size(); k++) {
		if (tmpNum[k] < min) {
			min = tmpNum[k];
			
		}
		//currentOrder.push_back(k);
		/*if (k == 200) {
			of << "200 at " << tmpNum[k] << std::endl;
		}
		if (tmpNum[k] == 263) {
			of << "TmpNUM 263 at " << k << std::endl;
		}
		if (tmpNum[k] == 279) {
			of << "TmpNUM 279 at " << k << std::endl;
		}*/
	}
	finalop.clear();
	for (int k = 0; k < tmpNum.size(); k++) {
		finalop.push_back(k);
	}
	std::vector<int> finalSrcs;
	std::vector<int> finalDsts;
	immop = tmpNum;
	for (int k = 0; k < tmpSrc.size(); k++) {
		int findk = 0;
		int mmk = 0;
		for (int m = 0; m < tmpNum.size(); m++) {
			if (tmpNum[m] == tmpSrc[k]) {
				findk = 1;
				mmk = m;
				break;
			}
		}
		if (findk == 0) {
			std::cout << "not find " << tmpSrc[k] << std::endl;
		}
		assert(findk == 1);
		finalSrcs.push_back(finalop[mmk]);
		findk = 0;
		for (int m = 0; m < tmpNum.size(); m++) {
			if (tmpNum[m] == tmpDst[k]) {
				findk = 1;
				mmk = m;
				break;
			}
		}
		assert(findk == 1);
		finalDsts.push_back(finalop[mmk]);

	}

	int maxNum = 0;
	int maxE = 0;
	int maxEs = 0;
	int nums = 0;
	int maxNodeConnections = longdist;
	for (int m = 0; m < finalSrcs.size(); m++) {
		int sn = 0;
		int dn = 0;
		for (int n = 0; n < finalop.size(); n++) {
			if (finalop[n] == finalDsts[m]) {
				sn = n;
				break;
			}
		}
		for (int n = 0; n < finalop.size(); n++) {
			if (finalop[n] == finalSrcs[m]) {
				dn = n;
				break;
			}
		}
		if (std::abs(this->currentOrder[dn] - this->currentOrder[sn]) > maxNum) {
			maxE = finalDsts[m];
			maxEs = finalSrcs[m];
			maxNum = std::abs(this->currentOrder[dn] - this->currentOrder[sn]);
		}
		if (std::abs(this->currentOrder[dn] - this->currentOrder[sn]) > maxNodeConnections) {
			nums++;
		}
	}
	std::cout << "Edges after opt exceed " << maxNodeConnections << " has " << nums << std::endl;
	std::cout << "Longest edge is at node " << maxE << " to node " << maxEs << ", whose dist is " << maxNum << std::endl;
	/*of << "Get ordered edges: [";
	for (int m = 0; m < finalSrcs.size(); m++) {
		of << "(" << finalSrcs[m] << ", " << finalDsts[m] << ")\n ";
	}
	of << "];\n";*/
	

	std::vector<int> haveSeen0;
	std::vector<int> haveSeen1;
	int Isee = 0;
	for (int i = 0; i < finalSrcs.size(); i++) {
		Isee = 0;
		for (int j = 0; j < haveSeen0.size(); j++) {
			if (haveSeen0[j] == finalSrcs[i] && haveSeen1[j] == finalDsts[i]) {
				Isee = 1;
			}
		}
		if (Isee == 0) {
			haveSeen0.push_back(finalSrcs[i]);
			haveSeen1.push_back(finalDsts[i]);
		}
	}
	//append tasks

	for (int k = 0; k < finalop.size(); k++) {
		int number = 0;
		for (int m = 0; m < finalop.size(); m++) {
			if (this->currentOrder[m] == k) {
				number = m;
				break;
			}
		}
		TaskNode* t = new TaskNode();
		//t->op_num = finalop[k];
		//t->name = t->op_num;
		//t->node_type = tmpTask[k];
		////make child
		//t->total_unique_edges = haveSeen0.size();
		//t->level = tmplevels[k];
		//t->inner = tmpinners[k];
		//t->depth = tmpdepths[k];
		//t->canParallel = tmpcanParallels[k];

		t->op_num = finalop[number];
		t->name = t->op_num;
		t->node_type = tmpTask[number];
		//make child
		t->total_unique_edges = haveSeen0.size();
		t->level = tmplevels[number];
		t->inner = tmpinners[number];
		t->depth = tmpdepths[number];
		t->canParallel = tmpcanParallels[number];
		t->clusterWeight = 1;
		
		tasks.push_back(t);
	}

	//for (int k = 0; k < finalop.size(); k++) {
	//	//std::cout << "num " << k << " task is " << tasks[k]->op_num << std::endl;
	//}
	for (int k = 0; k < finalop.size(); k++) {
		
		//make child
		for (int m = 0; m < finalSrcs.size(); m++) {
			if (finalSrcs[m] == tasks[k]->op_num) {
				int fk = 0;
				int num = 0;
				for (int n = 0; n < finalop.size(); n++) {
					if (finalop[n] == finalDsts[m]) {
						fk = 1;
						num = currentOrder[n];
						break;
					}
				}
				assert(fk == 1);
				std::vector<TaskNode*> childP;

				childP.push_back(tasks[k]);
				tasks[k]->child_insts.push_back(childP);
				tasks[k]->child_nodes.push_back(tasks[num]);
			}
		}
		//tasks.push_back(t);

		//make parent
		for (int m = 0; m < finalDsts.size(); m++) {
			if (finalDsts[m] == tasks[k]->op_num) {
				int fk = 0;
				int num = 0;
				for (int n = 0; n < finalop.size(); n++) {
					if (finalop[n] == finalSrcs[m]) {
						fk = 1;
						num = currentOrder[n];
						break;
					}
				}
				assert(fk == 1);
				tasks[k]->parent_nodes.push_back(tasks[num]);
			}
		}
	}
	
	fs.close();
	return tasks;
}

std::vector<std::vector<int>> Utils::parse_dotprofile(std::string parse_file, int maxFanOut) {
	std::vector<std::vector<int>> myprofilings;

	return myprofilings;
}
