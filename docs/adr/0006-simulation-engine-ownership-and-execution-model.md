# ADR-0006: Simulation Engine Ownership and Event-Driven Execution Model

- **Status:** Accepted
- **Date:** 2027-01-01

## Context

The simulator originally left runtime `Process` arrays caller-owned (`Process **processes`), which forced callers to allocate, initialize, reset, and free mutable `Process` objects between algorithm runs. It also left ownership, zero-process behavior, equal-timestamp ordering, and context-switch accounting underspecified before implementing `src/simulation.c`.

## Decision

Define the [`Simulation`](../../include/simulation.h) contract with clear ownership and execution semantics:

- **Single owner of runtime resources:** `Simulation` owns:
  - `Scheduler scheduler` (policy instance),
  - `Process *processes` (allocated once from immutable `const ProcessSpec *specs`; never reallocated so non-owning pointers held by schedulers and ready queues stay valid),
  - `TimelineBuffer timeline` (execution history),
  - `int64_t current_time` (simulation clock), and
  - lifecycle state (`SimulationState state` + `bool initialized`).
- **Explicit zero-initialization and safe lifecycle:**
  - Callers must zero-initialize `Simulation` (`Simulation simulation = {0};`). `simulation_init()` rejects instances where `initialized == true` or any resource/state field is non-zero/non-`NULL`.
  - Partial initialization failures must clean up allocated resources before returning.
  - `simulation_run()` runs only once (`initialized == true && state == SIMULATION_NOT_STARTED`).
  - `simulation_destroy()` is `NULL`-safe and idempotent, resetting `initialized = false` and all fields to zero/`NULL`.
- **Input validation and empty workloads:**
  - `specs` must be pre-sorted in non-decreasing `arrival_time` order, with unique `pid >= 0`, `burst_time > 0`, and `arrival_time >= start_time`.
  - `start_time >= 0`, `context_switch_cost >= 0`, and `initial_timeline_capacity > 0`.
  - `process_count == 0` is permitted (allowing `specs == NULL`), allocating no process array and completing immediately with an empty timeline.
- **Public read-only accessors:**
  - `simulation_get_timeline()` returns a borrowed `Timeline` value view (`{ NULL, 0 }` when `NULL` or uninitialized).
  - `simulation_get_processes(simulation, &count)` returns a borrowed `const Process *` array (setting `*count = 0` on failure or when `process_count == 0`).
- **Execution and accounting rules:**
  - **Event-driven clock:** Advance to the next meaningful event (arrival, completion, or algorithm execution boundary) rather than ticking one unit at a time.
  - **Equal-timestamp order at `t`:** (1) process all arrivals at `t`, (2) evaluate preemption, (3) re-enqueue a preempted process after arrivals at `t`, (4) select and dispatch the next process.
  - **Context-switch tracking:** Track `int last_pid` (initialized to `TIMELINE_NO_PID`, reset on idle). Initial dispatch and idle-to-process dispatch incur no cost; switching directly from one process to a different process records a `TIMELINE_CONTEXT_SWITCH` segment (with `TIMELINE_NO_PID`) when `context_switch_cost > 0`.

## Alternatives Considered

- **Caller-owned `Process **processes`:** Avoids copying specs into runtime structs, but spreads lifecycle/reset responsibility across callers and risks dangling pointers or mutated workloads between algorithm runs.
- **Tick-by-tick simulation loop:** Trivial to implement for small bursts, but scales poorly with large `int64_t` burst or arrival times.
- **Rejecting `process_count == 0`:** Slightly simpler validation, but forces callers to special-case empty workloads before initializing a simulation.
- **Returning `const TimelineBuffer *` instead of `Timeline`:** Reuses `timeline_buffer_*` helpers directly, but leaks internal `capacity` instead of exposing a minimal read-only view.

## Consequences

### Positive
- Callers can pass the same immutable `const ProcessSpec *` array to multiple algorithms cleanly.
- Pointer stability is guaranteed because `processes` is never reallocated after initialization.
- Deterministic equal-timestamp ordering and context-switch accounting produce textbook-consistent Gantt charts and metrics.
- `bool initialized` cleanly separates uninitialized structs from valid zero-process simulations.

### Negative / Trade-offs
- `simulation_init()` must validate uniqueness and ordering of `specs` upfront (and handle cleanup across three owned subsystems).
- Borrowed views from `simulation_get_timeline()` and `simulation_get_processes()` become invalid after `simulation_destroy()` (and timeline views may be invalidated by buffer growth during `simulation_run()`).
- Event-driven dispatch requires care when determining whether a context switch applies before passing the post-switch timestamp to `select_next()`.
