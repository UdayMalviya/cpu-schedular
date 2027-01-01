#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "process.h"

/**
 * @brief Scheduler operation status.
 */
typedef enum
{
    SCHEDULER_OK = 0,
    SCHEDULER_INVALID_ARGUMENT,
    SCHEDULER_OUT_OF_MEMORY,
    SCHEDULER_ERROR
} SchedulerStatus;

/**
 * @brief Configuration shared with scheduling algorithms.
 *
 * Algorithms that do not require a field can ignore it.
 * - Round Robin requires a positive `time_quantum`.
 * - Algorithms backed by a fixed-capacity ReadyQueue (e.g., FCFS, RR) require
 *   a positive `max_processes`.
 */
typedef struct
{
    int64_t time_quantum;
    size_t max_processes;
} SchedulerConfig;

/**
 * @brief Scheduling algorithm interface.
 *
 * Each scheduling algorithm provides its own implementation
 * of these operations.
 */
typedef struct
{
    /**
     * @brief Initialize algorithm-specific state.
     *
     * @param state  Output pointer for algorithm state.
     * @param config Shared scheduler configuration.
     * @return Scheduler operation status.
     */
    SchedulerStatus (*init)(
        void **state,
        const SchedulerConfig *config);

    /**
     * @brief Release algorithm-specific state.
     *
     * Must safely handle partially initialized state.
     */
    void (*destroy)(void *state);

    /**
     * @brief Notify the algorithm that a process has entered
     *        the ready state.
     *
     * When a running process is preempted at timestamp `t` and new processes
     * also arrive at `t`, the simulation engine calls this callback for all
     * newly arrived processes before re-enqueuing the preempted process.
     *
     * @param state        Algorithm-specific state.
     * @param process      Process becoming ready.
     * @param current_time Simulation time of the event.
     * @return Scheduler operation status.
     */
    SchedulerStatus (*on_process_ready)(
        void *state,
        Process *process,
        int64_t current_time);

    /**
     * @brief Select the next process to execute.
     *
     * `current_time` is the exact dispatch start time after any context-switch
     * cost has elapsed, allowing slice-tracking algorithms (e.g., Round Robin)
     * to record the start of the new time slice accurately.
     *
     * @param state        Algorithm-specific state.
     * @param current_time Dispatch start time in the simulation.
     * @return Selected process, or NULL if no process is ready.
     */
    Process *(*select_next)(
        void *state,
        int64_t current_time);

    /**
     * @brief Determine whether the running process should be
     *        preempted.
     *
     * Note: Returning `false` cannot distinguish "do not preempt" from an
     * internal error; invalid arguments and non-positive `remaining_time` also
     * return `false` via scheduler_should_preempt().
     *
     * @param state           Algorithm-specific state.
     * @param running_process Currently running process.
     * @param current_time    Current simulation time.
     * @param remaining_time  Remaining execution time.
     * @return true if the running process should be preempted.
     */
    bool (*should_preempt)(
        void *state,
        const Process *running_process,
        int64_t current_time,
        int64_t remaining_time);
    
    /**
 * @brief Determine the maximum continuous execution duration.
 *
 * @param state           Algorithm-specific state.
 * @param running_process Currently running process.
 * @param current_time    Current simulation time.
 * @param remaining_time  Remaining execution time.
 * @return Positive maximum execution duration, or a non-positive
 *         value indicating an invalid scheduler result.
 */
int64_t (*max_run_duration)(
    void *state,
    const Process *running_process,
    int64_t current_time,
    int64_t remaining_time);


} SchedulerOps;

/**
 * @brief Scheduler instance.
 *
 * ops   -> Algorithm-specific operations.
 * state -> Algorithm-specific internal state.
 */
typedef struct
{
    const SchedulerOps *ops;
    void *state;
} Scheduler;

/**
 * @brief Initialize a scheduler instance.
 *
 * The scheduler must be zero-initialized before its first use:
 * Scheduler scheduler = {0};
 *
 * @param scheduler Scheduler instance.
 * @param ops       Algorithm operations.
 * @param config    Scheduler configuration.
 * @return Scheduler operation status.
 */
SchedulerStatus scheduler_init(
    Scheduler *scheduler,
    const SchedulerOps *ops,
    const SchedulerConfig *config);

/**
 * @brief Release scheduler resources.
 *
 * Safe to call on a zero-initialized or already destroyed scheduler.
 *
 * @param scheduler Scheduler instance.
 */
void scheduler_destroy(Scheduler *scheduler);

/**
 * @brief Notify the scheduling algorithm about a ready process.
 *
 * @param scheduler   Scheduler instance.
 * @param process     Process entering the ready state.
 * @param current_time Current simulation time.
 * @return Scheduler operation status.
 */
SchedulerStatus scheduler_on_process_ready(
    Scheduler *scheduler,
    Process *process,
    int64_t current_time);

/**
 * @brief Request the next process from the scheduling algorithm.
 *
 * @param scheduler    Scheduler instance.
 * @param current_time Current simulation time.
 * @return Selected process, or NULL if no process is ready.
 */
Process *scheduler_select_next(
    Scheduler *scheduler,
    int64_t current_time);

/**
 * @brief Check whether the running process should be preempted.
 *
 * @param scheduler       Scheduler instance.
 * @param running_process Currently running process.
 * @param current_time    Current simulation time.
 * @param remaining_time  Remaining execution time.
 * @return true if preemption is required; otherwise false.
 */
bool scheduler_should_preempt(
    Scheduler *scheduler,
    const Process *running_process,
    int64_t current_time,
    int64_t remaining_time);


/**
 * @brief Get the maximum continuous execution duration.
 *
 * @param scheduler       Scheduler instance.
 * @param running_process Currently running process.
 * @param current_time    Current simulation time.
 * @param remaining_time  Remaining execution time.
 * @return Positive execution duration, or a non-positive value on error.
 */

 SchedulerStatus scheduler_max_run_duration(
    Scheduler *scheduler,
    const Process *running_process,
    int64_t current_time,
    int64_t remaining_time,
    int64_t *duration); 
    
#endif // SCHEDULER_H
