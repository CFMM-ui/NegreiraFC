/* Copyright 2024-2026 The MathWorks, Inc. */

#ifndef __MW_ACTUATOR_DEVICE_H__
#define __MW_ACTUATOR_DEVICE_H__
#include <uORB/uORB.h>
#include <uORB/topics/actuator_test.h>

#include <uORB/topics/vehicle_thrust_setpoint.h>
#include <uORB/topics/vehicle_torque_setpoint.h>
#include <px4_platform_common/defines.h>

#ifdef __cplusplus
extern "C" { /* sbcheck:ok:extern_c */
    #endif
    class MW_ACTUATOR_DEVICE {
        orb_advert_t actuator_test_pub;
        orb_advert_t vehicle_thrust_pub;
        orb_advert_t vehicle_torque_pub;
        bool publishThrust = false;
        bool publishTorque = false;
        void publishActuatorTest(int functionNum, float value, bool isArmed);

        public:
        MW_ACTUATOR_DEVICE() {};
        ~MW_ACTUATOR_DEVICE() {};
        void setActuatorValues(bool isArmed, float* motorValues, float* servoValues);
        void init();
        void terminate();
    };
    #ifdef __cplusplus
}
#endif

#endif /* __MW_ACTUATOR_DEVICE_H__ */
