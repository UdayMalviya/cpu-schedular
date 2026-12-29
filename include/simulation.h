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
    int64_t start_time;          /**< Initial simulation clock value (>= 0). */
    int64_t context_switch_cost; /**< Overhead ticks per context switch (>= 0). */
} SimulationConfig;

/**
 * @brief Simulation engine state.
 *
 * Must be zero-initialized before first use:
 * Simulation simulation = {0};
 *
 * Ownership and ordering:
 * - The simulation does NOT own `processes` or the Process objects it points
 *   to; the caller must keep them alive for the lifetime of the simulation.
 * - `processes` must be pre-sorted in non-decreasing `arrival_time` order.
 *   simulation_init() neither copies nor reorders the array.
 */
typedef struct
{
    Scheduler scheduler;

    Process **processes;
    size_t process_count;
    size_t next_arrival_index;

    Process *running_process;

    TimelineBuffer timeline;

    int64_t current_time;
    int64_t context_switch_cost;

    SimulationState state;

} Simulation;

/**
 * @brief Initialize a simulation.
 *
 * @param simulation        Zero-initialized simulation instance.
 * @param processes         Borrowed array of Process pointers, pre-sorted by
 *                          non-decreasing arrival_time.
 * @param process_count     Number of entries in processes.
 * @param scheduler_ops     Scheduling algorithm operations vtable.
 * @param scheduler_config  Shared scheduler configuration.
 * @param simulation_config Simulation clock and context-switch configuration.
 * @return Simulation operation status.
 */
SimulationStatus simulation_init(
    Simulation *simulation,
    Process **processes,
    size_t process_count,
    const SchedulerOps *scheduler_ops,
    const SchedulerConfig *scheduler_config,
    const SimulationConfig *simulation_config
);

/**
 * @brief Execute the simulation.
 */
SimulationStatus simulation_run(Simulation *simulation);

/**
 * @brief Release simulation resources.
 *
 * Frees internal scheduler and timeline resources; does NOT free caller-owned
 * processes. Safe to call on a zero-initialized or already-destroyed instance.
 */
void simulation_destroy(Simulation *simulation);

/**
 * @brief Retrieve a read-only view of the generated execution timeline.
 *
 * Returns `{ NULL, 0 }` if simulation is NULL. The returned view is borrowed
 * and remains valid until the timeline is modified or simulation_destroy() is
 * called.
 */
Timeline simulation_get_timeline(
    const Simulation *simulation
);

#endif // SIMULATION_H

