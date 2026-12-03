/* Compact CGRA kernel: dependency-aware CPU/GPU task placement. */
/* pred[t]: bit p is 1 iff task p must finish before task t. */
/* out[0..3]: resource (0=CPU, 1=GPU)
 * out[4..7]: finish time
 * out[8..11]: scheduling order
 * out[12]: completed-task count
 * out[13]: deadlock/invalid-DAG flag
 * For a valid DAG, out[0..11] are all written; on failure, use out[12..13].
 */
#define TASK_COUNT 4
#define GPU_MEMORY_CAPACITY 6

int agent_schedule_core_small(const unsigned int *pred,
                              const int *cpu_cost,
                              const int *gpu_cost,
                              const int *gpu_memory,
                              int *out)
{
    int dep_ready[TASK_COUNT];
    int cpu_ready = 0;
    int gpu_ready = 0;
    unsigned int scheduled = 0;
    int done = 0;
    for (int i = 0; i < TASK_COUNT; i++) {
		dep_ready[i] = 0;
    }

    while (done < TASK_COUNT) {
        int best = -1;
        int best_on_gpu = 0;
        int best_finish = 0x7fffffff;
        int task;

        for (task = 0; task < TASK_COUNT; ++task) {
            unsigned int bit = 1u << task;

            if ((scheduled & bit) == 0 &&
                (pred[task] & ~scheduled) == 0) {
                int dep = dep_ready[task];
                int cpu_start = cpu_ready < dep ? dep : cpu_ready;
                int cpu_finish = cpu_start + cpu_cost[task];
                int finish = cpu_finish;
                int on_gpu = 0;

                if (gpu_memory[task] <= GPU_MEMORY_CAPACITY) {
                    int gpu_start = gpu_ready < dep ? dep : gpu_ready;
                    int gpu_finish = gpu_start + gpu_cost[task];
                    if (gpu_finish <= cpu_finish) {
                        finish = gpu_finish;
                        on_gpu = 1;
                    }
                }

                /* Ascending scan already provides the original task-ID tie break. */
                if (finish < best_finish) {
                    best = task;
                    best_on_gpu = on_gpu;
                    best_finish = finish;
                }
            }
        }

        if (best < 0) {
            break;
        }

        out[best] = best_on_gpu;
        out[TASK_COUNT + best] = best_finish;
        out[2 * TASK_COUNT + done] = best;

        if (best_on_gpu != 0) {
            gpu_ready = best_finish;
        } else {
            cpu_ready = best_finish;
        }

        scheduled |= 1u << best;
        done++;

        for (task = 0; task < TASK_COUNT; ++task) {
            if ((pred[task] & (1u << best)) != 0 &&
                dep_ready[task] < best_finish) {
                dep_ready[task] = best_finish;
            }
        }
    }

    out[12] = done;
    out[13] = done != TASK_COUNT;
    return done == TASK_COUNT;
}
