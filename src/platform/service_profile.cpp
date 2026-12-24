#include "service_profile.h"

ReefServiceConfig reef_service_defaults(void) {
    // Preserve the proven 180-degree mechanics by default. Stepper users can
    // explicitly widen the range to e.g. 270 or 360 degrees in developer mode.
    ReefServiceConfig c={false,-1,3200U,300U,3200U,2400U,5U,180U};
    return c;
}
bool reef_service_valid(const ReefServiceConfig &c) {
    return (c.home_direction == -1 || c.home_direction == 1) &&
        c.home_pps >= 250U && c.home_pps <= 6400U &&
        c.motor_current_ma >= 100U && c.motor_current_ma <= 650U &&
        c.steps_per_rev >= 200U && c.steps_per_rev <= 30000U &&
        c.home_max_steps >= 100U && c.home_max_steps <= 8000U &&
        c.sg_threshold > 0U &&
        c.travel_deg >= 90U && c.travel_deg <= 360U;
}
float reef_service_axis_min_deg(const ReefServiceConfig &c) {
    return -0.5f * (float)c.travel_deg;
}
float reef_service_axis_max_deg(const ReefServiceConfig &c) {
    return 0.5f * (float)c.travel_deg;
}
