#ifndef PROCESS_H
#define PROCESS_H

#include <stdint.h>
#include <stdbool.h>

// Immutable process input structure

typedef struct {
    int pid;
    int64_t arrival_time;
    int64_t burst_time;
    int priority; /**< Scheduling priority (lower value = higher priority). */

} ProcessSpec;


// Runtime process structure

typedef enum{
    PROCESS_NEW,
    PROCESS_READY,
    PROCESS_RUNNING,
    PROCESS_TERMINATED
} ProcessState;

// Mutable execution info
typedef struct {
    ProcessSpec spec;
    int64_t remaining_time;
    int64_t first_start_time;
    int64_t completion_time;
    ProcessState state;
    bool has_started;
} Process;

#endif // PROCESS_H
