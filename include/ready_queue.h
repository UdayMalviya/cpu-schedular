#ifndef READY_QUEUE_H
#define READY_QUEUE_H

#include "process.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Status codes returned by ready queue operations.
 */
typedef enum {
    READY_QUEUE_OK,                 /**< Operation succeeded. */
    READY_QUEUE_EMPTY,              /**< Queue has no elements to remove or inspect. */
    READY_QUEUE_FULL,               /**< Queue has reached its maximum capacity. */
    READY_QUEUE_INVALID_ARGUMENT,   /**< A required pointer is NULL or queue is uninitialized. */
    READY_QUEUE_OUT_OF_MEMORY       /**< Memory allocation failed during initialization. */
} ReadyQueueStatus;

/**
 * @brief Fixed-capacity circular FIFO queue of Process pointers.
 *
 * Stores non-owning pointers to Process objects; the queue never allocates or
 * frees Process instances itself.
 *
 * Treat this struct as opaque in application code: use the accessor functions
 * rather than reading or modifying fields directly.
 */
typedef struct {
    Process **items;    /**< Backing array of process pointers (owned by the queue). */
    size_t capacity;    /**< Maximum number of processes the queue can hold. */
    size_t size;        /**< Number of processes currently stored. */
    size_t head;        /**< Index of the front element (next to be dequeued). */
    size_t tail;        /**< Index where the next enqueued element will be written. */
} ReadyQueue;

/**
 * @brief Initializes a ready queue with a fixed capacity.
 *
 * Allocates the internal backing array. Must be paired with ready_queue_destroy().
 * Do not call on an already-initialized queue without destroying it first.
 *
 * @param queue    Pointer to the queue structure to initialize. Must not be NULL.
 * @param capacity Maximum number of elements. Must be greater than 0.
 * @return READY_QUEUE_OK on success, READY_QUEUE_INVALID_ARGUMENT if queue is NULL
 *         or capacity is 0 (or overflows allocation size), or
 *         READY_QUEUE_OUT_OF_MEMORY if allocation fails.
 */
ReadyQueueStatus ready_queue_init(ReadyQueue *queue, size_t capacity);

/**
 * @brief Frees the queue's internal array and resets its fields.
 *
 * Does NOT free the Process objects pointed to by the queue. Safe to call with
 * NULL or on an already-destroyed queue.
 *
 * @param queue Pointer to the queue to destroy. May be NULL (no-op).
 */
void ready_queue_destroy(ReadyQueue *queue);

/**
 * @brief Appends a process to the back of the queue in O(1) time.
 *
 * @param queue   Pointer to an initialized queue.
 * @param process Pointer to a Process to enqueue. Must not be NULL. Ownership
 *                remains with the caller.
 * @return READY_QUEUE_OK on success, READY_QUEUE_FULL if at capacity, or
 *         READY_QUEUE_INVALID_ARGUMENT if queue, queue->items, or process is NULL.
 */
ReadyQueueStatus ready_queue_enqueue(ReadyQueue *queue, Process *process);

/**
 * @brief Removes and returns the process at the front of the queue in O(1) time.
 *
 * Sets *process to NULL on failure.
 *
 * @param queue   Pointer to an initialized queue.
 * @param process Output parameter receiving the dequeued Process. Must not be NULL.
 * @return READY_QUEUE_OK on success, READY_QUEUE_EMPTY if the queue is empty, or
 *         READY_QUEUE_INVALID_ARGUMENT if queue, queue->items, or process is NULL.
 */
ReadyQueueStatus ready_queue_dequeue(ReadyQueue *queue, Process **process);

/**
 * @brief Returns the front process without removing it, in O(1) time.
 *
 * Sets *process to NULL on failure.
 *
 * @param queue   Pointer to an initialized queue (not modified).
 * @param process Output parameter receiving the front Process. Must not be NULL.
 * @return READY_QUEUE_OK on success, READY_QUEUE_EMPTY if the queue is empty, or
 *         READY_QUEUE_INVALID_ARGUMENT if queue, queue->items, or process is NULL.
 */
ReadyQueueStatus ready_queue_peek(const ReadyQueue *queue, Process **process);

/**
 * @brief Checks whether the queue contains no elements.
 *
 * @param queue Pointer to a queue. NULL or uninitialized queues are treated as empty.
 * @return true if empty (or queue is NULL/uninitialized), false otherwise.
 */
bool ready_queue_is_empty(const ReadyQueue *queue);

/**
 * @brief Checks whether the queue is at full capacity.
 *
 * @param queue Pointer to a queue. NULL or uninitialized queues return false.
 * @return true if full, false otherwise.
 */
bool ready_queue_is_full(const ReadyQueue *queue);

/**
 * @brief Returns the current number of processes in the queue.
 *
 * @param queue Pointer to a queue. Returns 0 if NULL or uninitialized.
 * @return Current element count.
 */
size_t ready_queue_size(const ReadyQueue *queue);

#endif /* READY_QUEUE_H */
