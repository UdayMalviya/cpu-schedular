
#include <stddef.h>

#include "scheduler.h"

/**
 * @brief Initialize a scheduler instance.
 */
SchedulerStatus scheduler_init(
    Scheduler *scheduler,
    const SchedulerOps *ops,
    const SchedulerConfig *config)
{
    SchedulerStatus status;

    if (scheduler == NULL || ops == NULL || config == NULL)
    {
        return SCHEDULER_INVALID_ARGUMENT;
    }

    /*
     * Prevent accidental reinitialization and resource leaks.
     * The scheduler must initially be zero-initialized.
     */
    if (scheduler->ops != NULL || scheduler->state != NULL)
    {
        return SCHEDULER_INVALID_ARGUMENT;
    }

    /*
     * Validate the algorithm interface before invoking callbacks.
     */
    if (
        ops->init == NULL ||
        ops->destroy == NULL ||
        ops->on_process_ready == NULL ||
        ops->select_next == NULL ||
        ops->should_preempt == NULL ||
        ops->max_run_duration == NULL)
    {
        return SCHEDULER_INVALID_ARGUMENT;
    }

    /*
     * Initialize algorithm-specific state.
     */
    status = ops->init(&scheduler->state, config);

    if (status != SCHEDULER_OK)
    {
        /*
         * Release partially initialized state if present.
         */
        if (scheduler->state != NULL)
        {
            ops->destroy(scheduler->state);
            scheduler->state = NULL;
        }

        return status;
    }

    /*
     * Initialization succeeded.
     */
    scheduler->ops = ops;

    return SCHEDULER_OK;
}

/**
 * @brief Destroy a scheduler instance.
 */
void scheduler_destroy(Scheduler *scheduler)
{
    if (scheduler == NULL)
    {
        return;
    }

    /*
     * Release algorithm-specific resources.
     */
    if (scheduler->ops != NULL && scheduler->ops->destroy != NULL)
    {
        scheduler->ops->destroy(scheduler->state);
    }

    /*
     * Reset scheduler instance.
     */
    scheduler->ops = NULL;
    scheduler->state = NULL;
}

/**
 * @brief Notify the algorithm about a ready process.
 */
SchedulerStatus scheduler_on_process_ready(
    Scheduler *scheduler,
    Process *process,
    int64_t current_time)
{
    if (
        scheduler == NULL ||
        scheduler->ops == NULL ||
        scheduler->ops->on_process_ready == NULL ||
        process == NULL ||
        current_time < 0)
    {
        return SCHEDULER_INVALID_ARGUMENT;
    }

    return scheduler->ops->on_process_ready(
        scheduler->state,
        process,
        current_time);
}

/**
 * @brief Request the next process from the algorithm.
 */
Process *scheduler_select_next(
    Scheduler *scheduler,
    int64_t current_time)
{
    if (
        scheduler == NULL ||
        scheduler->ops == NULL ||
        scheduler->ops->select_next == NULL ||
        current_time < 0)
    {
        return NULL;
    }

    return scheduler->ops->select_next(
        scheduler->state,
        current_time);
}

/**
 * @brief Check whether the running process should be preempted.
 */
bool scheduler_should_preempt(
    Scheduler *scheduler,
    const Process *running_process,
    int64_t current_time,
    int64_t remaining_time)
{
    if (
        scheduler == NULL ||
        scheduler->ops == NULL ||
        scheduler->ops->should_preempt == NULL ||
        running_process == NULL ||
        current_time < 0 ||
        remaining_time <= 0)
    {
        return false;
    }

    return scheduler->ops->should_preempt(
        scheduler->state,
        running_process,
        current_time,
        remaining_time);
}

SchedulerStatus scheduler_max_run_duration(
    Scheduler *scheduler,
    const Process *running_process,
    int64_t current_time,
    int64_t remaining_time,
    int64_t *duration)
{
    int64_t result = 0;
    if (scheduler == NULL ||
        scheduler->ops == NULL ||
        scheduler->ops->max_run_duration == NULL ||
        running_process == NULL ||
        duration == NULL ||
        current_time < 0 ||
        remaining_time <= 0)
    {
        return SCHEDULER_INVALID_ARGUMENT;
    }
    *duration = 0;
    result = scheduler->ops->max_run_duration(scheduler->state, running_process, current_time, remaining_time);
    if (result <= 0 || result > remaining_time)
        return SCHEDULER_ERROR;

    *duration = result;

    return SCHEDULER_OK;
}
