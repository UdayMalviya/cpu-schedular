#ifndef READY_QUEUE_H
#define READY_QUEUE_H

#include "process.h"
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    READY_QUEUE_OK,
    READY_QUEUE_EMPTY,
    READY_QUEUE_FULL,
    READY_QUEUE_INVALID_ARGUMENT,
    READY_QUEUE_OUT_OF_MEMORY
} ReadyQueueStatus;

typedef struct {
    Process **items;
    size_t capacity;
    size_t size;

    size_t head;
    size_t tail;
} ReadyQueue;


ReadyQueueStatus ready_queue_init(ReadyQueue *queue, size_t capacity);

void ready_queue_destroy(ReadyQueue *queue);

ReadyQueueStatus ready_queue_enqueue(ReadyQueue *queue, Process *process);

ReadyQueueStatus ready_queue_deque(ReadyQueue *queue, Process **process);

ReadyQueueStatus ready_queue_peek(ReadyQueue *queue, Process **process);

bool ready_queue_is_empty(const ReadyQueue *queue);

bool ready_queue_is_full(const ReadyQueue *queue);

size_t ready_queue_size(const ReadyQueue *queue);

#endif 