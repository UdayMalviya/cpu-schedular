#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "process.h"
#include "scheduler.h"
#include "timeline.h"
#include "timeline_buffer.h"

/**
 * @brief Simulation operation status.
 */
typedef enum
{
    SIMULATION_OK = 0,
    SIMULATION_INVALID_ARGUMENT,
    SIMULATION_OUT_OF_MEMORY,
    SIMULATION_ERROR
} SimulationStatus;

/**
 * @brief Simulation lifecycle state.
 */
typedef enum
{
    SIMULATION_NOT_STARTED = 0,
    SIMULATION_RUNNING,
    SIMULATION_COMPLETED,
    SIMULATION_FAILED
} SimulationState;

/**
 * @brief Simulation configuration.
 */
typedef struct
{
    int64_t start_time;               /**< Initial simulation clock value (>= 0). */
    int64_t context_switch_cost;      /**< Overhead ticks when switching directly between processes (>= 0). */
    size_t initial_timeline_capacity; /**< Initial TimelineBuffer capacity (> 0). */
} SimulationConfig;

/**
 * @brief Simulation engine state.
 *
 * Must be zero-initialized before first use:
 * Simulation simulation = {0};
 *
 * Ownership model:
 * - The simulation OWNS `scheduler`, the runtime `processes` array, and
 *   `timeline`, and releases all three in simulation_destroy().
 * - `processes` is allocated once with fixed length `process_count` and is
 *   never reallocated; pointers held by the scheduler or ready queue remain
 *   valid until simulation_destroy().
 */
typedef struct
{
    Scheduler scheduler;

    Process *processes;
    size_t process_count;
    size_t next_arrival_index;

    Process *running_process;
    int last_pid; /**< Last dispatched PID, or TIMELINE_NO_PID initially / after idle. */

    TimelineBuffer timeline;

    int64_t current_time;
    int64_t context_switch_cost;

    SimulationState state;
    bool initialized; /**< true after successful simulation_init(); false initially and after destroy. */

} Simulation;

/**
 * @brief Initialize a simulation from immutable process specifications.
 *
 * Copies `specs` into an owned runtime `Process` array (when `process_count > 0`)
 * and initializes the scheduler and timeline buffer. On failure, partially
 * initialized resources are cleaned up before returning.
 *
 * Validation rules:
 * - `simulation` must be zero-initialized before its first use; instances with
 *   `initialized == true` or any non-zero/non-NULL resource or state field are
 *   rejected to prevent leaks.
 * - `scheduler_ops`, `scheduler_config`, and `simulation_config` must not be
 *   NULL.
 * - `process_count == 0` is allowed, and `specs` may be NULL in that case
 *   (no runtime process array is allocated). When `process_count > 0`, `specs`
 *   must not be NULL.
 * - `simulation_config->start_time >= 0`, `context_switch_cost >= 0`, and
 *   `initial_timeline_capacity > 0`.
 * - Each spec must have `pid >= 0`, unique PIDs, `burst_time > 0`,
 *   `arrival_time >= start_time`, and non-decreasing `arrival_time` order.
 *
 * @param simulation        Zero-initialized simulation instance.
 * @param specs             Immutable array of process specifications,
 *                          pre-sorted by non-decreasing arrival_time. May be
 *                          NULL when `process_count == 0`.
 * @param process_count     Number of entries in `specs` (may be 0).
 * @param scheduler_ops     Scheduling algorithm operations vtable.
 * @param scheduler_config  Shared scheduler configuration.
 * @param simulation_config Simulation clock, context-switch, and buffer config.
 * @return SIMULATION_OK on success, SIMULATION_INVALID_ARGUMENT on invalid
 *         inputs or reinitialization, or SIMULATION_OUT_OF_MEMORY / error
 *         status if allocation or scheduler initialization fails.
 */
SimulationStatus simulation_init(
    Simulation *simulation,
    const ProcessSpec *specs,
    size_t process_count,
    const SchedulerOps *scheduler_ops,
    const SchedulerConfig *scheduler_config,
    const SimulationConfig *simulation_config);

/**
 * @brief Execute the initialized simulation until all processes terminate.
 *
 * May only be called when `simulation->initialized` is true and
 * `simulation->state == SIMULATION_NOT_STARTED`. When `process_count == 0`,
 * completes immediately with an empty timeline.
 *
 * Event ordering at equal timestamp `t`:
 * 1. Process all arrivals at `t`.
 * 2. Evaluate preemption of the running process.
 * 3. Re-enqueue the preempted process (after arrivals at `t`).
 * 4. Select and dispatch the next process.
 *
 * Context-switch accounting:
 * - Initial dispatch and idle-to-process dispatch incur no cost.
 * - Switching directly from one process to a different process records a
 *   TIMELINE_CONTEXT_SWITCH segment (with TIMELINE_NO_PID) when
 *   `context_switch_cost > 0`.
 *
 * @param simulation Initialized simulation instance.
 * @return SIMULATION_OK on completion, SIMULATION_INVALID_ARGUMENT if NULL,
 *         uninitialized, or not in SIMULATION_NOT_STARTED, or an error status
 *         on failure (leaving `state == SIMULATION_FAILED`).
 */
SimulationStatus simulation_run(Simulation *simulation);

/**
 * @brief Release all simulation resources and reset fields to zero/NULL.
 *
 * Frees owned scheduler state, runtime `processes` array, and `timeline`
 * buffer, and sets `initialized` to false. Safe to call with NULL or on a
 * zero-initialized / already-destroyed instance (idempotent).
 *
 * @param simulation Simulation instance to destroy. May be NULL (no-op).
 */
void simulation_destroy(Simulation *simulation);

/**
 * @brief Retrieve a read-only view of the generated execution timeline.
 *
 * Returns `{ NULL, 0 }` if `simulation` is NULL or not initialized.
 * The returned view is borrowed and remains valid until the timeline buffer is
 * modified (which may reallocate) or simulation_destroy() is called.
 *
 * @param simulation Simulation instance.
 * @return Read-only Timeline view.
 */
Timeline simulation_get_timeline(const Simulation *simulation);

/**
 * @brief Retrieve a read-only view of the simulation's runtime processes.
 *
 * If `count` is non-NULL, sets `*count` to 0 on failure (or when
 * `process_count == 0`) and to `simulation->process_count` on success. The
 * returned pointer is borrowed and remains valid until simulation_destroy() is
 * called.
 *
 * @param simulation Simulation instance.
 * @param count      Optional output parameter receiving the process count.
 * @return Pointer to the read-only Process array, or NULL if `simulation` is
 *         NULL, uninitialized, or has `process_count == 0`.
 */
const Process *simulation_get_processes(
    const Simulation *simulation,
    size_t *count);

#endif // SIMULATION_H

