#include "parallel_mcts_v2.h"
#include "commit_fallback.h"
#include "backtrack.h"
#include "auto_b.h"

#include "cluster_mapping_validator.h"
#include "dynamic_mapping_validator.h"

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace ariadne {
namespace parallel {
namespace detail {

inline std::size_t default_worker_count() {
    const unsigned int hardware_threads = std::thread::hardware_concurrency();
    if (hardware_threads <= 1u) {
        return 1u;
    }
    // Rollouts copy and scan sizeable mapping vectors, so this workload becomes
    // memory-bandwidth bound before all logical cores are useful. Keep one
    // coordinator plus at most four workers by default; the environment can
    // still request a larger pool for a different machine.
    const std::size_t usable = static_cast<std::size_t>(hardware_threads - 1u);
    return (std::min)(static_cast<std::size_t>(4u), usable);
}

inline bool read_environment_value(
    const char* name,
    std::string* environment_value) {
    assert(name != nullptr);
    assert(environment_value != nullptr);
#if defined(_MSC_VER)
    char* buffer = nullptr;
    std::size_t buffer_size = 0u;
    const errno_t error = _dupenv_s(&buffer, &buffer_size, name);
    if (error != 0 || buffer == nullptr) {
        std::free(buffer);
        return false;
    }
    environment_value->assign(buffer);
    std::free(buffer);
#else
    const char* buffer = std::getenv(name);
    if (buffer == nullptr) {
        return false;
    }
    environment_value->assign(buffer);
#endif
    return !environment_value->empty();
}

inline bool parse_size_environment(
    const char* name,
    std::size_t* parsed_value) {
    assert(name != nullptr);
    assert(parsed_value != nullptr);
    std::string value_storage;
    if (!read_environment_value(name, &value_storage)) {
        return false;
    }
    const char* value = value_storage.c_str();
    char* end = nullptr;
    errno = 0;
    const unsigned long long parsed = std::strtoull(value, &end, 10);
    if (*value == '-' || end == value || *end != '\0' || errno == ERANGE ||
        parsed > static_cast<unsigned long long>(
            (std::numeric_limits<std::size_t>::max)())) {
        std::cerr << "[parallel-mcts] ignoring invalid " << name
                  << "='" << value << "'" << std::endl;
        return false;
    }
    *parsed_value = static_cast<std::size_t>(parsed);
    return true;
}

inline bool parse_seed_environment(
    const char* name,
    std::uint64_t* parsed_value) {
    assert(name != nullptr);
    assert(parsed_value != nullptr);
    std::string value_storage;
    if (!read_environment_value(name, &value_storage)) {
        return false;
    }
    const char* value = value_storage.c_str();
    char* end = nullptr;
    const unsigned long long parsed = std::strtoull(value, &end, 0);
    if (end == value || *end != '\0') {
        std::cerr << "[parallel-mcts] ignoring invalid " << name
                  << "='" << value << "'" << std::endl;
        return false;
    }
    *parsed_value = static_cast<std::uint64_t>(parsed);
    return true;
}

inline std::size_t mode_index(PlacementMode mode) {
    return mode == PlacementMode::Routed ? 1u : 0u;
}

inline std::uint64_t splitmix64(std::uint64_t value) {
    value = (value ^ (value >> 30u)) * UINT64_C(0xBF58476D1CE4E5B9);
    value = (value ^ (value >> 27u)) * UINT64_C(0x94D049BB133111EB);
    return value ^ (value >> 31u);
}

inline std::uint64_t attempt_seed(
    std::uint64_t base_seed,
    std::size_t attempt_index) {
    if (attempt_index == 0u) {
        return base_seed;
    }
    return splitmix64(base_seed + UINT64_C(0x9E3779B97F4A7C15) *
        static_cast<std::uint64_t>(attempt_index));
}

inline std::uint64_t invocation_seed(std::uint64_t configured_seed) {
    // RunMapper may invoke the facade repeatedly through rangesNum and through
    // its quality fallback. Give every sequential invocation a distinct,
    // repeatable stream instead of replaying exactly the same failed search.
    // The atomic also avoids introducing a new data race, although concurrent
    // complete RunMapper calls remain unsupported by legacy global state.
    static std::atomic<std::uint64_t> invocation_ordinal(0u);
    const std::uint64_t ordinal = invocation_ordinal.fetch_add(
        1u, std::memory_order_relaxed);
    if (ordinal == 0u) {
        return configured_seed;
    }
    return splitmix64(configured_seed +
        UINT64_C(0xD1B54A32D192ED03) * ordinal);
}

inline bool same_mode(const ParallelTreeEdge& edge, PlacementMode mode) {
    return edge.mode == mode;
}

inline bool finalize_parallel_mapping(Env* state, double total_time_ms) {
    assert(state != nullptr);
    ClusterMappingValue decoded_cluster_mapping;
    if (state->useCluster == 1) {
        ClusterMappingValidationResult validation = validateClusterMapping(*state);
        printDynamicValidationReport(validation.report, std::cout);
        if (!validation.report.ok()) {
            std::cout
                << "[mapper] clustered mapping attempt rejected by validator."
                << std::endl;
            return false;
        }
        decoded_cluster_mapping = std::move(validation.mapping);
        if (!state->dumpMapping()) {
            std::cout
                << "[mapper] clustered mapping attempt could not write aggregate output."
                << std::endl;
            return false;
        }
        std::string write_error;
        if (!writeClusterMapping(
                *state,
                decoded_cluster_mapping,
                &write_error)) {
            std::cout
                << "[mapper] clustered mapping attempt could not write decoded output: "
                << write_error << std::endl;
            return false;
        }
    }
    else {
        const DynamicValidationReport validation = validateDynamicMapping(*state);
        printDynamicValidationReport(validation, std::cout);
        if (!validation.ok()) {
            std::cout << "[mapper] mapping attempt rejected by validator."
                      << std::endl;
            return false;
        }
        if (!state->dumpMapping()) {
            std::cout << "[mapper] mapping attempt could not write output."
                      << std::endl;
            return false;
        }
    }

    state->qualityEstimate(1);
    if (state->useCluster == 1) {
        for (std::size_t i = 0;
             i < decoded_cluster_mapping.placements.size(); ++i) {
            const std::array<int, 2>& mapping =
                decoded_cluster_mapping.placements[i];
            std::cout << "[" << mapping[0] << ", " << mapping[1] << "] ";
        }
    }
    else {
        for (std::size_t i = 0; i < state->op_mapping_list.size(); ++i) {
            const std::vector<int>& mapping = state->op_mapping_list[i];
            if (mapping.size() >= 2u) {
                std::cout << "[" << mapping[0] << ", " << mapping[1] << "] ";
            }
        }
    }
    std::cout << std::endl;
    std::cout << "validation success!" << std::endl;
    std::cout << "Successfully mapped!" << std::endl;
    std::printf("max Inst per PE is %d\n", state->maxInst);
    std::cout << "How many routing pe added: "
              << state->current_routepe.size() << std::endl;
    std::printf("Routing penalty: %d\n", state->routing_penalty);
    std::printf("Total nodes num: %d\n", state->num_nodes);
    std::printf("Total running time : %lf MilliSeconds\n", total_time_ms);
    return true;
}

inline ParallelTreeEdge::ParallelTreeEdge(
    int selected_action,
    PlacementMode selected_mode,
    std::unique_ptr<ParallelTreeNode> owned_child)
    : action(selected_action),
      mode(selected_mode),
      child(std::move(owned_child)) {}

inline ParallelTreeEdge::ParallelTreeEdge(ParallelTreeEdge&& other) noexcept
    : action(other.action),
      mode(other.mode),
      child(std::move(other.child)) {}

inline ParallelTreeEdge& ParallelTreeEdge::operator=(
    ParallelTreeEdge&& other) noexcept {
    if (this != &other) {
        action = other.action;
        mode = other.mode;
        child = std::move(other.child);
    }
    return *this;
}

inline ParallelTreeNode::ParallelTreeNode(
    std::unique_ptr<Env> owned_state,
    ParallelTreeNode* parent_node)
    : state(std::move(owned_state)),
      parent(parent_node),
      candidates_initialized{{ false, false }},
      visits(1u),
      reward(0.0),
      in_flight(0u) {
    if (!state) {
        throw std::invalid_argument("ParallelTreeNode requires an Env");
    }
}

inline RolloutJob::RolloutJob(
    std::uint64_t job_id,
    std::uint64_t job_seed,
    PlacementMode first_mode,
    PlacementMode following_mode,
    const Env* borrowed_source_state)
    : id(job_id),
      seed(job_seed),
      initial_mode(first_mode),
      steady_mode(following_mode),
      source_state(borrowed_source_state) {
    if (source_state == nullptr) {
        throw std::invalid_argument("RolloutJob requires a source Env");
    }
}

inline RolloutJob::RolloutJob(RolloutJob&& other) noexcept
    : router_cost_before(other.router_cost_before), id(other.id),
      seed(other.seed),
      initial_mode(other.initial_mode),
      steady_mode(other.steady_mode),
      source_state(other.source_state) {
    other.source_state = nullptr;
}

inline RolloutJob& RolloutJob::operator=(RolloutJob&& other) noexcept {
    if (this != &other) {
        id = other.id;
        router_cost_before = other.router_cost_before;
        seed = other.seed;
        initial_mode = other.initial_mode;
        steady_mode = other.steady_mode;
        source_state = other.source_state;
        other.source_state = nullptr;
    }
    return *this;
}

inline RolloutOutcome::RolloutOutcome(std::uint64_t job_id)
    : id(job_id),
      reward(0.0),
      penalty(-1),
      status(MappingStatus::Blocked) {}

inline RolloutOutcome::RolloutOutcome(RolloutOutcome&& other) noexcept
    : id(other.id),
      reward(other.reward),
      penalty(other.penalty),
      status(other.status),
      solution(std::move(other.solution)),
      error(std::move(other.error)) {}

inline RolloutOutcome& RolloutOutcome::operator=(
    RolloutOutcome&& other) noexcept {
    if (this != &other) {
        id = other.id;
        reward = other.reward;
        penalty = other.penalty;
        status = other.status;
        solution = std::move(other.solution);
        error = std::move(other.error);
    }
    return *this;
}

inline SearchDecision::SearchDecision()
    : solution_found(false),
      child(nullptr),
      action(-1),
      mode(PlacementMode::Direct) {}

inline PendingRollout::PendingRollout() : leaf(nullptr) {}

inline PendingRollout::PendingRollout(ParallelTreeNode* selected_leaf)
    : leaf(selected_leaf) {}

} // namespace detail

ParallelMctsOptions::ParallelMctsOptions()
    : worker_count(detail::default_worker_count()),
      max_in_flight(0u),
      max_in_flight_configured(false),
      search_attempts(1u),
      seed(UINT64_C(0xA17AD0C6A5EED123)) {}

namespace {

ParallelMctsOptions load_parallel_options(
    bool has_worker_override,
    std::size_t worker_override) {
    ParallelMctsOptions options;
    if (!has_worker_override) {
        std::size_t configured_threads = 0u;
        if (detail::parse_size_environment(
                "ARIADNE_MCTS_THREADS", &configured_threads)) {
            if (configured_threads == 0u) {
                options.worker_count = detail::default_worker_count();
            }
            else {
                options.worker_count = (std::min)(
                    configured_threads,
                    kMaxRolloutWorkers);
            }
        }
    }
    else {
        if (worker_override == 0u) {
            options.worker_count = detail::default_worker_count();
        }
        else {
            options.worker_count = (std::min)(
                worker_override,
                kMaxRolloutWorkers);
        }
    }
    options.max_in_flight_configured = detail::parse_size_environment(
        "ARIADNE_MCTS_INFLIGHT", &options.max_in_flight) &&
        options.max_in_flight > 0u;
    detail::parse_size_environment(
        "ARIADNE_MCTS_ATTEMPTS", &options.search_attempts);
    detail::parse_seed_environment("ARIADNE_MCTS_SEED", &options.seed);
    if (options.worker_count == 0u) {
        options.worker_count = 1u;
    }
    if (options.max_in_flight == 0u) {
        // Keep one outstanding rollout per worker. Deeper speculative windows
        // do not add compute parallelism; with predominantly negative HIGHQ
        // rewards they also distort virtual UCT values and can turn otherwise
        // successful kmp/nwno searches into expensive serial fallbacks.
        options.max_in_flight = options.worker_count;
    }
    options.max_in_flight = (std::max)(
        options.max_in_flight,
        static_cast<std::size_t>(1u));
    options.search_attempts = (std::max)(
        static_cast<std::size_t>(1u),
        (std::min)(options.search_attempts, static_cast<std::size_t>(8u)));
    return options;
}

} // namespace

ParallelMctsOptions ParallelMctsOptions::from_environment() {
    return load_parallel_options(false, 0u);
}

ParallelMctsOptions ParallelMctsOptions::from_environment(
    std::size_t worker_count_override) {
    return load_parallel_options(true, worker_count_override);
}

std::size_t configured_worker_count() {
    return ParallelMctsOptions::from_environment().worker_count;
}

bool parallel_mcts_enabled() {
    return configured_worker_count() > 1u;
}

ParallelMctsRoot::ParallelMctsRoot(Env* owned_state)
    : state_(owned_state) {
    if (!state_) {
        throw std::invalid_argument("ParallelMctsRoot requires an Env");
    }
}

ParallelMctsRoot::~ParallelMctsRoot() {}

std::unique_ptr<Env> ParallelMctsRoot::release_state() {
    return std::move(state_);
}

ParallelMctsFacade::ParallelMctsFacade(ParallelMctsRoot* owned_root)
    : root_(owned_root),
      options_(ParallelMctsOptions::from_environment()) {
    if (!root_) {
        throw std::invalid_argument("ParallelMctsFacade requires a root");
    }
}

ParallelMctsFacade::ParallelMctsFacade(
    ParallelMctsRoot* owned_root,
    const ParallelMctsOptions& options)
    : root_(owned_root),
      options_(options) {
    if (!root_) {
        throw std::invalid_argument("ParallelMctsFacade requires a root");
    }
}

ParallelMctsFacade::~ParallelMctsFacade() {}

void ParallelMctsFacade::ConsumingDeleter::operator()(
    ParallelMctsFacade* facade) const {
    delete facade;
}

namespace detail {

inline std::uint64_t ParallelMctsEngine::derive_seed(
    std::uint64_t base_seed,
    std::uint64_t job_id) {
    // SplitMix64 makes every rollout's random stream independent of worker
    // scheduling while remaining repeatable for a fixed base seed.
    const std::uint64_t value = base_seed +
        UINT64_C(0x9E3779B97F4A7C15) * (job_id + 1u);
    return splitmix64(value);
}

inline ParallelMctsEngine::ParallelMctsEngine(
    std::unique_ptr<Env> initial_state,
    const ParallelMctsOptions& options,
    int simulation_budget)
    : options_(options),
      root_(new ParallelTreeNode(std::move(initial_state))),
      selection_rng_(options.seed),
      next_job_id_(0u),
      forget_count_(0),
      exploration_scalar_(2.0 * std::sqrt(2.0)) {
    if (root_->state->autoB) {
        exploration_scalar_ = ariadne::reward_b::configure(
            *root_->state, root_->state->parameters.gama, root_->state->parameters.theta,
            root_->state->parameters.lambda, "parallel");
    }
    if (simulation_budget <= 0) {
        simulation_budget = 1;
    }
    options_.worker_count = (std::min)(
        options_.worker_count,
        static_cast<std::size_t>(simulation_budget));
    options_.worker_count = (std::max)(
        options_.worker_count,
        static_cast<std::size_t>(1u));
    options_.max_in_flight = (std::min)(
        options_.max_in_flight,
        static_cast<std::size_t>(simulation_budget));
    options_.max_in_flight = (std::max)(
        options_.max_in_flight,
        static_cast<std::size_t>(1u));

    // HIGHQ clustered rewards have a much wider negative range than the
    // direct mapper. A deep speculative window changes UCT choices enough to
    // strand fragile kmp/nwno mappings near completion. A/B regression shows
    // two outstanding rollouts retain parallelism and recover search quality.
    // An explicit environment value remains an expert override.
    if (root_->state->useCluster == 1 && root_->state->high_quality &&
        !options_.max_in_flight_configured) {
        options_.max_in_flight = (std::min)(
            options_.max_in_flight,
            static_cast<std::size_t>(2u));
    }
    // More workers than simultaneously admissible jobs can never do useful
    // work and only add wake-up/memory overhead (notably cluster window=2).
    options_.worker_count = (std::min)(
        options_.worker_count,
        options_.max_in_flight);

    // Env clones share EnvProblemData.  Preflight the only dictionary keys
    // touched by routed rollout before workers start, ensuring legacy
    // operator[] calls are lookup-only and cannot insert concurrently.
    const std::map<std::string, int>& task_types = root_->state->myutil.dic_task_ch;
    if (task_types.find("route") == task_types.end() ||
        task_types.find("loopout") == task_types.end()) {
        throw std::runtime_error(
            "shared ProblemData is missing route/loopout task types");
    }

    executor_.reset(new Executor(
        options_.worker_count,
        options_.max_in_flight,
        [](RolloutJob job) {
            return ParallelMctsEngine::perform_rollout(std::move(job));
        }));
    std::cout << "[parallel-mcts] workers=" << options_.worker_count
              << " max-in-flight=" << options_.max_in_flight
              << " seed=" << options_.seed << std::endl;
}

inline ParallelMctsEngine::~ParallelMctsEngine() {
    // Executor is reset first so no worker can outlive the shared ProblemData
    // owned by root_ or successful_state_.
    executor_.reset();
}

inline RolloutOutcome ParallelMctsEngine::perform_rollout(
    RolloutJob job) noexcept {
    RolloutOutcome outcome(job.id);
    try {
        // Env::envCopy() is logically const, but its legacy declaration is not.
        // The source belongs to an immutable tree node whose lifetime extends
        // until this job is committed; only the private clone is mutated.
        std::unique_ptr<Env> rollout_state(
            const_cast<Env*>(job.source_state)->envCopy());
        Env* state = rollout_state.get();
        assert(state != nullptr);
        int quality_before_sum = 0;
        if (state->high_quality && state->II == 1) {
            const std::vector<std::vector<float> > quality_before =
                state->qualityEstimateFast();
            for (std::size_t i = 0; i < quality_before.size(); ++i) {
                if (!quality_before[i].empty()) {
                    quality_before_sum += static_cast<int>(quality_before[i][0]);
                }
            }
        }

        const int first_node = state->current_node;
        std::mt19937_64 rollout_rng(job.seed);
        PlacementMode mode = state->rollout_routing
            ? PlacementMode::Routed : job.initial_mode;
        MappingStatus status = state->routing_penalty < 0
            ? MappingStatus::Blocked : state->legal_actions(mode).status;
        while (status == MappingStatus::Running) {
            const AvailableActions& available = state->legal_actions(mode);
            const std::vector<int>& selection = available.selection_actions();
            assert(!selection.empty());
            std::uniform_int_distribution<std::size_t> distribution(
                0u, selection.size() - 1u);
            const int action = selection[distribution(rollout_rng)];
            if (mode == PlacementMode::Routed) {
                state->test_step_mul(action, 0);
            }
            else {
                state->test_stepNew(action, 0, 0);
            }
            mode = state->rollout_routing
                ? PlacementMode::Routed : job.steady_mode;
            status = state->routing_penalty < 0
                ? MappingStatus::Blocked : state->legal_actions(mode).status;
        }
        if (status == MappingStatus::Blocked) {
            state->routing_penalty = -1;
        }

        outcome.penalty = state->routing_penalty;
        outcome.status = status;
        const int last_node = state->current_node;
        if (outcome.penalty > 0 && status == MappingStatus::Complete) {
            outcome.solution = std::move(rollout_state);
            return outcome;
        }

        double reward = static_cast<double>(last_node - first_node);
        if (state->high_quality && state->II == 1 &&
            !state->pe_mapping_list.empty()) {
            int quality_after_sum = 0;
            float overall_variance = 0.0f;
            const std::vector<std::vector<float> > quality_after =
                state->qualityEstimateFast();
            for (std::size_t i = 0; i < quality_after.size(); ++i) {
                if (!quality_after[i].empty()) {
                    quality_after_sum += static_cast<int>(quality_after[i][0]);
                }
                if (quality_after[i].size() >= 2u) {
                    overall_variance += quality_after[i][1];
                }
            }

            const int pe_count =
                static_cast<int>(state->pe_mapping_list.size());
            const int average = last_node / pe_count;
            int distribution_penalty = 0;
            for (std::size_t pe = 0;
                 pe < state->pe_mapping_list.size(); ++pe) {
                const int difference =
                    state->pe_mapping_list[pe][state->current_II] + 1 - average;
                distribution_penalty += difference * difference;
            }
            const double quality_delta = static_cast<double>(
                quality_before_sum - quality_after_sum);
            reward = state->parameters.highq_reward(last_node - first_node,
                quality_delta, overall_variance, distribution_penalty, pe_count);
        }
        reward = state->router_reward(reward, job.router_cost_before);
        outcome.reward = ariadne::remain::adjust_reward(*state, reward);
    }
    catch (...) {
        outcome.error = std::current_exception();
    }
    return outcome;
}

inline void ParallelMctsEngine::initialize_candidates(
    ParallelTreeNode* node,
    PlacementMode mode) {
    assert(node != nullptr);
    const std::size_t index = mode_index(mode);
    if (node->candidates_initialized[index]) {
        return;
    }
    const AvailableActions& available = node->state->legal_actions(mode);
    if (available.status == MappingStatus::Running) {
        node->remaining_actions[index] = available.actions;
        if (node == root_.get()) {
            const auto& excluded = excluded_actions_[index];
            auto& remaining = node->remaining_actions[index];
            remaining.erase(std::remove_if(remaining.begin(), remaining.end(), [&](int action) {
                return std::find(excluded.begin(), excluded.end(), action) != excluded.end();
            }), remaining.end());
        }
        std::shuffle(
            node->remaining_actions[index].begin(),
            node->remaining_actions[index].end(),
            selection_rng_);
        if (!available.preferred_actions.empty()) {
            auto& remaining = node->remaining_actions[index];
            std::stable_partition(remaining.begin(), remaining.end(), [&](int action) {
                return std::find(available.preferred_actions.begin(), available.preferred_actions.end(),
                    action) == available.preferred_actions.end();
            });
        }
    }
    node->candidates_initialized[index] = true;
}

inline ParallelTreeNode* ParallelMctsEngine::expand(
    ParallelTreeNode* node,
    PlacementMode mode) {
    assert(node != nullptr);
    initialize_candidates(node, mode);
    std::vector<int>& remaining =
        node->remaining_actions[mode_index(mode)];
    if (remaining.empty()) {
        return nullptr;
    }
    const int action = remaining.back();
    remaining.pop_back();

    std::unique_ptr<Env> child_state(node->state->envCopy());
    if (mode == PlacementMode::Routed) {
        child_state->test_step_mul(action, 0);
    }
    else {
        child_state->test_stepNew(action, 0, 0);
    }
    std::unique_ptr<ParallelTreeNode> child(
        new ParallelTreeNode(std::move(child_state), node));
    ParallelTreeNode* child_pointer = child.get();
    node->edges.push_back(
        ParallelTreeEdge(action, mode, std::move(child)));
    return child_pointer;
}

inline ParallelTreeEdge* ParallelMctsEngine::best_child(
    ParallelTreeNode* node,
    PlacementMode mode,
    double exploration_scalar,
    bool prefer_actions) {
    assert(node != nullptr);
    const double negative_infinity =
        -std::numeric_limits<double>::infinity();
    double best_score = negative_infinity;
    std::vector<ParallelTreeEdge*> best_edges;
    const double parent_visits = static_cast<double>(
        (std::max)(node->visits + node->in_flight,
                   static_cast<std::uint64_t>(1u)));
    const std::vector<int>& preferred = node->state->legal_actions(mode).preferred_actions;
    bool has_preferred_child = false;
    if (prefer_actions && !preferred.empty()) {
        for (const ParallelTreeEdge& edge : node->edges) {
            if (same_mode(edge, mode) && edge.child &&
                std::find(preferred.begin(), preferred.end(), edge.action) != preferred.end()) {
                has_preferred_child = true;
                break;
            }
        }
    }
    for (std::size_t i = 0; i < node->edges.size(); ++i) {
        ParallelTreeEdge& edge = node->edges[i];
        if (!same_mode(edge, mode) || !edge.child) {
            continue;
        }
        if (has_preferred_child && std::find(preferred.begin(), preferred.end(), edge.action) == preferred.end()) {
            continue;
        }
        ParallelTreeNode* child = edge.child.get();
        const double effective_visits = static_cast<double>(
            (std::max)(child->visits + child->in_flight,
                       static_cast<std::uint64_t>(1u)));
        const double virtual_loss = static_cast<double>(child->in_flight);
        const double exploit = (child->reward - virtual_loss) /
            effective_visits;
        const double explore = std::sqrt(
            2.0 * std::log(parent_visits) / effective_visits);
        const double score = exploit + exploration_scalar * explore;
        if (score > best_score) {
            best_score = score;
            best_edges.clear();
            best_edges.push_back(&edge);
        }
        else if (score == best_score) {
            best_edges.push_back(&edge);
        }
    }
    if (best_edges.empty()) {
        return nullptr;
    }
    std::uniform_int_distribution<std::size_t> distribution(
        0u, best_edges.size() - 1u);
    return best_edges[distribution(selection_rng_)];
}

inline ParallelTreeNode* ParallelMctsEngine::tree_policy(
    ParallelTreeNode* node,
    PlacementMode initial_mode,
    PlacementMode steady_mode) {
    assert(node != nullptr);
    PlacementMode mode = initial_mode;
    const double scalar = exploration_scalar_;
    std::bernoulli_distribution prefer_known_child(0.15);
    for (;;) {
        const MappingStatus status = node->state->legal_actions(mode).status;
        if (status != MappingStatus::Running) {
            return node;
        }
        initialize_candidates(node, mode);

        bool has_known_child = false;
        for (std::size_t i = 0; i < node->edges.size(); ++i) {
            if (same_mode(node->edges[i], mode) && node->edges[i].child) {
                has_known_child = true;
                break;
            }
        }
        std::vector<int>& remaining =
            node->remaining_actions[mode_index(mode)];
        if (!remaining.empty() &&
            (!has_known_child || !prefer_known_child(selection_rng_))) {
            ParallelTreeNode* expanded = expand(node, mode);
            if (expanded != nullptr) {
                return expanded;
            }
        }

        ParallelTreeEdge* selected = best_child(node, mode, scalar);
        if (selected == nullptr) {
            if (!remaining.empty()) {
                return expand(node, mode);
            }
            return node;
        }
        node = selected->child.get();
        mode = steady_mode;
    }
}

inline void ParallelMctsEngine::mark_in_flight(
    ParallelTreeNode* node,
    int delta) {
    while (node != nullptr) {
        if (delta > 0) {
            node->in_flight += static_cast<std::uint64_t>(delta);
        }
        else {
            const std::uint64_t decrement =
                static_cast<std::uint64_t>(-delta);
            assert(node->in_flight >= decrement);
            node->in_flight -= decrement;
        }
        node = node->parent;
    }
}

inline void ParallelMctsEngine::commit_rollout(
    ParallelTreeNode* node,
    double rollout_reward) {
    // The normal completion path used to traverse the same parent chain once
    // to release the virtual reservation and again to back up the reward.
    // Combining them is semantics-preserving and shortens the coordinator's
    // serial section between two worker submissions.
    while (node != nullptr) {
        assert(node->in_flight > 0u);
        --node->in_flight;
        ++node->visits;
        node->reward += rollout_reward;
        node = node->parent;
    }
}

inline SearchDecision ParallelMctsEngine::best_action(
    int simulation_budget,
    int should_route,
    int done_without_route) {
    SearchDecision decision;
    if (simulation_budget <= 0) {
        simulation_budget = 1;
    }
    const PlacementMode initial_mode =
        (done_without_route == 2 || should_route == 1)
        ? PlacementMode::Routed
        : PlacementMode::Direct;
    const PlacementMode steady_mode = should_route == 1
        ? PlacementMode::Routed
        : PlacementMode::Direct;
    decision.mode = initial_mode;
    if (done_without_route == 2) {
        std::cout << "meant to be routed" << std::endl;
    }

    const std::size_t budget = static_cast<std::size_t>(simulation_budget);
    const std::size_t window = (std::min)(options_.max_in_flight, budget);
    const std::uint64_t first_job_id = next_job_id_;
    // Job ids in one decision are contiguous. Direct-indexed slots avoid the
    // per-simulation allocations and O(log window) lookup of two std::maps
    // while preserving exactly the same ordered-commit/refill schedule.
    std::vector<ParallelTreeNode*> pending_leaves(budget, nullptr);
    std::vector<unsigned char> outcome_ready(budget, 0u);
    std::vector<RolloutOutcome> outcomes;
    outcomes.reserve(budget);
    for (std::size_t offset = 0u; offset < budget; ++offset) {
        outcomes.emplace_back(first_job_id + offset);
    }
    std::size_t issued = 0u;
    std::size_t received = 0u;
    std::size_t committed = 0u;
    bool stop_issuing = false;
    std::exception_ptr first_error;

    for (;;) {
        while (!stop_issuing && issued < budget &&
               issued - committed < window) {
            ParallelTreeNode* leaf = tree_policy(
                root_.get(), initial_mode, steady_mode);
            if (leaf == nullptr) {
                stop_issuing = true;
                break;
            }
            // A freshly expanded child has invalid lazy action caches. Freeze
            // the mode that every later visit/rollout can use before a worker
            // starts copying this otherwise immutable Env. tree_policy already
            // initialized initial_mode; this additionally covers the one-off
            // routed-to-direct transition when the two modes differ.
            (void)leaf->state->legal_actions(steady_mode);
            const std::uint64_t id = next_job_id_++;
            assert(id == first_job_id + issued);
            mark_in_flight(leaf, 1);
            pending_leaves[issued] = leaf;
            try {
                RolloutJob job(
                    id,
                    derive_seed(options_.seed, id),
                    // tree_policy has already consumed the one-off routed
                    // first action before the selected leaf is cloned.
                    steady_mode,
                    steady_mode,
                    leaf->state.get());
                job.router_cost_before = root_->state->router_route_cost;
                executor_->submit(std::move(job));
            }
            catch (...) {
                mark_in_flight(leaf, -1);
                pending_leaves[issued] = nullptr;
                throw;
            }
            ++issued;
        }

        // Only wait when the next deterministic commit is not buffered.  A
        // completion with a larger id never changes the coordinator state.
        if (committed < issued && outcome_ready[committed] == 0u &&
            received < issued) {
            RolloutOutcome outcome = executor_->wait_one();
            const std::uint64_t outcome_id = outcome.id;
            if (outcome_id < first_job_id) {
                throw std::runtime_error(
                    "rollout completion id is outside the pending window");
            }
            const std::uint64_t offset64 = outcome_id - first_job_id;
            if (offset64 >= issued || offset64 < committed) {
                throw std::runtime_error(
                    "rollout completion id is outside the pending window");
            }
            const std::size_t offset = static_cast<std::size_t>(offset64);
            if (pending_leaves[offset] == nullptr) {
                throw std::runtime_error(
                    "rollout completion has no pending leaf");
            }
            if (outcome_ready[offset] != 0u) {
                throw std::runtime_error("duplicate rollout completion id");
            }
            outcomes[offset] = std::move(outcome);
            outcome_ready[offset] = 1u;
            ++received;
        }

        // Commit exactly one id per coordinator turn.  Filling the newly free
        // slot before committing id+1 makes issued tree policies independent
        // of how many later worker results happened to finish early.
        if (committed < issued && outcome_ready[committed] != 0u) {
            if (pending_leaves[committed] == nullptr) {
                throw std::runtime_error("rollout completion has no pending leaf");
            }
            ParallelTreeNode* leaf = pending_leaves[committed];
            RolloutOutcome& outcome = outcomes[committed];
            if (!stop_issuing && outcome.error && !first_error) {
                mark_in_flight(leaf, -1);
                first_error = outcome.error;
                stop_issuing = true;
            }
            else if (!stop_issuing && outcome.solution) {
                mark_in_flight(leaf, -1);
                successful_state_ = std::move(outcome.solution);
                decision.solution_found = true;
                stop_issuing = true;
            }
            else if (!stop_issuing) {
                commit_rollout(leaf, outcome.reward);
            }
            else {
                mark_in_flight(leaf, -1);
            }
            pending_leaves[committed] = nullptr;
            outcome_ready[committed] = 0u;
            ++committed;
        }

        const bool no_outstanding = received == issued && committed == issued;
        if (no_outstanding && (stop_issuing || issued == budget)) {
            break;
        }
        if (issued == 0u && no_outstanding) {
            break;
        }
    }

    bool slots_clear = true;
    for (std::size_t offset = 0u; offset < issued; ++offset) {
        if (pending_leaves[offset] != nullptr || outcome_ready[offset] != 0u) {
            slots_clear = false;
            break;
        }
    }
    if (received != issued || committed != issued || !slots_clear) {
        throw std::runtime_error("parallel rollout accounting mismatch");
    }
    if (first_error) {
        std::rethrow_exception(first_error);
    }
    if (decision.solution_found) {
        return decision;
    }

    ParallelTreeEdge* selected = best_child(root_.get(), initial_mode, 0.0, true);
    if (selected != nullptr) {
        decision.child = selected->child.get();
        decision.action = selected->action;
        decision.mode = selected->mode;
    }
    return decision;
}

inline void ParallelMctsEngine::reroot_after_action(
    const SearchDecision& decision,
    Env* advanced_state,
    bool force_fresh_tree) {
    assert(advanced_state != nullptr);
    assert(root_ && advanced_state == root_->state.get());
    // best_action drains every job before returning, and find_solution applies
    // the chosen step directly to root_->state. Transfer that authoritative
    // state into the next root instead of cloning it once more per placement.
    std::unique_ptr<Env> authoritative_state(std::move(root_->state));
    if (!force_fresh_tree && decision.child != nullptr) {
        for (std::size_t i = 0; i < root_->edges.size(); ++i) {
            ParallelTreeEdge& edge = root_->edges[i];
            if (edge.child.get() == decision.child) {
                std::unique_ptr<ParallelTreeNode> next_root =
                    std::move(edge.child);
                next_root->state = std::move(authoritative_state);
                next_root->parent = nullptr;
                root_ = std::move(next_root);
                return;
            }
        }
    }
    root_.reset(new ParallelTreeNode(std::move(authoritative_state)));
}

inline void ParallelMctsEngine::shutdown_executor() {
    if (!executor_) {
        return;
    }
    executor_->drain();
    const std::size_t submitted = executor_->submitted_jobs();
    const std::size_t completed = executor_->completed_jobs();
    const std::size_t received = executor_->received_completions();
    if (submitted != completed || completed != received) {
        throw std::runtime_error("rollout executor accounting mismatch");
    }
    std::cout << "[parallel-mcts] submitted=" << submitted
              << " completed=" << completed
              << " received=" << received << std::endl;
    executor_.reset();
}

inline int ParallelMctsEngine::find_solution(
    int simulations_number,
    int CGRA_size,
    int should_route,
    int forget) {
    if (root_->state->num_nodes >
        root_->state->II * CGRA_size * root_->state->upper) {
        std::printf(
            "Nodes too much-- %d, with II %d\n",
            root_->state->num_nodes,
            root_->state->II);
        shutdown_executor();
        return 0;
    }
    std::cout << "Start solutions, total nodes " << root_->state->num_nodes
              << " II is " << root_->state->II << std::endl;

    const std::chrono::steady_clock::time_point start =
        std::chrono::steady_clock::now();
    int mapped_steps = 0;
    Env* state = root_->state.get();
    std::size_t last_routed = state->current_routepe.size();
    signed int last_penalty = 0;
    int dumped = 0;
    int done = should_route == 1
        ? state->_done_mapping_route()
        : state->_done_mapping();
    int done_without_route = state->_done_mapping();
    if (state->commit_fallback && done == 2 && state->II == 1) done = state->_done_mapping_route();
    if (ALWAYSROUTE) {
        done_without_route = 2;
    }

    ariadne::commit::CommitCounters commit_counters;
    ariadne::backtrack::History history(state->backtrack_depth, state->backtrack_stride);
    const auto restore_prefix = [&]() {
        // best_action drains workers before any real trial or rollback.
        if (root_->in_flight != 0) throw std::logic_error("backtrack with pending rollouts");
        auto restored = history.restore(root_->state->current_node);
        if (!restored) return false;
        root_.reset(new ParallelTreeNode(std::move(restored)));
        history.exclude_into(excluded_actions_);
        state = root_->state.get();
        mapped_steps = state->current_node;
        dumped = 0;
        forget_count_ = 0;
        last_routed = state->current_routepe.size();
        last_penalty = 0;
        done = state->_done_mapping_route();
        done_without_route = state->_done_mapping();
        if (ALWAYSROUTE || !history.remaining(*state, PlacementMode::Direct)) done_without_route = 2;
        return true;
    };
    while (done == 0) {
        state = root_->state.get();
        if (history.enabled()) {
            if (!history.remaining(*state, PlacementMode::Routed)) {
                if (restore_prefix()) continue;
                dumped = 1; done = 1; break;
            }
            if (!history.remaining(*state, PlacementMode::Direct)) done_without_route = 2;
        }
        std::printf(
            "\rmapping[%d/%d]:",
            mapped_steps,
            state->num_nodes);
        ++mapped_steps;

        SearchDecision decision = best_action(
            simulations_number, should_route, done_without_route);
        if (decision.solution_found) {
            done = 2;
            break;
        }
        if ((decision.child == nullptr || decision.action < 0) && !state->commit_fallback) {
            dumped = 1;
            done = 1;
            break;
        }

        bool commit_recovered = false;
        if (state->commit_fallback) {
            // best_action has drained all worker jobs; only the coordinator
            // performs real commit trials and changes the authoritative Env.
            std::vector<ariadne::commit::ScoredAction> scores;
            for (const auto& edge : root_->edges) {
                if (edge.child && edge.child->visits > 0) {
                    scores.push_back({edge.action, edge.mode,
                        edge.child->reward / double(edge.child->visits)});
                }
            }
            auto committed = ariadne::commit::try_actions(*state, decision.action,
                decision.mode, scores, state->II == 1, selection_rng_, history.tried());
            commit_counters.record(committed);
            if (!committed.state) {
                if (restore_prefix()) continue;
                dumped = 1;
                done = 1;
                break;
            }
            commit_recovered = committed.rejected != 0 || decision.child == nullptr ||
                committed.action != decision.action || committed.mode != decision.mode;
            decision.action = committed.action;
            decision.mode = committed.mode;
            history.remember(*state);
            if (history.enabled()) history.exclude_into(excluded_actions_);
            root_->state = std::move(committed.state);
            state = root_->state.get();
        }
        else {
            const AvailableActions& legal = state->legal_actions(decision.mode);
            const bool action_is_legal = std::find(
                legal.actions.begin(), legal.actions.end(), decision.action)
                != legal.actions.end();
            if (!action_is_legal) {
                throw std::runtime_error(
                    "parallel MCTS selected an action that is not legal");
            }
            if (decision.mode == PlacementMode::Routed) {
                state->test_step_mul(decision.action, 1);
            }
            else {
                state->test_stepNew(decision.action, 1, 1);
            }
        }

        if (state->routing_penalty < last_penalty) {
            dumped = 1;
        }
        if (state->current_routepe.size() > last_routed) {
            last_routed = state->current_routepe.size();
        }

        bool force_fresh_tree = false;
        if (forget == 1) {
            if (forget_count_ >= FORGETBUDGET) {
                force_fresh_tree = true;
                forget_count_ = 0;
            }
            else {
                ++forget_count_;
            }
        }
        reroot_after_action(decision, state, force_fresh_tree || commit_recovered);
        last_penalty = root_->state->routing_penalty * 0;
        state = root_->state.get();
        done = should_route == 1
            ? state->_done_mapping_route()
            : state->_done_mapping();
        done_without_route = state->_done_mapping();
        if (ALWAYSROUTE) {
            done_without_route = 2;
        }
        if (done_without_route == 2 && dumped == 0 && state->II == 1) {
            done = state->_done_mapping_route();
        }
        if (successful_state_) {
            done = 2;
        }
        if (dumped == 1) {
            done = 1;
        }
        if (history.enabled() && !successful_state_ &&
            (dumped != 0 || done == 2) && restore_prefix()) continue;
    }

    shutdown_executor();
    const std::chrono::steady_clock::time_point end =
        std::chrono::steady_clock::now();
    const double total_time_ms =
        std::chrono::duration<double, std::milli>(end - start).count();
    std::printf("\n");
    if (root_->state->commit_fallback) commit_counters.print();
    history.print();

    Env* successful_state = nullptr;
    if (done == 1 && dumped == 0 && root_->state->routing_penalty > 0) {
        successful_state = root_->state.get();
    }
    else if (successful_state_) {
        successful_state = successful_state_.get();
    }
    if (successful_state != nullptr) {
        return finalize_parallel_mapping(successful_state, total_time_ms)
            ? 1
            : 0;
    }

    if (done != 1) {
        std::cout << "done by 2" << std::endl;
    }
    state = root_->state.get();
    for (std::size_t i = 0; i < state->op_mapping_list.size(); ++i) {
        const std::vector<int>& mapping = state->op_mapping_list[i];
        if (mapping.size() >= 2u) {
            std::cout << "[" << mapping[0] << ", " << mapping[1] << "] ";
        }
    }
    std::cout << std::endl;
    std::cout << "[mapper] mapping attempt failed" << std::endl;
    std::printf("max Inst per PE is %d\n", state->maxInst);
    std::cout << "How many routing pe added: "
              << state->current_routepe.size() << std::endl;
    std::printf("Routing penalty: %d\n", state->routing_penalty);
    std::printf("Total nodes num: %d\n", state->num_nodes);
    std::printf("Total running time : %lf MilliSeconds\n", total_time_ms);
    return 0;
}

} // namespace detail

int ParallelMctsFacade::find_solution(
    int simulations_number,
    int CGRA_size,
    int should_route,
    int forget) {
    // RunMapper historically allocates this facade with new and never deletes
    // it.  The compatibility call is therefore consuming: self_owner releases
    // the tiny wrapper as well as its root on every return and exception path.
    std::unique_ptr<ParallelMctsFacade, ConsumingDeleter> self_owner(this);
    try {
        std::unique_ptr<Env> initial_state = root_->release_state();
        root_.reset();
        if (!initial_state) {
            throw std::runtime_error("parallel MCTS root has no state");
        }

        // Modulo mapping is deliberately outside this implementation.  Keep
        // its behavior on the authoritative serial engine.
        if (initial_state->II != 1) {
            std::cout
                << "[parallel-mcts] II=" << initial_state->II
                << " is outside dynamic mapping; using serial MCTS."
                << std::endl;
            Node* serial_root = new Node(initial_state.get());
            initial_state.release();
            MonteCarloTreeSearch serial_search(serial_root);
            return serial_search.find_solution(
                simulations_number,
                CGRA_size,
                should_route,
                forget);
        }

        ParallelMctsOptions options = options_;
        options.seed = detail::invocation_seed(options.seed);
        const std::size_t attempts = options.search_attempts;
        if (attempts > 1u) {
            std::cout << "[parallel-mcts] maximum search attempts="
                      << attempts << std::endl;
        }
        for (std::size_t attempt = 0u; attempt < attempts; ++attempt) {
            // Keep one pristine state for the authoritative serial fallback.
            // Parallel attempts mutate only their own lightweight clones.
            std::unique_ptr<Env> attempt_state(initial_state->envCopy());
            ParallelMctsOptions attempt_options = options;
            attempt_options.seed = detail::attempt_seed(options.seed, attempt);
            if (attempt > 0u) {
                std::cout << "[parallel-mcts] deterministic retry "
                          << (attempt + 1u) << "/" << attempts << std::endl;
            }
            detail::ParallelMctsEngine engine(
                std::move(attempt_state),
                attempt_options,
                simulations_number);
            const int result = engine.find_solution(
                simulations_number,
                CGRA_size,
                should_route,
                forget);
            if (result == 1) {
                return 1;
            }
        }

        // Parallel tree search is speculative and can choose a different
        // path from the established mapper on fragile clustered graphs.
        // Preserve compatibility only after the configured parallel attempts
        // fail; successful common cases never pay this fallback cost.
        std::cout
            << "[parallel-mcts] parallel search exhausted; using serial fallback."
            << std::endl;
        const std::size_t serial_attempts = 2u;
        for (std::size_t serial_attempt = 0u;
             serial_attempt < serial_attempts;
             ++serial_attempt) {
            std::unique_ptr<Env> serial_state;
            if (serial_attempt + 1u == serial_attempts) {
                serial_state = std::move(initial_state);
            }
            else {
                serial_state.reset(initial_state->envCopy());
            }
            if (serial_attempt > 0u) {
                std::cout << "[parallel-mcts] serial fallback retry "
                          << (serial_attempt + 1u) << "/"
                          << serial_attempts << std::endl;
            }
            Node* serial_root = new Node(serial_state.get());
            serial_state.release();
            MonteCarloTreeSearch serial_search(serial_root);
            const int serial_result = serial_search.find_solution(
                simulations_number,
                CGRA_size,
                should_route,
                forget);
            if (serial_result == 1) {
                return 1;
            }
        }
        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "[parallel-mcts] search failed: "
                  << error.what() << std::endl;
        return 0;
    }
    catch (...) {
        std::cerr << "[parallel-mcts] search failed with an unknown exception"
                  << std::endl;
        return 0;
    }
}

} // namespace parallel
} // namespace ariadne
