/**
 * @file MW_uORB_Read.cpp
 * @brief Implementation of uORB Read API for PX4 Simulink Support Package
 *
 * Implements subscribe, read, existence check, and terminate functions for
 * uORB topics. Supports both single-instance (instance 0) and multi-instance
 * subscriptions. Initialization always subscribes; orb_exists() is checked
 * per step via uORB_read_topic_exists().
 *
 * Copyright 2018-2026 The MathWorks, Inc.
 */

#include "nuttxinitialize.h"
#include "MW_PX4_TaskControl.h"
#include "MW_uORB_Read.h"

#ifndef DEBUG
#define DEBUG 0
#endif

/* Subscribe to instance 0. Always subscribes to the topic metadata
 * regardless of whether the instance is currently published. */
void uORB_read_initialize(orb_metadata_t* orbData, pollfd_t* eventStructObj) {
    int fd = orb_subscribe(orbData);
    eventStructObj->fd = fd;
    eventStructObj->events = POLLIN;
#if DEBUG
    PX4_INFO("* Subscribed to topic: %s instance 0 (fd = %d) *\n", orbData->o_name, fd);
#endif
}

/* Subscribe to a specific multi-instance topic via orb_subscribe_multi().
 * Always subscribes regardless of whether the instance is currently published. */
void uORB_read_multi_initialize(orb_metadata_t* orbData,
                                pollfd_t* eventStructObj,
                                int32_T instance) {
    int fd = orb_subscribe_multi(orbData, (unsigned)instance);
    eventStructObj->fd = fd;
    eventStructObj->events = POLLIN;
#if DEBUG
    PX4_INFO("* Subscribed to topic: %s instance %d (fd = %d) *\n", orbData->o_name, instance, fd);
#endif
}

/* Check if a topic instance is currently published.
 * Returns 0 if the instance exists, 2 if not published. */
uint8_T uORB_read_topic_exists(orb_metadata_t* orbData, int32_T instance) {
    if (orb_exists(orbData, instance) != 0) {
#if DEBUG
        PX4_INFO("* Instance %d of topic %s not published *\n", instance, orbData->o_name);
#endif
        return static_cast<uint8_T>(2);
    }
    return static_cast<uint8_T>(0);
}

/* Poll for new data and copy the latest message into busData.
 * Supports blocking (wait up to timeout) and non-blocking (single check) modes.
 * Returns 0 if new data was copied, 1 if no new data is available. */
uint8_T uORB_read_step(orb_metadata_t* orbData,
                       pollfd_t* eventStructObj,
                       void* busData,
                       boolean_T blockingMode,
                       double blockingTimeout) {
    uint8_T status = 1;
    bool isUpdated = false;

    if (blockingMode) {
#if defined(MW_PX4_NUTTX_BUILD)
        int poll_ret = px4_poll(eventStructObj, 1, blockingTimeout);
        static int error_counter = 0;
        if (poll_ret == 0) {
#if DEBUG
            PX4_ERR("Got no data within %.9lf second", blockingTimeout / 1000.0);
#endif
        } else if (poll_ret < 0) {
            if (error_counter < 10 || error_counter % 500 == 0) {
#if DEBUG
                PX4_ERR("ERROR return value from poll(): %d", poll_ret);
#endif
            }
            error_counter++;

        } else {
            if (eventStructObj->revents & POLLIN) {
                orb_copy(orbData, eventStructObj->fd, busData);
                status = 0;
            }
        }
#elif defined(MW_PX4_POSIX_BUILD)
        double count = 0;
        /* Timeout is passed in milliseconds; loop sleeps 1ms per iteration */
        while (count < blockingTimeout) {
            usleep(1000);
            orb_check(eventStructObj->fd, &isUpdated);
            if (isUpdated) {
                orb_copy(orbData, eventStructObj->fd, busData);
                break;
            }
            count++;
        }

        status = isUpdated ? static_cast<uint8_T>(0) : static_cast<uint8_T>(1);
#endif
    } else {
        orb_check(eventStructObj->fd, &isUpdated);
        if (isUpdated) {
            orb_copy(orbData, eventStructObj->fd, busData);
        }
        status = isUpdated ? static_cast<uint8_T>(0) : static_cast<uint8_T>(1);
    }

    return status;
}

/* Unsubscribe and release the fd. Guards against fd = -1 which occurs
 * when the instance was not published at init time (no cleanup needed). */
void uORB_read_terminate(const pollfd_t* eventStructObj) {
    if (eventStructObj->fd >= 0) {
        orb_unsubscribe(eventStructObj->fd);
    }
}
