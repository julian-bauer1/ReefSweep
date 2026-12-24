#ifndef REEF_MOTION_PLANNER_H
#define REEF_MOTION_PLANNER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REEF_MOTION_SCHEMA_VERSION 2U
#define REEF_MAX_ZONES 6U

typedef enum {
    REEF_MOTION_STOPPED = 0,
    REEF_MOTION_MOVING_RIGHT,
    REEF_MOTION_HOLDING_RIGHT,
    REEF_MOTION_MOVING_LEFT,
    REEF_MOTION_HOLDING_LEFT,
    REEF_MOTION_HOLDING_ZONE
} ReefMotionState;

typedef struct {
    uint16_t schema_version;
    float safety_min_deg;
    float safety_max_deg;
    float left_deg;
    float right_deg;
    float speed_deg_s;
    float accel_deg_s2;
    uint32_t dwell_ms;
} ReefMotionConfig;

/* count=0 disables zones. Boundaries are strictly ascending, all within
 * the selected sweep range. Pause is applied at each interior boundary in
 * BOTH sweep directions. Endpoint dwell remains config.dwell_ms. */
typedef struct {
    uint8_t count;
    float boundary_deg[REEF_MAX_ZONES - 1U];
    float speed_deg_s[REEF_MAX_ZONES];
    uint32_t boundary_pause_ms[REEF_MAX_ZONES - 1U];
} ReefZoneConfig;

typedef struct {
    ReefMotionConfig config;
    ReefZoneConfig zones;
    ReefMotionState state;
    ReefMotionState resume_state;
    float commanded_deg;
    float velocity_deg_s;
    uint32_t previous_tick_ms;
    uint32_t hold_start_ms;
    uint32_t zone_hold_duration_ms;
    bool configured;
} ReefMotionPlanner;

ReefMotionConfig reef_motion_default_config(void);
ReefZoneConfig reef_zones_empty(void); /* Internal empty initializer; not a public configuration. */
ReefZoneConfig reef_zones_single(float speed_deg_s);
bool reef_motion_config_valid(const ReefMotionConfig *config);
bool reef_zones_valid(const ReefZoneConfig *zones, const ReefMotionConfig *motion);
bool reef_motion_configure(ReefMotionPlanner *planner,
                           const ReefMotionConfig *config);
/* Retain last commanded position; only valid while stopped. */
bool reef_motion_update_stopped(ReefMotionPlanner *planner,
                                const ReefMotionConfig *config);
bool reef_motion_set_zones_stopped(ReefMotionPlanner *planner,
                                     const ReefZoneConfig *zones);
/* Modify sweep limits, speed, acceleration and dwell without stopping.
 * Reject if current position would lie outside the new sweep or if calibrated
 * hard limits differ. Existing zone boundaries must remain valid. */
bool reef_motion_update_live(ReefMotionPlanner *planner,
                             const ReefMotionConfig *config);
/* Apply zone speeds/boundaries while running; no motor stop. */
bool reef_motion_set_zones_live(ReefMotionPlanner *planner,
                                  const ReefZoneConfig *zones);
/* Atomic change of geometry and zones. Current position stays unchanged.
 * Invalid proposals have zero side effects on the active sweep. */
bool reef_motion_apply_zones_live(ReefMotionPlanner *planner,
                                    const ReefMotionConfig *motion,
                                    const ReefZoneConfig *zones);
bool reef_motion_start(ReefMotionPlanner *planner, float initial_position_deg,
                       uint32_t now_ms);
void reef_motion_tick(ReefMotionPlanner *planner, uint32_t now_ms);
void reef_motion_stop(ReefMotionPlanner *planner);
bool reef_motion_active(const ReefMotionPlanner *planner);
int reef_motion_current_zone(const ReefMotionPlanner *planner);
const char *reef_motion_state_name(ReefMotionState state);

#ifdef __cplusplus
}
#endif
#endif
