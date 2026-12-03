#pragma once
#include "ILPMapping.h"

namespace ariadne { namespace ilp {

struct Options : mapping::Options {
    int threads = 1;
    std::string model_path;
    // Optional fixed placements for diagnostics; -1 leaves a node free.
    std::vector<int> fixed_placement;
    Options() { router = true; max_route = 3; }
};

struct Result {
    mapping::MappingResult mapping;
    int solver_status = 0;
    int binary_variables = 0;
    int integer_variables = 0;
    int constraints = 0;
    double branch_nodes = 0;
};

// Gurobi binary/integer model, with separate PE and source-tag router capacity.
Result solveRouter(const mapping::Graph&, const mapping::Topology&, const Options&);

} }
