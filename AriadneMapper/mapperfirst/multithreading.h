#pragma once

#include "parallel_mcts_v2.h"

// Preserve the historical RunMapper API without keeping the legacy MUL tree.
// The real class names live in a namespace, so this header does not introduce
// symbols that can collide with the serial MonteCarloTreeSearch implementation.
using MULNode = ariadne::parallel::ParallelMctsRoot;
using MULMonteCarloTreeSearch = ariadne::parallel::ParallelMctsFacade;

// RunMapper snapshots the runtime options once and passes them to the facade;
// no compile-time USETHREAD switch or process-global task configuration is
// required.
// ARIADNE_MCTS_THREADS=1  -> authoritative serial mapper
// ARIADNE_MCTS_THREADS=0  -> automatic worker count (also the default)
// ARIADNE_MCTS_THREADS=N  -> N rollout workers, capped at 64
// ARIADNE_MCTS_INFLIGHT=N -> deterministic outstanding rollout window;
//                            overrides the conservative HIGHQ-cluster default
// ARIADNE_MCTS_ATTEMPTS=N -> failure-only search attempts, clamped to [1, 8]
// ARIADNE_MCTS_SEED=N     -> repeatable base seed (decimal or 0x-prefixed)
// --threads N             -> CLI override for ARIADNE_MCTS_THREADS
