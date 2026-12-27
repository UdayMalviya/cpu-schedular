#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdbool.h>
#include <stdint.h>

#include "process.h"

/**
 * Scheduler operation status
*/

typedef enum {
    SCHEDULER_OK = 0,
    SCHEDULER_INVALID_ARGUMENT,
    SCHEDULER_OUT_OF_MEMORY,
    SCHEDULER_ERROR
} SchedulerStatus;


/**
* @brief Configuration shared with scheduling algorithm.
*/
typedef struct {
    int64_t time_quantum;
} SchedulerConfig;


/**
* @brief Scheduling algorithm interface
* Each algorithm provides its own implementation
* of these operations.
*/
typedef struct {
    SchedulerStatus (*init)(
        void **state, const SchedulerConfig *config
    );

    void (*destroy)(void *state);

    SchedulerStatus (*on_process_ready)(
        void *state,
        Process *process,
        int64_t current_time
    );

    Process *(*select_next)(
        void *state,
        const Process *running_process,
        int64_t current_time,
        int64_t remaining_time
    );
} SchedulerOps;


/** 
  * @brief Scheduler instance. 
  *
  * ops -> Algorithm-specific operations.
  * state -> Algorithm-specific internal state.
*/
typedef struct {
    const SchedulerOps *ops;
    void *state;
} Scheduler;


/**
 * @brief Initialize a scheduler instance
*/
SchedulerStatus scheduler_init(
    Scheduler *scheduler,
    const SchedulerOps *ops,
    const SchedulerConfig *config
);


/**
 * @brief Release algorithm-specific state
 */

void scheduler_destroy(Scheduler *scheduler);

/**
 * @brief Notify the algorithm about a ready process
 */
SchedulerStatus scheduler_on_process_ready(
    Scheduler *scheduler,
    Process *process,
    int64_t current_time
);

/**
 * @brief Request the next process
 */

Process *scheduler_select_next(
    Scheduler *scheduler,
    int64_t current_time
);

/**
 * Check weather the running process should be preempted
 */

bool scheduler_should_preempt(
    Scheduler *scheduler,
    const Process *running_process,
    int64_t current_time,
    int64_t remaining_time
);

#endif // SCHEDULER_H