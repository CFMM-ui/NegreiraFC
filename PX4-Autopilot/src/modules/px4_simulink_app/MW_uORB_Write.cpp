/**
 * @file MW_uORB_Write.cpp
 * @brief Implementation of uORB publish functions for all three publish modes.
 *
 * This file implements the C-linkage APIs declared in MW_uORB_Write.h.
 * It is compiled as C++ so that it can access PX4's internal uORB C++ classes
 * (Manager, DeviceMaster, DeviceNode) while still exporting C-compatible
 * symbols for the MATLAB Coder generated code.
 *
 * Three publish modes are implemented here:
 *
 *   1. Single-instance (uORB_write_initialize):
 *      Advertises instance 0 of a topic via orb_advertise().
 *
 *   2. Multi-instance (uORB_write_multi_initialize):
 *      Creates a new topic instance via orb_advertise_multi().
 *
 *   Both modes share uORB_write_step() for publishing and
 *   uORB_write_terminate() for cleanup, since the underlying
 *   orb_publish() and orb_unadvertise() calls are identical.
 *
 *   3. Existing-instance (uORB_write_existing_*):
 *      Looks up an already-advertised topic instance using the DeviceMaster
 *      and publishes to it. The caller does NOT own the advertisement —
 *      no cleanup is needed on terminate.
 *
 * Note on C++ header usage:
 *   The uORBManager.hpp, uORBDeviceMaster.hpp, and uORBDeviceNode.hpp headers
 *   are included here (not in the .h) because they contain C++ constructs
 *   (namespaces, classes) that are incompatible with C linkage. The .h header
 *   exposes only C-compatible function signatures.
 *
 * Copyright 2018-2026 The MathWorks, Inc.
 */

#include "nuttxinitialize.h"
#include "MW_PX4_TaskControl.h"
#include "MW_uORB_Write.h"

#include <uORB/uORBManager.hpp>
#include <uORB/uORBDeviceMaster.hpp>
#include <uORB/uORBDeviceNode.hpp>

/* Set to 1 to enable PX4_INFO/PX4_WARN debug prints.
 * Can be overridden at build time via -DDEBUG=1 without editing this file. */
#ifndef DEBUG
#define DEBUG 0
#endif

/* ========================================================================
 * Single-instance advertise
 * ======================================================================== */

/**
 * Advertise instance 0 of a topic using orb_advertise().
 */
void uORB_write_initialize(orb_metadata_t* orbData,
                           orb_advert_t* orbAdvertObj,
                           void* busData) {
    *orbAdvertObj = orb_advertise(orbData, busData);
#if DEBUG
    PX4_INFO("Started advertising topic: %s\n", orbData->o_name);
#endif
}

/* ========================================================================
 * Multi-instance advertise
 * ======================================================================== */

/**
 * Advertise a new topic instance using orb_advertise_multi().
 *
 * PX4 internally tracks available instance slots (0 to ORB_MULTI_MAX_INSTANCES-1)
 * and assigns the next free one. The allocated instance number is returned
 * via instanceOut so the Simulink model can optionally output it.
 */
void uORB_write_multi_initialize(orb_metadata_t* orbData,
                                 orb_advert_t* orbAdvertObj,
                                 void* busData,
                                 uint8_T* instanceOut) {
    int instance = -1;
    *orbAdvertObj = orb_advertise_multi(orbData, busData, &instance);
    *instanceOut = static_cast<uint8_T>(instance);
#if DEBUG
    PX4_INFO("Multi-advertised topic: %s, instance: %d\n", orbData->o_name, instance);
#endif
}

/* ========================================================================
 * Shared publish and terminate (used by all three modes)
 * ======================================================================== */

/**
 * Publish a message to a topic (all modes: single, multi, existing).
 *
 * Silently skips the publish if the handle is nullptr (e.g. existing
 * instance was never advertised by another module).
 */
void uORB_write_step(orb_metadata_t* orbData, orb_advert_t* orbAdvertObj, void* busData) {
    if (*orbAdvertObj == nullptr) {
        return;
    }
    orb_publish(orbData, *orbAdvertObj, busData);
}

/**
 * Unadvertise and null the handle on model termination.
 *
 * Used by both single-instance and multi-instance modes since we own
 * the advertisement in both cases.
 */
void uORB_write_terminate(orb_advert_t* orbAdvertObj) {
    orb_unadvertise(*orbAdvertObj);
    *orbAdvertObj = nullptr;
}

/* ========================================================================
 * Existing-instance publish implementation
 * ======================================================================== */

/**
 * Obtain a publish handle to an already-advertised topic instance.
 *
 * Uses the PX4 C++ internal API chain:
 *   uORB::Manager::get_instance()   — singleton manager
 *     ->get_device_master()          — master node registry
 *       ->getDeviceNode(meta, inst)  — lookup by metadata + instance number
 *
 * The returned DeviceNode pointer is cast to orb_advert_t (which is void*)
 * so it can be passed directly to orb_publish(). This works because
 * orb_publish() internally casts the handle back to DeviceNode*.
 *
 * If the instance doesn't exist (not yet advertised by any module), the
 * handle is set to nullptr and status is set to -1.
 */
void uORB_write_existing_initialize(orb_metadata_t* orbData,
                                    orb_advert_t* orbAdvertObj,
                                    int instanceNum,
                                    uint8_T* status) {
    *orbAdvertObj = nullptr;
    *status = static_cast<uint8_T>(1);

    uORB::DeviceMaster *dev = uORB::Manager::get_instance()->get_device_master();
    if (dev) {
        uORB::DeviceNode *node = dev->getDeviceNode(orbData, (uint8_t)instanceNum);
        if (node) {
            /* Cast DeviceNode* to orb_advert_t for use with orb_publish() */
            *orbAdvertObj = (orb_advert_t)node;
            *status = static_cast<uint8_T>(0);
#if DEBUG
            PX4_INFO("Acquired handle for existing topic: %s, instance: %d\n",
                     orbData->o_name, instanceNum);
#endif
        }
#if DEBUG
        else {
            PX4_WARN("DeviceNode not found for topic: %s, instance: %d\n",
                     orbData->o_name, instanceNum);
        }
#endif
    }
#if DEBUG
    else {
        PX4_WARN("DeviceMaster not available\n");
    }
#endif
}


/**
 * Terminate handler for existing-instance publish — intentional no-op.
 *
 * We did NOT create this advertisement (another module did), so calling
 * orb_unadvertise() here would destroy that module's active publisher.
 * The DeviceNode continues to exist in the DeviceMaster's registry
 * regardless of whether we hold a pointer to it.
 */
void uORB_write_existing_terminate(orb_advert_t* orbAdvertObj) {
    *orbAdvertObj = nullptr;
}
