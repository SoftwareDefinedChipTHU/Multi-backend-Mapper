#include "SATMapperMinRouting.h"
#include "SATModel.h"
#include "cadical.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>

namespace ariadne {
namespace sat {
namespace {
using Clock = std::chrono::steady_clock;
struct CounterTimeout {};

double elapsed(Clock::time_point start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}
} // namespace

std::vector<int> encodeRoutingTotalizer(CNFEncoder& cnf,
    const std::vector<int>& inputs, int limit,
    const std::function<bool()>& expired) {
    if (limit < 0) throw std::runtime_error("Negative totalizer limit");
    if (inputs.empty() || !limit) return {};
    std::function<std::vector<int>(std::size_t, std::size_t)> build;
    build = [&](std::size_t begin, std::size_t end) -> std::vector<int> {
        if (expired && expired()) throw CounterTimeout{};
        if (end - begin == 1) return {inputs[begin]};
        const std::size_t middle = begin + (end - begin) / 2;
        const auto left = build(begin, middle);
        const auto right = build(middle, end);
        std::vector<int> output(std::min(left.size() + right.size(), static_cast<std::size_t>(limit)));
        for (int& variable : output) variable = cnf.newVariable();
        for (std::size_t i = 0; i <= left.size(); ++i) {
            for (std::size_t j = 0; j <= right.size() && i + j <= output.size(); ++j) {
                if (!i && !j) continue;
                std::vector<int> clause;
                if (i) clause.push_back(-left[i - 1]);
                if (j) clause.push_back(-right[j - 1]);
                clause.push_back(output[i + j - 1]);
                cnf.addClause(clause);
            }
        }
        for (std::size_t i = 1; i < output.size(); ++i)
            cnf.addClause({-output[i], output[i - 1]});
        return output;
    };
    return build(0, inputs.size());
}

MappingResult solveMinRouting(const Graph& graph, const Topology& topology, const Options& options) {
    const auto start = Clock::now();
    const bool limited = options.time_limit_seconds > 0;
    const auto expired = [&]() { return limited && elapsed(start) >= options.time_limit_seconds; };
    const auto remaining = [&]() {
        return limited ? std::max(0.0, options.time_limit_seconds - elapsed(start)) : 0.0;
    };
    SATModel model(graph, topology, options);
    int calls = 0;
    int first = 0;
    const double first_budget = remaining();
    if (!limited || first_budget > 0) { ++calls; first = model.solve(first_budget); }
    MappingResult best = model.decode(first);
    best.routing_optimization = true;
    best.optimization_calls = calls;
    if (best.status != Status::sat) {
        model.writeAssignment(best);
        return best;
    }
    int upper = best.routing_cost, lower = 0;
    double counter_seconds = 0;
    auto publish = [&]() {
        const auto metadata = model.decode(0); // Does not query an invalidated model.
        best.variables = metadata.variables;
        best.clauses = metadata.clauses;
        best.solve_seconds = metadata.solve_seconds;
        best.encode_seconds = metadata.encode_seconds + counter_seconds;
        best.routing_lower_bound = lower;
        best.routing_optimal = lower == upper;
        best.routing_optimization = true;
        best.optimization_calls = calls;
        validateMapping(graph, topology, options, best);
        if (options.on_incumbent) options.on_incumbent(best);
    };
    publish(); // Preserve the first feasible mapping before attempting optimization.
    std::vector<int> thresholds;
    if (upper > 0 && !expired()) {
        const auto counter_start = Clock::now();
        try {
            thresholds = encodeRoutingTotalizer(model.encoder(), model.routingVariables(), upper + 1, expired);
        } catch (const CounterTimeout&) {
            thresholds.clear();
        }
        counter_seconds = elapsed(counter_start);
    }
    while (lower < upper && !thresholds.empty() && !expired()) {
        const int bound = lower + (upper - lower - 1) / 2;
        const double budget = remaining();
        if (limited && budget <= 0) break;
        model.solver().assume(-thresholds[bound]);
        ++calls;
        const int status = model.solve(budget);
        if (status == 10) {
            best = model.decode(status); // Save before any assumption or clause invalidates it.
            if (best.routing_cost > bound) throw std::runtime_error("Routing bound violated by SAT model");
            upper = best.routing_cost;
        } else if (status == 20) {
            lower = bound + 1;
        } else {
            break;
        }
        publish();
    }
    publish();
    // The CNF export represents the best feasible bound, not the last failed
    // assumption. Assignment export uses the saved model, even after UNSAT.
    if (!thresholds.empty() && best.routing_cost < static_cast<int>(thresholds.size()))
        model.encoder().addClause({-thresholds[best.routing_cost]});
    best.variables = model.encoder().variables();
    best.clauses = model.encoder().clauses();
    model.writeDimacs();
    model.writeAssignment(best);
    return best;
}

} // namespace sat
} // namespace ariadne
