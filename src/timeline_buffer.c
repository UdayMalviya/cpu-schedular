#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "timeline_buffer.h"

static bool timeline_segment_is_valid(TimelineSegment segment)
{
    if (segment.start_time < 0 || segment.end_time <= segment.start_time)
    {
        return false;
    }

    switch (segment.type)
    {
    case TIMELINE_PROCESS:
        return segment.pid >= 0;

    case TIMELINE_IDLE:
    case TIMELINE_CONTEXT_SWITCH:
        return segment.pid == TIMELINE_NO_PID;

    default:
        return false;
    }
}

static TimelineBufferStatus timeline_buffer_grow(TimelineBuffer *buffer)
{
    size_t new_capacity;
    TimelineSegment *new_segments;

    if (buffer == NULL ||
        buffer->capacity == 0 ||
        buffer->segments == NULL)
    {
        return TIMELINE_BUFFER_INVALID_ARGUMENT;
    }

    if (buffer->capacity > SIZE_MAX / 2)
    {
        return TIMELINE_BUFFER_OUT_OF_MEMORY;
    }

    new_capacity = buffer->capacity * 2;

    if (new_capacity > SIZE_MAX / sizeof(TimelineSegment))
    {
        return TIMELINE_BUFFER_OUT_OF_MEMORY;
    }

    new_segments = realloc(
        buffer->segments,
        new_capacity * sizeof(TimelineSegment));

    if (new_segments == NULL)
    {
        return TIMELINE_BUFFER_OUT_OF_MEMORY;
    }

    buffer->segments = new_segments;
    buffer->capacity = new_capacity;

    return TIMELINE_BUFFER_OK;
}

TimelineBufferStatus timeline_buffer_init(
    TimelineBuffer *buffer,
    size_t initial_capacity)
{
    TimelineSegment *segments;

    if (buffer == NULL || initial_capacity == 0)
    {
        return TIMELINE_BUFFER_INVALID_ARGUMENT;
    }

    /* Prevent accidental reinitialization and memory leaks. */
    if (buffer->segments != NULL || buffer->capacity != 0)
    {
        return TIMELINE_BUFFER_INVALID_ARGUMENT;
    }

    /* Prevent integer overflow in initial_capacity * sizeof(TimelineSegment). */
    if (initial_capacity > SIZE_MAX / sizeof(TimelineSegment))
    {
        return TIMELINE_BUFFER_INVALID_ARGUMENT;
    }

    segments = malloc(initial_capacity * sizeof(TimelineSegment));
    if (segments == NULL)
    {
        return TIMELINE_BUFFER_OUT_OF_MEMORY;
    }

    buffer->segments = segments;
    buffer->size = 0;
    buffer->capacity = initial_capacity;

    return TIMELINE_BUFFER_OK;
}

void timeline_buffer_destroy(TimelineBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    free(buffer->segments);

    buffer->segments = NULL;
    buffer->size = 0;
    buffer->capacity = 0;
}

TimelineBufferStatus timeline_buffer_append(
    TimelineBuffer *buffer,
    TimelineSegment segment)
{
    if (buffer == NULL || buffer->segments == NULL || buffer->capacity == 0)
    {
        return TIMELINE_BUFFER_INVALID_ARGUMENT;
    }

    if (!timeline_segment_is_valid(segment))
    {
        return TIMELINE_BUFFER_INVALID_SEGMENT;
    }

    if (buffer->size > 0 &&
        segment.start_time < buffer->segments[buffer->size - 1].end_time)
    {
        return TIMELINE_BUFFER_INVALID_ORDER;
    }

    if (buffer->size == buffer->capacity)
    {
        TimelineBufferStatus status = timeline_buffer_grow(buffer);
        if (status != TIMELINE_BUFFER_OK)
        {
            return status;
        }
    }

    buffer->segments[buffer->size] = segment;
    buffer->size++;

    return TIMELINE_BUFFER_OK;
}

TimelineBufferStatus timeline_buffer_get(
    const TimelineBuffer *buffer,
    size_t index,
    const TimelineSegment **segment)
{
    if (segment == NULL)
    {
        return TIMELINE_BUFFER_INVALID_ARGUMENT;
    }

    *segment = NULL;

    if (buffer == NULL ||
        buffer->segments == NULL ||
        buffer->capacity == 0 ||
        index >= buffer->size)
    {
        return TIMELINE_BUFFER_INVALID_ARGUMENT;
    }

    *segment = &buffer->segments[index];

    return TIMELINE_BUFFER_OK;
}

size_t timeline_buffer_size(const TimelineBuffer *buffer)
{
    if (buffer == NULL || buffer->segments == NULL || buffer->capacity == 0)
    {
        return 0;
    }

    return buffer->size;
}
