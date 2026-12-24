#include "motor_factory.h"
#include "servo_arduino.h"
#if defined(REEFSWEEP_MOTOR_TMC2209)
#include "stepper_tmc2209.h"
#endif
#include "../board/board_profile.h"

ReefMotor reef_platform_motor(void) {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    return reef_tmc2209_motor();
#elif defined(REEFSWEEP_BOARD_D1_MINI)
    return reef_servo_motor();
#else
    // The ESP32-C3 reference target deliberately has no working driver yet.
    // A real stepper HAL will be selected here when it passes HIL acceptance.
    return reef_servo_motor();
#endif
}
