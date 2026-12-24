#include "servo_arduino.h"
#include "../board/board_profile.h"

#include <Arduino.h>
#include <math.h>

#if defined(REEFSWEEP_BOARD_D1_MINI)
#include <Servo.h> /* Part of the ESP8266 Arduino core, no lib_deps needed. */
#endif

namespace {
#if defined(REEFSWEEP_BOARD_D1_MINI)
Servo g_servo;
#endif
constexpr int SERVO_MID_US = 1500;
constexpr int SERVO_MIN_US = 1000;
constexpr int SERVO_MAX_US = 2000;
/* Nominal 1000..2000us -> 0..180deg. Real angle depends on servo. */
constexpr float SERVO_US_PER_DEG = 1000.0f / 180.0f;
constexpr float SERVO_MAX_REL_DEG = 90.0f;
bool armed = false;
float zero_offset_deg = 0.0f;
int last_us = 0;

int angle_to_pulse(float angle_deg) {
    if (!isfinite(angle_deg) || angle_deg < -SERVO_MAX_REL_DEG ||
        angle_deg > SERVO_MAX_REL_DEG) {
        return -1;
    }
    const int pulse = (int)lroundf((float)SERVO_MID_US +
                                   (angle_deg + zero_offset_deg) * SERVO_US_PER_DEG);
    /* Protect the real PWM envelope after applying center trim.
     * Nominally -90..+90 maps to 1000..2000 us; a nonzero center trim
     * reduces the available logical travel on one side. */
    if (pulse < SERVO_MIN_US || pulse > SERVO_MAX_US) return -1;
    return pulse;
}

bool initialize(void *) {
    armed = false;
    zero_offset_deg=0.0f;
    last_us = 0;
#if defined(REEFSWEEP_BOARD_D1_MINI)
    if (g_servo.attached()) g_servo.detach();
    pinMode(REEF_SERVO_GPIO, INPUT);
    // GPIO15/D8 is a boot strap: never pull it HIGH during reset/initialization.
#endif
    return true;
}

bool arm(void *, float angle_deg) {
    if (armed) return true;
    const int pulse = angle_to_pulse(angle_deg);
    if (pulse < 0) return false;
#if defined(REEFSWEEP_BOARD_D1_MINI)
    /* Initial position is specified BEFORE the first PWM waveform starts. */
    g_servo.attach(REEF_SERVO_GPIO, SERVO_MIN_US, SERVO_MAX_US, pulse);
    armed = g_servo.attached();
    if (!armed) {
        pinMode(REEF_SERVO_GPIO, INPUT);
        return false;
    }
    last_us = pulse;
    return true;
#else
    /* Future ESP32-C3 driver intentionally not implemented in M1. */
    (void)pulse;
    return false;
#endif
}

void position(void *, float angle_deg) {
    if (!armed) return;
    const int pulse = angle_to_pulse(angle_deg);
    if (pulse < 0) return; /* Independent driver-level hard safety guard. */
#if defined(REEFSWEEP_BOARD_D1_MINI)
    g_servo.writeMicroseconds(pulse);
    last_us = pulse;
#else
    (void)pulse;
#endif
}

void hold(void *) {
    /* Servo library keeps outputting the last pulse -> holding torque. */
}

void release(void *) {
#if defined(REEFSWEEP_BOARD_D1_MINI)
    if (g_servo.attached()) g_servo.detach();
    pinMode(REEF_SERVO_GPIO, INPUT);
#endif
    armed = false;
    last_us = 0;
}
bool set_zero(void *, float trim) {
    if (!isfinite(trim) || trim < -8.0f || trim > 8.0f) return false;
    /* If armed, the old waveform stays untouched until the next
     * position command. The C controller rebases its logical zero then. */
    zero_offset_deg=trim;
    return true;
}
}  // namespace

ReefMotorCapabilities servo_capabilities(void *) {
    ReefMotorCapabilities c={REEF_MOTOR_SERVO_POSITION,-90.0f,90.0f,false,false,true};
    return c;
}
ReefMotorFeedback servo_feedback(void *) {
    ReefMotorFeedback f={false,0.0f,false,false,last_us};
    return f;
}
ReefMotor reef_servo_motor(void) {
    ReefMotor m = {initialize, arm, position, hold, release, nullptr, set_zero, servo_capabilities, servo_feedback, nullptr};
    return m;
}

int reef_servo_last_pulse_us(void) { return last_us; }
