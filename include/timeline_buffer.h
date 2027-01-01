#ifndef TIMELINE_BUFFER_H
#define TIMELINE_BUFFER_H

#include <stddef.h>

#include "timeline.h"

/**
 * @brief Status codes returned by timeline buffer operations.
 */
typedef enum {
    TIMELINE_BUFFER_OK = 0,
    TIMELINE_BUFFER_INVALID_ARGUMENT,
    TIMELINE_BUFFER_OUT_OF_MEMORY,
    TIMELINE_BUFFER_INVALID_SEGMENT,
    TIMELINE_BUFFER_INVALID_ORDER
} TimelineBufferStatus;

/**
 * @brief Dynamically growing buffer of TimelineSegment entries.
 *
 * Must be zero-initialized before first use:
 * TimelineBuffer buffer = {0};
 */
typedef struct {
    TimelineSegment *segments;
    size_t size;
    size_t capacity;
} TimelineBuffer;

/**
 * @brief Initializes a timeline buffer with a positive initial capacity.
 *
 * Must be paired with timeline_buffer_destroy(). Rejects already-initialized
 * buffers to prevent leaks.
 *
 * @param buffer           Zero-initialized buffer to initialize. Must not be NULL.
 * @param initial_capacity Initial segment capacity. Must be greater than 0.
 * @return TIMELINE_BUFFER_OK on success, TIMELINE_BUFFER_INVALID_ARGUMENT if
 *         buffer is NULL, already initialized, initial_capacity is 0, or
 *         allocation size overflows, or TIMELINE_BUFFER_OUT_OF_MEMORY on
 *         allocation failure.
 */
TimelineBufferStatus timeline_buffer_init(
    TimelineBuffer *buffer,
    size_t initial_capacity);

/**
 * @brief Frees the buffer's backing array and resets all fields to zero/NULL.
 *
 * Safe to call with NULL or on an already-destroyed buffer (idempotent).
 *
 * @param buffer Buffer to destroy. May be NULL (no-op).
 */
void timeline_buffer_destroy(TimelineBuffer *buffer);

/**
 * @brief Appends a validated timeline segment, growing capacity as needed.
 *
 * Enforces non-negative start_time, end_time > start_time, valid segment type,
 * pid >= 0 for TIMELINE_PROCESS (TIMELINE_NO_PID otherwise), and non-overlapping
 * chronological order (segment.start_time >= previous segment.end_time).
 *
 * @param buffer  Initialized timeline buffer. Must not be NULL.
 * @param segment Segment to append.
 * @return TIMELINE_BUFFER_OK on success, or an error status describing failure.
 */
TimelineBufferStatus timeline_buffer_append(
    TimelineBuffer *buffer,
    TimelineSegment segment);


/**
 * @brief Retrieve a timeline segment by index.
 *
 * Sets `*segment` to NULL on failure. The returned pointer is borrowed and
 * remains valid only while the underlying buffer allocation remains unchanged
 * (appending may trigger reallocation and invalidate it).
 *
 * @param buffer  Initialized source buffer. Must not be NULL.
 * @param index   Segment index (must be less than buffer->size).
 * @param segment Output pointer receiving the stored segment. Must not be NULL.
 * @return TIMELINE_BUFFER_OK on success, or TIMELINE_BUFFER_INVALID_ARGUMENT if
 *         buffer is NULL/uninitialized, segment is NULL, or index is out of range.
 */
TimelineBufferStatus timeline_buffer_get(
    const TimelineBuffer *buffer,
    size_t index,
    const TimelineSegment **segment);

/**
 * @brief Get the number of stored timeline segments.
 *
 * @param buffer Source buffer.
 * @return Number of segments, or 0 if buffer is NULL or uninitialized.
 */
size_t timeline_buffer_size(const TimelineBuffer *buffer);

#endif /* TIMELINE_BUFFER_H */
