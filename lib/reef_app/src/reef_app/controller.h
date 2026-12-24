#ifndef REEF_APP_CONTROLLER_H
#define REEF_APP_CONTROLLER_H

#include "reef_core/motion_planner.h"
#include "reef_hal/interfaces.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    REEF_MODE_STOPPED = 0,
    REEF_MODE_AUTO,
    REEF_MODE_MANUAL,
    REEF_MODE_FEED,
    REEF_MODE_CALIBRATION
} ReefMode;

typedef struct {
    ReefClock clock;
    ReefMotor motor;
    ReefMotionPlanner planner;
    bool initialized;
    bool armed;
    ReefMode mode;
    float manual_target_deg;
    float manual_velocity_deg_s;
    uint32_t manual_tick_ms;
    uint32_t feed_start_ms;
    uint32_t feed_duration_ms;
    float center_trim_deg;
    float calibration_original_trim_deg;
    ReefMotionConfig calibration_original_motion;
    ReefZoneConfig calibration_original_zones;
    float calibration_left_deg;
    float calibration_right_deg;
    bool calibration_left_set;
    bool calibration_right_set;
    bool calibration_center_set;
} ReefController;

/* Zero initialize before first use. The servo stays disarmed after boot. */
bool reef_controller_initialize(ReefController *controller,
                                const ReefMotionConfig *config,
                                ReefClock clock, ReefMotor motor);
bool reef_controller_arm_at(ReefController *controller, float last_commanded_deg);
bool reef_controller_arm(ReefController *controller);
bool reef_controller_start(ReefController *controller);
void reef_controller_service(ReefController *controller);
/* Stops motion but keeps PWM / holding torque if armed. */
void reef_controller_stop(ReefController *controller);
/* Removes servo PWM; no holding torque afterward. */
void reef_controller_off(ReefController *controller);
bool reef_controller_set_zones(ReefController *controller,
                                 const ReefZoneConfig *zones);
/* Atomic motion + zone live tuning, including synchronized boundary edits. */
bool reef_controller_apply_zones(ReefController *controller,
                                   const ReefMotionConfig *motion,
                                   const ReefZoneConfig *zones);
bool reef_controller_set_center_trim_off(ReefController *controller,
                                         float trim_deg);
/* Atomic profile handoff, preserving position; never arms or starts.
 * A disjoint span is entered by the normal acceleration-limited planner. */
bool reef_controller_apply_profile(ReefController *controller,
                                   const ReefMotionConfig *motion,
                                   const ReefZoneConfig *zones);
/* Safe center trim + mechanical limit capture. Never moves on capture. */
bool reef_controller_calibration_begin(ReefController *controller);
bool reef_controller_calibration_jog(ReefController *controller, float delta_deg);
bool reef_controller_calibration_capture_center(ReefController *controller);
bool reef_controller_calibration_capture_left(ReefController *controller);
bool reef_controller_calibration_capture_right(ReefController *controller);
bool reef_controller_calibration_finish(ReefController *controller);
void reef_controller_calibration_abort(ReefController *controller);
bool reef_controller_calibration_settled(const ReefController *controller);
/* Live tune the swing without leaving AUTO; rejects unsafe tightening. */
bool reef_controller_set_config(ReefController *controller,
                                const ReefMotionConfig *config);
/* Target is bounded by safety limits. May stop automatic motion. */
bool reef_controller_manual_move(ReefController *controller, float target_deg);
/* Pauses *oscillation*, not the water pump. Resumes automatic sweep after time. */
bool reef_controller_feed_pause(ReefController *controller, uint32_t duration_ms);
uint32_t reef_controller_feed_remaining_ms(const ReefController *controller);
const char *reef_controller_mode_name(ReefMode mode);
/* Device-neutral capabilities and optional physical position. */
ReefMotorCapabilities reef_controller_motor_capabilities(const ReefController *app);
ReefMotorFeedback reef_controller_motor_feedback(const ReefController *app);

#ifdef __cplusplus
}
#endif
#endif
