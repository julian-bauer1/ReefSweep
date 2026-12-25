#include "service_profile.h"

ReefServiceConfig reef_service_defaults(void) {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    ReefServiceConfig c={false,-1,1200U,250U,3200U,3120U,1U,325U};
#else
    ReefServiceConfig c={false,-1,3200U,300U,3200U,2400U,5U,180U};
#endif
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
    return -reef_service_axis_max_deg(c);
}
float reef_service_axis_max_deg(const ReefServiceConfig &c) {
    // 325 deg is the nominal mechanical sweep. Reserve five degrees each side.
    return c.travel_deg==325 ? 157.5f : 0.5f * (float)c.travel_deg;
}
