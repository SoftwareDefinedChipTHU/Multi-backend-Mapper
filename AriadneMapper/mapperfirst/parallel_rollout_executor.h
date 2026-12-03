#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace ariadne {

// Raised when work is submitted after close(), or when wait_one() is called
// after every accepted job has completed and every completion has been read.
class RolloutExecutorClosed : public std::logic_error {
public:
    explicit RolloutExecutorClosed(const char* message)
        : std::logic_error(message) {}
};

// A reusable, per-search executor for independent rollout jobs.
//
// Properties:
//   * Job and Result may be move-only and need not be default-constructible.
//   * submit() blocks while the bounded input queue is full.
//   * wait_one() blocks without polling and returns results in completion order.
//   * close() stops admission but lets every accepted job finish.
//   * drain() closes, waits for accepted jobs, joins every worker, and rethrows
//     the first worker exception that has not already been read by wait_one().
//   * The destructor performs the same graceful close/join, but cannot rethrow.
//
// The Worker callable is shared by all worker threads. It must therefore be
// safe for concurrent calls. A stateless lambda is the intended integration.
// No worker may access or mutate the MCTS tree. A Job may own its rollout Env,
// or borrow an immutable Env whose lifetime is guaranteed until drain; Result
// should contain all information needed by the coordinator thread.
template <typename Job, typename Result>
class ParallelRolloutExecutor {
public:
    typedef Job job_type;
    typedef Result result_type;
    typedef std::function<Result(Job)> worker_function;

    static_assert(std::is_move_constructible<Job>::value,
        "ParallelRolloutExecutor Job must be move-constructible");
    static_assert(std::is_move_constructible<Result>::value,
        "ParallelRolloutExecutor Result must be move-constructible");

    ParallelRolloutExecutor(
        std::size_t worker_count,
        std::size_t queue_capacity,
        worker_function worker)
        : queue_capacity_(queue_capacity),
          worker_(std::move(worker)),
          accepting_(true),
          active_jobs_(0),
          submitted_jobs_(0),
          completed_jobs_(0),
          received_completions_(0) {
        if (worker_count == 0) {
            throw std::invalid_argument(
                "ParallelRolloutExecutor requires at least one worker");
        }
        if (queue_capacity_ == 0) {
            throw std::invalid_argument(
                "ParallelRolloutExecutor queue capacity must be positive");
        }
        if (!worker_) {
            throw std::invalid_argument(
                "ParallelRolloutExecutor requires a worker function");
        }

        workers_.reserve(worker_count);
        try {
            for (std::size_t i = 0; i < worker_count; ++i) {
                workers_.push_back(std::thread(
                    &ParallelRolloutExecutor::worker_loop, this));
            }
        }
        catch (...) {
            // A partially constructed vector of joinable std::threads would
            // call terminate during stack unwinding. Close and join it first.
            close();
            join_workers();
            throw;
        }
    }

    ~ParallelRolloutExecutor() noexcept {
        close();
        join_workers_noexcept();
    }

    ParallelRolloutExecutor(const ParallelRolloutExecutor&) = delete;
    ParallelRolloutExecutor& operator=(const ParallelRolloutExecutor&) = delete;
    ParallelRolloutExecutor(ParallelRolloutExecutor&&) = delete;
    ParallelRolloutExecutor& operator=(ParallelRolloutExecutor&&) = delete;

    // Blocks until input capacity is available. Ownership of job transfers to
    // the executor only after the wait succeeds. Closing the executor wakes a
    // blocked submitter and throws RolloutExecutorClosed.
    void submit(Job job) {
        // Allocate/move the job before taking the shared queue mutex. Env jobs
        // can be comparatively large, and holding this lock during allocation
        // needlessly prevents workers from publishing completed rollouts.
        std::unique_ptr<Job> queued_job(new Job(std::move(job)));
        std::unique_lock<std::mutex> lock(mutex_);
        input_space_available_.wait(lock, [this] {
            return !accepting_ || jobs_.size() < queue_capacity_;
        });
        if (!accepting_) {
            throw RolloutExecutorClosed(
                "cannot submit to a closed rollout executor");
        }

        // Keeping a stable, exclusively owned Job object in the queue means a
        // worker never has to move a Job while holding the executor mutex. A
        // throwing Job move into the worker callable is caught and reported
        // through the normal completion channel.
        jobs_.push_back(std::move(queued_job));
        ++submitted_jobs_;
        lock.unlock();
        job_available_.notify_one();
    }

    // Waits for one completion. Worker exceptions are rethrown in this caller.
    // A thrown worker exception still counts as one received completion.
    Result wait_one() {
        Completion completion = take_completion();
        if (completion.error) {
            std::rethrow_exception(completion.error);
        }
        return std::move(*completion.result);
    }

    // Stops admission. Accepted queued and active jobs are not discarded.
    // This operation is idempotent and non-blocking.
    void close() noexcept {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            accepting_ = false;
        }
        job_available_.notify_all();
        input_space_available_.notify_all();
        completion_available_.notify_all();
        drained_.notify_all();
    }

    // Gracefully completes accepted jobs and joins all workers. Results remain
    // available through wait_one(). If a buffered completion contains a worker
    // exception, the first such exception is rethrown after all workers join.
    void drain() {
        close();
        {
            std::unique_lock<std::mutex> lock(mutex_);
            drained_.wait(lock, [this] {
                return jobs_.empty() && active_jobs_ == 0;
            });
        }
        join_workers();
        rethrow_first_buffered_exception();
    }

    bool is_closed() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return !accepting_;
    }

    bool is_drained() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return !accepting_ && jobs_.empty() && active_jobs_ == 0;
    }

    std::size_t queue_capacity() const noexcept {
        return queue_capacity_;
    }

    std::size_t queued_jobs() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return jobs_.size();
    }

    std::size_t active_jobs() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return active_jobs_;
    }

    std::size_t buffered_completions() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return completions_.size();
    }

    std::size_t submitted_jobs() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return submitted_jobs_;
    }

    std::size_t completed_jobs() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return completed_jobs_;
    }

    std::size_t received_completions() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return received_completions_;
    }

private:
    struct Completion {
        explicit Completion(Result&& value)
            : result(new Result(std::move(value))) {}

        explicit Completion(std::exception_ptr exception)
            : error(std::move(exception)) {}

        Completion(Completion&&) noexcept = default;
        Completion& operator=(Completion&&) noexcept = default;

        Completion(const Completion&) = delete;
        Completion& operator=(const Completion&) = delete;

        std::unique_ptr<Result> result;
        std::exception_ptr error;
    };

    void worker_loop() noexcept {
        for (;;) {
            std::unique_lock<std::mutex> lock(mutex_);
            job_available_.wait(lock, [this] {
                return !jobs_.empty() || !accepting_;
            });

            if (jobs_.empty()) {
                // A closed executor exits only after the accepted queue drains.
                return;
            }

            std::unique_ptr<Job> job(std::move(jobs_.front()));
            jobs_.pop_front();
            ++active_jobs_;
            lock.unlock();
            input_space_available_.notify_one();

            try {
                Result result = worker_(std::move(*job));
                publish(Completion(std::move(result)));
            }
            catch (...) {
                // The coordinator observes this through wait_one() or drain().
                // If publishing itself fails (normally only allocation failure),
                // the process cannot preserve the executor accounting contract.
                try {
                    publish(Completion(std::current_exception()));
                }
                catch (...) {
                    std::terminate();
                }
            }
        }
    }

    void publish(Completion completion) {
        bool now_drained = false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            completions_.push_back(std::move(completion));
            --active_jobs_;
            ++completed_jobs_;
            now_drained = !accepting_ && jobs_.empty() && active_jobs_ == 0;
        }
        completion_available_.notify_one();
        if (now_drained) {
            drained_.notify_all();
        }
    }

    Completion take_completion() {
        std::unique_lock<std::mutex> lock(mutex_);
        completion_available_.wait(lock, [this] {
            return !completions_.empty() ||
                (!accepting_ && jobs_.empty() && active_jobs_ == 0);
        });

        if (completions_.empty()) {
            throw RolloutExecutorClosed(
                "no more rollout completions are available");
        }

        Completion completion(std::move(completions_.front()));
        completions_.pop_front();
        ++received_completions_;
        return completion;
    }

    void rethrow_first_buffered_exception() const {
        std::exception_ptr first_error;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (typename std::deque<Completion>::const_iterator it =
                     completions_.begin();
                 it != completions_.end(); ++it) {
                if (it->error) {
                    first_error = it->error;
                    break;
                }
            }
        }
        if (first_error) {
            std::rethrow_exception(first_error);
        }
    }

    void join_workers() {
        std::lock_guard<std::mutex> join_lock(join_mutex_);
        for (std::size_t i = 0; i < workers_.size(); ++i) {
            if (workers_[i].joinable()) {
                workers_[i].join();
            }
        }
    }

    void join_workers_noexcept() noexcept {
        try {
            join_workers();
        }
        catch (...) {
            // A join failure means destroying a still-joinable std::thread would
            // terminate anyway. Make that invariant explicit and immediate.
            std::terminate();
        }
    }

    const std::size_t queue_capacity_;
    worker_function worker_;

    mutable std::mutex mutex_;
    std::condition_variable job_available_;
    std::condition_variable input_space_available_;
    std::condition_variable completion_available_;
    std::condition_variable drained_;
    std::deque<std::unique_ptr<Job>> jobs_;
    std::deque<Completion> completions_;
    bool accepting_;
    std::size_t active_jobs_;
    std::size_t submitted_jobs_;
    std::size_t completed_jobs_;
    std::size_t received_completions_;

    std::mutex join_mutex_;
    std::vector<std::thread> workers_;
};

} // namespace ariadne
