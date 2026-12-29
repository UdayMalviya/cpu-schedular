#ifndef TIMELINE_H
#define TIMELINE_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Sentinel PID used for non-process timeline segments
 *        (TIMELINE_IDLE and TIMELINE_CONTEXT_SWITCH).
 */
#define TIMELINE_NO_PID (-1)

typedef enum {
    TIMELINE_PROCESS = 0,
    TIMELINE_IDLE = 1,
    TIMELINE_CONTEXT_SWITCH = 2
} TimelineSegmentType;

typedef struct {
    TimelineSegmentType type;
    int pid;            /**< Process ID for TIMELINE_PROCESS; TIMELINE_NO_PID otherwise. */
    int64_t start_time;
    int64_t end_time;
} TimelineSegment;

/**
 * @brief Read-only view of an execution timeline.
 *
 * Borrowed from the owning TimelineBuffer/Simulation; valid until the
 * underlying buffer is modified or destroyed.
 */
typedef struct {
    const TimelineSegment *segments;
    size_t size;
} Timeline;

#endif /* TIMELINE_H */

