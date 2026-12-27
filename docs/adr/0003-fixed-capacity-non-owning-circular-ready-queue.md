# ADR-0003: Use a Fixed-Capacity Non-Owning Circular Ready Queue

- **Status:** Accepted
- **Date:** 2026-12-20

## Context

FIFO-based scheduling algorithms (such as FCFS and Round Robin) need a predictable, fast ready queue that stores `Process` instances without duplicating process structs or performing dynamic memory allocation during every enqueue/dequeue event. In C, unclear ownership and silent failure modes frequently cause double-frees, memory leaks, or dangling pointer bugs.

## Decision

Implement [`ReadyQueue`](../../include/ready_queue.h) ([`src/ready_queue.c`](../../src/ready_queue.c)) with the following properties:

- **Fixed-capacity circular ring buffer:** Allocates one `Process **` backing array in `ready_queue_init()`, with wraparound `head`/`tail` indices (using branch comparison instead of modulo division).
- **Non-owning pointers:** The queue stores pointers to caller-owned `Process` objects and never allocates or frees them.
- **Explicit status enum:** Mutating/fallible operations return `ReadyQueueStatus` (`READY_QUEUE_OK`, `READY_QUEUE_EMPTY`, `READY_QUEUE_FULL`, `READY_QUEUE_INVALID_ARGUMENT`, `READY_QUEUE_OUT_OF_MEMORY`).
- **Defensive safety:**
  - Checks `capacity == 0` and integer overflow (`capacity > SIZE_MAX / sizeof(Process *)`) before `malloc`.
  - Rejects `NULL` pointers and uninitialized/destroyed queues (`queue->items == NULL`).
  - Clears `*process = NULL` upfront on dequeue/peek failure and clears dequeued array slots to `NULL`.
  - `ready_queue_destroy()` is `NULL`-safe and idempotent, resetting all fields to zero/`NULL`.
- **Opaque usage convention:** Callers use the accessor API (`ready_queue_is_empty`, `ready_queue_is_full`, `ready_queue_size`) rather than accessing struct fields directly.

## Alternatives Considered

- **Linked list queue:** Unbounded capacity, but incurs `malloc`/`free` overhead per enqueue/dequeue and worse cache locality.
- **Dynamically resizing array:** Removes fixed-capacity constraint, but complicates error handling (`realloc` failures), breaks strict upfront allocation bounds, and is unnecessary when the maximum number of processes is known before simulation begins.
- **Value-copied `Process` elements:** Avoids pointer lifetime concerns, but breaks shared mutation of `Process` state across the simulator engine and ready queue.

## Consequences

### Positive
- Guaranteed $O(1)$ time for `enqueue`, `dequeue`, and `peek` with zero allocations on the simulation hot path.
- Clear memory ownership prevents double-free bugs between the simulator and algorithms.
- Explicit error codes and defensive pointer clearing make invalid states fail loudly and safely.

### Negative / Trade-offs
- Callers must know or bound the maximum queue capacity upfront; exceeding it returns `READY_QUEUE_FULL`.
- Callers must ensure referenced `Process` objects outlive their presence in the queue.
- Struct fields remain visible in the header (rather than forward-declared opaque type) to allow stack allocation of `ReadyQueue`, so encapsulation relies on convention.
