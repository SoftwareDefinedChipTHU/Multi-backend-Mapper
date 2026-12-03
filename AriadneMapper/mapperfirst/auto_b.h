#pragma once

#include "montecarlo.h"
#include "remain_estimate.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <stdexcept>

namespace ariadne {
namespace reward_b {

struct RewardBounds {
    double theoretical_lower;
    double lower;
    double upper;
    double width;
    double variance_bound;
    double delta_bound;
    std::size_t groups;
};

// Routes occupy one slot and inherit an existing task group. Loopout routes
// with inner=0 contribute only to total PE occupancy, not quality groups.
inline RewardBounds conservative_bounds(
    const Env& state, double gamma, double theta, double lambda) {
    if (state.useCluster != 0 || state.II != 1 || state.cgra_len <= 0 ||
        state.upper <= 0 || state.num_nodes < 0 ||
        !std::isfinite(gamma) || !std::isfinite(theta) || !std::isfinite(lambda) ||
        gamma < 0 || theta < 0 || lambda < 0)
        throw std::invalid_argument("autoB requires ordinary mapping, II=1, and finite nonnegative weights");
    const double p = state.cgra_len;
    const double c = state.upper;
    const double m = state.num_nodes;
    if (m > p * c)
        throw std::invalid_argument("Graph exceeds total PE capacity");
    std::set<std::pair<int, int>> groups;
    for (const TaskNode* task : state.opnodes_list) {
        if (!task || task->clusterWeight != 1)
            throw std::invalid_argument("autoB requires unit instruction weights");
        if (task->inner == 1) groups.emplace(task->level, task->depth);
    }
    const double g = static_cast<double>(groups.size());
    const double delta = (std::min)(g, p) * c;
    const double variance = (std::min)(g * c * c / 4.0, c * c * (p - 1.0) / p);
    const double router_tags = (std::min)(m, static_cast<double>(state.router_slots));
    const double entry_bound = state.route_cost_mode == RouteCostMode::Piecewise ? 4.0 :
        1.0 + state.parameters.route_barrier_eta * (state.router_slots-1.0) * (state.router_slots-1.0);
    const double router_penalty = state.use_router ? lambda * router_tags *
        (1.0 + 0.25 * router_tags + entry_bound / state.router_slots) : 0.0;
    const double penalty = (state.high_quality
        ? gamma * delta * delta + theta * variance + lambda * c * c : 0.0)
        + (state.remainestimate ? remain::kRewardWeight : 0.0) + router_penalty;
    // Round outward for float-backed reward samples. Bounds are computed once
    // for the complete parsed graph, before search mutates its placement.
    const double lower = -std::ceil(penalty);
    return {-penalty, lower, m, m - lower, variance, delta, groups.size()};
}

// Full B selected by the matched smooth KMP/NW experiment. This scales the
// existing sqrt(2*log(parent visits)/child visits) term; rewards stay unchanged.
constexpr double kExplorationScale = 1.0;

inline double exploration_scalar(const RewardBounds& bounds) {
    return kExplorationScale * bounds.width;
}

inline double configure(const Env& state, double gamma, double theta,
                        double lambda, const char* engine) {
    const RewardBounds bounds = conservative_bounds(state, gamma, theta, lambda);
    const double scalar = exploration_scalar(bounds);
    std::cout << "[autoB] engine=" << engine
              << " HIGHQ=" << (state.high_quality ? 1 : 0)
              << " nodes=" << state.num_nodes << " groups=" << bounds.groups
              << " lower=" << bounds.lower << " upper=" << bounds.upper
              << " B=" << bounds.width << " scale=" << kExplorationScale
              << " scalar=" << scalar
              << " gamma=" << gamma << " theta=" << theta << " lambda=" << lambda << std::endl;
    return scalar;
}

} // namespace reward_b
} // namespace ariadne
