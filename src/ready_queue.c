
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include "ready_queue.h"

/**
 * @brief Initializes a ready queue with the given capacity.
 *
 * Allocates the internal pointer array. The caller must eventually call
 * ready_queue_destroy() to release the allocation.
 */
ReadyQueueStatus ready_queue_init(ReadyQueue *queue, size_t capacity) {
    if (queue == NULL || capacity == 0)
        return READY_QUEUE_INVALID_ARGUMENT;

    /* Prevent integer overflow in capacity * sizeof(Process *) */
    if (capacity > SIZE_MAX / sizeof(Process *))
        return READY_QUEUE_INVALID_ARGUMENT;

    Process **items = malloc(capacity * sizeof(Process *));
    if (items == NULL)
        return READY_QUEUE_OUT_OF_MEMORY;

    queue->items = items;
    queue->capacity = capacity;
    queue->size = 0;
    queue->head = 0;
    queue->tail = 0;

    return READY_QUEUE_OK;
}

/**
 * @brief Adds a process to the back of the queue (FIFO).
 *
 * Runs in O(1) time. Wraps the tail index around to 0 when it reaches capacity.
 */
ReadyQueueStatus ready_queue_enqueue(ReadyQueue *queue, Process *process) {
    /* Reject NULL pointers and uninitialized/destroyed queues */
    if (queue == NULL || process == NULL || queue->items == NULL)
        return READY_QUEUE_INVALID_ARGUMENT;

    if (queue->size == queue->capacity)
        return READY_QUEUE_FULL;

    queue->items[queue->tail] = process;

    /* Advance tail with wraparound (avoids division from modulo) */
    queue->tail++;
    if (queue->tail == queue->capacity)
        queue->tail = 0;

    queue->size++;
    return READY_QUEUE_OK;
}

/**
 * @brief Removes and returns the process at the front of the queue.
 *
 * Sets *process to NULL on failure so callers never use a stale pointer.
 * Does not free the Process itself; ownership remains with the caller.
 */
ReadyQueueStatus ready_queue_dequeue(ReadyQueue *queue, Process **process) {
    if (process == NULL)
        return READY_QUEUE_INVALID_ARGUMENT;

    /* Clear output parameter upfront for safe failure handling */
    *process = NULL;

    if (queue == NULL || queue->items == NULL)
        return READY_QUEUE_INVALID_ARGUMENT;

    if (queue->size == 0)
        return READY_QUEUE_EMPTY;

    *process = queue->items[queue->head];

    /* Clear slot to avoid leaving dangling pointers in the backing array */
    queue->items[queue->head] = NULL;

    /* Advance head with wraparound */
    queue->head++;
    if (queue->head == queue->capacity)
        queue->head = 0;

    queue->size--;
    return READY_QUEUE_OK;
}

/**
 * @brief Returns the front process without removing it from the queue.
 *
 * Sets *process to NULL on failure. Runs in O(1) time.
 */
ReadyQueueStatus ready_queue_peek(const ReadyQueue *queue, Process **process) {
    if (process == NULL)
        return READY_QUEUE_INVALID_ARGUMENT;

    *process = NULL;

    if (queue == NULL || queue->items == NULL)
        return READY_QUEUE_INVALID_ARGUMENT;

    if (queue->size == 0)
        return READY_QUEUE_EMPTY;

    *process = queue->items[queue->head];
    return READY_QUEUE_OK;
}

/**
 * @brief Checks whether the queue has no elements.
 *
 * Treats NULL or uninitialized/destroyed queues as empty.
 */
bool ready_queue_is_empty(const ReadyQueue *queue) {
    return queue == NULL || queue->items == NULL || queue->size == 0;
}

/**
 * @brief Checks whether the queue has reached its capacity.
 *
 * Returns false for NULL or uninitialized queues 
 * (note: false here does not guarantee enqueue() will succeed,
 *  since the queue itself may be invalid).
 */
bool ready_queue_is_full(const ReadyQueue *queue) {
    if (queue == NULL || queue->items == NULL)
        return false;

    return queue->size == queue->capacity;
}

/**
 * @brief Returns the number of processes currently in the queue.
 *
 * Returns 0 if queue is NULL or uninitialized/destroyed.
 */
size_t ready_queue_size(const ReadyQueue *queue) {
    if (queue == NULL || queue->items == NULL)
        return 0;

    return queue->size;
}

/** @brief Frees the internal array and resets the queue to an empty state.
  * Safe to call with NULL or on an already-destroyed queue (idempotent).
  * Does NOT free the individual Process objects stored in the queue.
 */
void ready_queue_destroy(ReadyQueue *queue) {
    if (queue == NULL)
        return;

    free(queue->items);

    /* Reset fields so subsequent calls fail safely instead of using freed memory */
    queue->items = NULL;
    queue->capacity = 0;
    queue->size = 0;
    queue->head = 0;
    queue->tail = 0;
}
