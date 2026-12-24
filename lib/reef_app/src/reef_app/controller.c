#include "reef_app/controller.h"
#include <math.h>
#include <stddef.h>

static float min_f(float a, float b) { return a < b ? a : b; }
static float max_f(float a, float b) { return a > b ? a : b; }

static bool motion_inside_motor_limits(const ReefController *app,
                                       const ReefMotionConfig *config) {
    if (app == NULL || config == NULL) return false;
    const ReefMotorCapabilities caps=reef_controller_motor_capabilities(app);
    return isfinite(caps.min_deg) && isfinite(caps.max_deg) &&
           caps.min_deg < caps.max_deg &&
           config->safety_min_deg + app->center_trim_deg >= caps.min_deg &&
           config->safety_max_deg + app->center_trim_deg <= caps.max_deg;
}

bool reef_controller_initialize(ReefController *app,
                                const ReefMotionConfig *config,
                                ReefClock clock, ReefMotor motor) {
    if (app == NULL || clock.monotonic_ms == NULL || motor.initialize == NULL ||
        motor.arm == NULL || motor.command_position_deg == NULL ||
        motor.hold == NULL || motor.release == NULL) return false;
    if (app->initialized) reef_controller_off(app);
    app->initialized = false;
    app->armed = false;
    app->mode = REEF_MODE_STOPPED;
    app->clock = clock;
    app->motor = motor;
    app->manual_target_deg = 0.0f;
    app->manual_velocity_deg_s = 0.0f;
    app->manual_tick_ms = 0U;
    app->feed_start_ms = 0U;
    app->feed_duration_ms = 0U;
    app->center_trim_deg = 0.0f;
    app->calibration_original_trim_deg = 0.0f;
    app->calibration_left_set = false;
    app->calibration_right_set = false;
    app->calibration_center_set = false;
    if (!reef_motion_configure(&app->planner, config)) return false;
    app->initialized = app->motor.initialize(app->motor.context);
    if (app->initialized && app->motor.capabilities) {
        const ReefMotorCapabilities caps=app->motor.capabilities(app->motor.context);
        if (!isfinite(caps.min_deg) || !isfinite(caps.max_deg) ||
            caps.min_deg>=caps.max_deg ||
            config->safety_min_deg<caps.min_deg ||
            config->safety_max_deg>caps.max_deg ||
            (caps.reference_required && !app->motor.feedback)) {
            app->initialized=false;
        }
    }
    return app->initialized;
}

bool reef_controller_arm_at(ReefController *app, float start_deg) {
    if (app == NULL || !app->initialized || !isfinite(start_deg) ||
        start_deg < app->planner.config.safety_min_deg ||
        start_deg > app->planner.config.safety_max_deg) return false;

    if (app == NULL || !app->initialized) return false;
    if (app->motor.capabilities) {
        const ReefMotorCapabilities caps=app->motor.capabilities(app->motor.context);
        if (start_deg<caps.min_deg || start_deg>caps.max_deg) return false;
        if (caps.reference_required) {
            const ReefMotorFeedback state=reef_controller_motor_feedback(app);
            if (!state.referenced || state.fault || !state.position_valid) return false;
        }
    }
    if (app->armed) return true;
    /* Initial physical position is unknown: center command MAY cause motion. */
    if (!app->motor.arm(app->motor.context, start_deg)) return false;
    reef_motion_stop(&app->planner);
    app->planner.commanded_deg = start_deg;
    app->manual_target_deg = start_deg;
    app->manual_velocity_deg_s = 0.0f;
    app->manual_tick_ms = app->clock.monotonic_ms(app->clock.context);
    app->mode = REEF_MODE_STOPPED;
    app->armed = true;
    return true;
}

bool reef_controller_arm(ReefController *app) {
    return reef_controller_arm_at(app, 0.0f);
}

bool reef_controller_start(ReefController *app) {
    if (app == NULL || !app->initialized || !app->armed ||
        app->mode == REEF_MODE_AUTO || app->mode == REEF_MODE_CALIBRATION) return false;
    reef_motion_stop(&app->planner);
    app->manual_velocity_deg_s = 0.0f;
    app->feed_duration_ms = 0U;
    if (!reef_motion_start(&app->planner, app->planner.commanded_deg,
            app->clock.monotonic_ms(app->clock.context))) return false;
    app->mode = REEF_MODE_AUTO;
    return true;
}

static void service_manual(ReefController *app, uint32_t now) {
    uint32_t elapsed = (uint32_t)(now - app->manual_tick_ms);
    app->manual_tick_ms = now;
    if (elapsed > 100U) elapsed = 100U;
    if (elapsed == 0U) return;
    const float remain = app->manual_target_deg - app->planner.commanded_deg;
    const float distance = fabsf(remain);
    if (distance <= 0.0002f) {
        app->planner.commanded_deg = app->manual_target_deg;
        app->manual_velocity_deg_s = 0.0f;
        return;
    }
    const float direction = remain >= 0.0f ? 1.0f : -1.0f;
    const float dt = (float)elapsed * 0.001f;
    const float accel = app->mode == REEF_MODE_CALIBRATION ?
        min_f(app->planner.config.accel_deg_s2,20.0f) :
        app->planner.config.accel_deg_s2;
    const float speed = app->mode == REEF_MODE_CALIBRATION ?
        min_f(app->planner.config.speed_deg_s,5.0f) :
        app->planner.config.speed_deg_s;
    float desired = sqrtf(2.0f * accel * distance);
    desired = min_f(desired, speed);
    float previous = direction * app->manual_velocity_deg_s;
    previous = max_f(0.0f, previous);
    const float delta = accel * dt;
    const float next = previous < desired ? min_f(previous + delta, desired) :
                                            max_f(previous - delta, desired);
    const float step = 0.5f * (previous + next) * dt;
    if (step >= distance - 0.0002f) {
        app->planner.commanded_deg = app->manual_target_deg;
        app->manual_velocity_deg_s = 0.0f;
    } else {
        app->planner.commanded_deg += direction * step;
        app->manual_velocity_deg_s = direction * next;
    }
    app->motor.command_position_deg(app->motor.context,
                                    app->planner.commanded_deg);
}

void reef_controller_service(ReefController *app) {
    if (app == NULL || !app->initialized || !app->armed) return;
    const ReefMotorCapabilities caps=reef_controller_motor_capabilities(app);
    const ReefMotorFeedback feedback=reef_controller_motor_feedback(app);
    if (feedback.fault ||
        (caps.reference_required && (!feedback.position_valid || !feedback.referenced))) {
        // Never continue blindly after encoder/reference failure on a stepper.
        reef_controller_off(app);
        return;
    }
    const uint32_t now = app->clock.monotonic_ms(app->clock.context);
    if (app->mode == REEF_MODE_FEED) {
        if ((uint32_t)(now - app->feed_start_ms) >= app->feed_duration_ms) {
            (void)reef_controller_start(app);
            /* Let the profile scheduler apply the current window before the
             * first resumed motion tick. A feed pause must not move early. */
            return;
        }
    }
    if (app->mode == REEF_MODE_AUTO) {
        reef_motion_tick(&app->planner, now);
        app->motor.command_position_deg(app->motor.context,
                                        app->planner.commanded_deg);
    } else if (app->mode == REEF_MODE_MANUAL ||
               app->mode == REEF_MODE_CALIBRATION) {
        service_manual(app, now);
    }
}

void reef_controller_stop(ReefController *app) {
    if (app == NULL) return;
    if (app->mode == REEF_MODE_CALIBRATION) {
        reef_controller_calibration_abort(app);
        return;
    }
    reef_motion_stop(&app->planner);
    app->manual_velocity_deg_s = 0.0f;
    app->manual_target_deg = app->planner.commanded_deg;
    app->feed_duration_ms = 0U;
    app->mode = REEF_MODE_STOPPED;
    if (app->initialized && app->armed) app->motor.hold(app->motor.context);
}

void reef_controller_off(ReefController *app) {
    if (app == NULL) return;
    reef_controller_stop(app);
    if (app->initialized) app->motor.release(app->motor.context);
    app->armed = false;
}

bool reef_controller_set_config(ReefController *app,
                                const ReefMotionConfig *config) {
    return app != NULL && app->initialized &&
           app->mode != REEF_MODE_CALIBRATION && config != NULL &&
           motion_inside_motor_limits(app,config) &&
           reef_motion_update_live(&app->planner, config);
}

bool reef_controller_manual_move(ReefController *app, float target_deg) {
    if (app == NULL || !app->initialized || !app->armed ||
        !isfinite(target_deg) ||
        target_deg < app->planner.config.safety_min_deg ||
        target_deg > app->planner.config.safety_max_deg) return false;
    if (app->mode == REEF_MODE_CALIBRATION) return false;
    if (app->mode != REEF_MODE_MANUAL) {
        reef_controller_stop(app);
    }
    app->mode = REEF_MODE_MANUAL;
    app->manual_target_deg = target_deg;
    app->manual_tick_ms = app->clock.monotonic_ms(app->clock.context);
    app->manual_velocity_deg_s=0.0f;
    return true;
}

bool reef_controller_feed_pause(ReefController *app, uint32_t duration_ms) {
    if (app == NULL || !app->initialized || !app->armed ||
        app->mode != REEF_MODE_AUTO || duration_ms < 1000U ||
        duration_ms > 1800000U) return false;
    reef_motion_stop(&app->planner);
    app->motor.hold(app->motor.context);
    app->mode = REEF_MODE_FEED;
    app->feed_start_ms = app->clock.monotonic_ms(app->clock.context);
    app->feed_duration_ms = duration_ms;
    return true;
}

uint32_t reef_controller_feed_remaining_ms(const ReefController *app) {
    if (app == NULL || app->mode != REEF_MODE_FEED) return 0U;
    const uint32_t elapsed = (uint32_t)(app->clock.monotonic_ms(app->clock.context) -
                                         app->feed_start_ms);
    return elapsed >= app->feed_duration_ms ? 0U : app->feed_duration_ms - elapsed;
}

const char *reef_controller_mode_name(ReefMode mode) {
    switch (mode) {
        case REEF_MODE_STOPPED: return "STOPPED";
        case REEF_MODE_AUTO: return "AUTO";
        case REEF_MODE_MANUAL: return "MANUAL";
        case REEF_MODE_FEED: return "FEED_PAUSE";
        case REEF_MODE_CALIBRATION: return "CALIBRATION";
        default: return "UNKNOWN";
    }
}


bool reef_controller_apply_zones(ReefController *app,
                                   const ReefMotionConfig *motion,
                                   const ReefZoneConfig *zones) {
    return app!=NULL && app->initialized && app->mode!=REEF_MODE_CALIBRATION &&
           motion!=NULL && motion_inside_motor_limits(app,motion) &&
           reef_motion_apply_zones_live(&app->planner,motion,zones);
}

bool reef_controller_set_zones(ReefController *app,
                                 const ReefZoneConfig *zones) {
    return app!=NULL && app->initialized && app->mode!=REEF_MODE_CALIBRATION &&
           reef_motion_set_zones_live(&app->planner,zones);
}

bool reef_controller_set_center_trim_off(ReefController *app, float trim) {
    if (app==NULL || !app->initialized || app->armed ||
        !isfinite(trim) || trim < -8.0f || trim > 8.0f ||
        app->planner.config.safety_min_deg+trim < -90.0f ||
        app->planner.config.safety_max_deg+trim > 90.0f ||
        app->motor.set_zero_offset_deg==NULL ||
        !app->motor.set_zero_offset_deg(app->motor.context,trim)) return false;
    app->center_trim_deg=trim;
    return true;
}

bool reef_controller_calibration_begin(ReefController *app) {
    if (app==NULL || !app->initialized || !app->armed ||
        app->mode==REEF_MODE_CALIBRATION) return false;
    /* Calibrating requires a stationary output; leave AUTO/MANUAL/FEED
     * automatically, hold the last commanded angle, and keep PWM attached.
     * This intentional safety handoff is NOT a live calibration while rotating. */
    reef_motion_stop(&app->planner);
    app->manual_velocity_deg_s=0.0f;
    app->feed_duration_ms=0U;
    app->motor.hold(app->motor.context);
    app->calibration_original_motion=app->planner.config;
    app->calibration_original_zones=app->planner.zones;
    app->calibration_original_trim_deg=app->center_trim_deg;
    app->calibration_left_set=false;
    app->calibration_right_set=false;
    app->calibration_center_set=false;
    app->manual_target_deg=app->planner.commanded_deg;
    app->manual_velocity_deg_s=0.0f;
    app->manual_tick_ms=app->clock.monotonic_ms(app->clock.context);
    app->mode=REEF_MODE_CALIBRATION;
    return true;
}

bool reef_controller_calibration_settled(const ReefController *app) {
    return app!=NULL && app->mode==REEF_MODE_CALIBRATION &&
           fabsf(app->manual_target_deg-app->planner.commanded_deg)<0.05f &&
           fabsf(app->manual_velocity_deg_s)<0.05f;
}

bool reef_controller_calibration_jog(ReefController *app,float delta) {
    if (app==NULL || app->mode!=REEF_MODE_CALIBRATION ||
        !isfinite(delta) || fabsf(delta)<0.01f || fabsf(delta)>2.0f) return false;
    const float new_target=app->manual_target_deg+delta;
    if (new_target<app->planner.config.safety_min_deg ||
        new_target>app->planner.config.safety_max_deg) return false;
    app->manual_target_deg=new_target;
    app->manual_tick_ms=app->clock.monotonic_ms(app->clock.context);
    return true;
}

bool reef_controller_calibration_capture_center(ReefController *app) {
    if (!reef_controller_calibration_settled(app) ||
        app->calibration_center_set || app->calibration_left_set ||
        app->calibration_right_set || app->motor.set_zero_offset_deg==NULL)
        return false;
    const float x=app->planner.commanded_deg;
    const float next=app->center_trim_deg+x;
    if (fabsf(x)>8.0f || fabsf(next)>8.0f) return false;
    const float shift=app->center_trim_deg-next;
    ReefMotionConfig c=app->planner.config;
    c.safety_min_deg=max_f(-90.0f, c.safety_min_deg+shift);
    c.safety_max_deg=min_f(90.0f, c.safety_max_deg+shift);
    c.safety_min_deg=max_f(c.safety_min_deg,-90.0f-next);
    c.safety_max_deg=min_f(c.safety_max_deg,90.0f-next);
    c.left_deg=c.safety_min_deg;
    c.right_deg=c.safety_max_deg;
    if (!reef_motion_config_valid(&c) ||
        c.safety_min_deg>0.0f || c.safety_max_deg<0.0f) return false;
    if (!app->motor.set_zero_offset_deg(app->motor.context,next)) return false;
    app->center_trim_deg=next;
    /* The emitted pulse is unchanged: physical position corresponds to
     * new 0 deg. Reset logical coordinates, sweep and zone profile. */
    app->planner.config=c;
    app->planner.zones=reef_zones_single(c.speed_deg_s);
    app->planner.commanded_deg=0.0f;
    app->manual_target_deg=0.0f;
    app->manual_velocity_deg_s=0.0f;
    app->calibration_center_set=true;
    return true;
}

bool reef_controller_calibration_capture_left(ReefController *app) {
    if (!reef_controller_calibration_settled(app) ||
        app->planner.commanded_deg>=-1.0f ||
        (app->calibration_right_set &&
         app->planner.commanded_deg>=app->calibration_right_deg-1.0f)) return false;
    app->calibration_left_deg=app->planner.commanded_deg;
    app->calibration_left_set=true;
    return true;
}

bool reef_controller_calibration_capture_right(ReefController *app) {
    if (!reef_controller_calibration_settled(app) ||
        app->planner.commanded_deg<=1.0f ||
        (app->calibration_left_set &&
         app->planner.commanded_deg<=app->calibration_left_deg+1.0f)) return false;
    app->calibration_right_deg=app->planner.commanded_deg;
    app->calibration_right_set=true;
    return true;
}

bool reef_controller_calibration_finish(ReefController *app) {
    if (!reef_controller_calibration_settled(app) ||
        !app->calibration_left_set || !app->calibration_right_set) return false;
    ReefMotionConfig c=app->planner.config;
    c.safety_min_deg=app->calibration_left_deg;
    c.left_deg=app->calibration_left_deg;
    c.safety_max_deg=app->calibration_right_deg;
    c.right_deg=app->calibration_right_deg;
    if (!reef_motion_config_valid(&c) ||
        app->planner.commanded_deg<c.safety_min_deg ||
        app->planner.commanded_deg>c.safety_max_deg) return false;
    reef_motion_stop(&app->planner);
    app->planner.config=c;
    app->planner.zones=reef_zones_single(c.speed_deg_s);
    app->manual_target_deg=app->planner.commanded_deg;
    app->manual_velocity_deg_s=0.0f;
    app->mode=REEF_MODE_STOPPED;
    return true;
}

void reef_controller_calibration_abort(ReefController *app) {
    if (app==NULL || app->mode!=REEF_MODE_CALIBRATION) return;
    /* Remove pulses BEFORE restoring a potentially different zero point. */
    app->motor.release(app->motor.context);
    app->armed=false;
    if (app->motor.set_zero_offset_deg!=NULL)
        (void)app->motor.set_zero_offset_deg(app->motor.context,
                         app->calibration_original_trim_deg);
    app->center_trim_deg=app->calibration_original_trim_deg;
    (void)reef_motion_configure(&app->planner,&app->calibration_original_motion);
    (void)reef_motion_set_zones_stopped(&app->planner,
                          &app->calibration_original_zones);
    app->manual_target_deg=0.0f;
    app->manual_velocity_deg_s=0.0f;
    app->mode=REEF_MODE_STOPPED;
}

ReefMotorFeedback reef_controller_motor_feedback(const ReefController *app) {
    ReefMotorFeedback empty={false,0.0f,false,false,0};
    if (app==NULL || !app->initialized || !app->motor.feedback) return empty;
    return app->motor.feedback(app->motor.context);
}
ReefMotorCapabilities reef_controller_motor_capabilities(const ReefController *app) {
    ReefMotorCapabilities default_caps={REEF_MOTOR_SIMULATED,-90.0f,90.0f,false,false,true};
    if (app==NULL || !app->initialized || !app->motor.capabilities) return default_caps;
    return app->motor.capabilities(app->motor.context);
}

/* Profile boundaries may exclude the current position. Rebase the planner at
 * that exact position and enter the new span with its bounded acceleration.
 * Calibrated limits remain fixed, so even the transit stays mechanically safe. */
bool reef_controller_apply_profile(ReefController *app,
                                   const ReefMotionConfig *motion,
                                   const ReefZoneConfig *zones) {
    if (!app || !app->initialized || !motion || !zones ||
        (app->mode!=REEF_MODE_AUTO && app->mode!=REEF_MODE_STOPPED) ||
        !reef_motion_config_valid(motion) || !reef_zones_valid(zones,motion) ||
        motion->safety_min_deg!=app->planner.config.safety_min_deg ||
        motion->safety_max_deg!=app->planner.config.safety_max_deg ||
        !motion_inside_motor_limits(app,motion)) return false;
    const bool running=app->mode==REEF_MODE_AUTO;
    const float position=app->planner.commanded_deg;
    if (position<motion->safety_min_deg || position>motion->safety_max_deg) return false;
    /* If already inside the span retain velocity and direction via live tuning. */
    if (position>=motion->left_deg && position<=motion->right_deg)
        return reef_controller_apply_zones(app,motion,zones);
    reef_motion_stop(&app->planner);
    app->planner.config=*motion;
    app->planner.zones=*zones;
    if (running) return reef_motion_start(&app->planner,position,
        app->clock.monotonic_ms(app->clock.context));
    return true;
}
