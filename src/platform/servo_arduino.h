#ifndef REEF_PLATFORM_SERVO_ARDUINO_H
#define REEF_PLATFORM_SERVO_ARDUINO_H

#include "reef_hal/interfaces.h"

/* Board-specific HAL; pin attach only after the explicit 'arm' command. */
ReefMotor reef_servo_motor(void);
int reef_servo_last_pulse_us(void);

#endif
