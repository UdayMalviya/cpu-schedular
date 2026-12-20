#ifndef TIMELINE_H
#define TIMELINE_H

#include <stdint.h>

typedef struct  {
    int pid;
    int64_t start_time;
    int64_t end_time;
} TimelineSegment;

#endif


