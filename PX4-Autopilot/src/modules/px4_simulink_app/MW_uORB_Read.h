/* Copyright 2018-2026 The MathWorks, Inc. */
#ifndef MW_uORB_READ_H
#define MW_uORB_READ_H

/**
 * @file MW_uORB_Read.h
 * @brief uORB Read API for PX4 Simulink Support Package
 *
 * Provides subscribe and read functions for uORB topics with multi-instance
 * support. Initialize functions always subscribe; use uORB_read_topic_exists()
 * at each step to check if the instance is actively published.
 *
 * Existence check (returned by uORB_read_topic_exists as uint8_T):
 *   0 - Instance is published
 *   2 - Instance not published
 *
 * Read status (returned by step function as uint8_T):
 *   0 - New data received (latest message copied to output buffer)
 *   1 - No new data available (output buffer unchanged)
 */

#if (defined(MATLAB_MEX_FILE) || defined(RSIM_PARAMETER_LOADING) || defined(RSIM_WITH_SL_SOLVER))

#define uORB_read_initialize(a, b) (void)0
#define uORB_read_multi_initialize(a, b, c) (void)0
#define uORB_read_topic_exists(a, b) (0)
#define uORB_read_step(a, b, c, d, e) (0)
#define uORB_read_terminate(a) (0)

#else

#include "MW_uORB_Init.h"

#ifdef __cplusplus

extern "C" {

#endif

/**
 * @brief Subscribe to instance 0 of a uORB topic.
 *
 * Always subscribes to the topic metadata regardless of whether the
 * instance is currently published.
 *
 * @param[in]  orbData        Pointer to the topic metadata (from ORB_ID macro)
 * @param[out] eventStructObj Poll fd struct populated with subscription handle
 */
void uORB_read_initialize(
                    orb_metadata_t* orbData,
                    pollfd_t* eventStructObj);

/**
 * @brief Subscribe to a specific instance of a uORB topic.
 *
 * Uses orb_subscribe_multi() to subscribe to the given instance number.
 * Always subscribes regardless of whether the instance is currently published.
 *
 * @param[in]  orbData        Pointer to the topic metadata (from ORB_ID macro)
 * @param[out] eventStructObj Poll fd struct populated with subscription handle
 * @param[in]  instance       0-based instance index to subscribe to
 */
void uORB_read_multi_initialize(
                    orb_metadata_t* orbData,
                    pollfd_t* eventStructObj,
                    int32_T instance);

/**
 * @brief Check if a topic instance is currently published.
 *
 * Calls orb_exists() for the given instance. Use this at each time step
 * to determine if the read should proceed or output status 2.
 *
 * @param[in]  orbData   Pointer to the topic metadata
 * @param[in]  instance  0-based instance index to check
 * @return 0 if instance exists, 2 if not published
 */
uint8_T uORB_read_topic_exists(
                    orb_metadata_t* orbData,
                    int32_T instance);

/**
 * @brief Poll and copy the latest message from a subscribed uORB topic.
 *
 * Supports both blocking and non-blocking modes. In blocking mode, waits
 * up to blockingTimeout milliseconds for new data. Only call this function
 * if the corresponding initialize function returned 0 (subscribed).
 *
 * @param[in]  orbData         Pointer to the topic metadata
 * @param[in]  eventStructObj  Poll fd struct from initialization
 * @param[out] busData         Output buffer for the received message
 * @param[in]  blockingMode    true = block until data or timeout, false = poll once
 * @param[in]  blockingTimeout Timeout in milliseconds (only used if blockingMode is true)
 * @return 0 if new data copied to busData, 1 if no new data available
 */
uint8_T uORB_read_step(
                    orb_metadata_t* orbData,
                    pollfd_t* eventStructObj,
                    void* busData,
                    boolean_T blockingMode,
                    double blockingTimeout);

/**
 * @brief Unsubscribe from a uORB topic and release the subscription fd.
 *
 * Safe to call even if the subscription was never established (fd = -1),
 * e.g., when the instance was not published at initialization time.
 *
 * @param[in] eventStructObj Poll fd struct holding the subscription handle
 */
void uORB_read_terminate(const pollfd_t* eventStructObj);

#ifdef __cplusplus

}
#endif

#endif // ( defined(MATLAB_MEX_FILE) || defined(RSIM_PARAMETER_LOADING) ||
       // defined(RSIM_WITH_SL_SOLVER) )

#endif // MW_uORB_READ_H
