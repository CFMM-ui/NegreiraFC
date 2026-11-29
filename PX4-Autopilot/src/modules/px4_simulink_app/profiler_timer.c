/* Copyright 2019-2025 The MathWorks, Inc. */

#include <drivers/drv_hrt.h>

/*
Using high resolution system time to get the timestamp for
profiler. The resolution of this timer is 1us. Using only 
the lower 32-bits as the timestamp.
*/
uint32_t profileTimerRead(void) {
    uint64_t currentTime = hrt_absolute_time();
    uint32_t time32bit = currentTime & 0xFFFFFFFF;

    return time32bit;
}


/* EOF */
