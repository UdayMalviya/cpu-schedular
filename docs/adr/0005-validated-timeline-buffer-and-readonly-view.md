# ADR-0005: Use a Validated Dynamic Timeline Buffer with a Read-Only View

- **Status:** Accepted
- **Date:** 2027-01-01

## Context

Unlike `ReadyQueue`, whose maximum size is bounded by the number of processes (see [ADR-0003](0003-fixed-capacity-non-owning-circular-ready-queue.md)), the number of execution segments produced by a simulation is not known upfront—preemptive algorithms, idle gaps, and context switches can produce many more segments than processes.

The timeline must also remain consistent (valid timestamps, valid segment types, proper PIDs, no overlaps) and must be exposed to callers for Gantt charts and metrics without leaking internal buffer capacity or risking strict-aliasing undefined behavior.

## Decision

Implement [`TimelineBuffer`](../../include/timeline_buffer.h) ([`src/timeline_buffer.c`](../../src/timeline_buffer.c)) and the [`Timeline`](../../include/timeline.h) view:

- **Dynamic doubling array:** `timeline_buffer_init()` requires `initial_capacity > 0` and rejects already-initialized buffers (`segments != NULL || capacity != 0`). Capacity doubles on demand inside an internal `static` `timeline_buffer_grow()` helper with `SIZE_MAX` overflow checks.
- **Strict append validation:** `timeline_buffer_append()` takes `TimelineSegment` by value and enforces:
  - `start_time >= 0` and `end_time > start_time`.
  - Valid `TimelineSegmentType` (`TIMELINE_PROCESS`, `TIMELINE_IDLE`, `TIMELINE_CONTEXT_SWITCH`).
  - `pid >= 0` for `TIMELINE_PROCESS`, and `pid == TIMELINE_NO_PID` (`-1`) for idle and context-switch segments.
  - Non-overlapping chronological order (`segment.start_time >= previous.end_time`).
- **Explicit status enum:** `TimelineBufferStatus` distinguishes `TIMELINE_BUFFER_OK`, `TIMELINE_BUFFER_INVALID_ARGUMENT`, `TIMELINE_BUFFER_OUT_OF_MEMORY`, `TIMELINE_BUFFER_INVALID_SEGMENT`, and `TIMELINE_BUFFER_INVALID_ORDER`. Caller-supplied `SIZE_MAX` overflow returns `TIMELINE_BUFFER_INVALID_ARGUMENT`; growth overflow returns `TIMELINE_BUFFER_OUT_OF_MEMORY`.
- **Safe read access & lifecycle:**
  - `timeline_buffer_get()` clears `*segment = NULL` upfront on failure and returns a borrowed pointer valid until the next reallocation or destruction.
  - `timeline_buffer_size()` returns `0` for `NULL`, uninitialized, or destroyed buffers.
  - `timeline_buffer_destroy()` is `NULL`-safe and idempotent, resetting all fields to zero/`NULL`.
- **Read-only value view:** Expose timeline history from the simulation engine as a 2-word `Timeline { const TimelineSegment *segments; size_t size; }` struct returned by value rather than casting `TimelineBuffer *` to a separate struct type.

## Alternatives Considered

- **Fixed-capacity timeline buffer:** Avoids reallocation, but cannot safely hold long preemptive traces (e.g., Round Robin with a small quantum and large bursts).
- **Linked list of segments:** Avoids reallocation invalidation, but hurts cache locality, adds per-segment `malloc`/`free` overhead, and prevents simple index-based access.
- **Returning `const Timeline *` via cast from `TimelineBuffer *`:** Two distinct `typedef struct` types are incompatible in C even with identical layouts, creating strict-aliasing undefined behavior and leaking `capacity`.
- **Allowing `initial_capacity == 0`:** Creates a trap where initialization succeeds but subsequent growth rejects `capacity == 0 || segments == NULL`.

## Consequences

### Positive
- Amortized $O(1)$ appends with strict invariant enforcement at the storage boundary.
- Eliminates strict-aliasing UB and hides internal allocation capacity from consumers.
- Consistent zero-initialization, error-handling, and idempotent destruction patterns across `ReadyQueue`, `Scheduler`, and `TimelineBuffer`.

### Negative / Trade-offs
- Appending may `realloc` the backing array, invalidating pointers previously obtained from `timeline_buffer_get()` or `Timeline.segments`.
- Segment data is copied by value into `timeline_buffer_append()`, though `TimelineSegment` is small (32 bytes on typical 64-bit targets).
- `timeline_buffer_get()` returns `TIMELINE_BUFFER_INVALID_ARGUMENT` for out-of-range indices instead of a dedicated out-of-bounds status code.
