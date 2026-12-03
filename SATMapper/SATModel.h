#pragma once

#include "SATMapper.h"
#include <memory>

namespace ariadne {
namespace sat {

// Shared placement/routing formula. The feasibility and optimization versions
// use exactly the same base clauses and model decoder.
class SATModel {
public:
    SATModel(const Graph& graph, const Topology& topology, const Options& options);
    ~SATModel();
    SATModel(const SATModel&) = delete;
    SATModel& operator=(const SATModel&) = delete;
    CNFEncoder& encoder();
    CaDiCaL::Solver& solver();
    const std::vector<int>& routingVariables() const;
    int solve(double timeout_seconds);
    MappingResult decode(int status) const;
    void writeAssignment(const MappingResult& result) const;
    void writeDimacs() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace sat
} // namespace ariadne
