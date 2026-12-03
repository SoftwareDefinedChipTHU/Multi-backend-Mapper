#pragma once

#include "dynamic_mapping_validator.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

class Env;

// All operation identifiers in a decoded cluster mapping are indices into the
// expanded operation vectors.  Edges intentionally form a multiset: a DFG may
// contain more than one edge with the same endpoints.
struct ClusterMappingEdge {
	int source = -1;
	int destination = -1;
};

struct ClusterMappingNodeProvenance {
	int expanded_op = -1;
	int fanout_reduced_op = -1;
	int original_index = -1;
	int original_op = -1;
	int owner = -1;
	bool supplemental = false;
	int introduced_by = -1;
};

struct ClusterMappingConnectionProvenance {
	std::size_t active_route_index = 0;
	int active_source = -1;
	int active_destination = -1;
};

// A side-effect-free, fully decoded form of Env's clustered mapping state.
// full_paths are deliberately not prefix-compressed.  Compression is performed
// only while writing the legacy .cluster.map representation.
struct ClusterMappingValue {
	std::vector<std::array<int, 2>> placements;
	std::vector<int> ori;
	std::vector<int> imm;
	std::vector<int> finalop;
	std::vector<int> owner;
	std::vector<ClusterMappingEdge> expected_edges;
	std::vector<ClusterMappingEdge> connections;
	std::vector<std::vector<int>> full_paths;
	std::vector<ClusterMappingNodeProvenance> provenance;
	std::vector<ClusterMappingConnectionProvenance> connection_provenance;
};

struct ClusterMappingValidationResult {
	ClusterMappingValue mapping;
	DynamicValidationReport report;
};

ClusterMappingValidationResult validateClusterMapping(const Env& env);

// Writes env.parse_file + ".cluster.map" using the historical Cluster2Map
// layout and shared-prefix path compression.  On failure, error_message is
// populated when it is non-null.  This function does not mutate env or value.
bool writeClusterMapping(
	const Env& env,
	const ClusterMappingValue& value,
	std::string* error_message = nullptr);

