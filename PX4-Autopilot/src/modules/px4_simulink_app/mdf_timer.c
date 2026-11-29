/* Copyright 2025-2026 The MathWorks, Inc. */
#include "mdf_timer.h"
#include "mdf_types.h"
#include <drivers/drv_hrt.h>   // PX4 high-resolution timer

static uint64_T initialTimeStamp;

MDFUINT64 mdfStartTimer(void) {
    initialTimeStamp = (uint64_T) hrt_absolute_time();
    return (uint64_t)0;
}

MDF_TIMER_TYPE mdfGetCurrentTimestamp(void) {
    MDFUINT64 currentTimeStamp;
    currentTimeStamp = (uint64_T) hrt_absolute_time();
    return currentTimeStamp - initialTimeStamp;
}
