# ADR-0002: Separate Immutable Process Specification from Runtime State

- **Status:** Accepted
- **Date:** 2026-12-20

## Context

The simulator will run the same workload across multiple scheduling algorithms (e.g., FCFS, SJF, Round Robin, Priority) and produce execution timelines and derived metrics (waiting, turnaround, response time). Mixing static input parameters with mutable simulation fields makes it harder to reason about resets, reuse workloads cleanly, or avoid accidental mutation of input data.

Time units also need a consistent, non-overflow-prone type across processes, timelines, and scheduler configuration.

## Decision

- Define [`ProcessSpec`](../../include/process.h) for immutable input attributes: `pid`, `arrival_time`, `burst_time`, and `priority`.
- Define [`ProcessState`](../../include/process.h) (`PROCESS_NEW`, `PROCESS_READY`, `PROCESS_RUNNING`, `PROCESS_TERMINATED`) to make lifecycle transitions explicit.
- Define [`Process`](../../include/process.h) wrapping `ProcessSpec` alongside mutable execution fields: `remaining_time`, `first_start_time`, `completion_time`, `state`, and `has_started`.
- Define [`TimelineSegment`](../../include/timeline.h) (`type`, `pid`, `start_time`, `end_time`) using `TimelineSegmentType` (`TIMELINE_PROCESS`, `TIMELINE_IDLE`, `TIMELINE_CONTEXT_SWITCH`) and sentinel `TIMELINE_NO_PID` (`-1`) for non-process segments to record contiguous execution slices for Gantt/timeline output and analysis.
- Define [`Timeline`](../../include/timeline.h) (`const TimelineSegment *segments`, `size_t size`) as a borrowed read-only view over the timeline storage.
- Use signed 64-bit integers (`int64_t`) for all time fields (and `SchedulerConfig.time_quantum`).

## Alternatives Considered

- **Single flat `Process` struct:** Simpler at first, but blurs the boundary between caller-provided workload data and simulator-managed state.
- **Unsigned time (`uint64_t`):** Prevents negative values at the type level, but introduces wraparound bugs during subtraction and prevents using negative values for sentinel/validation checks (e.g., `current_time < 0` in `scheduler.c`).
- **`int` / 32-bit time:** Risk of overflow on large synthetic workloads or long time horizons.

## Consequences

### Positive
- Workloads can be represented cleanly as `ProcessSpec` arrays and re-instantiated per algorithm run without mutating input specs.
- `has_started` distinguishes "never ran yet" from "started at time `0`" for accurate response-time calculation.
- `int64_t` supports safe negative-value validation checks and very large simulation times.
- `TimelineSegment` decouples execution tracing from scheduling logic and output formatting.

### Negative / Trade-offs
- Slightly larger per-process struct and extra nesting (`process.spec.pid`) compared to a flat struct.
- Validation of negative `arrival_time`, `burst_time`, or invalid state transitions must be enforced at runtime by the simulator/loader.
