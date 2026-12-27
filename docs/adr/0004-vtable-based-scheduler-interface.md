# ADR-0004: Use a Vtable-Based Pluggable Scheduler Interface

- **Status:** Accepted
- **Date:** 2026-12-27

## Context

The simulator needs to support multiple CPU scheduling algorithms—both non-preemptive (e.g., FCFS, SJF, Priority) and preemptive (e.g., Round Robin, SRTF, Preemptive Priority)—under a single simulation engine. Hardcoding algorithm branches (`switch`/`if-else`) inside the engine would tightly couple simulation logic with policy logic and make adding new algorithms error-prone.

## Decision

Introduce a polymorphic C interface in [`include/scheduler.h`](../../include/scheduler.h) and wrapper functions in [`src/scheduler.c`](../../src/scheduler.c):

- **`SchedulerOps` vtable:** Each algorithm provides a `const SchedulerOps` struct containing five required function pointers:
  - `init(void **state, const SchedulerConfig *config)`
  - `destroy(void *state)`
  - `on_process_ready(void *state, Process *process, int64_t current_time)`
  - `select_next(void *state, int64_t current_time)`
  - `should_preempt(void *state, const Process *running_process, int64_t current_time, int64_t remaining_time)`
- **Opaque algorithm state:** `Scheduler` pairs `const SchedulerOps *ops` with `void *state`, letting each algorithm store whatever data structure it needs (e.g., `ReadyQueue` for FCFS/RR, heap/priority queue for SJF/SRTF/Priority).
- **Shared configuration:** Pass `SchedulerConfig` (currently containing `int64_t time_quantum`) to `init`; algorithms that do not need a field ignore it.
- **Explicit status enum:** Return `SchedulerStatus` (`SCHEDULER_OK`, `SCHEDULER_INVALID_ARGUMENT`, `SCHEDULER_OUT_OF_MEMORY`, `SCHEDULER_ERROR`).
- **Strict lifecycle & wrapper validation:**
  - Callers must zero-initialize `Scheduler` (`Scheduler scheduler = {0};`). `scheduler_init()` rejects already-initialized instances and validates that all five callbacks are non-`NULL`.
  - If `ops->init` fails after partially populating `state`, `scheduler_init()` invokes `ops->destroy` and clears `state` to prevent leaks.
  - `scheduler_destroy()` is `NULL`-safe and idempotent, resetting `ops` and `state` to `NULL`.
  - Wrapper functions reject `NULL` pointers, uninitialized schedulers, negative `current_time`, and non-positive `remaining_time` before delegating to callbacks.

## Alternatives Considered

- **Enum + `switch` dispatch in the simulation engine:** Simpler initially, but violates open/closed separation and causes the engine to grow with every new algorithm.
- **Direct algorithm-specific APIs called from `main`:** Prevents running a single generic simulation loop across all algorithms and duplicates timing/metrics logic.
- **Optional (`NULL`-allowed) callbacks (e.g., `should_preempt = NULL` for non-preemptive algorithms):** Slightly less boilerplate in non-preemptive implementations, but weakens contract uniformity and increases the risk of accidentally omitting a callback.

## Consequences

### Positive
- New scheduling algorithms can be added under `src/algorithms/` without modifying the simulation engine or `scheduler.c`.
- Uniform lifecycle, argument validation, and partial-init cleanup live in one place.
- Algorithm internals stay completely encapsulated behind `void *state`.

### Negative / Trade-offs
- Indirect calls through function pointers and `void *` state introduce minor boilerplate and lose static typing on algorithm state inside callbacks.
- Non-preemptive algorithms must still provide a `should_preempt` implementation (returning `false`).
- `should_preempt()` returns `bool` rather than `SchedulerStatus`, so it cannot distinguish "do not preempt" from an invalid argument or internal error.
- `SchedulerConfig` may need to grow (or switch to algorithm-specific config extensions) if future algorithms require additional parameters beyond `time_quantum`.
