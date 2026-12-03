#include "dynamic_mapping_validator.h"

#include "montecarlo.h"
#include "router_validation.h"

#include <algorithm>
#include <map>
#include <ostream>
#include <queue>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace {
	using Edge = std::pair<int, int>;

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

	std::string edge_text(const Edge& edge) {
		std::ostringstream stream;
		stream << edge.first << " -> " << edge.second;
		return stream.str();
	}

	bool valid_pe(const Env& env, int pe) {
		return pe >= 0 && pe < env.cgra_len;
	}

	bool valid_mapping_row(const std::vector<int>& row) {
		return row.size() >= 2;
	}
}

bool DynamicValidationReport::ok() const {
	return std::none_of(
		issues.begin(),
		issues.end(),
		[](const DynamicValidationIssue& issue) {
			return issue.severity == DynamicValidationSeverity::error;
		});
}

DynamicValidationReport validateDynamicMapping(const Env& env) {
	DynamicValidationReport report;

	if (env.II != 1) {
		add_error(report, "UNSUPPORTED_II", "dynamic validator only accepts II == 1");
	}
	if (env.cgra_len <= 0) {
		add_error(report, "CGRA_SIZE", "cgra_len must be positive");
	}
	if (env.upper <= 0) {
		add_error(report, "PE_CAPACITY", "upper must be positive");
	}
	if (env.num_nodes < 0) {
		add_error(report, "NODE_COUNT", "num_nodes must not be negative");
	}
	if (env.current_node != env.num_nodes) {
		std::ostringstream stream;
		stream << "mapping stopped at node " << env.current_node << " of " << env.num_nodes;
		add_error(report, "INCOMPLETE_MAPPING", stream.str());
	}
	if (env.current_II != 0) {
		std::ostringstream stream;
		stream << "current_II is " << env.current_II << "; dynamic mapping requires slot 0";
		add_error(report, "CURRENT_TIME_SLOT", stream.str());
	}
	if (env.routing_penalty <= 0) {
		add_error(report, "FAILED_STATE", "routing_penalty does not describe a successful final state");
	}
	if (env.opnodes_list.size() != static_cast<std::size_t>(env.num_nodes)) {
		std::ostringstream stream;
		stream << "opnodes_list has " << env.opnodes_list.size()
			<< " entries but num_nodes is " << env.num_nodes;
		add_error(report, "NODE_VECTOR_SIZE", stream.str());
	}
	const std::size_t active_mapping_rows =
		static_cast<std::size_t>(std::max(env.num_nodes, 0));
	const bool placement_vector_size_valid =
		env.useCluster != 0
			? env.op_mapping_list.size() >= active_mapping_rows
			: env.op_mapping_list.size() == active_mapping_rows;
	if (!placement_vector_size_valid) {
		std::ostringstream stream;
		stream << "op_mapping_list has " << env.op_mapping_list.size()
			<< " entries but "
			<< (env.useCluster != 0 ? "must cover at least " : "expected ")
			<< env.num_nodes << " active nodes";
		add_error(report, "PLACEMENT_VECTOR_SIZE", stream.str());
	}
	if (env.useCluster != 0 && env.op_mapping_list.size() > active_mapping_rows) {
		for (std::size_t index = active_mapping_rows;
			index < env.op_mapping_list.size();
			++index) {
			const std::vector<int>& mapping = env.op_mapping_list[index];
			if (!valid_mapping_row(mapping) || mapping[0] != -1 || mapping[1] != -1) {
				std::ostringstream stream;
				stream << "inactive cluster backing row " << index
					<< " contains a placement";
				add_error(report, "INACTIVE_CLUSTER_PLACEMENT", stream.str());
			}
		}
	}
	if (env.useCluster == 0) {
		if (env.finalop.size() != static_cast<std::size_t>(env.num_nodes)) {
			add_error(report, "FINAL_OP_VECTOR_SIZE", "finalop size does not match num_nodes");
		}
		else {
			std::set<int> final_ids(env.finalop.begin(), env.finalop.end());
			bool final_ids_valid =
				final_ids.size() == static_cast<std::size_t>(env.num_nodes);
			for (int op_id = 0; final_ids_valid && op_id < env.num_nodes; ++op_id) {
				final_ids_valid = final_ids.find(op_id) != final_ids.end();
			}
			if (!final_ids_valid) {
				add_error(report, "FINAL_OP_IDS", "finalop is not a permutation of active op IDs");
			}
		}
		if (env.immop.size() != static_cast<std::size_t>(env.num_nodes)) {
			add_error(report, "IMM_OP_VECTOR_SIZE", "immop size does not match num_nodes");
		}
	}

	bool cgra_shape_valid =
		env.cgra_len > 0 &&
		env.cgra_type.size() == static_cast<std::size_t>(env.cgra_len);
	if (!cgra_shape_valid) {
		add_error(report, "CGRA_MATRIX_ROWS", "cgra_type row count does not match cgra_len");
	}
	else {
		for (std::size_t row = 0; row < env.cgra_type.size(); ++row) {
			if (env.cgra_type[row].size() != static_cast<std::size_t>(env.cgra_len)) {
				std::ostringstream stream;
				stream << "cgra_type row " << row << " is not cgra_len wide";
				add_error(report, "CGRA_MATRIX_COLUMNS", stream.str());
				cgra_shape_valid = false;
			}
		}
	}

	if (cgra_shape_valid) {
		if (env.connectionPEs.size() != static_cast<std::size_t>(env.cgra_len)) {
			add_error(report, "CONNECTION_CACHE_ROWS", "connectionPEs row count does not match cgra_len");
		}
		else {
			for (int from = 0; from < env.cgra_len; ++from) {
				std::set<int> expected;
				for (int to = 0; to < env.cgra_len; ++to) {
					if (env.cgra_type[from][to] < MAXPENALTY) {
						expected.insert(to);
					}
				}
				const std::set<int> actual(
					env.connectionPEs[from].begin(),
					env.connectionPEs[from].end());
				if (actual != expected ||
					actual.size() != env.connectionPEs[from].size()) {
					std::ostringstream stream;
					stream << "connectionPEs[" << from
						<< "] is stale, incomplete, or contains duplicates";
					add_error(report, "CONNECTION_CACHE_CONTENT", stream.str());
				}
			}
		}
	}

	if (env.lspe.size() != static_cast<std::size_t>(std::max(env.cgra_len, 0))) {
		add_error(report, "LSPE_SIZE", "lspe size does not match cgra_len");
	}

	bool occupancy_shape_valid =
		env.cgra_len > 0 &&
		env.pe_mapping_list.size() == static_cast<std::size_t>(env.cgra_len);
	if (!occupancy_shape_valid) {
		add_error(report, "OCCUPANCY_ROWS", "pe_mapping_list row count does not match cgra_len");
	}
	else {
		for (std::size_t pe = 0; pe < env.pe_mapping_list.size(); ++pe) {
			if (env.pe_mapping_list[pe].size() != 1) {
				std::ostringstream stream;
				stream << "PE " << pe << " has " << env.pe_mapping_list[pe].size()
					<< " time slots; dynamic validator requires exactly one";
				add_error(report, "OCCUPANCY_COLUMNS", stream.str());
				occupancy_shape_valid = false;
			}
		}
	}

	std::unordered_map<int, const TaskNode*> nodes_by_id;
	std::unordered_set<const TaskNode*> active_nodes;
	std::unordered_set<int> known_node_types;
	for (const auto& entry : env.myutil.dic_task_ch) {
		known_node_types.insert(entry.second);
	}

	int load_type = -1;
	int store_type = -1;
	int route_type = -1;
	const auto load_iter = env.myutil.dic_task_ch.find("loadi");
	const auto store_iter = env.myutil.dic_task_ch.find("storei");
	const auto route_iter = env.myutil.dic_task_ch.find("route");
	if (load_iter != env.myutil.dic_task_ch.end()) {
		load_type = load_iter->second;
	}
	if (store_iter != env.myutil.dic_task_ch.end()) {
		store_type = store_iter->second;
	}
	if (route_iter != env.myutil.dic_task_ch.end()) {
		route_type = route_iter->second;
	}

	for (std::size_t index = 0; index < env.opnodes_list.size(); ++index) {
		const TaskNode* node = env.opnodes_list[index];
		if (node == nullptr) {
			std::ostringstream stream;
			stream << "opnodes_list[" << index << "] is null";
			add_error(report, "NULL_NODE", stream.str());
			continue;
		}
		active_nodes.insert(node);
		if (!nodes_by_id.emplace(node->op_num, node).second) {
			std::ostringstream stream;
			stream << "duplicate op_num " << node->op_num;
			add_error(report, "DUPLICATE_OP_ID", stream.str());
		}
		if (node->op_num < 0 || node->op_num >= env.num_nodes) {
			std::ostringstream stream;
			stream << "op_num " << node->op_num << " is outside [0, " << env.num_nodes << ')';
			add_error(report, "OP_ID_RANGE", stream.str());
		}
		if (node->name != node->op_num) {
			std::ostringstream stream;
			stream << "node name " << node->name << " differs from op_num " << node->op_num;
			add_error(report, "OP_NAME_MISMATCH", stream.str());
		}
		if (node->clusterWeight <= 0) {
			std::ostringstream stream;
			stream << "op " << node->op_num << " has non-positive clusterWeight";
			add_error(report, "OP_WEIGHT", stream.str());
		}
		if (known_node_types.find(node->node_type) == known_node_types.end()) {
			std::ostringstream stream;
			stream << "op " << node->op_num << " has unknown node_type " << node->node_type;
			add_error(report, "OP_TYPE", stream.str());
		}
	}

	report.recomputed_pe_units.assign(static_cast<std::size_t>(std::max(env.cgra_len, 0)), 0);
	std::unordered_map<int, int> mapped_pe_by_op;

	for (const auto& entry : nodes_by_id) {
		const int op_id = entry.first;
		const TaskNode* node = entry.second;
		if (op_id < 0 || op_id >= static_cast<int>(env.op_mapping_list.size())) {
			continue;
		}
		const std::vector<int>& mapping = env.op_mapping_list[op_id];
		if (!valid_mapping_row(mapping)) {
			std::ostringstream stream;
			stream << "placement row for op " << op_id << " has fewer than two fields";
			add_error(report, "PLACEMENT_ROW", stream.str());
			continue;
		}
		if (mapping[0] != 0) {
			std::ostringstream stream;
			stream << "op " << op_id << " is assigned to time slot " << mapping[0]
				<< "; dynamic validator requires slot 0";
			add_error(report, "PLACEMENT_TIME", stream.str());
		}
		const int pe = mapping[1];
		if (!valid_pe(env, pe)) {
			std::ostringstream stream;
			stream << "op " << op_id << " is assigned to invalid PE " << pe;
			add_error(report, "PLACEMENT_PE", stream.str());
			continue;
		}
		mapped_pe_by_op[op_id] = pe;
		if (node->clusterWeight > 0) {
			report.recomputed_pe_units[pe] += node->clusterWeight;
		}
		if ((node->node_type == load_type || node->node_type == store_type) &&
			(pe >= static_cast<int>(env.lspe.size()) || env.lspe[pe] == 0)) {
			std::ostringstream stream;
			stream << "load/store op " << op_id << " is assigned to non-LS PE " << pe;
			add_error(report, "LS_PLACEMENT", stream.str());
		}
	}

	std::map<Edge, int> child_edges;
	std::map<Edge, int> parent_edges;
	for (const TaskNode* node : active_nodes) {
		if (node == nullptr) {
			continue;
		}
		for (const TaskNode* child : node->child_nodes) {
			if (child == nullptr || active_nodes.find(child) == active_nodes.end()) {
				std::ostringstream stream;
				stream << "op " << node->op_num << " has a child outside the active graph";
				add_error(report, "CHILD_POINTER", stream.str());
				continue;
			}
			++child_edges[{ node->op_num, child->op_num }];
		}
		for (const TaskNode* parent : node->parent_nodes) {
			if (parent == nullptr || active_nodes.find(parent) == active_nodes.end()) {
				std::ostringstream stream;
				stream << "op " << node->op_num << " has a parent outside the active graph";
				add_error(report, "PARENT_POINTER", stream.str());
				continue;
			}
			++parent_edges[{ parent->op_num, node->op_num }];
		}
	}
	if (child_edges != parent_edges) {
		add_error(report, "EDGE_BIDIRECTIONAL_METADATA", "child_nodes and parent_nodes describe different edge multisets");
	}

	std::set<Edge> unique_edges;
	for (const auto& entry : child_edges) {
		unique_edges.insert(entry.first);
	}
	if (env.useCluster == 0) {
		for (const TaskNode* node : active_nodes) {
			if (node != nullptr &&
				node->total_unique_edges != static_cast<int>(unique_edges.size())) {
				std::ostringstream stream;
				stream << "op " << node->op_num << " stores total_unique_edges="
					<< node->total_unique_edges << " but graph contains " << unique_edges.size();
				add_error(report, "UNIQUE_EDGE_COUNT", stream.str());
			}
		}
	}

	if (env.routingNodePair.size() != env.routingPath.size()) {
		std::ostringstream stream;
		stream << "routingNodePair has " << env.routingNodePair.size()
			<< " entries while routingPath has " << env.routingPath.size();
		add_error(report, "ROUTE_VECTOR_SIZE", stream.str());
	}

	std::map<Edge, int> routed_edges;
	std::unordered_map<int, std::vector<std::vector<int>>> route_graph_by_source;
	std::unordered_map<int, std::vector<std::size_t>> route_indices_by_source;
	std::unordered_set<int> internal_route_pes;
	const std::size_t route_record_count =
		std::min(env.routingNodePair.size(), env.routingPath.size());

	for (std::size_t index = 0; index < route_record_count; ++index) {
		const std::vector<int>& pair = env.routingNodePair[index];
		const std::vector<int>& path = env.routingPath[index];
		if (pair.size() != 2) {
			std::ostringstream stream;
			stream << "routingNodePair[" << index << "] must contain exactly two op IDs";
			add_error(report, "ROUTE_PAIR_SHAPE", stream.str());
			continue;
		}
		const Edge edge{ pair[0], pair[1] };
		++routed_edges[edge];
		route_indices_by_source[edge.first].push_back(index);
		if (unique_edges.find(edge) == unique_edges.end()) {
			add_error(report, "EXTRA_ROUTE_EDGE", "route record is not a DFG edge: " + edge_text(edge));
		}
		if (path.size() < 2) {
			std::ostringstream stream;
			stream << "routingPath[" << index << "] has fewer than two PEs";
			add_error(report, "ROUTE_PATH_SHAPE", stream.str());
			continue;
		}

		bool path_pe_valid = true;
		// Dedicated routers have their own node space and resource ledger.
		// The independent router validator below checks both fixed and router paths.
		if (env.use_router) continue;
		for (int pe : path) {
			if (!valid_pe(env, pe)) {
				std::ostringstream stream;
				stream << "routingPath[" << index << "] contains invalid PE " << pe;
				add_error(report, "ROUTE_PE_RANGE", stream.str());
				path_pe_valid = false;
			}
		}

		const auto src_mapping = mapped_pe_by_op.find(edge.first);
		const auto dst_mapping = mapped_pe_by_op.find(edge.second);
		if (dst_mapping == mapped_pe_by_op.end()) {
			add_error(report, "ROUTE_DEST_UNMAPPED", "route destination is not mapped: " + edge_text(edge));
		}
		else if (path.back() != dst_mapping->second) {
			std::ostringstream stream;
			stream << "route " << edge_text(edge) << " ends at PE " << path.back()
				<< " but destination is mapped to PE " << dst_mapping->second;
			add_error(report, "ROUTE_DESTINATION", stream.str());
		}

		if (path_pe_valid && cgra_shape_valid) {
			std::vector<std::vector<int>>& adjacency = route_graph_by_source[edge.first];
			if (adjacency.empty()) {
				adjacency.resize(static_cast<std::size_t>(env.cgra_len));
			}
			for (std::size_t hop = 1; hop < path.size(); ++hop) {
				const int from = path[hop - 1];
				const int to = path[hop];
				if (env.cgra_type[from][to] >= MAXPENALTY) {
					std::ostringstream stream;
					stream << "route " << edge_text(edge) << " uses disconnected hop "
						<< from << " -> " << to;
					add_error(report, "ROUTE_HOP", stream.str());
				}
				adjacency[from].push_back(to);
			}
			if (src_mapping != mapped_pe_by_op.end() && dst_mapping != mapped_pe_by_op.end()) {
				for (int pe : path) {
					if (pe != src_mapping->second && pe != dst_mapping->second) {
						internal_route_pes.insert(pe);
					}
				}
			}
		}
	}

	for (const Edge& edge : unique_edges) {
		const auto routed = routed_edges.find(edge);
		if (routed == routed_edges.end()) {
			add_error(report, "MISSING_ROUTE_EDGE", "missing route record for DFG edge " + edge_text(edge));
		}
		else if (routed->second != 1) {
			std::ostringstream stream;
			stream << "DFG edge " << edge_text(edge) << " has " << routed->second
				<< " route records; expected one unique-pair record";
			add_error(report, "DUPLICATE_ROUTE_EDGE", stream.str());
		}
	}

	for (const auto& source_graph : route_graph_by_source) {
		const int source_op = source_graph.first;
		const auto source_mapping = mapped_pe_by_op.find(source_op);
		if (source_mapping == mapped_pe_by_op.end() || !valid_pe(env, source_mapping->second)) {
			continue;
		}
		std::vector<int> reachable(static_cast<std::size_t>(env.cgra_len), 0);
		std::queue<int> work;
		reachable[source_mapping->second] = 1;
		work.push(source_mapping->second);
		while (!work.empty()) {
			const int from = work.front();
			work.pop();
			for (int to : source_graph.second[from]) {
				if (!reachable[to]) {
					reachable[to] = 1;
					work.push(to);
				}
			}
		}
		for (const Edge& edge : unique_edges) {
			if (edge.first != source_op) {
				continue;
			}
			const auto destination_mapping = mapped_pe_by_op.find(edge.second);
			if (destination_mapping != mapped_pe_by_op.end() &&
				valid_pe(env, destination_mapping->second) &&
				!reachable[destination_mapping->second]) {
				add_error(report, "ROUTE_REACHABILITY", "source route network cannot reach " + edge_text(edge));
			}
		}
		const auto route_indices = route_indices_by_source.find(source_op);
		if (route_indices != route_indices_by_source.end()) {
			for (std::size_t index : route_indices->second) {
				const std::vector<int>& path = env.routingPath[index];
				if (!path.empty() && valid_pe(env, path.front()) && !reachable[path.front()]) {
					std::ostringstream stream;
					stream << "routingPath[" << index << "] starts at PE " << path.front()
						<< " outside the reachable network of source op " << source_op;
					add_error(report, "ROUTE_ORIGIN_REACHABILITY", stream.str());
				}
			}
		}
		const auto alias_iter = env.alias.find(source_op);
		if (alias_iter != env.alias.end()) {
			for (int pe : alias_iter->second) {
				if (!valid_pe(env, pe)) {
					std::ostringstream stream;
					stream << "alias for source op " << source_op << " contains invalid PE " << pe;
					add_error(report, "ALIAS_PE", stream.str());
				}
				else if (!reachable[pe]) {
					std::ostringstream stream;
					stream << "alias PE " << pe << " is disconnected from source op " << source_op;
					add_error(report, "ALIAS_REACHABILITY", stream.str());
				}
			}
		}
	}
	for (const auto& alias_entry : env.alias) {
		if (nodes_by_id.find(alias_entry.first) == nodes_by_id.end()) {
			std::ostringstream stream;
			stream << "alias references inactive source op " << alias_entry.first;
			add_error(report, "ALIAS_SOURCE", stream.str());
		}
	}

	if (env.addedRoute.size() != env.route_mapping_list.size()) {
		std::ostringstream stream;
		stream << "addedRoute has " << env.addedRoute.size()
			<< " entries while route_mapping_list has " << env.route_mapping_list.size();
		add_error(report, "ROUTE_NODE_VECTOR_SIZE", stream.str());
	}
	if (env.current_routepe.size() != env.addedRoute.size()) {
		add_error(report, "ROUTE_PE_LEDGER_SIZE", "current_routepe size does not match addedRoute");
	}
	if (env.current_routepair.size() != env.addedRoute.size()) {
		add_error(report, "ROUTE_PAIR_LEDGER_SIZE", "current_routepair size does not match addedRoute");
	}

	const std::size_t route_node_count =
		std::min(env.addedRoute.size(), env.route_mapping_list.size());
	for (std::size_t index = 0; index < route_node_count; ++index) {
		const std::shared_ptr<TaskNode>& route_node = env.addedRoute[index];
		if (route_node == nullptr) {
			std::ostringstream stream;
			stream << "addedRoute[" << index << "] is null";
			add_error(report, "NULL_ROUTE_NODE", stream.str());
			continue;
		}
		if (route_node->op_num != env.num_nodes + static_cast<int>(index) ||
			route_node->name != route_node->op_num) {
			std::ostringstream stream;
			stream << "route node " << index << " has inconsistent synthetic ID";
			add_error(report, "ROUTE_NODE_ID", stream.str());
		}
		if (route_type >= 0 && route_node->node_type != route_type) {
			std::ostringstream stream;
			stream << "route node " << route_node->op_num << " has node_type "
				<< route_node->node_type << " instead of route type " << route_type;
			add_error(report, "ROUTE_NODE_TYPE", stream.str());
		}
		if (route_node->clusterWeight <= 0) {
			std::ostringstream stream;
			stream << "route node " << route_node->op_num << " has non-positive weight";
			add_error(report, "ROUTE_NODE_WEIGHT", stream.str());
		}

		const std::vector<int>& mapping = env.route_mapping_list[index];
		if (!valid_mapping_row(mapping)) {
			std::ostringstream stream;
			stream << "route mapping row " << index << " has fewer than two fields";
			add_error(report, "ROUTE_NODE_MAPPING", stream.str());
			continue;
		}
		if (mapping[0] != 0) {
			std::ostringstream stream;
			stream << "route node " << route_node->op_num << " is not in dynamic slot 0";
			add_error(report, "ROUTE_NODE_TIME", stream.str());
		}
		const int pe = mapping[1];
		if (!valid_pe(env, pe)) {
			std::ostringstream stream;
			stream << "route node " << route_node->op_num << " is assigned to invalid PE " << pe;
			add_error(report, "ROUTE_NODE_PE", stream.str());
			continue;
		}
		report.recomputed_pe_units[pe] += route_node->clusterWeight;
		if (index < env.current_routepe.size() && env.current_routepe[index] != pe) {
			std::ostringstream stream;
			stream << "route node " << route_node->op_num
				<< " disagrees with current_routepe ledger";
			add_error(report, "ROUTE_PE_LEDGER", stream.str());
		}
		if (internal_route_pes.find(pe) == internal_route_pes.end()) {
			std::ostringstream stream;
			stream << "route node " << route_node->op_num
				<< " occupies PE " << pe << " that is not internal to any recorded path";
			add_warning(report, "ROUTE_NODE_UNATTRIBUTED", stream.str());
		}
	}

	for (std::size_t index = 0; index < env.current_routepair.size(); ++index) {
		const std::vector<int>& pair = env.current_routepair[index];
		if (pair.size() != 2 || !valid_pe(env, pair[0]) || !valid_pe(env, pair[1])) {
			std::ostringstream stream;
			stream << "current_routepair[" << index << "] is malformed";
			add_error(report, "ROUTE_PAIR_LEDGER", stream.str());
		}
	}

	if (occupancy_shape_valid) {
		int max_units = 0;
		for (int pe = 0; pe < env.cgra_len; ++pe) {
			const int units = report.recomputed_pe_units[pe];
			max_units = std::max(max_units, units);
			if (units > env.upper) {
				std::ostringstream stream;
				stream << "PE " << pe << " uses " << units
					<< " units but capacity is " << env.upper;
				add_error(report, "CAPACITY_EXCEEDED", stream.str());
			}
			const int expected_stored = units == 0 ? -1 : units - 1;
			const int actual_stored = env.pe_mapping_list[pe][0];
			if (actual_stored != expected_stored) {
				std::ostringstream stream;
				stream << "PE " << pe << " stores occupancy " << actual_stored
					<< " but recomputed value is " << expected_stored;
				add_error(report, "OCCUPANCY_MISMATCH", stream.str());
			}
			if (actual_stored < -1 || actual_stored > env.upper - 1) {
				std::ostringstream stream;
				stream << "PE " << pe << " stores out-of-range occupancy " << actual_stored;
				add_error(report, "OCCUPANCY_RANGE", stream.str());
			}
		}
		report.recomputed_max_units = max_units;
		const int expected_max_stored = max_units == 0 ? 0 : max_units - 1;
		if (env.maxInst != expected_max_stored) {
			std::ostringstream stream;
			stream << "maxInst is " << env.maxInst
				<< " but recomputed stored maximum is " << expected_max_stored;
			add_error(report, "MAX_INST_MISMATCH", stream.str());
		}
	}

	for (std::size_t index = 0; index < env.resolvedPair.size(); ++index) {
		const std::vector<int>& pair = env.resolvedPair[index];
		if (pair.size() != 2 || !valid_pe(env, pair[0]) || !valid_pe(env, pair[1])) {
			std::ostringstream stream;
			stream << "resolvedPair[" << index << "] is malformed";
			add_warning(report, "RESOLVED_PAIR_LEDGER", stream.str());
		}
	}

	if (env.use_router) {
		const auto router_report = ariadne::router::validate(env);
		for (const auto& error : router_report.errors)
			add_error(report, "ROUTER_MAPPING", error);
	}
	return report;
}

void printDynamicValidationReport(
	const DynamicValidationReport& report,
	std::ostream& output) {
	int error_count = 0;
	int warning_count = 0;
	for (const DynamicValidationIssue& issue : report.issues) {
		const bool is_error = issue.severity == DynamicValidationSeverity::error;
		if (is_error) {
			++error_count;
		}
		else {
			++warning_count;
		}
		output << "[validator][" << (is_error ? "error" : "warning") << "]["
			<< issue.code << "] " << issue.message << '\n';
	}
	output << "[validator] " << error_count << " error(s), "
		<< warning_count << " warning(s), recomputed max PE units "
		<< report.recomputed_max_units << '\n';
}
