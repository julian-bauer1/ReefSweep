#pragma once
#include <stdint.h>
#include <stdbool.h>

/* Device-specific service settings, separate from user motion speed.
 * The stepper travel is a finite mechanical envelope even though the motor
 * itself can rotate continuously. */
struct ReefServiceConfig {
    bool auto_home;
    int8_t home_direction;    /* -1 to mechanical left stop, or +1 */
    uint16_t home_pps;        /* physical STEP pulses / second */
    uint16_t motor_current_ma;
    uint16_t steps_per_rev;   /* motor steps incl microsteps AND gear ratio */
    uint16_t home_max_steps;  /* independent maximum reference travel */
    uint8_t sg_threshold;     /* StallGuard4 threshold, valid range 1..255; default 5 */
    uint16_t travel_deg;      /* symmetric absolute ReefSweep range, 90..360 deg */
};
ReefServiceConfig reef_service_defaults(void);
bool reef_service_valid(const ReefServiceConfig &c);
float reef_service_axis_min_deg(const ReefServiceConfig &c);
float reef_service_axis_max_deg(const ReefServiceConfig &c);
