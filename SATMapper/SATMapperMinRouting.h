#pragma once

#include "SATMapper.h"

namespace ariadne {
namespace sat {

// Output i is forced true whenever at least i+1 inputs are true. Negating
// output[k] enforces sum(inputs)<=k. Truncated at 'limit' output thresholds.
std::vector<int> encodeRoutingTotalizer(CNFEncoder& cnf,
    const std::vector<int>& inputs, int limit,
    const std::function<bool()>& expired = {});

// Minimize the number of distinct (source node, intermediate PE) forwarding
// operations. Return and checkpoint the best valid mapping on timeout; only
// routing_optimal=true means that the global minimum has been proved.
MappingResult solveMinRouting(const Graph& graph, const Topology& topology,
                              const Options& options = Options{});

} // namespace sat
} // namespace ariadne
