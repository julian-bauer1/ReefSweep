#pragma once
#include "reef_hal/interfaces.h"
#include "service_profile.h"
#include <stdint.h>

/* NO encoder: position is an estimate after a sensorless reference only. */
struct ReefStepperReport {
    bool uart_ok;
    bool referencing;
    bool referenced;
    bool fault;
    int32_t sg_result;
    int32_t steps;
    int32_t target_steps;
    const char *state;
};
ReefMotor reef_tmc2209_motor(void);
void reef_stepper_service(uint32_t now_us, uint32_t now_ms);
bool reef_stepper_probe(void); /* may retry after motor power is connected */
bool reef_stepper_begin_reference(void);
void reef_stepper_cancel_reference(void);
bool reef_stepper_usb_jog(int16_t signed_steps); /* <=40/command, <=160/boot */
bool reef_stepper_apply_parameters(const ReefServiceConfig &cfg);
ReefStepperReport reef_stepper_report(void);
float reef_stepper_estimated_deg(void);
void reef_stepper_set_velocity(float degrees_per_second);
