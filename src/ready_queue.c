#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include "ready_queue.h"

ReadyQueueStatus ready_queue_init(ReadyQueue *queue, size_t capacity){
    if(queue == NULL || capacity==0)
        return READY_QUEUE_INVALID_ARGUMENT;

    if(capacity > SIZE_MAX / sizeof(Process *))
        return READY_QUEUE_INVALID_ARGUMENT;

    Process **items = malloc(capacity * sizeof(Process *));

    if(items == NULL)
        return READY_QUEUE_OUT_OF_MEMORY;
    
    queue->items = items;
    queue->capacity = capacity;
    queue->size = 0;
    queue->head = 0;
    queue->tail = 0;

    return READY_QUEUE_OK;

}

ReadyQueueStatus ready_queue_enqueue(ReadyQueue *queue, Process *process){
    if(queue == NULL || process == NULL || queue->items == NULL)
        return READY_QUEUE_INVALID_ARGUMENT;
    
    if(queue->size == queue->capacity)
        return READY_QUEUE_FULL;
    
    queue->items[queue->tail] = process;
    queue->tail = (queue->tail+1) % queue->capacity;

    queue->size++;
    return READY_QUEUE_OK;
}

ReadyQueueStatus ready_queue_dequeue(ReadyQueue *queue, Process **process){
    if(queue == NULL || process == NULL || queue->items == NULL)   
        return READY_QUEUE_INVALID_ARGUMENT;
    
    if(queue->size==0)
        return READY_QUEUE_EMPTY;
    
    *process = queue->items[queue->head];
    queue->items[queue->head]= NULL;
    queue->head = (queue->head+1) % queue->capacity;
    queue->size--;

    return READY_QUEUE_OK;

}

ReadyQueueStatus ready_queue_peek(const ReadyQueue *queue, Process **process){
    if(queue==NULL || process == NULL || queue->items == NULL)
        return READY_QUEUE_INVALID_ARGUMENT;
    
    if(queue->size==0)    
        return READY_QUEUE_EMPTY;

    *process = queue->items[queue->head];
    return READY_QUEUE_OK;

}

bool ready_queue_is_empty(const ReadyQueue *queue) {
    if(queue == NULL)
        return true;
    return queue->size ==0;
}

bool ready_queue_is_full(const ReadyQueue *queue){
    if(queue == NULL || queue->items == NULL)
        return false;
    return queue->size == queue->capacity;
}

size_t ready_queue_size(const ReadyQueue *queue){
    if(queue == NULL)
        return 0;
    return queue->size;
}

void ready_queue_destroy(ReadyQueue *queue){
    int i;
    if(queue==NULL)
        return;

    free(queue->items);
    queue->items = NULL;
    queue->capacity = 0;
    queue->size = 0;
    queue->head = 0;
    queue->tail = 0;
    return;

}
/*
ready_queue_is_empty
ready_queue_is_full
ready_queue_size
ready_queue_destroy
*/