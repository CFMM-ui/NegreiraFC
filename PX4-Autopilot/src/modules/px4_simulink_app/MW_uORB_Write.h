/**
 * @file MW_uORB_Write.h
 * @brief uORB publish API to publish data to single or multiple instances.
 *
 * This header provides function declarations for three uORB
 * publish modes:
 *
 *   1. Single-instance publish
 *      Advertises and publishes to instance 0 of a topic using
 *      orb_advertise(). The caller owns this advertisement and must
 *      call uORB_write_terminate() on model termination.
 *
 *   2. Multi-instance publish
 *      Advertises a NEW instance of a topic using orb_advertise_multi().
 *      PX4 allocates the next available instance number automatically.
 *      The caller owns this advertisement and must call
 *      uORB_write_terminate() on model termination.
 *
 *   3. Existing-instance publish
 *      Publishes to a topic instance that was already advertised by another
 *      PX4 module. Obtains the DeviceNode handle from the uORB DeviceMaster
 *      internally (via C++ APIs in the .cpp file) and exposes it through the
 *      opaque orb_advert_t handle. The caller does NOT own this advertisement
 *      and must NOT call uORB_write_terminate().
 *
 * Note:
 *   uORB_write_step() and uORB_write_terminate() are shared by both
 *   single-instance and multi-instance modes since the underlying
 *   orb_publish() and orb_unadvertise() calls are identical regardless
 *   of how the advertisement was created.
 *
 * Copyright 2018-2026 The MathWorks, Inc.
 */

#ifndef MW_uORB_WRITE_H
#define MW_uORB_WRITE_H

/*
 * Simulation/rapid-accelerator stubs:
 * When building for MATLAB MEX, RSIM, or Rapid Accelerator targets, these
 * functions are stubbed out as no-ops since uORB is not available on the host.
 */
#if (defined(MATLAB_MEX_FILE) || defined(RSIM_PARAMETER_LOADING) || defined(RSIM_WITH_SL_SOLVER))

#define uORB_write_initialize(a, b, c) (0)
#define uORB_write_multi_initialize(a, b, c, d) (0)
#define uORB_write_step(a, b, c) (0)
#define uORB_write_terminate(a) (0)
#define uORB_write_existing_initialize(a, b, c, d) (0)
#define uORB_write_existing_terminate(a) (0)

#else

#include "MW_uORB_Init.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 * Single-instance advertise API
 * ======================================================================== */

/**
 * @brief Advertise instance 0 of a topic.
 *
 * Calls orb_advertise() to create the default (0th) instance of the topic.
 *
 * @param[in]  orbData      Pointer to the topic's orb_metadata (via ORB_ID macro).
 * @param[out] orbAdvertObj Receives the advertisement handle for subsequent publish calls.
 * @param[in]  busData      Pointer to initial message data (published on advertise).
 */
void uORB_write_initialize(
                    orb_metadata_t* orbData,
                    orb_advert_t* orbAdvertObj,
                    void* busData);

/* ========================================================================
 * Multi-instance advertise API
 * ======================================================================== */

/**
 * @brief Advertise a new multi-instance topic.
 *
 * Calls orb_advertise_multi() to create a new instance of the specified topic.
 * The PX4 uORB subsystem assigns the next available instance number.
 *
 * @param[in]  orbData      Pointer to the topic's orb_metadata (via ORB_ID macro).
 * @param[out] orbAdvertObj Receives the advertisement handle for subsequent publish calls.
 * @param[in]  busData      Pointer to initial message data (published on advertise).
 * @param[out] instanceOut  Receives the 0-based instance number allocated by PX4.
 */
void uORB_write_multi_initialize(
                    orb_metadata_t* orbData,
                    orb_advert_t* orbAdvertObj,
                    void* busData,
                    uint8_T* instanceOut);

/* ========================================================================
 * Shared publish and terminate API (used by all three modes)
 * ======================================================================== */

/**
 * @brief Publish a message to a topic (all modes: single, multi, existing).
 *
 * Calls orb_publish() with the handle obtained from any initialize function.
 * Silently skips the publish if the handle is nullptr.
 *
 * @param[in] orbData      Pointer to the topic's orb_metadata.
 * @param[in] orbAdvertObj Pointer to the advertisement handle from initialize.
 * @param[in] busData      Pointer to the message data to publish.
 */
void uORB_write_step(
                    orb_metadata_t* orbData,
                    orb_advert_t* orbAdvertObj,
                    void* busData);

/**
 * @brief Unadvertise a topic on model termination (single or multi-instance).
 *
 * Calls orb_unadvertise() to release the advertisement created during
 * uORB_write_initialize() or uORB_write_multi_initialize(), then nulls the
 * handle to prevent accidental reuse.
 *
 * @param[in,out] orbAdvertObj Pointer to the advertisement handle to release.
 *                             Set to nullptr after unadvertise.
 */
void uORB_write_terminate(orb_advert_t* orbAdvertObj);

/* ========================================================================
 * Existing-instance publish API
 * Publishes to a topic instance owned by another module.
 * ======================================================================== */

/**
 * @brief Obtain a publish handle to an already-advertised topic instance.
 *
 * Internally uses the PX4 C++ API:
 *   uORB::Manager::get_instance()->get_device_master()->getDeviceNode(meta, instance)
 * to look up the DeviceNode for the specified instance, then casts it to
 * orb_advert_t for use with orb_publish().
 *
 * This does NOT create a new advertisement. The target instance must already
 * be advertised by another module; otherwise status returns -1.
 *
 * @param[in]  orbData      Pointer to the topic's orb_metadata (via ORB_ID macro).
 * @param[out] orbAdvertObj Receives the DeviceNode handle cast as orb_advert_t.
 *                          Set to nullptr if the instance is not found.
 * @param[in]  instanceNum  0-based instance number of the existing advertisement.
 * @param[out] status       0 if handle was acquired successfully, 1 on failure.
 */
void uORB_write_existing_initialize(
                    orb_metadata_t* orbData,
                    orb_advert_t* orbAdvertObj,
                    int instanceNum,
                    uint8_T* status);


/**
 * @brief Terminate handler for existing-instance publish (no-op).
 *
 * We do not own the advertisement for existing instances — calling
 * orb_unadvertise() here would destroy another module's active publisher,
 * which could crash the system.
 *
 * @param[in] orbAdvertObj Unused. Handle belongs to the original advertiser.
 */
void uORB_write_existing_terminate(orb_advert_t* orbAdvertObj);

#ifdef __cplusplus
}
#endif

#endif /* ( defined(MATLAB_MEX_FILE) || defined(RSIM_PARAMETER_LOADING) ||
          defined(RSIM_WITH_SL_SOLVER) ) */

#endif /* MW_uORB_WRITE_H */
