#pragma once

namespace ariadne { namespace ilp {

// Used only by CNF.cpp when ARIADNE_LEGACY_ILP_RUNTIME is enabled.
// The original mesh constraints, parser and output format remain in CNF.cpp.
struct LegacyMeshRuntime {
    int max_route = 2;
    double time_limit_seconds = 1800;
    int threads = 1;
    int solver_status = 0;
    int solution_count = 0;
    bool map_written = false;
};
LegacyMeshRuntime& legacyMeshRuntime();
int runILPBackend(int argc, char** argv);

} }
