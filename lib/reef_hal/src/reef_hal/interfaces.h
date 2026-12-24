#ifndef REEF_HAL_INTERFACES_H
#define REEF_HAL_INTERFACES_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t (*monotonic_ms)(void *context);
    void *context;
} ReefClock;

/* Motor-neutral contracts. The axis always uses OUTPUT angles in degrees.
 * A servo can provide only commanded position, an encoder-equipped stepper
 * can also report actual position and require/reference homing.
 */
typedef enum {
    REEF_MOTOR_SERVO_POSITION = 1,
    REEF_MOTOR_STEPPER = 2,
    REEF_MOTOR_SIMULATED = 3
} ReefMotorKind;

typedef struct {
    ReefMotorKind kind;
    float min_deg;
    float max_deg;
    bool position_feedback;
    bool reference_required;
    bool can_hold;
} ReefMotorCapabilities;

typedef struct {
    bool position_valid;
    float measured_position_deg;
    bool referenced;
    bool fault;
    int32_t diagnostic_value;  /* servo: PWM microseconds; stepper: driver code */
} ReefMotorFeedback;

/* Driver is initialized at boot but physically DISARMED: no motor pulses. */
typedef struct {
    bool (*initialize)(void *context);
    bool (*arm)(void *context, float initial_position_deg);
    void (*command_position_deg)(void *context, float position_deg);
    void (*hold)(void *context);    /* stop trajectory, keep positioning torque */
    void (*release)(void *context); /* detach pulses, no holding torque */
    void *context;
    /* Optional: redefines logical zero without altering the current PWM
     * command. Implementations MUST enforce their physical safety envelope. */
    bool (*set_zero_offset_deg)(void *context, float offset_deg);
    /* Optional capability and feedback callbacks, never used for motion planning.
     * NULL feedback = open loop, and must NOT be reported as a measured angle. */
    ReefMotorCapabilities (*capabilities)(void *context);
    ReefMotorFeedback (*feedback)(void *context);
    bool (*reference)(void *context); /* optional encoder/limit reference */
} ReefMotor;

#ifdef __cplusplus
}
#endif
#endif
