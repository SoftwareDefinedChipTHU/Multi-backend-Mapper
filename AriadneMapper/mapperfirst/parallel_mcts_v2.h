#pragma once

#include "montecarlo.h"
#include "parallel_rollout_executor.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace ariadne {
namespace parallel {

constexpr std::size_t kMaxRolloutWorkers = 64u;

// Environment variables remain the fallback configuration. RunMapper parses
// the CLI once and passes an immutable per-run options snapshot to the facade.
struct ParallelMctsOptions {
    std::size_t worker_count;
    std::size_t max_in_flight;
    bool max_in_flight_configured;
    std::size_t search_attempts;
    std::uint64_t seed;

    ParallelMctsOptions();
    static ParallelMctsOptions from_environment();
    static ParallelMctsOptions from_environment(
        std::size_t worker_count_override);
};

std::size_t configured_worker_count();
bool parallel_mcts_enabled();

// Source-compatible owner for RunMapper's historical `new MULNode(newEnv)`.
// Unlike the legacy MULNode, construction takes ownership without cloning the
// Env a second time.
class ParallelMctsRoot {
public:
    explicit ParallelMctsRoot(Env* owned_state);
    ~ParallelMctsRoot();

    ParallelMctsRoot(const ParallelMctsRoot&) = delete;
    ParallelMctsRoot& operator=(const ParallelMctsRoot&) = delete;

private:
    friend class ParallelMctsFacade;
    std::unique_ptr<Env> release_state();

    std::unique_ptr<Env> state_;
};

// Compatibility facade for the existing RunMapper call sequence. All real
// search state and all worker threads are scoped to find_solution(). The
// historical caller allocates with new and never deletes, so find_solution()
// is deliberately consuming; the private destructor prevents stack or
// external smart-pointer ownership from silently becoming a double delete.
class ParallelMctsFacade {
public:
    explicit ParallelMctsFacade(ParallelMctsRoot* owned_root);
    ParallelMctsFacade(
        ParallelMctsRoot* owned_root,
        const ParallelMctsOptions& options);

    ParallelMctsFacade(const ParallelMctsFacade&) = delete;
    ParallelMctsFacade& operator=(const ParallelMctsFacade&) = delete;

    int find_solution(
        int simulations_number,
        int CGRA_size,
        int should_route,
        int forget);

private:
    struct ConsumingDeleter {
        void operator()(ParallelMctsFacade* facade) const;
    };

    ~ParallelMctsFacade();
    std::unique_ptr<ParallelMctsRoot> root_;
    ParallelMctsOptions options_;
};

namespace detail {

struct ParallelTreeNode;

struct ParallelTreeEdge {
    int action;
    PlacementMode mode;
    std::unique_ptr<ParallelTreeNode> child;

    ParallelTreeEdge(
        int selected_action,
        PlacementMode selected_mode,
        std::unique_ptr<ParallelTreeNode> owned_child);
    ParallelTreeEdge(ParallelTreeEdge&& other) noexcept;
    ParallelTreeEdge& operator=(ParallelTreeEdge&& other) noexcept;

    ParallelTreeEdge(const ParallelTreeEdge&) = delete;
    ParallelTreeEdge& operator=(const ParallelTreeEdge&) = delete;
};

// Only the coordinator thread may access a ParallelTreeNode.  Workers receive
// Env clones and never receive tree pointers.
struct ParallelTreeNode {
    explicit ParallelTreeNode(
        std::unique_ptr<Env> owned_state,
        ParallelTreeNode* parent_node = nullptr);

    std::unique_ptr<Env> state;
    ParallelTreeNode* parent;
    std::vector<ParallelTreeEdge> edges;
    std::array<std::vector<int>, 2> remaining_actions;
    std::array<bool, 2> candidates_initialized;
    std::uint64_t visits;
    double reward;
    std::uint64_t in_flight;
};

struct RolloutJob {
    double router_cost_before = 0;
    std::uint64_t id;
    std::uint64_t seed;
    PlacementMode initial_mode;
    PlacementMode steady_mode;
    // The coordinator keeps the entire search tree alive until every pending
    // rollout is received. Workers may therefore borrow this immutable leaf
    // state and perform the logically-const envCopy() themselves, moving the
    // expensive clone off the coordinator's serial critical path.
    const Env* source_state;

    RolloutJob(
        std::uint64_t job_id,
        std::uint64_t job_seed,
        PlacementMode first_mode,
        PlacementMode following_mode,
        const Env* borrowed_source_state);
    RolloutJob(RolloutJob&& other) noexcept;
    RolloutJob& operator=(RolloutJob&& other) noexcept;

    RolloutJob(const RolloutJob&) = delete;
    RolloutJob& operator=(const RolloutJob&) = delete;
};

struct RolloutOutcome {
    explicit RolloutOutcome(std::uint64_t job_id);
    RolloutOutcome(RolloutOutcome&& other) noexcept;
    RolloutOutcome& operator=(RolloutOutcome&& other) noexcept;

    RolloutOutcome(const RolloutOutcome&) = delete;
    RolloutOutcome& operator=(const RolloutOutcome&) = delete;

    std::uint64_t id;
    double reward;
    signed int penalty;
    MappingStatus status;
    std::unique_ptr<Env> solution;
    std::exception_ptr error;
};

struct SearchDecision {
    bool solution_found;
    ParallelTreeNode* child;
    int action;
    PlacementMode mode;

    SearchDecision();
};

struct PendingRollout {
    PendingRollout();
    explicit PendingRollout(ParallelTreeNode* selected_leaf);

    ParallelTreeNode* leaf;
};

class ParallelMctsEngine {
public:
    ParallelMctsEngine(
        std::unique_ptr<Env> initial_state,
        const ParallelMctsOptions& options,
        int simulation_budget);
    ~ParallelMctsEngine();

    ParallelMctsEngine(const ParallelMctsEngine&) = delete;
    ParallelMctsEngine& operator=(const ParallelMctsEngine&) = delete;

    int find_solution(
        int simulations_number,
        int CGRA_size,
        int should_route,
        int forget);

private:
    typedef ParallelRolloutExecutor<RolloutJob, RolloutOutcome> Executor;

    SearchDecision best_action(
        int simulation_budget,
        int should_route,
        int done_without_route);
    ParallelTreeNode* tree_policy(
        ParallelTreeNode* node,
        PlacementMode initial_mode,
        PlacementMode steady_mode);
    ParallelTreeNode* expand(
        ParallelTreeNode* node,
        PlacementMode mode);
    ParallelTreeEdge* best_child(
        ParallelTreeNode* node,
        PlacementMode mode,
        double exploration_scalar,
        bool prefer_actions = false);
    void initialize_candidates(
        ParallelTreeNode* node,
        PlacementMode mode);
    void mark_in_flight(ParallelTreeNode* node, int delta);
    void commit_rollout(ParallelTreeNode* node, double reward);
    void reroot_after_action(
        const SearchDecision& decision,
        Env* advanced_state,
        bool force_fresh_tree);
    void shutdown_executor();

    static RolloutOutcome perform_rollout(RolloutJob job) noexcept;
    static std::uint64_t derive_seed(
        std::uint64_t base_seed,
        std::uint64_t job_id);

    ParallelMctsOptions options_;
    std::unique_ptr<ParallelTreeNode> root_;
    std::array<std::vector<int>, 2> excluded_actions_;
    std::unique_ptr<Env> successful_state_;
    std::unique_ptr<Executor> executor_;
    std::mt19937_64 selection_rng_;
    std::uint64_t next_job_id_;
    int forget_count_;
    double exploration_scalar_;
};

} // namespace detail
} // namespace parallel
} // namespace ariadne
