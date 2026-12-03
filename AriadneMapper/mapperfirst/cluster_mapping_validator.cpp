#include "cluster_mapping_validator.h"

#include "montecarlo.h"

#include <algorithm>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <queue>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {
	using EdgeKey = std::pair<int, int>;

	void add_issue(
		DynamicValidationReport& report,
		DynamicValidationSeverity severity,
		const std::string& code,
		const std::string& message) {
		report.issues.push_back({ severity, code, message });
	}

	void add_error(
		DynamicValidationReport& report,
		const std::string& code,
		const std::string& message) {
		add_issue(report, DynamicValidationSeverity::error, code, message);
	}

	void add_warning(
		DynamicValidationReport& report,
		const std::string& code,
		const std::string& message) {
		add_issue(report, DynamicValidationSeverity::warning, code, message);
	}

	std::string edge_text(const EdgeKey& edge) {
		std::ostringstream stream;
		stream << edge.first << " -> " << edge.second;
		return stream.str();
	}

	bool valid_pe(const Env& env, int pe) {
		return pe >= 0 && pe < env.cgra_len;
	}

	bool has_mapping_row(const Env& env, int op) {
		return op >= 0 &&
			op < static_cast<int>(env.op_mapping_list.size()) &&
			env.op_mapping_list[op].size() >= 2;
	}

	bool contains_value(const std::vector<int>& values, int value) {
		return std::find(values.begin(), values.end(), value) != values.end();
	}

	struct CloneArena {
		std::vector<std::unique_ptr<TaskNode>> storage;
		std::unordered_map<const TaskNode*, TaskNode*> clones;
		std::unordered_set<const TaskNode*> unknown_pointers;

		TaskNode* register_node(const TaskNode* original) {
			if (original == nullptr) {
				return nullptr;
			}
			const auto found = clones.find(original);
			if (found != clones.end()) {
				return found->second;
			}
			std::unique_ptr<TaskNode> clone(new TaskNode());
			TaskNode* result = clone.get();
			storage.push_back(std::move(clone));
			clones.emplace(original, result);
			return result;
		}

		TaskNode* make_node() {
			std::unique_ptr<TaskNode> node(new TaskNode());
			TaskNode* result = node.get();
			storage.push_back(std::move(node));
			return result;
		}

		TaskNode* lookup(
			const TaskNode* original,
			DynamicValidationReport& report,
			const char* relation) {
			if (original == nullptr) {
				std::ostringstream stream;
				stream << "null TaskNode pointer in " << relation;
				add_error(report, "CLUSTER_NULL_GRAPH_POINTER", stream.str());
				return nullptr;
			}
			const auto found = clones.find(original);
			if (found != clones.end()) {
				return found->second;
			}
			if (unknown_pointers.insert(original).second) {
				std::ostringstream stream;
				stream << relation
					<< " references a node outside the reserved and active cluster graphs";
				add_error(report, "CLUSTER_FOREIGN_GRAPH_POINTER", stream.str());
			}
			return nullptr;
		}
	};

	void copy_node_scalars(const TaskNode& source, TaskNode& destination) {
		destination.name = source.name;
		destination.node_type = source.node_type;
		destination.op_num = source.op_num;
		destination.total_unique_edges = source.total_unique_edges;
		destination.level = source.level;
		destination.inner = source.inner;
		destination.depth = source.depth;
		destination.clusterWeight = source.clusterWeight;
		destination.canParallel = source.canParallel;
		destination.scheduleNum = source.scheduleNum;
		destination.inherentEdge = source.inherentEdge;
	}

	void clone_registered_graphs(
		CloneArena& arena,
		DynamicValidationReport& report) {
		for (const auto& entry : arena.clones) {
			copy_node_scalars(*entry.first, *entry.second);
		}
		for (const auto& entry : arena.clones) {
			const TaskNode* source = entry.first;
			TaskNode* destination = entry.second;

			destination->child_nodes.reserve(source->child_nodes.size());
			for (const TaskNode* child : source->child_nodes) {
				destination->child_nodes.push_back(
					arena.lookup(child, report, "child_nodes"));
			}

			destination->parent_nodes.reserve(source->parent_nodes.size());
			for (const TaskNode* parent : source->parent_nodes) {
				destination->parent_nodes.push_back(
					arena.lookup(parent, report, "parent_nodes"));
			}

			destination->child_insts.reserve(source->child_insts.size());
			for (const std::vector<TaskNode*>& source_group : source->child_insts) {
				std::vector<TaskNode*> destination_group;
				destination_group.reserve(source_group.size());
				for (const TaskNode* instruction : source_group) {
					destination_group.push_back(
						arena.lookup(instruction, report, "child_insts"));
				}
				destination->child_insts.push_back(std::move(destination_group));
			}

			if (source->inherent != nullptr) {
				destination->inherent =
					arena.lookup(source->inherent, report, "inherent");
			}
		}
	}

	struct OriginalEdge {
		int source_index = -1;
		int destination_index = -1;
	};

	struct DecodeState {
		CloneArena arena;
		std::vector<TaskNode*> reserved;
		std::vector<TaskNode*> active;
		std::vector<OriginalEdge> original_edges;
	};

	std::vector<std::size_t> find_by_op_num(
		const std::vector<TaskNode*>& nodes,
		int op_num) {
		std::vector<std::size_t> result;
		for (std::size_t index = 0; index < nodes.size(); ++index) {
			if (nodes[index] != nullptr && nodes[index]->op_num == op_num) {
				result.push_back(index);
			}
		}
		return result;
	}

	int find_active_child_edge(
		const TaskNode& source,
		const TaskNode& destination,
		DynamicValidationReport& report) {
		int result = -1;
		int matches = 0;
		for (std::size_t index = 0; index < source.child_nodes.size(); ++index) {
			const TaskNode* child = source.child_nodes[index];
			if (child != nullptr && child->op_num == destination.op_num) {
				if (result < 0) {
					result = static_cast<int>(index);
				}
				++matches;
			}
		}
		if (matches == 0) {
			add_error(
				report,
				"CLUSTER_ACTIVE_EDGE_MISSING",
				"active route record references an edge absent from the active cluster graph");
		}
		else if (matches > 1) {
			std::ostringstream stream;
			stream << "active cluster edge " << source.op_num << " -> "
				<< destination.op_num << " occurs " << matches << " times";
			add_error(report, "CLUSTER_ACTIVE_EDGE_DUPLICATE", stream.str());
		}
		return result;
	}

	void prepare_clones(
		const Env& env,
		ClusterMappingValidationResult& result,
		DecodeState& state) {
		const std::size_t reserved_count = env.sc.reservedNode.size();
		if (reserved_count == 0) {
			add_error(
				result.report,
				"CLUSTER_RESERVED_EMPTY",
				"cluster state has no reserved original graph");
		}
		if (env.sc.ori.size() != reserved_count) {
			std::ostringstream stream;
			stream << "sc.ori has " << env.sc.ori.size()
				<< " entries while reservedNode has " << reserved_count;
			add_error(result.report, "CLUSTER_ORI_SIZE", stream.str());
		}
		if (env.sc.clusters.size() != reserved_count) {
			std::ostringstream stream;
			stream << "sc.clusters has " << env.sc.clusters.size()
				<< " entries while reservedNode has " << reserved_count;
			add_error(result.report, "CLUSTER_ASSIGNMENT_SIZE", stream.str());
		}
		if (env.sc.residesCluster.size() != reserved_count) {
			std::ostringstream stream;
			stream << "sc.residesCluster has " << env.sc.residesCluster.size()
				<< " entries while reservedNode has " << reserved_count;
			add_error(result.report, "CLUSTER_OWNER_SIZE", stream.str());
		}
		if (env.opnodes_list.empty()) {
			add_error(
				result.report,
				"CLUSTER_ACTIVE_EMPTY",
				"cluster state has no active graph");
		}

		for (const TaskNode* node : env.sc.reservedNode) {
			state.arena.register_node(node);
		}
		for (const TaskNode* node : env.opnodes_list) {
			state.arena.register_node(node);
		}
		for (const TaskNode* node : env.sc.oritasks) {
			state.arena.register_node(node);
		}
		clone_registered_graphs(state.arena, result.report);

		state.reserved.reserve(reserved_count);
		for (std::size_t index = 0; index < reserved_count; ++index) {
			const TaskNode* original = env.sc.reservedNode[index];
			TaskNode* clone =
				state.arena.lookup(original, result.report, "reservedNode");
			state.reserved.push_back(clone);
			if (original != nullptr &&
				original->op_num != static_cast<int>(index)) {
				std::ostringstream stream;
				stream << "reservedNode[" << index << "] has op_num "
					<< original->op_num << "; Cluster2Map requires index IDs";
				add_error(result.report, "CLUSTER_RESERVED_ID", stream.str());
			}
		}

		state.active.reserve(env.opnodes_list.size());
		for (const TaskNode* original : env.opnodes_list) {
			state.active.push_back(
				state.arena.lookup(original, result.report, "opnodes_list"));
		}

		result.mapping.ori = env.sc.ori;
		result.mapping.imm = env.sc.ori;
		result.mapping.owner.reserve(reserved_count);
		result.mapping.provenance.reserve(reserved_count);
		for (std::size_t index = 0; index < reserved_count; ++index) {
			int owner = -1;
			if (index < env.sc.residesCluster.size()) {
				owner = env.sc.residesCluster[index];
			}
			result.mapping.owner.push_back(owner);

			ClusterMappingNodeProvenance provenance;
			provenance.expanded_op = static_cast<int>(index);
			provenance.fanout_reduced_op =
				index < result.mapping.imm.size()
					? result.mapping.imm[index]
					: -1;
			provenance.original_index = static_cast<int>(index);
			provenance.original_op =
				index < env.sc.ori.size()
					? env.sc.ori[index]
					: (state.reserved[index] == nullptr
						? -1
						: state.reserved[index]->op_num);
			provenance.owner = owner;
			result.mapping.provenance.push_back(provenance);

			if (index < env.sc.clusters.size() &&
				index < env.sc.residesCluster.size() &&
				env.sc.clusters[index].minIndex != owner) {
				std::ostringstream stream;
				stream << "original op index " << index << " is assigned to cluster "
					<< env.sc.clusters[index].minIndex
					<< " but residesCluster stores " << owner;
				add_error(result.report, "CLUSTER_OWNER_ASSIGNMENT", stream.str());
			}
		}

		std::unordered_map<TaskNode*, int> reserved_index;
		for (std::size_t index = 0; index < state.reserved.size(); ++index) {
			TaskNode* node = state.reserved[index];
			if (node != nullptr) {
				reserved_index.emplace(node, static_cast<int>(index));
			}
		}

		std::map<EdgeKey, int> child_edges;
		std::map<EdgeKey, int> parent_edges;
		for (std::size_t source = 0; source < state.reserved.size(); ++source) {
			TaskNode* node = state.reserved[source];
			if (node == nullptr) {
				continue;
			}
			for (TaskNode* child : node->child_nodes) {
				const auto found = reserved_index.find(child);
				if (found == reserved_index.end()) {
					add_error(
						result.report,
						"CLUSTER_RESERVED_CHILD",
						"reserved original graph has a child outside reservedNode");
					continue;
				}
				state.original_edges.push_back(
					{ static_cast<int>(source), found->second });
				++child_edges[{ static_cast<int>(source), found->second }];
			}
			for (TaskNode* parent : node->parent_nodes) {
				const auto found = reserved_index.find(parent);
				if (found == reserved_index.end()) {
					add_error(
						result.report,
						"CLUSTER_RESERVED_PARENT",
						"reserved original graph has a parent outside reservedNode");
					continue;
				}
				++parent_edges[{ found->second, static_cast<int>(source) }];
			}
		}
		if (child_edges != parent_edges) {
			add_error(
				result.report,
				"CLUSTER_RESERVED_EDGE_METADATA",
				"reserved graph child_nodes and parent_nodes describe different edge multisets");
		}
	}

	bool belongs_to_destination_owner(
		TaskNode* child,
		const std::vector<TaskNode*>& expanded,
		const std::vector<int>& owner,
		const std::vector<TaskNode*>& destination_clusters) {
		if (child == nullptr) {
			return false;
		}
		for (TaskNode* destination : destination_clusters) {
			if (destination == nullptr) {
				continue;
			}
			for (std::size_t index = 0; index < expanded.size(); ++index) {
				if (expanded[index] != nullptr &&
					expanded[index]->op_num == child->op_num &&
					index < owner.size() &&
					owner[index] == destination->op_num) {
					return true;
				}
			}
		}
		return false;
	}

	void decode_supplemental_nodes(
		const Env& env,
		ClusterMappingValidationResult& result,
		DecodeState& state) {
		const auto cluster_route_iter =
			env.myutil.dic_task_ch.find("clusterroute");
		if (cluster_route_iter == env.myutil.dic_task_ch.end()) {
			add_error(
				result.report,
				"CLUSTER_ROUTE_TYPE",
				"task dictionary does not define clusterroute");
			return;
		}
		const int cluster_route_type = cluster_route_iter->second;

		int next_expanded_op =
			static_cast<int>(result.mapping.ori.size());
		int next_imm_op = 0;
		for (int op : result.mapping.ori) {
			if (op == std::numeric_limits<int>::max()) {
				add_error(
					result.report,
					"CLUSTER_IMM_ID_OVERFLOW",
					"cannot allocate supplemental fanout-reduced operation ID");
				return;
			}
			next_imm_op = std::max(next_imm_op, op + 1);
		}

		for (std::size_t active_index = 0;
			active_index < state.active.size();
			++active_index) {
			TaskNode* route_node = state.active[active_index];
			if (route_node == nullptr ||
				route_node->node_type != cluster_route_type) {
				continue;
			}
			if (route_node->parent_nodes.empty() ||
				route_node->parent_nodes.front() == nullptr) {
				std::ostringstream stream;
				stream << "clusterroute op " << route_node->op_num
					<< " has no active parent";
				add_error(result.report, "CLUSTER_ROUTE_PARENT", stream.str());
				continue;
			}
			if (route_node->parent_nodes.size() != 1) {
				std::ostringstream stream;
				stream << "clusterroute op " << route_node->op_num
					<< " has " << route_node->parent_nodes.size()
					<< " parents; Cluster2Map requires one";
				add_error(result.report, "CLUSTER_ROUTE_PARENT_COUNT", stream.str());
			}

			TaskNode* parent = route_node->parent_nodes.front();
			const int parent_edge =
				find_active_child_edge(*parent, *route_node, result.report);
			if (parent_edge < 0) {
				continue;
			}
			if (parent_edge >= static_cast<int>(parent->child_insts.size())) {
				std::ostringstream stream;
				stream << "active edge " << parent->op_num << " -> "
					<< route_node->op_num << " has no child_insts provenance";
				add_error(result.report, "CLUSTER_CHILD_INST_EDGE", stream.str());
				continue;
			}

			std::vector<TaskNode*> destination_clusters;
			for (std::size_t index = active_index;
				index < state.active.size();
				++index) {
				TaskNode* current = state.active[index];
				if (current == nullptr ||
					current->node_type != cluster_route_type) {
					break;
				}
				for (TaskNode* child : current->child_nodes) {
					if (child != nullptr &&
						child->node_type != cluster_route_type) {
						destination_clusters.push_back(child);
					}
				}
			}
			if (destination_clusters.empty()) {
				std::ostringstream stream;
				stream << "clusterroute op " << route_node->op_num
					<< " has no downstream non-clusterroute child";
				add_error(result.report, "CLUSTER_ROUTE_DOWNSTREAM", stream.str());
			}

			std::vector<TaskNode*> new_nodes;
			std::vector<TaskNode*> source_nodes;
			const std::vector<TaskNode*> sources =
				parent->child_insts[static_cast<std::size_t>(parent_edge)];
			for (TaskNode* source_reference : sources) {
				if (source_reference == nullptr) {
					add_error(
						result.report,
						"CLUSTER_ROUTE_SOURCE_NULL",
						"clusterroute child_insts contains a null source");
					continue;
				}
				std::vector<std::size_t> matches =
					find_by_op_num(state.reserved, source_reference->op_num);
				if (matches.empty()) {
					std::ostringstream stream;
					stream << "clusterroute op " << route_node->op_num
						<< " references absent expanded source op "
						<< source_reference->op_num;
					add_error(result.report, "CLUSTER_ROUTE_SOURCE", stream.str());
					continue;
				}
				if (matches.size() != 1) {
					std::ostringstream stream;
					stream << "expanded source op_num " << source_reference->op_num
						<< " resolves to " << matches.size() << " nodes";
					add_error(
						result.report,
						"CLUSTER_ROUTE_SOURCE_AMBIGUOUS",
						stream.str());
				}
				const std::size_t source_index = matches.front();
				TaskNode* source = state.reserved[source_index];
				TaskNode* supplemental = state.arena.make_node();
				supplemental->op_num = next_expanded_op++;
				supplemental->name = supplemental->op_num;

				std::vector<TaskNode*> kept_children;
				for (TaskNode* child : source->child_nodes) {
					if (belongs_to_destination_owner(
						child,
						state.reserved,
						result.mapping.owner,
						destination_clusters)) {
						supplemental->child_nodes.push_back(child);
					}
					else {
						kept_children.push_back(child);
					}
				}
				source->child_nodes = std::move(kept_children);
				source->child_nodes.push_back(supplemental);
				if (supplemental->child_nodes.empty()) {
					std::ostringstream stream;
					stream << "clusterroute op " << route_node->op_num
						<< " did not take ownership of any original edge";
					add_error(result.report, "CLUSTER_SUPPLEMENTAL_EMPTY", stream.str());
				}

				const std::size_t insert_at = source_index + 1;
				state.reserved.insert(
					state.reserved.begin() +
						static_cast<std::ptrdiff_t>(insert_at),
					supplemental);
				result.mapping.imm.insert(
					result.mapping.imm.begin() +
						static_cast<std::ptrdiff_t>(insert_at),
					next_imm_op);
				result.mapping.owner.insert(
					result.mapping.owner.begin() +
						static_cast<std::ptrdiff_t>(insert_at),
					route_node->op_num);

				ClusterMappingNodeProvenance provenance =
					result.mapping.provenance[source_index];
				provenance.expanded_op = supplemental->op_num;
				provenance.fanout_reduced_op = next_imm_op;
				provenance.owner = route_node->op_num;
				provenance.supplemental = true;
				provenance.introduced_by = route_node->op_num;
				result.mapping.provenance.insert(
					result.mapping.provenance.begin() +
						static_cast<std::ptrdiff_t>(insert_at),
					provenance);
				++next_imm_op;

				source_nodes.push_back(source);
				new_nodes.push_back(supplemental);
			}

			std::vector<int> distinct_sources;
			for (const std::vector<TaskNode*>& group : route_node->child_insts) {
				for (TaskNode* instruction : group) {
					if (instruction != nullptr &&
						!contains_value(distinct_sources, instruction->op_num)) {
						distinct_sources.push_back(instruction->op_num);
					}
				}
			}
			if (distinct_sources.size() != source_nodes.size()) {
				std::ostringstream stream;
				stream << "clusterroute op " << route_node->op_num
					<< " exposes " << distinct_sources.size()
					<< " distinct source instructions but parent edge expands "
					<< source_nodes.size();
				add_error(result.report, "CLUSTER_ROUTE_PROVENANCE_COUNT", stream.str());
			}

			for (std::size_t index = active_index;
				index < state.active.size();
				++index) {
				TaskNode* current = state.active[index];
				if (current == nullptr ||
					current->node_type != cluster_route_type) {
					break;
				}
				for (std::vector<TaskNode*>& group : current->child_insts) {
					for (TaskNode*& instruction : group) {
						if (instruction == nullptr) {
							continue;
						}
						int match = -1;
						for (std::size_t source = 0;
							source < source_nodes.size();
							++source) {
							if (source_nodes[source] != nullptr &&
								source_nodes[source]->op_num ==
									instruction->op_num) {
								if (match != -1) {
									match = -2;
									break;
								}
								match = static_cast<int>(source);
							}
						}
						if (match >= 0) {
							instruction =
								new_nodes[static_cast<std::size_t>(match)];
						}
						else {
							std::ostringstream stream;
							stream << "clusterroute op " << current->op_num
								<< " cannot replace child_insts source "
								<< instruction->op_num;
							add_error(
								result.report,
								match == -2
									? "CLUSTER_ROUTE_REPLACE_AMBIGUOUS"
									: "CLUSTER_ROUTE_REPLACE_MISSING",
								stream.str());
						}
					}
				}
			}
		}

		for (std::size_t index = 0;
			index < result.mapping.provenance.size();
			++index) {
			result.mapping.provenance[index].expanded_op =
				static_cast<int>(index);
			if (index < result.mapping.imm.size()) {
				result.mapping.provenance[index].fanout_reduced_op =
					result.mapping.imm[index];
			}
		}
	}

	void build_placements(
		const Env& env,
		ClusterMappingValidationResult& result,
		const DecodeState& state) {
		result.mapping.finalop.reserve(state.reserved.size());
		result.mapping.placements.reserve(state.reserved.size());
		for (std::size_t index = 0; index < state.reserved.size(); ++index) {
			result.mapping.finalop.push_back(static_cast<int>(index));
			const int owner =
				index < result.mapping.owner.size()
					? result.mapping.owner[index]
					: -1;
			int pe = -1;
			if (!has_mapping_row(env, owner)) {
				std::ostringstream stream;
				stream << "expanded op " << index << " has invalid owner "
					<< owner << " or owner has no placement row";
				add_error(result.report, "CLUSTER_OWNER_PLACEMENT", stream.str());
			}
			else {
				pe = env.op_mapping_list[owner][1];
			}
			result.mapping.placements.push_back({ { 0, pe } });
		}
	}

	void build_expected_edges(
		ClusterMappingValidationResult& result,
		const DecodeState& state) {
		std::unordered_map<TaskNode*, int> index_by_pointer;
		for (std::size_t index = 0; index < state.reserved.size(); ++index) {
			if (state.reserved[index] != nullptr) {
				if (!index_by_pointer.emplace(
					state.reserved[index],
					static_cast<int>(index)).second) {
					add_error(
						result.report,
						"CLUSTER_EXPANDED_POINTER_DUPLICATE",
						"expanded operation vector contains the same TaskNode twice");
				}
			}
		}
		for (std::size_t source = 0;
			source < state.reserved.size();
			++source) {
			TaskNode* node = state.reserved[source];
			if (node == nullptr) {
				continue;
			}
			for (TaskNode* child : node->child_nodes) {
				const auto found = index_by_pointer.find(child);
				if (found == index_by_pointer.end()) {
					std::ostringstream stream;
					stream << "expanded op " << source
						<< " has a child outside the expanded graph";
					add_error(result.report, "CLUSTER_EXPANDED_CHILD", stream.str());
					continue;
				}
				result.mapping.expected_edges.push_back(
					{ static_cast<int>(source), found->second });
			}
		}
	}

	void build_connections(
		const Env& env,
		ClusterMappingValidationResult& result,
		const DecodeState& state) {
		std::unordered_map<int, TaskNode*> active_by_id;
		for (TaskNode* node : state.active) {
			if (node != nullptr &&
				!active_by_id.emplace(node->op_num, node).second) {
				std::ostringstream stream;
				stream << "active cluster graph has duplicate op_num "
					<< node->op_num;
				add_error(result.report, "CLUSTER_ACTIVE_ID_DUPLICATE", stream.str());
			}
		}
		std::unordered_map<TaskNode*, int> expanded_index;
		for (std::size_t index = 0; index < state.reserved.size(); ++index) {
			if (state.reserved[index] != nullptr) {
				expanded_index.emplace(
					state.reserved[index],
					static_cast<int>(index));
			}
		}

		const std::size_t route_count =
			std::min(env.routingNodePair.size(), env.routingPath.size());
		for (std::size_t route_index = 0;
			route_index < route_count;
			++route_index) {
			const std::vector<int>& pair = env.routingNodePair[route_index];
			if (pair.size() != 2) {
				continue;
			}
			const auto source_found = active_by_id.find(pair[0]);
			const auto destination_found = active_by_id.find(pair[1]);
			if (source_found == active_by_id.end() ||
				destination_found == active_by_id.end()) {
				add_error(
					result.report,
					"CLUSTER_ROUTE_ACTIVE_ENDPOINT",
					"active route endpoint is absent from the active cluster graph");
				continue;
			}
			TaskNode* source = source_found->second;
			TaskNode* destination = destination_found->second;
			const int edge_index =
				find_active_child_edge(*source, *destination, result.report);
			if (edge_index < 0) {
				continue;
			}
			if (edge_index >= static_cast<int>(source->child_insts.size())) {
				std::ostringstream stream;
				stream << "active edge " << pair[0] << " -> " << pair[1]
					<< " has no child_insts provenance";
				add_error(result.report, "CLUSTER_ROUTE_EDGE_PROVENANCE", stream.str());
				continue;
			}

			for (TaskNode* expanded_source :
				source->child_insts[static_cast<std::size_t>(edge_index)]) {
				if (expanded_source == nullptr) {
					add_error(
						result.report,
						"CLUSTER_CONNECTION_SOURCE_NULL",
						"active edge provenance contains a null expanded source");
					continue;
				}
				const auto source_index = expanded_index.find(expanded_source);
				if (source_index == expanded_index.end()) {
					add_error(
						result.report,
						"CLUSTER_CONNECTION_SOURCE",
						"active edge provenance source is absent from the expanded graph");
					continue;
				}
				const int decoded_source = source_index->second;
				if (decoded_source < 0 ||
					decoded_source >=
						static_cast<int>(result.mapping.owner.size()) ||
					result.mapping.owner[decoded_source] != pair[0]) {
					std::ostringstream stream;
					stream << "active route " << pair[0] << " -> " << pair[1]
						<< " cites expanded source " << decoded_source
						<< " owned by "
						<< (decoded_source >= 0 &&
								decoded_source <
									static_cast<int>(result.mapping.owner.size())
							? result.mapping.owner[decoded_source]
							: -1);
					add_error(
						result.report,
						"CLUSTER_CONNECTION_SOURCE_OWNER",
						stream.str());
					continue;
				}
				for (TaskNode* expanded_destination :
					expanded_source->child_nodes) {
					const auto destination_index =
						expanded_index.find(expanded_destination);
					if (destination_index == expanded_index.end()) {
						continue;
					}
					const int decoded_destination = destination_index->second;
					if (decoded_destination < 0 ||
						decoded_destination >=
							static_cast<int>(result.mapping.owner.size()) ||
						result.mapping.owner[decoded_destination] != pair[1]) {
						continue;
					}

					result.mapping.connections.push_back(
						{ decoded_source, decoded_destination });
					result.mapping.full_paths.push_back(
						env.routingPath[route_index]);
					ClusterMappingConnectionProvenance provenance;
					provenance.active_route_index = route_index;
					provenance.active_source = pair[0];
					provenance.active_destination = pair[1];
					result.mapping.connection_provenance.push_back(provenance);
				}
			}
		}
	}

	std::map<EdgeKey, int> edge_multiset(
		const std::vector<ClusterMappingEdge>& edges) {
		std::map<EdgeKey, int> result;
		for (const ClusterMappingEdge& edge : edges) {
			++result[{ edge.source, edge.destination }];
		}
		return result;
	}

	void compare_multisets(
		const std::map<EdgeKey, int>& expected,
		const std::map<EdgeKey, int>& actual,
		DynamicValidationReport& report,
		const char* missing_code,
		const char* extra_code,
		const char* subject) {
		std::set<EdgeKey> keys;
		for (const auto& entry : expected) {
			keys.insert(entry.first);
		}
		for (const auto& entry : actual) {
			keys.insert(entry.first);
		}
		for (const EdgeKey& edge : keys) {
			const auto expected_found = expected.find(edge);
			const auto actual_found = actual.find(edge);
			const int expected_count =
				expected_found == expected.end() ? 0 : expected_found->second;
			const int actual_count =
				actual_found == actual.end() ? 0 : actual_found->second;
			if (actual_count < expected_count) {
				std::ostringstream stream;
				stream << subject << ' ' << edge_text(edge) << " occurs "
					<< actual_count << " time(s); expected " << expected_count;
				add_error(report, missing_code, stream.str());
			}
			else if (actual_count > expected_count) {
				std::ostringstream stream;
				stream << subject << ' ' << edge_text(edge) << " occurs "
					<< actual_count << " time(s); expected " << expected_count;
				add_error(report, extra_code, stream.str());
			}
		}
	}

	void validate_original_edges(
		ClusterMappingValidationResult& result,
		const DecodeState& state) {
		std::map<EdgeKey, int> original_multiset;
		for (const OriginalEdge& edge : state.original_edges) {
			++original_multiset[{ edge.source_index, edge.destination_index }];
		}

		std::vector<std::vector<int>> adjacency(state.reserved.size());
		for (const ClusterMappingEdge& edge : result.mapping.expected_edges) {
			if (edge.source >= 0 &&
				edge.destination >= 0 &&
				edge.source < static_cast<int>(state.reserved.size()) &&
				edge.destination < static_cast<int>(state.reserved.size())) {
				adjacency[edge.source].push_back(edge.destination);
			}
		}

		std::unordered_map<int, int> root_by_original;
		for (std::size_t index = 0;
			index < result.mapping.provenance.size();
			++index) {
			const ClusterMappingNodeProvenance& provenance =
				result.mapping.provenance[index];
			if (!provenance.supplemental) {
				if (!root_by_original.emplace(
					provenance.original_index,
					static_cast<int>(index)).second) {
					std::ostringstream stream;
					stream << "original index " << provenance.original_index
						<< " has more than one non-supplemental expanded node";
					add_error(
						result.report,
						"CLUSTER_PROVENANCE_ROOT_DUPLICATE",
						stream.str());
				}
			}
		}

		std::vector<int> reachable_from_original(state.reserved.size(), 0);
		for (const auto& root_entry : root_by_original) {
			const int original = root_entry.first;
			const int root = root_entry.second;
			if (root < 0 ||
				root >= static_cast<int>(state.reserved.size())) {
				continue;
			}
			std::queue<int> work;
			reachable_from_original[root] = 1;
			work.push(root);
			while (!work.empty()) {
				const int source = work.front();
				work.pop();
				for (int destination : adjacency[source]) {
					if (destination < 0 ||
						destination >=
							static_cast<int>(result.mapping.provenance.size()) ||
						result.mapping.provenance[destination].original_index !=
							original ||
						reachable_from_original[destination]) {
						continue;
					}
					reachable_from_original[destination] = 1;
					work.push(destination);
				}
			}
		}

		std::map<EdgeKey, int> projected_multiset;
		for (const ClusterMappingEdge& edge :
			result.mapping.expected_edges) {
			if (edge.source < 0 ||
				edge.destination < 0 ||
				edge.source >=
					static_cast<int>(result.mapping.provenance.size()) ||
				edge.destination >=
					static_cast<int>(result.mapping.provenance.size())) {
				continue;
			}
			const ClusterMappingNodeProvenance& source =
				result.mapping.provenance[edge.source];
			const ClusterMappingNodeProvenance& destination =
				result.mapping.provenance[edge.destination];
			if (destination.supplemental) {
				continue;
			}
			++projected_multiset[
				{ source.original_index, destination.original_index }];
			if (!reachable_from_original[edge.source]) {
				std::ostringstream stream;
				stream << "expanded edge " << edge.source << " -> "
					<< edge.destination
					<< " is not connected to original source index "
					<< source.original_index << " through its supplemental chain";
				add_error(
					result.report,
					"CLUSTER_SUPPLEMENTAL_CONNECTIVITY",
					stream.str());
			}
		}

		compare_multisets(
			original_multiset,
			projected_multiset,
			result.report,
			"CLUSTER_ORIGINAL_EDGE_MISSING",
			"CLUSTER_ORIGINAL_EDGE_EXTRA",
			"projected original edge");
	}

	void validate_owner_weights_and_ls(
		const Env& env,
		ClusterMappingValidationResult& result,
		const DecodeState& state) {
		std::unordered_map<int, const TaskNode*> active_by_id;
		for (TaskNode* node : state.active) {
			if (node != nullptr) {
				active_by_id.emplace(node->op_num, node);
			}
		}
		std::unordered_map<int, int> owner_units;
		std::vector<int> decoded_pe_units(
			static_cast<std::size_t>(std::max(env.cgra_len, 0)), 0);
		for (std::size_t index = 0;
			index < result.mapping.owner.size();
			++index) {
			const int owner = result.mapping.owner[index];
			++owner_units[owner];
			if (index >= result.mapping.placements.size()) {
				continue;
			}
			const int pe = result.mapping.placements[index][1];
			if (valid_pe(env, pe)) {
				++decoded_pe_units[pe];
			}
		}
		for (const auto& active_entry : active_by_id) {
			const int actual = owner_units[active_entry.first];
			const int expected = active_entry.second->clusterWeight;
			if (actual != expected) {
				std::ostringstream stream;
				stream << "active cluster op " << active_entry.first
					<< " owns " << actual << " expanded unit(s), but clusterWeight is "
					<< expected;
				add_error(result.report, "CLUSTER_OWNER_WEIGHT", stream.str());
			}
		}
		for (const auto& owner_entry : owner_units) {
			if (active_by_id.find(owner_entry.first) == active_by_id.end()) {
				std::ostringstream stream;
				stream << "expanded nodes reference inactive owner "
					<< owner_entry.first;
				add_error(result.report, "CLUSTER_OWNER_INACTIVE", stream.str());
			}
		}

		for (std::size_t pe = 0;
			pe < decoded_pe_units.size();
			++pe) {
			const int units = decoded_pe_units[pe];
			if (units > env.upper) {
				std::ostringstream stream;
				stream << "decoded cluster mapping uses " << units
					<< " units on PE " << pe << " but capacity is " << env.upper;
				add_error(result.report, "CLUSTER_CAPACITY_EXCEEDED", stream.str());
			}
		}

		int load_type = -1;
		int store_type = -1;
		const auto load = env.myutil.dic_task_ch.find("loadi");
		const auto store = env.myutil.dic_task_ch.find("storei");
		if (load != env.myutil.dic_task_ch.end()) {
			load_type = load->second;
		}
		if (store != env.myutil.dic_task_ch.end()) {
			store_type = store->second;
		}
		for (std::size_t index = 0;
			index < state.reserved.size() &&
				index < result.mapping.provenance.size() &&
				index < result.mapping.placements.size();
			++index) {
			if (result.mapping.provenance[index].supplemental ||
				state.reserved[index] == nullptr) {
				continue;
			}
			const int type = state.reserved[index]->node_type;
			const int pe = result.mapping.placements[index][1];
			if ((type == load_type || type == store_type) &&
				(!valid_pe(env, pe) ||
					pe >= static_cast<int>(env.lspe.size()) ||
					env.lspe[pe] == 0)) {
				std::ostringstream stream;
				stream << "expanded load/store op " << index
					<< " is assigned to non-LS PE " << pe;
				add_error(result.report, "CLUSTER_LS_PLACEMENT", stream.str());
			}
		}
	}

	void validate_connections_and_paths(
		const Env& env,
		ClusterMappingValidationResult& result) {
		if (result.mapping.connections.size() !=
				result.mapping.full_paths.size() ||
			result.mapping.connections.size() !=
				result.mapping.connection_provenance.size()) {
			add_error(
				result.report,
				"CLUSTER_CONNECTION_VECTOR_SIZE",
				"connections, full_paths, and connection_provenance sizes differ");
		}

		compare_multisets(
			edge_multiset(result.mapping.expected_edges),
			edge_multiset(result.mapping.connections),
			result.report,
			"CLUSTER_CONNECTION_MISSING",
			"CLUSTER_CONNECTION_EXTRA",
			"decoded routed connection");

		std::unordered_map<int, std::vector<std::vector<int>>>
			route_graph_by_owner;
		const std::size_t route_count =
			std::min(
				result.mapping.connections.size(),
				result.mapping.full_paths.size());
		for (std::size_t index = 0; index < route_count; ++index) {
			const ClusterMappingEdge& connection =
				result.mapping.connections[index];
			const std::vector<int>& path =
				result.mapping.full_paths[index];
			if (index < result.mapping.connection_provenance.size()) {
				const ClusterMappingConnectionProvenance& provenance =
					result.mapping.connection_provenance[index];
				bool provenance_valid =
					provenance.active_route_index <
						env.routingNodePair.size() &&
					provenance.active_route_index <
						env.routingPath.size();
				if (provenance_valid) {
					const std::vector<int>& active_pair =
						env.routingNodePair[provenance.active_route_index];
					provenance_valid =
						active_pair.size() == 2 &&
						active_pair[0] == provenance.active_source &&
						active_pair[1] == provenance.active_destination &&
						env.routingPath[provenance.active_route_index] == path;
				}
				if (provenance_valid &&
					connection.source >= 0 &&
					connection.destination >= 0 &&
					connection.source <
						static_cast<int>(result.mapping.owner.size()) &&
					connection.destination <
						static_cast<int>(result.mapping.owner.size())) {
					provenance_valid =
						result.mapping.owner[connection.source] ==
							provenance.active_source &&
						result.mapping.owner[connection.destination] ==
							provenance.active_destination;
				}
				else {
					provenance_valid = false;
				}
				if (!provenance_valid) {
					std::ostringstream stream;
					stream << "connection[" << index
						<< "] does not match its active route provenance";
					add_error(
						result.report,
						"CLUSTER_CONNECTION_PROVENANCE",
						stream.str());
				}
			}
			if (connection.source < 0 ||
				connection.destination < 0 ||
				connection.source >=
					static_cast<int>(result.mapping.placements.size()) ||
				connection.destination >=
					static_cast<int>(result.mapping.placements.size())) {
				std::ostringstream stream;
				stream << "connection[" << index
					<< "] has an invalid expanded endpoint";
				add_error(result.report, "CLUSTER_CONNECTION_ENDPOINT", stream.str());
				continue;
			}
			if (path.size() < 2) {
				std::ostringstream stream;
				stream << "connection path " << index
					<< " has fewer than two PEs";
				add_error(result.report, "CLUSTER_PATH_SHAPE", stream.str());
				continue;
			}
			bool path_valid = true;
			for (int pe : path) {
				if (!valid_pe(env, pe)) {
					std::ostringstream stream;
					stream << "connection path " << index
						<< " contains invalid PE " << pe;
					add_error(result.report, "CLUSTER_PATH_PE", stream.str());
					path_valid = false;
				}
			}
			if (path.back() !=
				result.mapping.placements[connection.destination][1]) {
				std::ostringstream stream;
				stream << "connection " << connection.source << " -> "
					<< connection.destination << " ends at PE "
					<< path.back() << " instead of destination PE "
					<< result.mapping.placements[connection.destination][1];
				add_error(result.report, "CLUSTER_PATH_DESTINATION", stream.str());
			}
			if (!path_valid ||
				env.cgra_type.size() !=
					static_cast<std::size_t>(env.cgra_len)) {
				continue;
			}

			const int owner =
				result.mapping.owner[connection.source];
			std::vector<std::vector<int>>& adjacency =
				route_graph_by_owner[owner];
			if (adjacency.empty()) {
				adjacency.resize(
					static_cast<std::size_t>(std::max(env.cgra_len, 0)));
			}
			for (std::size_t hop = 1; hop < path.size(); ++hop) {
				const int from = path[hop - 1];
				const int to = path[hop];
				if (from < 0 ||
					from >= static_cast<int>(env.cgra_type.size()) ||
					to < 0 ||
					to >= static_cast<int>(env.cgra_type[from].size())) {
					continue;
				}
				if (env.cgra_type[from][to] >= MAXPENALTY) {
					std::ostringstream stream;
					stream << "connection " << connection.source << " -> "
						<< connection.destination
						<< " uses disconnected hop " << from << " -> " << to;
					add_error(result.report, "CLUSTER_PATH_HOP", stream.str());
				}
				adjacency[from].push_back(to);
			}
		}

		for (const auto& owner_graph : route_graph_by_owner) {
			const int owner = owner_graph.first;
			if (!has_mapping_row(env, owner) ||
				!valid_pe(env, env.op_mapping_list[owner][1])) {
				continue;
			}
			std::vector<int> reachable(
				static_cast<std::size_t>(env.cgra_len), 0);
			std::queue<int> work;
			const int source_pe = env.op_mapping_list[owner][1];
			reachable[source_pe] = 1;
			work.push(source_pe);
			while (!work.empty()) {
				const int from = work.front();
				work.pop();
				for (int to : owner_graph.second[from]) {
					if (!reachable[to]) {
						reachable[to] = 1;
						work.push(to);
					}
				}
			}
			for (std::size_t index = 0; index < route_count; ++index) {
				const ClusterMappingEdge& connection =
					result.mapping.connections[index];
				if (connection.source < 0 ||
					connection.source >=
						static_cast<int>(result.mapping.owner.size()) ||
					result.mapping.owner[connection.source] != owner ||
					result.mapping.full_paths[index].empty()) {
					continue;
				}
				const int first = result.mapping.full_paths[index].front();
				if (valid_pe(env, first) && !reachable[first]) {
					std::ostringstream stream;
					stream << "connection path " << index << " starts at PE "
						<< first << " outside owner " << owner
						<< "'s reachable route network";
					add_error(
						result.report,
						"CLUSTER_PATH_ORIGIN_REACHABILITY",
						stream.str());
				}
				const int destination =
					result.mapping.placements[
						connection.destination][1];
				if (valid_pe(env, destination) &&
					!reachable[destination]) {
					std::ostringstream stream;
					stream << "owner " << owner
						<< " route network cannot reach decoded connection "
						<< connection.source << " -> "
						<< connection.destination;
					add_error(
						result.report,
						"CLUSTER_PATH_REACHABILITY",
						stream.str());
				}
			}
		}
	}

	void validate_value_shapes(
		ClusterMappingValidationResult& result,
		const DecodeState& state) {
		const std::size_t size = state.reserved.size();
		if (result.mapping.placements.size() != size ||
			result.mapping.imm.size() != size ||
			result.mapping.finalop.size() != size ||
			result.mapping.owner.size() != size ||
			result.mapping.provenance.size() != size) {
			add_error(
				result.report,
				"CLUSTER_DECODE_VECTOR_SIZE",
				"decoded placement, imm, finalop, owner, and provenance vectors differ in size");
		}
		for (std::size_t index = 0;
			index < result.mapping.finalop.size();
			++index) {
			if (result.mapping.finalop[index] !=
				static_cast<int>(index)) {
				add_error(
					result.report,
					"CLUSTER_FINAL_OP_IDS",
					"decoded finalop is not the identity permutation");
				break;
			}
		}

		const std::set<int> original_ids(
			result.mapping.ori.begin(),
			result.mapping.ori.end());
		if (original_ids.size() != result.mapping.ori.size()) {
			add_error(
				result.report,
				"CLUSTER_ORI_IDS",
				"sc.ori contains duplicate operation IDs");
		}
		const std::set<int> intermediate_ids(
			result.mapping.imm.begin(),
			result.mapping.imm.end());
		if (intermediate_ids.size() != result.mapping.imm.size()) {
			add_error(
				result.report,
				"CLUSTER_IMM_IDS",
				"decoded imm contains duplicate operation IDs");
		}
		for (int original_id : original_ids) {
			if (intermediate_ids.find(original_id) ==
				intermediate_ids.end()) {
				std::ostringstream stream;
				stream << "original operation ID " << original_id
					<< " is absent from decoded imm";
				add_error(
					result.report,
					"CLUSTER_ORI_NOT_IN_IMM",
					stream.str());
			}
		}
		const int max_original_id =
			original_ids.empty()
				? std::numeric_limits<int>::min()
				: *original_ids.rbegin();
		const std::size_t provenance_count =
			std::min(
				result.mapping.imm.size(),
				result.mapping.provenance.size());
		for (std::size_t index = 0;
			index < provenance_count;
			++index) {
			const ClusterMappingNodeProvenance& provenance =
				result.mapping.provenance[index];
			if (provenance.supplemental) {
				if (result.mapping.imm[index] <= max_original_id) {
					std::ostringstream stream;
					stream << "supplemental decoded op " << index
						<< " reuses original ID "
						<< result.mapping.imm[index];
					add_error(
						result.report,
						"CLUSTER_SUPPLEMENTAL_IMM_ID",
						stream.str());
				}
			}
			else if (result.mapping.imm[index] != provenance.original_op) {
				std::ostringstream stream;
				stream << "original decoded op " << index << " stores imm ID "
					<< result.mapping.imm[index]
					<< " but provenance identifies "
					<< provenance.original_op;
				add_error(
					result.report,
					"CLUSTER_ORIGINAL_IMM_ID",
					stream.str());
			}
		}
	}

	void decode_and_validate(
		const Env& env,
		ClusterMappingValidationResult& result) {
		if (env.useCluster != 1) {
			add_error(
				result.report,
				"CLUSTER_MODE_DISABLED",
				"cluster validator requires env.useCluster == 1");
		}

		const std::size_t reserved_count = env.sc.reservedNode.size();
		const bool decode_shapes_valid =
			reserved_count > 0 &&
			env.sc.ori.size() == reserved_count &&
			env.sc.clusters.size() == reserved_count &&
			env.sc.residesCluster.size() == reserved_count &&
			!env.opnodes_list.empty();

		DecodeState state;
		prepare_clones(env, result, state);
		if (!decode_shapes_valid ||
			state.reserved.empty() ||
			state.active.empty()) {
			return;
		}
		decode_supplemental_nodes(env, result, state);
		build_placements(env, result, state);
		build_expected_edges(result, state);
		build_connections(env, result, state);
		validate_value_shapes(result, state);
		validate_original_edges(result, state);
		validate_owner_weights_and_ls(env, result, state);
		validate_connections_and_paths(env, result);
	}

	bool value_shapes_writable(
		const ClusterMappingValue& value,
		std::string& error) {
		const std::size_t size = value.placements.size();
		if (value.imm.size() != size ||
			value.finalop.size() != size ||
			value.owner.size() != size ||
			value.provenance.size() != size) {
			error =
				"decoded cluster mapping vectors have inconsistent sizes";
			return false;
		}
		if (value.connections.size() != value.full_paths.size()) {
			error = "decoded connections and full_paths have inconsistent sizes";
			return false;
		}
		for (std::size_t index = 0;
			index < value.connections.size();
			++index) {
			const ClusterMappingEdge& edge = value.connections[index];
			if (edge.source < 0 ||
				edge.source >= static_cast<int>(size) ||
				edge.destination < 0 ||
				edge.destination >= static_cast<int>(size) ||
				value.full_paths[index].empty()) {
				std::ostringstream stream;
				stream << "decoded connection " << index
					<< " cannot be serialized";
				error = stream.str();
				return false;
			}
		}
		return true;
	}

	void write_integer_vector(
		std::ostream& output,
		const std::vector<int>& values) {
		output << '[';
		for (int value : values) {
			output << ' ' << value;
		}
		output << "]\n";
	}

	void write_compressed_paths(
		std::ostream& output,
		const ClusterMappingValue& value) {
		std::vector<std::vector<int>> route_alias(value.finalop.size());
		output << '[';
		for (std::size_t index = 0;
			index < value.full_paths.size();
			++index) {
			const std::vector<int>& path = value.full_paths[index];
			const int source = value.connections[index].source;
			std::vector<int>& aliases =
				route_alias[static_cast<std::size_t>(source)];
			output << '[';
			int shared_prefix = 1;
			for (std::size_t hop = 0; hop < path.size(); ++hop) {
				if (hop + 1 < path.size()) {
					int current_is_shared = 0;
					if (shared_prefix == 1 &&
						contains_value(aliases, path[hop])) {
						current_is_shared = 1;
					}
					if (current_is_shared == 0) {
						shared_prefix = 0;
					}
					if (shared_prefix == 1) {
						if (hop + 2 < path.size()) {
							if (!contains_value(aliases, path[hop + 1])) {
								shared_prefix = 0;
							}
						}
						else {
							shared_prefix = 0;
						}
					}
					if (shared_prefix == 0) {
						output << path[hop] << ", ";
					}
					if (!contains_value(aliases, path[hop])) {
						aliases.push_back(path[hop]);
					}
				}
				else {
					output << path[hop];
				}
			}
			output << ']';
			if (index + 1 < value.full_paths.size()) {
				output << ", ";
			}
		}
		output << "]\n";
	}
}

ClusterMappingValidationResult validateClusterMapping(const Env& env) {
	ClusterMappingValidationResult result;
	if (env.use_router) {
		add_error(result.report, "ROUTER_CLUSTER", "router mappings require ordinary non-cluster mode");
		return result;
	}
	try {
		result.report = validateDynamicMapping(env);
		decode_and_validate(env, result);
	}
	catch (const std::exception& exception) {
		add_error(
			result.report,
			"CLUSTER_VALIDATOR_EXCEPTION",
			std::string("cluster validation raised an exception: ") +
				exception.what());
	}
	catch (...) {
		add_error(
			result.report,
			"CLUSTER_VALIDATOR_EXCEPTION",
			"cluster validation raised an unknown exception");
	}
	return result;
}

bool writeClusterMapping(
	const Env& env,
	const ClusterMappingValue& value,
	std::string* error_message) {
	try {
		std::string shape_error;
		if (!value_shapes_writable(value, shape_error)) {
			if (error_message != nullptr) {
				*error_message = shape_error;
			}
			return false;
		}

		std::ostringstream serialized;
		serialized << "Dumping mapping results!\n";
		serialized << "placement results!\n";
		serialized << '[';
		for (std::size_t index = 0;
			index < value.placements.size();
			++index) {
			serialized << "[ " << value.placements[index][0] << ' '
				<< value.placements[index][1] << ']';
			if (index + 1 == value.placements.size()) {
				serialized << "]\n";
			}
			else {
				serialized << '\n';
			}
		}
		if (value.placements.empty()) {
			serialized << "]\n";
		}

		serialized << "original ops!\n";
		write_integer_vector(serialized, value.ori);
		serialized << "fanout reduced ops!\n";
		write_integer_vector(serialized, value.imm);
		serialized << "final processing ops!\n";
		write_integer_vector(serialized, value.finalop);

		serialized << "connections!\n";
		serialized << '[';
		for (std::size_t index = 0;
			index < value.connections.size();
			++index) {
			serialized << '[' << value.connections[index].source << ", "
				<< value.connections[index].destination << ']';
			if (index + 1 < value.connections.size()) {
				serialized << ", ";
			}
		}
		serialized << "]\n";

		serialized << "connection paths!\n";
		write_compressed_paths(serialized, value);
		serialized << "mapping dumped over!\n";

		const std::string output_path = env.parse_file + ".cluster.map";
		std::ofstream output(output_path, std::ios::out | std::ios::trunc);
		if (!output.is_open()) {
			if (error_message != nullptr) {
				*error_message = "cannot open " + output_path;
			}
			return false;
		}
		output << serialized.str();
		output.flush();
		if (!output.good()) {
			if (error_message != nullptr) {
				*error_message = "failed while writing " + output_path;
			}
			return false;
		}
		return true;
	}
	catch (const std::exception& exception) {
		if (error_message != nullptr) {
			*error_message =
				std::string("cluster mapping writer raised an exception: ") +
				exception.what();
		}
		return false;
	}
	catch (...) {
		if (error_message != nullptr) {
			*error_message =
				"cluster mapping writer raised an unknown exception";
		}
		return false;
	}
}
