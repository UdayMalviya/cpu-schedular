# Code Review Fixes & Rationale

- **Date:** 2026-12-29
- **Branch:** `feature/simulation`
- **Compiler Flags:** `-std=c23 -Wall -Wextra -Werror -Wpedantic -g`

This document records the fixes applied after reviewing the repository, why each change was necessary, and how the previous code or design would fail.

## Summary Table

| # | Severity | Area | File(s) | Issue Fixed |
|---|----------|------|---------|-------------|
| 1 | Build failure | `timeline_buffer` | [`include/timeline_buffer.h`](../include/timeline_buffer.h), [`src/timeline_buffer.c`](../src/timeline_buffer.c) | `static` helper declared in header and unused under `-Werror` |
| 2 | Bug | `timeline_buffer` | [`src/timeline_buffer.c`](../src/timeline_buffer.c) | `initial_capacity == 0` succeeded but could never grow |
| 3 | Bug / Leak risk | `timeline_buffer` | [`include/timeline_buffer.h`](../include/timeline_buffer.h), [`src/timeline_buffer.c`](../src/timeline_buffer.c) | Missing reinit guard, `destroy()`, and `append()` |
| 4 | UB / Design | `timeline` | [`include/timeline.h`](../include/timeline.h), [`include/simulation.h`](../include/simulation.h) | Duplicate `Timeline` vs. `TimelineBuffer` struct (strict-aliasing risk) |
| 5 | Design gap | `scheduler` | [`include/scheduler.h`](../include/scheduler.h) | No queue capacity field in `SchedulerConfig` for fixed-size `ReadyQueue` |
| 6 | Design gap | `scheduler` | [`include/scheduler.h`](../include/scheduler.h) | Undocumented timing/tie-breaking contracts for callbacks |
| 7 | Design gap | `simulation` | [`include/simulation.h`](../include/simulation.h) | Undocumented ownership and sorting contract for `Simulation.processes` |
| 8 | Design gap | `timeline` | [`include/timeline.h`](../include/timeline.h) | Undefined `pid` value for idle and context-switch segments |
| 9 | Design gap | `process` | [`include/process.h`](../include/process.h) | Undocumented `priority` ordering convention |
| 10 | Build bug | Build | [`Makefile`](../Makefile) | Header-only edits did not trigger recompilation |
| 11 | Consistency | `timeline_buffer` | [`src/timeline_buffer.c`](../src/timeline_buffer.c) | `SIZE_MAX` overflow returned `OUT_OF_MEMORY` instead of `INVALID_ARGUMENT` |
| 12 | Consistency | `ready_queue` | [`src/ready_queue.c`](../src/ready_queue.c), [`include/ready_queue.h`](../include/ready_queue.h) | `ready_queue_size()` skipped `queue->items == NULL` check |
| 13 | Doc drift | ADR | [`docs/adr/0002-...md`](adr/0002-separate-immutable-spec-from-runtime-process-state.md) | ADR-0002 did not reflect `TimelineSegmentType`, `TIMELINE_NO_PID`, or `Timeline` view |
| 14 | Hygiene | Misc | `main.c`, `process.h`, `ready_queue.c`, `README.md`, headers | Typos, truncated comment, unused includes, `main(void)`, trailing newlines |

---

## 1. Build-Breaking & Bug Fixes

### 1.1 `static` function prototype in header (`timeline_buffer_grow`)

* **Previous code:**
  [`include/timeline_buffer.h`](../include/timeline_buffer.h) declared `static TimelineBufferStatus timeline_buffer_grow(TimelineBuffer *buffer);`, and [`src/timeline_buffer.c`](../src/timeline_buffer.c) defined it without calling it anywhere.
* **Why it fails:**
  1. In `src/timeline_buffer.c`, GCC fails the build immediately under `-Werror`:
     `error: 'timeline_buffer_grow' defined but not used [-Werror=unused-function]`
  2. In C, `static` in a header gives *every* `.c` file that includes the header its own private declaration. Any translation unit including `timeline_buffer.h` (or `simulation.h`, which includes it) gets:
     `warning: 'timeline_buffer_grow' declared 'static' but never defined [-Wunused-function]`
     which also becomes a hard build failure under `-Werror`.
* **Fix & why it's necessary:**
  Removed the `static` declaration from `timeline_buffer.h`, kept `timeline_buffer_grow()` strictly internal to `timeline_buffer.c`, and called it from `timeline_buffer_append()`. This enforces encapsulation and keeps header includes warning-free.

### 1.2 Zero-capacity initialization trap in `timeline_buffer_init()`

* **Previous code:**
  `timeline_buffer_init(buffer, 0)` returned `TIMELINE_BUFFER_OK` with `segments = NULL` and `capacity = 0`. Meanwhile, `timeline_buffer_grow()` checked:
  `if (buffer == NULL || buffer->capacity == 0 || buffer->segments == NULL) return TIMELINE_BUFFER_INVALID_ARGUMENT;`
* **Why it fails:**
  A caller could "successfully" initialize a buffer with capacity `0`, then fail permanently on the very first append because `timeline_buffer_grow()` refuses to grow a buffer whose `capacity == 0` or `segments == NULL`.
* **Fix & why it's necessary:**
  Rejected `initial_capacity == 0` with `TIMELINE_BUFFER_INVALID_ARGUMENT`, matching `ready_queue_init()` in [`src/ready_queue.c`](../src/ready_queue.c). Every successfully initialized `TimelineBuffer` now satisfies the invariant `segments != NULL && capacity > 0`.

### 1.3 Reinitialization leak risk & missing lifecycle API

* **Previous code:**
  `timeline_buffer_init()` unconditionally set `buffer->segments = NULL; buffer->capacity = 0; buffer->size = 0;` without checking if the buffer already owned an allocation. Neither `timeline_buffer_destroy()` nor `timeline_buffer_append()` existed, even though `TIMELINE_BUFFER_INVALID_SEGMENT` and `TIMELINE_BUFFER_INVALID_ORDER` were already defined in the status enum.
* **Why it fails:**
  Calling `timeline_buffer_init()` twice on the same buffer silently overwrites the existing `segments` pointer and leaks the heap allocation. Without `destroy()` and `append()`, the buffer could neither free its memory nor be used by the simulation engine (leaving `timeline_buffer_grow()` dead code).
* **Fix & why it's necessary:**
  * Documented zero-initialization (`TimelineBuffer buffer = {0};`) as a precondition and rejected buffers where `buffer->segments != NULL || buffer->capacity != 0`, matching `scheduler_init()`.
  * Added NULL-safe, idempotent `timeline_buffer_destroy()`.
  * Added `timeline_buffer_append()` with `timeline_segment_is_valid()` and chronological order enforcement (`start_time >= prev.end_time`), fulfilling the existing status enum codes.

### 1.4 Duplicate `Timeline` vs. `TimelineBuffer` structs (strict-aliasing risk)

* **Previous code:**
  [`include/simulation.h`](../include/simulation.h) defined `Timeline { TimelineSegment *segments; size_t size; size_t capacity; }`, and [`include/timeline_buffer.h`](../include/timeline_buffer.h) defined `TimelineBuffer` with the exact same three fields. `Simulation` stored a `TimelineBuffer`, while `simulation_get_timeline()` returned `const Timeline *`.
* **Why it fails:**
  In C, two distinct `typedef struct` types are incompatible types even when their field layouts are identical. Casting `const TimelineBuffer *` to `const Timeline *` inside `simulation_get_timeline()` violates C's strict-aliasing rules (undefined behavior), allowing optimizing compilers to miscompile reads through the returned pointer. Exposing `capacity` in the public `Timeline` type also leaks an internal allocation detail.
* **Fix & why it's necessary:**
  Removed the duplicate struct from `simulation.h`, defined a single read-only view struct in [`include/timeline.h`](../include/timeline.h):
  ```c
  typedef struct {
      const TimelineSegment *segments;
      size_t size;
  } Timeline;
  ```
  and updated `simulation_get_timeline()` to return `Timeline` by value (`{ NULL, 0 }` on `NULL`). Returning a 2-word view has zero heap or aliasing overhead and prevents callers from mutating internal buffer storage or relying on `capacity`.

---

## 2. Design & Contract Fixes

### 2.1 `SchedulerConfig.max_processes` for fixed-capacity ready queues

* **Previous code:**
  `SchedulerConfig` in [`include/scheduler.h`](../include/scheduler.h) contained only `int64_t time_quantum;`.
* **Why it fails:**
  Per [ADR-0003](adr/0003-fixed-capacity-non-owning-circular-ready-queue.md), `ReadyQueue` is fixed-capacity and requires `capacity > 0` at initialization time. Because `SchedulerOps.init(void **state, const SchedulerConfig *config)` only receives `SchedulerConfig`, algorithms like FCFS and Round Robin had no way to know how large a `ReadyQueue` to allocate.
* **Fix & why it's necessary:**
  Added `size_t max_processes;` to `SchedulerConfig` and documented that queue-backed algorithms require a positive value while other algorithms may ignore it.

### 2.2 Unspecified scheduler callback contracts

* **Previous code:**
  [`include/scheduler.h`](../include/scheduler.h) did not specify:
  1. Whether `current_time` passed to `select_next()` is *before* or *after* adding `context_switch_cost`.
  2. Whether newly arriving processes or a preempted process are passed to `on_process_ready()` first when both occur at the exact same timestamp `t`.
  3. That `should_preempt()` cannot distinguish "do not preempt" from invalid-argument errors (already mentioned in ADR-0004, but missing from the header doc).
* **Why it fails:**
  * If `select_next()` records the slice start time *before* `context_switch_cost` is added, Round Robin's time quantum expires early by `context_switch_cost` ticks.
  * In Round Robin, re-enqueuing the preempted process before new arrivals at the same timestamp produces textbook-wrong Gantt charts and turnaround times.
* **Fix & why it's necessary:**
  Documented all three invariants directly on `SchedulerOps` so the simulation engine and every algorithm implementation agree on one exact contract.

### 2.3 Undocumented `Simulation.processes` ownership and sorting

* **Previous code:**
  [`include/simulation.h`](../include/simulation.h) stored `Process **processes`, `size_t process_count`, and `size_t next_arrival_index`, without stating whether the array is owned, copied, or sorted by `simulation_init()`.
* **Why it fails:**
  An arrival cursor (`next_arrival_index`) only works if `processes` is sorted in non-decreasing `arrival_time` order. Without a documented contract, callers risk either passing unsorted workloads (missing/delaying arrivals) or double-freeing / prematurely freeing `Process` objects.
* **Fix & why it's necessary:**
  Documented that `Simulation` must be zero-initialized, borrows `processes` (caller keeps the array and objects alive), expects non-decreasing `arrival_time` order without sorting/copying, and requires non-negative `start_time` and `context_switch_cost`.

### 2.4 Missing sentinel `pid` for non-process timeline segments

* **Previous code:**
  [`include/timeline.h`](../include/timeline.h) added `TIMELINE_IDLE` and `TIMELINE_CONTEXT_SWITCH` to `TimelineSegmentType`, but left `int pid` undocumented for those types.
* **Why it fails:**
  Leaving `pid` uninitialized or using arbitrary values (`0`, `-1`, stale PIDs) breaks timeline printing/tests and can collide with a real process PID `0`.
* **Fix & why it's necessary:**
  Defined `#define TIMELINE_NO_PID (-1)` and enforced in `timeline_buffer_append()` that `TIMELINE_PROCESS` has `pid >= 0` while `TIMELINE_IDLE` and `TIMELINE_CONTEXT_SWITCH` must have `pid == TIMELINE_NO_PID`.

### 2.5 Undocumented `priority` ordering convention

* **Previous code:**
  `ProcessSpec.priority` in [`include/process.h`](../include/process.h) had no ordering comment.
* **Why it fails:**
  Half of OS textbooks/implementations treat lower numbers (e.g., `0` or `1`) as higher priority, and the other half treat higher numbers as higher priority. Leaving it unspecified risks inverted priority scheduling later.
* **Fix & why it's necessary:**
  Documented `lower value = higher priority` directly on the field (easy to invert if coursework requires the opposite).

### 2.6 `Makefile` missed header dependencies

* **Previous code:**
  `$(TARGET): $(SRC)` listed only `.c` files.
* **Why it fails:**
  Editing a header in `include/` (such as changing a struct layout or macro) without touching any `.c` file causes `make` to report `Nothing to be done for 'all'`, leaving a stale binary on disk.
* **Fix & why it's necessary:**
  Added `HEADERS = $(wildcard include/*.h)` and changed the rule to `$(TARGET): $(SRC) $(HEADERS)`.

---

## 3. Consistency, Hygiene & Documentation Fixes

* **`SIZE_MAX` overflow error code consistency:**
  In `timeline_buffer_init()`, overflow on caller-supplied `initial_capacity * sizeof(TimelineSegment)` previously returned `TIMELINE_BUFFER_OUT_OF_MEMORY`, whereas `ready_queue_init()` returns `READY_QUEUE_INVALID_ARGUMENT`. Updated `timeline_buffer_init()` to return `TIMELINE_BUFFER_INVALID_ARGUMENT` for caller-supplied overflow while keeping `TIMELINE_BUFFER_OUT_OF_MEMORY` in `timeline_buffer_grow()` when doubling genuinely hits the address-space limit.
* **`ready_queue_size()` uninitialized guard:**
  `ready_queue_is_empty()` and `ready_queue_is_full()` both checked `queue == NULL || queue->items == NULL`, but `ready_queue_size()` only checked `queue == NULL`. Adding `|| queue->items == NULL` makes all three accessors behave consistently on uninitialized or stale structs.
* **ADR-0002 drift:**
  Updated [`docs/adr/0002-separate-immutable-spec-from-runtime-process-state.md`](adr/0002-separate-immutable-spec-from-runtime-process-state.md) to reflect `TimelineSegmentType`, `TIMELINE_NO_PID`, and the read-only `Timeline` view.
* **Minor cleanup:**
  * Completed the truncated `@brief` comment in [`src/ready_queue.c`](../src/ready_queue.c).
  * Fixed `// mUtable execution info` in [`include/process.h`](../include/process.h).
  * Fixed `"build on C language."` -> `"built in the C language."` and removed trailing whitespace in [`README.md`](../README.md).
  * Removed unused `#include "process.h"` / `"timeline.h"` from [`src/main.c`](../src/main.c) and changed `int main()` to `int main(void)`.
  * Added missing trailing newlines to `Makefile`, `include/process.h`, `include/ready_queue.h`, `include/timeline_buffer.h`, `src/main.c`, `src/ready_queue.c`, and `src/timeline_buffer.c`.

---

## 4. Verification

* **Project build:** Compiled `build/scheduler` with `-Iinclude -std=c23 -Wall -Wextra -Werror -Wpedantic -g` — zero warnings, ran cleanly.
* **Standalone header checks:** Syntax-checked all six headers under `include/` individually with `-std=c23 -Wall -Wextra -Werror -Wpedantic -x c -fsyntax-only` — zero warnings.
* **Smoke tests:** Verified `timeline_buffer_init()` (NULL, zero capacity, `SIZE_MAX` overflow, reinitialization), `timeline_buffer_append()` (valid `PROCESS`/`IDLE`/`CONTEXT_SWITCH`, capacity growth `1 -> 2 -> 4`, invalid time/PID/type rejection, overlap rejection), `timeline_buffer_destroy()` (idempotency, NULL safety, post-destroy append rejection), and `ready_queue_size()` (NULL and `items == NULL` with stale `size`). All assertions passed.
