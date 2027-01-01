# ADR-0007: Add Execution-Boundary Callback for Event-Driven Scheduling

- **Status:** Accepted
- **Date:** 2027-01-01

## Context

[ADR-0004](0004-vtable-based-scheduler-interface.md) introduced `SchedulerOps` with `init`, `destroy`, `on_process_ready`, `select_next`, and `should_preempt`. That interface works for tick-by-tick stepping, but under an event-driven simulation loop (see [ADR-0006](0006-simulation-engine-ownership-and-execution-model.md)), `should_preempt()` cannot tell the engine *when* the next algorithm-internal event will fire—such as a Round Robin time-quantum expiration.

Without an execution-boundary hook, the simulation engine would either have to fall back to unit-tick stepping or inspect `SchedulerConfig.time_quantum` directly, breaking separation of policy and mechanism.

## Decision

Extend `SchedulerOps` in [`include/scheduler.h`](../../include/scheduler.h) and [`src/scheduler.c`](../../src/scheduler.c):

- **Add `max_run_duration` callback to `SchedulerOps`:**
  ```c
  int64_t (*max_run_duration)(
      void *state,
      const Process *running_process,
      int64_t current_time,
      int64_t remaining_time);
  ```
  Each algorithm returns the maximum continuous duration the currently running process may execute from `current_time` before the scheduler must regain control (e.g., non-preemptive policies return `remaining_time`; Round Robin returns `min(remaining_quantum, remaining_time)`).
- **Add public wrapper `scheduler_max_run_duration()` returning `SchedulerStatus`:**
  - Writes the validated duration to an `int64_t *duration` output parameter.
  - Returns `SCHEDULER_INVALID_ARGUMENT` for `NULL` pointers, uninitialized schedulers, negative `current_time`, or non-positive `remaining_time`.
  - Returns `SCHEDULER_ERROR` when the callback returns an invalid duration (`result <= 0 || result > remaining_time`).
- **Require the callback at initialization:** `scheduler_init()` rejects any `SchedulerOps` with `max_run_duration == NULL`, keeping the uniform non-`NULL` vtable contract from ADR-0004.
- **Additional `SchedulerConfig` and timing contracts:**
  - `SchedulerConfig.max_processes` supplies the upfront capacity needed by `ReadyQueue`-backed algorithms (ADR-0003).
  - `select_next()` receives the dispatch start time after any context-switch cost has elapsed.
  - On preemption at timestamp `t`, `on_process_ready()` is invoked for all newly arrived processes at `t` before re-enqueuing the preempted process.

## Alternatives Considered

- **Track `time_quantum` directly inside `Simulation`:** Simple for Round Robin, but couples the simulation engine to a specific policy and does not generalize to future algorithms (e.g., MLFQ, aging).
- **Tick-by-tick fallback when running preemptive policies:** Avoids modifying `SchedulerOps`, but defeats event-driven progression and degrades badly on large time values.
- **Make `max_run_duration` optional (`NULL`-allowed):** Saves one trivial function in non-preemptive algorithms, but weakens the uniform vtable validation rule established in ADR-0004.
- **Return duration directly (negative on error):** Fewer parameters, but conflates algorithm errors with caller errors instead of using `SchedulerStatus`.

## Consequences

### Positive
- The simulation engine stays completely agnostic to algorithm-specific time slices and preemption timers.
- Caller errors (`SCHEDULER_INVALID_ARGUMENT`) are cleanly separated from buggy algorithm callbacks (`SCHEDULER_ERROR`).
- Supports event-driven progression across non-preemptive, Round Robin, and future multi-level or aging schedulers.

### Negative / Trade-offs
- Every scheduling algorithm—including non-preemptive ones—must implement `max_run_duration` (typically returning `remaining_time`).
- Extends the vtable established in ADR-0004, so any mock/test `SchedulerOps` must also provide this callback.
- The simulation engine must still independently bound execution intervals by the next process arrival time and `remaining_time`.
