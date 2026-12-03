#include "montecarlo.h"
#include "cluster_mapping_validator.h"
#include <random>
#define ALPHA 0.5
#define BETA 1.0


std::vector<int> Env::_find_available_pe() {
	std::vector<int> pe_list;
	TaskNode* n = nullptr;
	for (int i = 0; i < this->cgra_len; i++) {
		pe_list.push_back(0);
	}
	if (this->current_node < this->num_nodes) {
		n = opnodes_list[this->current_node];
		// Unplaced children may share a PE and a connection. Already placed
		// children need connectivity, not additional neighbor capacity.
		// Keep those checks below; neighbor count is not a legality bound.
		int myparent = -1;
		for (int j = 0; j < n->parent_nodes.size(); j++) {
			signed int parent_pe = int(this->op_mapping_list[n->parent_nodes[j]->name][1]);
			if (parent_pe == -1) {
				continue;
			}
			else {
				myparent = parent_pe;
				break;
			}
		}
		if (myparent == -1) {
			for (int j = 0; j < n->child_nodes.size(); j++) {
				signed int parent_pe = int(this->op_mapping_list[n->child_nodes[j]->name][1]);
				if (parent_pe == -1) {
					continue;
				}
				else {
					myparent = parent_pe;
					break;
				}
			}
		}
		if (myparent == -1) {
			for (int i = 0; i < this->pe_mapping_list.size(); i++) {
				if (this->pe_mapping_list[i][this->current_II] < this->upper - this->opnodes_list[this->current_node]->clusterWeight) {
					int canConnect = 1;
					/*for (int j = 0; j < n->parent_nodes.size(); j++) {
						signed int parent_pe = int(this->op_mapping_list[n->parent_nodes[j]->name][1]);
						if (parent_pe == -1) {
							continue;
						}
						else {
							if (this->cgra_type[parent_pe][i] >= MAXPENALTY) {
								canConnect = 0;
								break;
							}
						}
					}
					for (int j = 0; j < n->child_nodes.size(); j++) {
						signed int parent_pe = int(this->op_mapping_list[n->child_nodes[j]->name][1]);
						if (parent_pe == -1) {
							continue;
						}
						else {
							if (this->cgra_type[parent_pe][i] >= MAXPENALTY) {
								canConnect = 0;
								break;
							}
						}
					}*/
					if (n->node_type == 24 || n->node_type == 25) {//load and store should check the pr
						if (this->lspe[i] == 0)
							canConnect = 0;
					}
					//if(this->pe_mapping_list[i][this->current_II]>)
					if (canConnect == 1) {
						pe_list[i] = 1;
					}
				}
			}
		}
		else {
			const std::vector<int>& tofind = this->connectionPEs[myparent];
			for (int s = 0; s < tofind.size(); s++) {
				int ik = tofind[s];
				if (this->pe_mapping_list[ik][this->current_II] < this->upper - this->opnodes_list[this->current_node]->clusterWeight) {
					int canConnect = 1;
					for (int j = 0; j < n->parent_nodes.size(); j++) {
						signed int parent_pe = int(this->op_mapping_list[n->parent_nodes[j]->name][1]);
						if (parent_pe == -1) {
							continue;
						}
						else {
							if (this->cgra_type[parent_pe][ik] >= MAXPENALTY) {
								canConnect = 0;
								break;
							}
						}
					}
					for (int j = 0; j < n->child_nodes.size(); j++) {
						signed int parent_pe = int(this->op_mapping_list[n->child_nodes[j]->name][1]);
						if (parent_pe == -1) {
							continue;
						}
						else {
							if (this->cgra_type[parent_pe][ik] >= MAXPENALTY) {
								canConnect = 0;
								break;
							}
						}
					}
					if (n->node_type == 24 || n->node_type == 25) {//load and store should check the pr
						if (this->lspe[ik] == 0)
							canConnect = 0;
					}
					if (canConnect == 1) {
						pe_list[ik] = 1;
					}
				}
			}
		}
	}
	return pe_list;
}

bool Env::preserves_child_domains(int action) const {
	if (this->II != 1 || this->useCluster != 0 || this->cgra_len < 1 ||
		this->current_node >= this->num_nodes) {
		return true;
	}
	assert(problem_data_->outgoing_pe_masks.size() == static_cast<std::size_t>(this->cgra_len));
	TaskNode* current = this->opnodes_list[this->current_node];
	std::vector<TaskNode*> children;
	for (TaskNode* child : current->child_nodes) {
		if (child == current || this->op_mapping_list[child->op_num][1] >= 0 ||
			std::find(children.begin(), children.end(), child) != children.end()) {
			continue;
		}
		children.push_back(child);
	}
	if (children.empty()) return true;

	std::vector<int> free_slots(this->cgra_len, 0);
	PeMask free_mask(this->cgra_len);
	for (int pe = 0; pe < this->cgra_len; ++pe) {
		free_slots[pe] = this->upper - (this->pe_mapping_list[pe][0] + 1)
			- (pe == action ? current->clusterWeight : 0);
		if (free_slots[pe] > 0) free_mask.set(pe);
	}
	if (free_slots[action] < 0) return false;
	const auto placed_pe = [&](TaskNode* node) {
		return node == current ? action : this->op_mapping_list[node->op_num][1];
	};
	std::vector<PeMask> domains;
	std::vector<int> weights;
	for (TaskNode* child : children) {
		PeMask domain = free_mask;
		if (child->clusterWeight != 1) {
			for (int pe = 0; pe < this->cgra_len; ++pe) {
				if (free_slots[pe] < child->clusterWeight) domain.reset(pe);
			}
		}
		if (child->node_type == 24 || child->node_type == 25) {
			domain.intersect_with(problem_data_->memory_pe_mask);
		}
		for (TaskNode* parent : child->parent_nodes) {
			const int pe = placed_pe(parent);
			if (pe >= 0) domain.intersect_with(problem_data_->outgoing_pe_masks[pe]);
		}
		for (TaskNode* successor : child->child_nodes) {
			const int pe = placed_pe(successor);
			if (pe >= 0) domain.intersect_with(problem_data_->incoming_pe_masks[pe]);
		}
		if (!domain.any()) return false;
		domains.push_back(domain);
		weights.push_back(child->clusterWeight);
	}
	const auto capacity = [&](const PeMask& domain) {
		int slots = 0;
		for (int pe = 0; pe < this->cgra_len; ++pe) {
			if (domain.contains(pe)) slots += free_slots[pe];
		}
		return slots;
	};
	// Hall's capacity condition allows several children on one PE. For unit
	// weights it checks their domain/capacity assignment, not the whole graph.
	// Bound subset enumeration when callers use an unusually large fan-out.
	if (children.size() > 8) {
		PeMask combined(this->cgra_len);
		int demand = 0;
		for (std::size_t i = 0; i < children.size(); ++i) {
			combined.union_with(domains[i]);
			demand += weights[i];
		}
		return capacity(combined) >= demand;
	}
	std::array<PeMask, 256> unions;
	std::array<int, 256> demands{};
	for (std::size_t subset = 1; subset < (std::size_t(1) << children.size()); ++subset) {
		const std::size_t previous = subset & (subset - 1);
		const std::size_t bit = subset ^ previous;
		std::size_t child = 0;
		while ((std::size_t(1) << child) != bit) ++child;
		unions[subset] = unions[previous];
		unions[subset].union_with(domains[child]);
		demands[subset] = demands[previous] + weights[child];
		if (capacity(unions[subset]) < demands[subset]) return false;
	}
	return true;
}

std::vector<int> Env::_find_available_pelist(int route_weight) {
	std::vector<int> pe_list;
	for (int i = 0; i < this->cgra_len; i++) {
		pe_list.push_back(0);
	}
	if (route_weight > 0 && this->current_node < this->num_nodes) {
		for (int i = 0; i < this->pe_mapping_list.size(); i++) {
			if (this->pe_mapping_list[i][this->current_II] < this->upper - route_weight) {
				int canConnect = 1;
				
				if (canConnect == 1) {
					pe_list[i] = 1;
				}
			}
		}
	}
	return pe_list;
}

std::vector<int> Env::_find_available_pe_route() {
	std::vector<int> pe_list;
	TaskNode* n = nullptr;
	int childNum = 0;
	for (int i = 0; i < this->cgra_len; i++) {
		pe_list.push_back(0);
	}
	if (this->current_node < this->num_nodes) {
		n = opnodes_list[this->current_node];
		childNum = n->child_nodes.size();
		for (int i = 0; i < this->pe_mapping_list.size(); i++) {
			if (this->pe_mapping_list[i][this->current_II] < this->upper - this->opnodes_list[this->current_node]->clusterWeight) {
				int canConnect = 1;
				if (n->node_type == 24 || n->node_type == 25) {//load and store should check the pr
					if (this->lspe[i] == 0)
						canConnect = 0;
				}
				if (canConnect == 1) {
					pe_list[i] = 1;
				}
			}
		}
	}
	return pe_list;
}

namespace {
	std::mt19937& rollout_random_engine() {
		thread_local std::mt19937 engine(std::random_device{}());
		return engine;
	}

	int rollout_policy(const std::vector<int>& possible_moves) {
		assert(!possible_moves.empty());
		if (possible_moves.size() == 1) {
			return possible_moves.front();
		}

		std::uniform_int_distribution<std::size_t> distribution(0, possible_moves.size() - 1);
		return possible_moves[distribution(rollout_random_engine())];
	}
}

const AvailableActions& Env::legal_actions(PlacementMode mode) {
	const std::size_t cache_index = mode == PlacementMode::Routed ? 1u : 0u;
	if (this->legal_actions_cache_valid_[cache_index]) {
		return this->legal_actions_cache_[cache_index];
	}

	AvailableActions& result = this->legal_actions_cache_[cache_index];
	result.actions.clear();
	result.preferred_actions.clear();
	if (this->current_node >= this->num_nodes) {
		result.status = MappingStatus::Complete;
		this->legal_actions_cache_valid_[cache_index] = true;
		return result;
	}

	const std::vector<int> pe_list = mode == PlacementMode::Routed
		? this->_find_available_pe_route()
		: this->_find_available_pe();
	result.actions.reserve(pe_list.size());
	for (std::size_t pe = 0; pe < pe_list.size(); ++pe) {
		if (pe_list[pe] == 1) {
			result.actions.push_back(static_cast<int>(pe));
			if (this->child_lookahead && mode == PlacementMode::Direct &&
				this->preserves_child_domains(static_cast<int>(pe))) {
				result.preferred_actions.push_back(static_cast<int>(pe));
			}
		}
	}
	result.status = result.actions.empty()
		? MappingStatus::Blocked
		: MappingStatus::Running;
	this->legal_actions_cache_valid_[cache_index] = true;
	return result;
}

StepChoice Env::next_state(PlacementMode mode) {
	const AvailableActions& available = this->legal_actions(mode);
	assert(available.status == MappingStatus::Running);
	if (available.status != MappingStatus::Running) {
		return { -1, this };
	}
	const int action = rollout_policy(available.selection_actions());
	if (mode == PlacementMode::Routed) {
		this->test_step_mul(action, 0);
	}
	else {
		this->test_stepNew(action, 0, 0);
	}
	return { action, this };
}

StepChoice Env::next_state() {
	return this->next_state(
		this->should_route == 1 ? PlacementMode::Routed : PlacementMode::Direct);
}

StepChoice Env::next_state_mul() {
	return this->next_state(PlacementMode::Routed);
}

int Env::_done_mapping() {
	return static_cast<int>(this->legal_actions(PlacementMode::Direct).status);
}

int Env::_done_mapping_route() {
	return static_cast<int>(this->legal_actions(PlacementMode::Routed).status);
}

void Env::test_stepNew(int action, int i, int j) {
	//this->pe_mapping_list[action][0] = 0;
	this->pe_mapping_list[action][this->current_II] = this->pe_mapping_list[action][this->current_II] + this->opnodes_list[this->current_node]->clusterWeight;
	if (this->pe_mapping_list[action][this->current_II] >= this->maxInst)
		this->maxInst = this->pe_mapping_list[action][this->current_II];
	this->op_mapping_list[this->opnodes_list[this->current_node]->op_num][0] = this->current_II;
	this->op_mapping_list[this->opnodes_list[this->current_node]->op_num][1] = action;
	int tt_reward = this->_get_reward_nodij(this->opnodes_list[this->current_node], action);
	if (tt_reward >= 0 && this->routing_penalty >= 0)
		this->routing_penalty = 1;
	else {
		this->routing_penalty = -1;
		if (i == 1)
			std::printf("\nnew tt_reward at nodj %d\n", tt_reward);
	}
	this->_get_node_to_be_mapped();
	this->invalidate_legal_actions();
	int done = this->_done_mapping();
	if (this->II > 1 && this->current_node < this->num_nodes) {
		this->current_II = this->opnodes_list[this->current_node]->level % this->II;
	}
	else {
		this->current_II = 0;
	}
	if (this->II > 1) {
		// Preserve the legacy modulo order above, but never expose a cache that
		// was computed for the previous II slot.
		this->invalidate_legal_actions();
	}
	if (this->maxInst > this->upper - 1 || this->routing_penalty == -1)
		done = 2;
	if (done == 1)
		if (this->routing_penalty >= 0)
			this->routing_penalty = 1;
	// Lack of a direct candidate is not failure if the rollout can still route.
	if (done == 2 && j == 0 && (!this->rollout_routing ||
		this->maxInst > this->upper - 1 || this->routing_penalty < 0 ||
		this->_done_mapping_route() == 2)) {
		
		this->routing_penalty = -1;
			
		done = 2;
	}
}

int Env::_get_reward_nodij(TaskNode* t, int act) {
	int cost = 0;
	int	cannotConnect = 0;
	std::vector<int> newPair;
	if (t->child_nodes.size() != 0) {
		int parent_pe = act;
		for (int i = 0; i < t->child_nodes.size(); i++) {
			int chile_pe = int(this->op_mapping_list[t->child_nodes[i]->name][1]);
			if (chile_pe == -1) {
				cost = cost + 0;
			}
			else if (this->cgra_type[parent_pe][chile_pe] >= MAXPENALTY) {
				int flag = 0;
				for (int k = 0; k < this->resolvedPair.size(); k++) {
					if (chile_pe == this->resolvedPair[k][0] && parent_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
					else if (parent_pe == this->resolvedPair[k][0] && chile_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
				}
				if (flag == 0) {
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->resolvedPair.push_back(newPair);
					cannotConnect = 1;
				}
				cannotConnect = 1;
			}
			else if (this->cgra_type[parent_pe][chile_pe] < MAXPENALTY) {
				int flag = 0;
				int	alr = 0;
				for (int k = 0; k < this->routingNodePair.size(); k++) {
					if (t->op_num == this->routingNodePair[k][0] && t->child_nodes[i]->name ==this->routingNodePair[k][1]){
						alr = 1;
						break;
					}
				}
				//assert(alr == 0);
				if (alr == 0) {
					newPair.clear();
					newPair.push_back(t->op_num);
					newPair.push_back(t->child_nodes[i]->name);
					this->routingNodePair.push_back(newPair);
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->routingPath.push_back(newPair);
				}
				for (int k = 0; k < this->resolvedPair.size(); k++) {
					if (chile_pe == this->resolvedPair[k][0] && parent_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
					else if (parent_pe == this->resolvedPair[k][0] && chile_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
				}
				if (flag == 0) {
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->resolvedPair.push_back(newPair);
					//cannotConnect = 1;
				}
			}
		}
	}
	if (t->parent_nodes.size() != 0) {
		int chile_pe = act;
		for (int i = 0; i < t->parent_nodes.size(); i++) {
			int parent_pe = int(this->op_mapping_list[t->parent_nodes[i]->name][1]);
			if (parent_pe == -1) {
				cost = cost + 0;
			}
			else if (this->cgra_type[chile_pe][parent_pe] >= MAXPENALTY) {
				int flag = 0;
				for (int k = 0; k < this->resolvedPair.size(); k++) {
					if (chile_pe == this->resolvedPair[k][0] && parent_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
					else if (parent_pe == this->resolvedPair[k][0] && chile_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
				}
				if (flag == 0) {
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->resolvedPair.push_back(newPair);
					cannotConnect = 1;
				}
				cannotConnect = 1;
			}
			else if (this->cgra_type[parent_pe][chile_pe] < MAXPENALTY) {
				int flag = 0;
				int	alr = 0;
				for (int k = 0; k < this->routingNodePair.size(); k++) {
					if (t->op_num == this->routingNodePair[k][1] && t->parent_nodes[i]->name == this->routingNodePair[k][0]) {
						alr = 1;
						break;
					}
				}
				//assert(alr == 0);
				if (alr == 0) {
					newPair.clear();
					
					newPair.push_back(t->parent_nodes[i]->name);
					newPair.push_back(t->op_num);
					this->routingNodePair.push_back(newPair);
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->routingPath.push_back(newPair);
				}
				for (int k = 0; k < this->resolvedPair.size(); k++) {
					if (chile_pe == this->resolvedPair[k][0] && parent_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
					else if (parent_pe == this->resolvedPair[k][0] && chile_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
				}
				if (flag == 0) {
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->resolvedPair.push_back(newPair);
					//cannotConnect = 1;
				}
			}
		}
	}
	if (cannotConnect == 1) {
		cost = MAXPENALTY;
	}
	else {
		cost = -MAXPENALTY;
	}
	return -cost;
}

#include "router_routing.h"

namespace {
// A selected path may begin at an existing alias rather than parent_pe.
// Only its interior can require new forwarding. Keep every ledger and the
// capacity charge together, and reuse same-source aliases in ordinary II=1.
void append_routing_forwarders(Env& env, const TaskNode& task, int source_op,
    int parent_pe, int child_pe, const std::vector<int>& path, int route_weight) {
    for (std::size_t hop = 1; hop + 1 < path.size(); ++hop) {
        const int pe = path[hop];
        if (pe == parent_pe || pe == child_pe) continue;
        const auto existing = env.alias.find(source_op);
        if (env.useCluster == 0 && env.II == 1 && existing != env.alias.end() &&
            std::find(existing->second.begin(), existing->second.end(), pe) != existing->second.end()) {
            continue;
        }

        env.current_routepe.push_back(pe);
        env.alias[source_op].push_back(pe);
        env.current_routepair.push_back({parent_pe, child_pe});
        env.pe_mapping_list[pe][env.current_II] += route_weight;

        auto node = std::make_shared<TaskNode>();
        node->op_num = env.num_nodes + static_cast<int>(env.addedRoute.size());
        node->name = node->op_num;
        node->node_type = env.myutil.dic_task_ch["route"];
        node->total_unique_edges = 0;
        node->clusterWeight = route_weight;
        bool outsider = false;
        if (task.node_type == env.myutil.dic_task_ch["loopout"]) {
            for (const TaskNode* child : task.child_nodes) {
                if (child->level != task.level) { outsider = true; break; }
            }
        }
        node->level = outsider ? 0 : task.level;
        node->inner = outsider ? 0 : task.inner;
        node->depth = outsider ? 0 : task.depth;
        node->canParallel = task.canParallel;
        env.addedRoute.push_back(std::move(node));
        env.route_mapping_list.push_back({0, pe});
        env.maxInst = (std::max)(env.maxInst, env.pe_mapping_list[pe][env.current_II]);
    }
}
}

int Env::_get_reward_mul(TaskNode* t, int act,int mmm) {
	int cost = 0;
	int cost0 = 0;
	int cost1 = 0;
	std::vector<int> newPair;
	if (t->child_nodes.size() != 0) {
		int parent_pe = act;
		for (int i = 0; i < t->child_nodes.size(); i++) {
			int chile_pe = int(this->op_mapping_list[t->child_nodes[i]->name][1]);
			if (chile_pe == -1) {
				cost = cost + 0;
			}
			else if (this->cgra_type[parent_pe][chile_pe] >= MAXPENALTY) {
				if (use_router) {
					if (!ariadne::router::connect(*this, t->op_num, t->child_nodes[i]->name,
						parent_pe, chile_pe)) cost0 = 1;
					continue;
				}
				int flag = 0;
				for (int k = 0; k < this->resolvedPair.size(); k++) {
					if (parent_pe == this->resolvedPair[k][0] && chile_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
				}
				if (flag == 1 && this->upper==1 && 0) {
					int alr = 0;
					int findk = 0;
					for (int k = 0; k < this->routingNodePair.size(); k++) {
						if (t->op_num == this->routingNodePair[k][0] && t->child_nodes[i]->name == this->routingNodePair[k][1]) {
							alr = 1;
							break;
						}
					}
					//assert(alr == 0);
					if (alr == 0) {
						for (int k = 0; k < this->routingNodePair.size(); k++) {
							if (parent_pe == int(this->op_mapping_list[this->routingNodePair[k][0]][1])&& chile_pe == int(this->op_mapping_list[this->routingNodePair[k][1]][1])) {
								findk = k;
								break;
							}
						}
						newPair.clear();
						newPair.push_back(t->op_num);
						newPair.push_back(t->child_nodes[i]->name);
						
						this->routingNodePair.push_back(newPair);
						newPair.clear();
						newPair.push_back(this->routingPath[findk][this->routingPath[findk].size() - 2]);
						newPair.push_back(this->routingPath[findk][this->routingPath[findk].size() - 1]);
						this->routingPath.push_back(newPair);
					}
					else {
						cost0 = 1;
					}
				}
				else {
					if (flag == 0) {
						newPair.clear();
						newPair.push_back(parent_pe);
						newPair.push_back(chile_pe);
						this->resolvedPair.push_back(newPair);
					}
					int route_weight = 1;
					if (this->useCluster == 1) {
						if (i >= static_cast<int>(t->child_insts.size()) || t->child_insts[i].empty()) {
							cost0 = 1;
							continue;
						}
						route_weight = static_cast<int>(t->child_insts[i].size());
					}
					RouteResult route = try_dijkstra(parent_pe, chile_pe, route_weight);
					std::vector<int> path = route.path;
					double distance = route.distance;
					int it = 0;
					if (this->useCluster == 0) {
						if (this->alias.find(t->op_num) != this->alias.end()) {
							while (it < this->alias[t->op_num].size()) {
								if (this->alias[t->op_num][it] == chile_pe) {
									distance = 1;
									path.clear();
									path.push_back(chile_pe);
									path.push_back(chile_pe);
								}
								else {
									route = try_dijkstra(this->alias[t->op_num][it], chile_pe, route_weight);
									if (route.distance < distance) {
										path = route.path;
										distance = route.distance;
									}
								}
								it++;
							}
						}
					}
					if (distance < MAXPENALTY && distance > 0) {
						it = 0;
						if (mmm) {
							std::cout << "get distance " << distance << " and its path is " << path.size() << std::endl;
						}
						append_routing_forwarders(*this, *t, t->op_num,
							parent_pe, chile_pe, path, route_weight);
						int alr = 0;
						for (int k = 0; k < this->routingNodePair.size(); k++) {
							if (t->op_num == this->routingNodePair[k][0] && t->child_nodes[i]->name == this->routingNodePair[k][1]) {
								alr = 1;
								break;
							}
						}
						if (alr == 0) {
							newPair.clear();
							newPair.push_back(t->op_num);
							newPair.push_back(t->child_nodes[i]->name);

							this->routingNodePair.push_back(newPair);
							this->routingPath.push_back(path);
						}
					}
					else {
						if (mmm) {
							std::cout << "to child penalty " << distance << std::endl;
							std::cout << t->child_nodes.size() << std::endl;
							std::cout << t->parent_nodes.size() << std::endl;
							for (int me = 0; me < t->child_nodes.size(); me++) {
								std::cout << "wanna get edge from PE " << this->op_mapping_list[t->child_nodes[me]->op_num][1] << std::endl;
							}
							std::cout << "edge end at " << act << std::endl;
						}
						cost0 = 1;
					}
				}
			}
			else if (this->cgra_type[parent_pe][chile_pe] < MAXPENALTY) {
				int flag = 0;
				int	alr = 0;
				for (int k = 0; k < this->routingNodePair.size(); k++) {
					if (t->op_num == this->routingNodePair[k][0] && t->child_nodes[i]->name == this->routingNodePair[k][1]) {
						alr = 1;
						break;
					}
				}
				if (alr == 0) {
					newPair.clear();
					newPair.push_back(t->op_num);
					newPair.push_back(t->child_nodes[i]->name);
					this->routingNodePair.push_back(newPair);
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->routingPath.push_back(newPair);
				}
				for (int k = 0; k < this->resolvedPair.size(); k++) {
					if (chile_pe == this->resolvedPair[k][0] && parent_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
					else if (parent_pe == this->resolvedPair[k][0] && chile_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
				}
				if (flag == 0) {
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->resolvedPair.push_back(newPair);
					//cannotConnect = 1;
				}
			}
		}
	}
	if (t->parent_nodes.size() != 0) {
		int chile_pe = act;
		for (int i = 0; i < t->parent_nodes.size(); i++) {
			int parent_pe = int(this->op_mapping_list[t->parent_nodes[i]->name][1]);
			if (parent_pe == -1) {
				cost = cost + 0;
			}
			else if ((use_router ? this->cgra_type[parent_pe][chile_pe] :
				this->cgra_type[chile_pe][parent_pe]) >= MAXPENALTY) {
				if (use_router) {
					if (!ariadne::router::connect(*this, t->parent_nodes[i]->name, t->op_num,
						parent_pe, chile_pe)) cost1 = 1;
					continue;
				}
				int flag = 0;
				for (int k = 0; k < this->resolvedPair.size(); k++) {
					if (parent_pe == this->resolvedPair[k][0] && chile_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
				}
				if (flag == 1 && this->upper == 1 && 0) {
					int alr = 0;
					int findk = 0;
					for (int k = 0; k < this->routingNodePair.size(); k++) {
						if (t->op_num == this->routingNodePair[k][1] && t->parent_nodes[i]->name == this->routingNodePair[k][0]) {
							alr = 1;
							break;
						}
					}
					if (alr == 0) {
						for (int k = 0; k < this->routingNodePair.size(); k++) {
							if (parent_pe == int(this->op_mapping_list[this->routingNodePair[k][0]][1]) && chile_pe == int(this->op_mapping_list[this->routingNodePair[k][1]][1])) {
								findk = k;
								break;
							}
						}
						newPair.clear();
						
						newPair.push_back(t->parent_nodes[i]->name);
						newPair.push_back(t->op_num);
						this->routingNodePair.push_back(newPair);
						newPair.clear();
						newPair.push_back(this->routingPath[findk][this->routingPath[findk].size() - 2]);
						newPair.push_back(this->routingPath[findk][this->routingPath[findk].size() - 1]);
						this->routingPath.push_back(newPair);
					}
					else {
						cost1 = 1;
					}
				}
				else {
					if (flag == 0) {
						newPair.clear();
						newPair.push_back(parent_pe);
						newPair.push_back(chile_pe);
						this->resolvedPair.push_back(newPair);
					}
					int route_weight = 1;
					if (this->useCluster == 1) {
						route_weight = 0;
						for (int ksw = 0; ksw < t->parent_nodes[i]->child_nodes.size(); ksw++) {
							if (t->parent_nodes[i]->child_nodes[ksw]->name == t->name) {
								if (ksw < static_cast<int>(t->parent_nodes[i]->child_insts.size())) {
									route_weight = static_cast<int>(
										t->parent_nodes[i]->child_insts[ksw].size());
								}
								break;
							}
						}
						if (route_weight <= 0) {
							cost1 = 1;
							continue;
						}
					}
					RouteResult route = try_dijkstra(parent_pe, chile_pe, route_weight);
					std::vector<int> path = route.path;
					double distance = route.distance;
					int it = 0;
					if (this->useCluster == 0) {
						if (this->alias.find(t->parent_nodes[i]->name) != this->alias.end()) {
							while (it < this->alias[t->parent_nodes[i]->name].size()) {
								if (this->alias[t->parent_nodes[i]->name][it] == chile_pe) {
									distance = 1;
									path.clear();
									path.push_back(chile_pe);
									path.push_back(chile_pe);
								}
								else {
									route = try_dijkstra(this->alias[t->parent_nodes[i]->name][it], chile_pe, route_weight);
									if (route.distance < distance) {
										path = route.path;
										distance = route.distance;
									}
								}
								it++;
							}
						}
					}
					if (distance < MAXPENALTY && distance > 0) {
						it = 0;
						if (mmm) {
							std::cout << "get distance " << distance << " and its path is " << path.size() << std::endl;
						}
						append_routing_forwarders(*this, *t, t->parent_nodes[i]->name,
							parent_pe, chile_pe, path, route_weight);
						int alr = 0;
						for (int k = 0; k < this->routingNodePair.size(); k++) {
							if (t->op_num == this->routingNodePair[k][1] && t->parent_nodes[i]->name == this->routingNodePair[k][0]) {
								alr = 1;
								break;
							}
						}
						if (alr == 0) {
							newPair.clear();
							
							newPair.push_back(t->parent_nodes[i]->name);
							newPair.push_back(t->op_num);
							this->routingNodePair.push_back(newPair);
							this->routingPath.push_back(path);
						}
					}
					else {
						//std::cout << "to parent penalty " << distance << std::endl;
						cost1 = 1;
						if (mmm) {
							std::cout << "to parent penalty " << distance << std::endl;
							std::cout << t->child_nodes.size() << std::endl;
							std::cout << t->parent_nodes.size() << std::endl;
							for (int me = 0; me < t->parent_nodes.size(); me++) {
								std::cout << "wanna get edge from PE " << this->op_mapping_list[t->parent_nodes[me]->op_num][1] << std::endl;
							}
							std::cout << "edge end at " << act << std::endl;
						}
					}
				}
			}
			else if (this->cgra_type[parent_pe][chile_pe] < MAXPENALTY) {
				int flag = 0;
				int	alr = 0;
				for (int k = 0; k < this->routingNodePair.size(); k++) {
					if (t->op_num == this->routingNodePair[k][1] && t->parent_nodes[i]->name == this->routingNodePair[k][0]) {
						alr = 1;
						break;
					}
				}
				if (alr == 0) {
					newPair.clear();

					newPair.push_back(t->parent_nodes[i]->name);
					newPair.push_back(t->op_num);
					this->routingNodePair.push_back(newPair);
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->routingPath.push_back(newPair);
				}
				for (int k = 0; k < this->resolvedPair.size(); k++) {
					if (chile_pe == this->resolvedPair[k][0] && parent_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
					else if (parent_pe == this->resolvedPair[k][0] && chile_pe == this->resolvedPair[k][1]) {
						flag = 1;
						break;
					}
				}
				if (flag == 0) {
					newPair.clear();
					newPair.push_back(parent_pe);
					newPair.push_back(chile_pe);
					this->resolvedPair.push_back(newPair);
					//cannotConnect = 1;
				}
			}
		}
	}
	if (cost0 || cost1) {
		cost = MAXPENALTY;
	}
	else {
		cost = -MAXPENALTY;
	}
	return -cost;
}

void Env::test_step_mul(int action, int i) {
	/*this->pe_mapping_list[action][0] = 0;*/
	this->pe_mapping_list[action][this->current_II] = this->pe_mapping_list[action][this->current_II] + this->opnodes_list[this->current_node]->clusterWeight;
	if (this->pe_mapping_list[action][this->current_II] >= this->maxInst)
		this->maxInst = this->pe_mapping_list[action][this->current_II];
	this->op_mapping_list[this->opnodes_list[this->current_node]->op_num][0] = this->current_II;
	this->op_mapping_list[this->opnodes_list[this->current_node]->op_num][1] = action;
	if (i) {
		std::cout << "start route\n";
	}
	int tt_reward = this->_get_reward_mul(this->opnodes_list[this->current_node], action,i);

	if (tt_reward >= 0 && this->routing_penalty >= 0)
		this->routing_penalty = 1;
	else {
		this->routing_penalty = -1;
		if (i == 1) {
			std::printf("new tt_reward %d\n", tt_reward);
			std::cout << "try to locate " << this->current_node << " with type " << this->opnodes_list[this->current_node]->node_type << " at " << action << " failed\n";
			int y = 0;
			for (int mm = 0; mm < this->pe_mapping_list.size(); mm++) {
				//std::cout << pe_mapping_list[mm] << std::endl;
				
				y += (this->pe_mapping_list[mm][this->current_II] + 1);
			}
			std::cout << "total nodes " << y << std::endl;
		}
	}
	this->_get_node_to_be_mapped();
	this->invalidate_legal_actions();
	int done = this->_done_mapping_route();
	if (this->II > 1 && this->current_node < this->num_nodes) {
		this->current_II = this->opnodes_list[this->current_node]->level % this->II;
	}
	else {
		this->current_II = 0;
	}
	if (this->II > 1) {
		this->invalidate_legal_actions();
	}
	if (this->maxInst > this->upper - 1 || this->routing_penalty == -1)
		done = 2;
	
	if (done == 2 ) {

		this->routing_penalty = -1;

		done = 2;
	}
}

bool Env::dumpMapping() {
	if (this->useCluster == 1) {
		return true;
	}
	std::ofstream of(this->parse_file + ".map");
	if (of.is_open() == 0) {
		std::cout << "cannot open " << this->parse_file + ".map" << std::endl;
		return false;
	}
	of << "Dumping mapping results!\n";

	of << "placement results!\n";
	of << "[";
	for (int i = 0; i < this->op_mapping_list.size(); i++) {
		of << "[ 0 " << this->op_mapping_list[i][1] << "]";
		if (i == this->op_mapping_list.size() - 1) {
			of << "]\n";
		}
		else {
			of << "\n";
		}
	}

	of << "original ops!\n";
	of << "[";
	for (int i = 0; i < this->oriop.size(); i++) {
		of << " " << this->oriop[i];
	}
	of << "]\n";

	of << "fanout reduced ops!\n";
	of << "[";
	for (int i = 0; i < this->immop.size(); i++) {
		of << " " << this->immop[i];
	}
	of << "]\n";

	of << "final processing ops!\n";
	of << "[";
	for (int i = 0; i < this->finalop.size(); i++) {
		of << " " << this->finalop[i];
	}
	of << "]\n";

	of << "connections!\n";
	of << "[";
	for (int i = 0; i < this->routingNodePair.size(); i++) {
		if (i != 0) {
			of << ", ";
		}
		of << "[" << this->routingNodePair[i][0]<<", " << this->routingNodePair[i][1] << "]";
	}
	of << "]\n";

	of << "connection paths!\n";
	of << "[";
	for (int i = 0; i < this->routingPath.size(); i++) {
		if (i != 0) {
			of << ", ";
		}
		of << "[";
		for (int j = 0; j < this->routingPath[i].size(); j++) {
			if (j != this->routingPath[i].size() - 1) {
				of << this->routingPath[i][j] << ", ";
			}
			else {
				of << this->routingPath[i][j];
			}
		}

		of << "]";
	}
	of << "]\n";
	of << "mapping dumped over!\n";
	of.flush();
	const bool write_succeeded = of.good();
	of.close();
	if (use_router && write_succeeded) {
		std::ofstream report(parse_file + ".router.txt");
		if (!report.is_open()) return false;
		report << "router-like " << router_like << "\nrouter-slots " << router_slots
			<< "\nrouter-cost " << router_route_cost << "\n";
		for (int r = 0; r < cgra_len; ++r) {
			report << "router " << r+cgra_len << " entries " << router_entries[r] << " sources";
			for (const auto& tree : router_parent)
				if (tree.second.count(r)) report << ' ' << tree.first << ":tag=" << tree.first+1;
			report << '\n';
		}
		for (int from = 0; from < cgra_len; ++from)
			for (int to = 0; to < cgra_len; ++to)
				if (router_link_load[from][to]) report << "link " << from+cgra_len << ' '
					<< to+cgra_len << " sources " << router_link_load[from][to] << '\n';
		report.flush();
		if (!report.good()) return false;
	}
	return write_succeeded;
}

void findPath(
	int source,
	int x,
	std::vector<int>& finalPath,
	const std::vector<int>& path,
	int n) {
	if (x >= n || x==-1) {
		std::cout << "x is " << x << " n is " << n << std::endl;
	}
	assert(x < n);
	if (path[x] == source) {
		finalPath.push_back(source);
	}
	else {
		findPath(source,path[x],finalPath,path,n);
	}
	finalPath.push_back(x);
	return;
}

RouteResult Env::Dijkstra(
	const std::vector<int>& Nodes,
	const std::vector<std::vector<double>>& Arcs,
	int source,
	int target) {
	int size = Nodes.size();
	std::vector<double> dist(static_cast<std::size_t>(size)); // 起点到各点的最短距离
	std::vector<int> visited_nodes(static_cast<std::size_t>(size), 0); // 记录节点是否被访问过
	int n = size;
	int s = source;
	double max = INF;
	std::vector<int> path;
	for (int i = 0; i < n; i++)
	{
		dist[i] = Arcs[s][i];
		visited_nodes[i] = false;
		path.push_back(source);
	}

	// 遍历所有节点: 看看是否从起始点先经过i，再由i到终点权值会小一点
	for (int i = 0; i < n; i++)
	{
		double min = max;
		int u = -1;
		//遍历&比较 => 找到未访问节点中距离起点最近的节点
		for (int j = 0; j < n; j++)
		{
			if (dist[j] < min && !visited_nodes[j])
			{
				u = j;
				min = dist[j];//可以用i=1的情况来理解，找到离原点最近的一个节点
			}
		}
		if (u == -1) break; // 若未找到可达节点，退出循环
		visited_nodes[u] = true; // 标记节点u为已访问

		// 更新起点到各节点的距离
		for (int v = 0; v < n; v++)
		{
			//从起始点先到u再到v的路径 < 原先记录的从原点到v的路径  &&    u,v之间有通路
			if (dist[v] > dist[u] + Arcs[u][v] && !visited_nodes[v] && Arcs[u][v] != max)
			{										//v尚未访问过
				dist[v] = dist[u] + Arcs[u][v];
				path[v] = u;
			}
		}
	}

	double distance = dist[target];
	std::vector<int> finalPath;
	findPath(source,target, finalPath, path,n);
	return { distance, std::move(finalPath) };
}

void Env::Cluster2Map(int splits) {
	(void)splits;
	ClusterMappingValidationResult validation = validateClusterMapping(*this);
	printDynamicValidationReport(validation.report, std::cout);
	if (!validation.report.ok()) {
		std::cout
			<< "[mapper] clustered mapping rejected; decoded output was not written."
			<< std::endl;
		return;
	}
	std::string write_error;
	if (!writeClusterMapping(*this, validation.mapping, &write_error)) {
		std::cout
			<< "[mapper] clustered mapping output failed: "
			<< write_error << std::endl;
	}
	return;

	std::vector<std::unique_ptr<TaskNode>> supplemental_nodes;
	assert(this->sc.ori.size() == this->sc.clusters.size());
	assert(this->sc.ori.size() == this->sc.reservedNode.size());
	this->sc.imm.clear();
	this->sc.finalop.clear();
	assert(this->sc.ori.size() > 0);
	int maxes = 0;
	for (int i = 0; i < this->sc.ori.size(); i++) {
		if (maxes < this->sc.ori[i]) {
			maxes = this->sc.ori[i];
		}
		assert(this->sc.reservedNode[i]->op_num == i);
		/*if (this->sc.ori[i] != this->sc.reservedNode[i]->op_num) {
			assert(0);
		}*/
		/*std::cout << "ori " << i << " is " << this->sc.ori[i] << std::endl;
		std::cout << "reserved " << i << " is " << this->sc.reservedNode[i]->op_num << std::endl;*/
		//this-residesCluster.push_back(this->sc.clusters[i].minIndex);
	}
	maxes++;
	std::vector<int> op_mapping_list_new;
	std::vector<std::vector<int>> routingNodePair_new;
	std::vector<std::vector<int>> routingPath_new;
	this->sc.imm = this->sc.ori;
	int last = 0;
	int start = this->sc.imm.size();
	std::vector<TaskNode*> tmpReserve = this->sc.reservedNode;
	std::vector<int> appended;
	for (int i = 0; i < tmpReserve.size(); i++) {
		appended.push_back(0);
	}
	for (int i = 0; i < this->opnodes_list.size(); i++) {
		
		if (this->opnodes_list[i]->node_type == this->myutil.dic_task_ch["clusterroute"]) {
			TaskNode* tn = this->opnodes_list[i]->parent_nodes[0];
			
			int kkk = 0;
			for (int j = 0; j < tn->child_nodes.size(); j++) {
				if (tn->child_nodes[j]->op_num == this->opnodes_list[i]->op_num) {
					//append extra node into the child_insts after
					std::vector<TaskNode*> newTasks;
					std::vector<TaskNode*> supples;
					kkk = 1;
					for (int k = 0; k < tn->child_insts[j].size(); k++) {
						int sees = 0;
						
						for (int n = 0; n < tmpReserve.size(); n++) {
							//std::cout << "tmpReserve " << n << " is " << tmpReserve[n]->op_num << std::endl;
							if (tmpReserve[n]->op_num == tn->child_insts[j][k]->op_num) {
								sees = 1;
								std::unique_ptr<TaskNode> kn_owner = std::make_unique<TaskNode>();
								TaskNode* kn = kn_owner.get();
								supplemental_nodes.push_back(std::move(kn_owner));
								kn->op_num = start++;
								kn->name = kn->op_num;
								supples.push_back(tmpReserve[n]);
								if (n == tmpReserve.size() - 1) {
									
									tmpReserve.push_back(kn);
									this->sc.imm.push_back(maxes);
									this->sc.residesCluster.push_back(this->opnodes_list[i]->op_num);
									appended.push_back(0);
									maxes++;
									
								}
								else {
									tmpReserve.insert(tmpReserve.begin() + 1 + n, kn);
									this->sc.imm.insert(this->sc.imm.begin() + 1 + n, maxes);
									this->sc.residesCluster.insert(this->sc.residesCluster.begin() + 1 + n, this->opnodes_list[i]->op_num);
									appended.insert(appended.begin() + 1 + n, 0);
									maxes++;
								}
								//remove tmpReserve's child_nodes to kn
								std::vector<TaskNode*> fullchild;
								for (int x = i; x < this->opnodes_list.size(); x++) {
									if (this->opnodes_list[x]->node_type != this->myutil.dic_task_ch["clusterroute"]) {
										break;
									}
									for (int y = 0; y < this->opnodes_list[x]->child_nodes.size(); y++) {
										if (this->opnodes_list[x]->child_nodes[y]->node_type == this->myutil.dic_task_ch["clusterroute"]) {
											continue;
										}
										fullchild.push_back(this->opnodes_list[x]->child_nodes[y]);
									}
								}
								assert(fullchild.size() > 0);
								int inchild = 0;
								std::vector<int> toRemove;
								for (int x = 0; x < tmpReserve[n]->child_nodes.size(); x++) {
									inchild = 0;
									for (int y = 0; y < fullchild.size(); y++) {
										for (int m = 0; m < tmpReserve.size(); m++) {
											if (tmpReserve[m]->op_num == tmpReserve[n]->child_nodes[x]->op_num && this->sc.residesCluster[m] == fullchild[y]->op_num) {
												inchild = 1;
												
												break;
											}

										}
										if (inchild == 1) {
											break;
										}
									}
									if (inchild == 1) {
										toRemove.push_back(x);
										kn->child_nodes.push_back(tmpReserve[n]->child_nodes[x]);
										tmpReserve[n]->child_nodes.erase(tmpReserve[n]->child_nodes.begin() + x);
										x--;
									}
								}
								tmpReserve[n]->child_nodes.push_back(kn);
								newTasks.push_back(kn);
								assert(kn->child_nodes.size() > 0);
								break;
							}
							
						}
						assert(sees == 1);
					}
					std::vector<TaskNode*> seesee;
					for (int k = 0; k < this->opnodes_list[i]->child_insts.size(); k++) {
						//this->opnodes_list[i]->child_insts[i] = newTasks;
						for (int n = 0; n < this->opnodes_list[i]->child_insts[k].size(); n++) {
							int f = 0;
							for (int sk = 0; sk < seesee.size(); sk++) {
								if (seesee[sk]->op_num == this->opnodes_list[i]->child_insts[k][n]->op_num) {
									f = 1;
									break;
								}
							}
							if (f == 0) {
								seesee.push_back(this->opnodes_list[i]->child_insts[k][n]);
							}
						}
					}
					if (seesee.size() != supples.size()) {
						std::cout << "?????????????????????????????????\n";
						for (int k = 0; k < seesee.size(); k++) {
							std::cout << "seesee " << k << " is " << seesee[k]->op_num << std::endl;
						}
						for (int k = 0; k < supples.size(); k++) {
							std::cout << "supples " << k << " is " << supples[k]->op_num << std::endl;
						}
					}
					assert(seesee.size() == supples.size());
					/*for (int k = 0; k < supples.size(); k++) {
						std::cout << "seesee and supples " << k << " is " << seesee[k]->op_num << " " << supples[k]->op_num << std::endl;
					}*/
					for (int x = i; x < this->opnodes_list.size(); x++) {
						if (this->opnodes_list[x]->node_type != this->myutil.dic_task_ch["clusterroute"]) {
							break;
						}
						for (int k = 0; k < this->opnodes_list[x]->child_insts.size(); k++) {
							//this->opnodes_list[i]->child_insts[i] = newTasks;
							for (int n = 0; n < this->opnodes_list[x]->child_insts[k].size(); n++) {
								int sees = 0;
								for (int m = 0; m < newTasks.size(); m++) {
									if (supples[m]->op_num == this->opnodes_list[x]->child_insts[k][n]->op_num) {
										this->opnodes_list[x]->child_insts[k][n] = newTasks[m];
										sees = 1;
										break;
									}
								}
								assert(sees == 1);
							}
						}
					}
					break;
				}
			}
			assert(kkk == 1);
		}
		else {
			last = i;
		}
	}
	//return;
	for (int i = 0; i < this->sc.imm.size(); i++) {
		this->sc.finalop.push_back(i);
		int clustersss = this->sc.residesCluster[i];
		op_mapping_list_new.push_back(this->op_mapping_list[clustersss][1]);
	}
	//walk the routedPath to get the connections
	for (int i = 0; i < this->routingNodePair.size(); i++) {
		//get corresponding Edges
		
		TaskNode* tn1 = nullptr;
		for (int j = 0; j < this->opnodes_list.size(); j++) {
			if (this->opnodes_list[j]->op_num == this->routingNodePair[i][0]) {
				tn1 = this->opnodes_list[j];
				break;
			}
		}
		TaskNode* tn2 = nullptr;
		for (int j = 0; j < this->opnodes_list.size(); j++) {
			if (this->opnodes_list[j]->op_num == this->routingNodePair[i][1]) {
				tn2 = this->opnodes_list[j];
				break;
			}
		}
		assert(tn1 != nullptr);
		assert(tn2 != nullptr);
		std::vector<int> tmp;
		int sees = 0;
		//std::cout << "Current pairing is " << this->routingNodePair[i][0] << " " << this->routingNodePair[i][1] << std::endl;
		
		for (int j = 0; j < tn1->child_nodes.size(); j++) {
			//std::cout << tn1->child_nodes[j]->op_num << std::endl;
			if (tn1->child_nodes[j]->op_num == tn2->op_num) {
				sees = 1;
				assert(tn1->child_insts[j].size() > 0);
				for (int k = 0; k < tn1->child_insts[j].size(); k++) {
					assert(tn1->child_insts[j][k]->child_nodes.size() > 0);
					for (int n = 0; n < tn1->child_insts[j][k]->child_nodes.size(); n++) {
						int inTN = 0;
						int sees0 = 0;
						for (int m = 0; m < tmpReserve.size(); m++) {
							if (tmpReserve[m]->op_num == tn1->child_insts[j][k]->child_nodes[n]->op_num && this->sc.residesCluster[m] == tn2->op_num) {
								inTN = 1;
								sees0 = m;
								break;
							}

						}
						if (inTN == 1) {
							tmp.clear();
							for (int m = 0; m < tmpReserve.size(); m++) {
								if (tmpReserve[m]->op_num == tn1->child_insts[j][k]->op_num) {
									tmp.push_back(m);
								}
							}
							for (int m = 0; m < tmpReserve.size(); m++) {
								if (tmpReserve[m]->op_num == tn1->child_insts[j][k]->child_nodes[n]->op_num) {
									tmp.push_back(m);
								}
							}
							assert(tmp.size() == 2);
							//tmp.push_back();
							routingNodePair_new.push_back(tmp);
							tmp.clear();
							for (int m = 0; m < this->routingPath[i].size(); m++) {
								tmp.push_back(this->routingPath[i][m]);
							}
							routingPath_new.push_back(tmp);
						}
					}
				}
				break;
			}
		}
		
		assert(sees == 1);
	}

	std::ofstream of(this->parse_file + ".cluster.map");
	if (of.is_open() == 0) {
		std::cout << "cannot open " << this->parse_file + ".map" << std::endl;
		return;
	}
	of << "Dumping mapping results!\n";

	of << "placement results!\n";
	of << "[";
	for (int i = 0; i < op_mapping_list_new.size(); i++) {
		of << "[ 0 " << op_mapping_list_new[i] << "]";
		if (i == op_mapping_list_new.size() - 1) {
			of << "]\n";
		}
		else {
			of << "\n";
		}
	}

	of << "original ops!\n";
	of << "[";
	for (int i = 0; i < this->sc.ori.size(); i++) {
		of << " " << this->sc.ori[i];
	}
	of << "]\n";

	of << "fanout reduced ops!\n";
	of << "[";
	for (int i = 0; i < this->sc.imm.size(); i++) {
		of << " " << this->sc.imm[i];
	}
	of << "]\n";

	of << "final processing ops!\n";
	of << "[";
	for (int i = 0; i < this->sc.finalop.size(); i++) {
		of << " " << this->sc.finalop[i];
	}
	of << "]\n";

	of << "connections!\n";
	of << "[";
	for (int i = 0; i < routingNodePair_new.size(); i++) {
		of << "[" << routingNodePair_new[i][0] << ", " << routingNodePair_new[i][1] << "]";
		if (i == routingNodePair_new.size() - 1) {
			of << "]\n";
		}
		else {
			of << ", ";
		}
	}

	of << "connection paths!\n";
	of << "[";
	//get routing alias
	std::vector<std::vector<int>> RouteAlias;
	std::vector<int> tmpsss;
	for (int i = 0; i < this->sc.finalop.size(); i++) {
		RouteAlias.push_back(tmpsss);
	}
	/*for (int i = 0; i < routingPath_new.size(); i++) {
		
		for (int j = 0; j < routingPath_new[i].size(); j++) {
			if (j != routingPath_new[i].size() - 1) {
				if (j != 0) {
					int sees = 0;
					for (int k = 0; k < RouteAlias[routingNodePair_new[i][0]].size(); k++) {
						if (RouteAlias[routingNodePair_new[i][0]][k] == routingPath_new[i][j]) {
							sees = 1;
							break;
						}
					
					}
					if (sees == 0) {
						RouteAlias[routingNodePair_new[i][0]].push_back(routingPath_new[i][j]);
					}
				}

			}
			else {
				
			}
		}

		
	}*/
	for (int i = 0; i < routingPath_new.size(); i++) {
		of << "[";
		int find = 1;
		for (int j = 0; j < routingPath_new[i].size(); j++) {
			if (j != routingPath_new[i].size() - 1) {
				int find1 = 0;
				if (find == 1) {
					for (int k = 0; k < RouteAlias[routingNodePair_new[i][0]].size(); k++) {
						if (RouteAlias[routingNodePair_new[i][0]][k] == routingPath_new[i][j]) {
							find1 = 1;
							break;
						}

					}
				}
				if (find1 == 0) {
					find = 0;
				}
				if (find == 1) {
					int find2 = 0;
					if (j + 1 != routingPath_new[i].size() - 1) {
						for (int k = 0; k < RouteAlias[routingNodePair_new[i][0]].size(); k++) {
							if (RouteAlias[routingNodePair_new[i][0]][k] == routingPath_new[i][j + 1]) {
								find2 = 1;
								break;
							}

						}
						if (find2 == 0) {
							find = 0;
						}
					}
					else {
						find = 0;
					}
				}
				
				if (find == 0) {
					of << routingPath_new[i][j] << ", ";
				}
				
				if (j != 0 || 1) {
					int sees = 0;
					for (int k = 0; k < RouteAlias[routingNodePair_new[i][0]].size(); k++) {
						if (RouteAlias[routingNodePair_new[i][0]][k] == routingPath_new[i][j]) {
							sees = 1;
							break;
						}

					}
					if (sees == 0) {
						RouteAlias[routingNodePair_new[i][0]].push_back(routingPath_new[i][j]);
					}
				}
			}
			else {
				of << routingPath_new[i][j];
			}
		}

		of << "]";
		if (i == routingPath_new.size() - 1) {
			of << "]\n";
		}
		else {
			of << ", ";
		}
	}
	of << "mapping dumped over!\n";
	of.close();
	return;
}
