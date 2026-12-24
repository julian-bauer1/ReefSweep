#include "reef_core/motion_planner.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

#define REEF_MOTION_MAX_TICK_MS 100U
#define REEF_MOTION_ENDPOINT_EPSILON 0.0001f

static float min_f(float x, float y) { return x < y ? x : y; }
static float max_f(float x, float y) { return x > y ? x : y; }

ReefMotionConfig reef_motion_default_config(void) {
    ReefMotionConfig c = {0};
    c.schema_version = REEF_MOTION_SCHEMA_VERSION;
    c.safety_min_deg = -90.0f;
    c.safety_max_deg = 90.0f;
    c.left_deg = -90.0f;
    c.right_deg = 90.0f;
    c.speed_deg_s = 12.0f;
    c.accel_deg_s2 = 40.0f;
    c.dwell_ms = 500U;
    return c;
}

ReefZoneConfig reef_zones_empty(void) {
    ReefZoneConfig zones = {0};
    return zones;
}

/* Canonical ReefSweep configuration: one zone always spans the full swing. */
ReefZoneConfig reef_zones_single(float speed_deg_s) {
    ReefZoneConfig zones = {0};
    zones.count = 1U;
    zones.speed_deg_s[0] = speed_deg_s;
    return zones;
}

bool reef_motion_config_valid(const ReefMotionConfig *c) {
    if (c == NULL || c->schema_version != REEF_MOTION_SCHEMA_VERSION ||
        !isfinite(c->safety_min_deg) || !isfinite(c->safety_max_deg) ||
        !isfinite(c->left_deg) || !isfinite(c->right_deg) ||
        !isfinite(c->speed_deg_s) || !isfinite(c->accel_deg_s2)) return false;
    return c->safety_min_deg >= -180.0f && c->safety_max_deg <= 180.0f &&
           c->safety_min_deg < c->safety_max_deg &&
           c->safety_max_deg - c->safety_min_deg <= 360.0f &&
           c->left_deg >= c->safety_min_deg &&
           c->right_deg <= c->safety_max_deg &&
           c->right_deg - c->left_deg >= 1.0f &&
           c->speed_deg_s >= 0.2f && c->speed_deg_s <= 90.0f &&
           c->accel_deg_s2 >= 1.0f && c->accel_deg_s2 <= 1000.0f &&
           c->dwell_ms <= 120000U;
}

bool reef_zones_valid(const ReefZoneConfig *s, const ReefMotionConfig *c) {
    if (s == NULL || !reef_motion_config_valid(c)) return false;
    if (s->count == 0U) return false;
    if (s->count < 1U || s->count > REEF_MAX_ZONES) return false;
    float previous = c->left_deg;
    for (unsigned i=0; i<s->count; ++i) {
        if (!isfinite(s->speed_deg_s[i]) || s->speed_deg_s[i] < 0.2f ||
            s->speed_deg_s[i] > 90.0f) return false;
        const float end = i+1U==s->count ? c->right_deg : s->boundary_deg[i];
        if (!isfinite(end) || end - previous < 1.0f) return false;
        if (i+1U < s->count && s->boundary_pause_ms[i] > 120000U) return false;
        previous = end;
    }
    return previous == c->right_deg;
}

bool reef_motion_configure(ReefMotionPlanner *p, const ReefMotionConfig *c) {
    if (p == NULL || !reef_motion_config_valid(c)) return false;
    p->config = *c;
    p->zones = reef_zones_single(c->speed_deg_s);
    p->state = REEF_MOTION_STOPPED;
    p->resume_state = REEF_MOTION_STOPPED;
    p->commanded_deg = 0.0f;
    p->velocity_deg_s = 0.0f;
    p->previous_tick_ms = 0U;
    p->hold_start_ms = 0U;
    p->zone_hold_duration_ms = 0U;
    p->configured = true;
    return true;
}

bool reef_motion_update_stopped(ReefMotionPlanner *p, const ReefMotionConfig *c) {
    if (p == NULL || !p->configured || p->state != REEF_MOTION_STOPPED ||
        !reef_motion_config_valid(c) || !reef_zones_valid(&p->zones,c) ||
        p->commanded_deg < c->safety_min_deg ||
        p->commanded_deg > c->safety_max_deg ||
        p->commanded_deg < c->left_deg ||
        p->commanded_deg > c->right_deg) return false;
    p->config = *c;
    return true;
}

bool reef_motion_set_zones_stopped(ReefMotionPlanner *p,
                                     const ReefZoneConfig *s) {
    if (p == NULL || !p->configured || p->state != REEF_MOTION_STOPPED ||
        !reef_zones_valid(s, &p->config)) return false;
    p->zones = *s;
    return true;
}

/* Atomic runtime configuration: never change the target PWM position, velocity,
 * motion direction, or stop the sweep. Range must contain the current position.
 * This also means a shrinking range cannot clamp the servo to a distant angle.
 * Changing a boundary while holding at the old endpoint may resume movement
 * toward its new endpoint, starting from zero velocity. */
bool reef_motion_apply_zones_live(ReefMotionPlanner *p,
                                    const ReefMotionConfig *c,
                                    const ReefZoneConfig *s) {
    if (p == NULL || !p->configured || !reef_motion_config_valid(c) ||
        !reef_zones_valid(s, c) ||
        p->commanded_deg < c->safety_min_deg ||
        p->commanded_deg > c->safety_max_deg ||
        p->commanded_deg < c->left_deg ||
        p->commanded_deg > c->right_deg) return false;
    /* Hard/calibrated limits are not changed by general online tuning. */
    if (c->safety_min_deg != p->config.safety_min_deg ||
        c->safety_max_deg != p->config.safety_max_deg) return false;
    const ReefMotionState old_state=p->state;
    /* Commit both structs only after validating the complete candidate. */
    p->config=*c;
    p->zones=*s;
    /* For a single zone its speed IS the base speed; never let two different
     * effective speeds appear in status/config/CLI after the live commit. */
    if (s->count==1U) p->config.speed_deg_s=s->speed_deg_s[0];
    if (old_state==REEF_MOTION_HOLDING_ZONE) {
        /* Discard an old pause when its boundary might have moved. */
        p->state=p->resume_state;
        p->velocity_deg_s=0.0f;
    } else if (old_state==REEF_MOTION_HOLDING_RIGHT &&
               p->commanded_deg < c->right_deg-REEF_MOTION_ENDPOINT_EPSILON) {
        p->state=REEF_MOTION_MOVING_RIGHT;
        p->velocity_deg_s=0.0f;
    } else if (old_state==REEF_MOTION_HOLDING_LEFT &&
               p->commanded_deg > c->left_deg+REEF_MOTION_ENDPOINT_EPSILON) {
        p->state=REEF_MOTION_MOVING_LEFT;
        p->velocity_deg_s=0.0f;
    }
    /* No motor command, planner stop, direction reversal, or PWM reattach. */
    return true;
}

bool reef_motion_update_live(ReefMotionPlanner *p, const ReefMotionConfig *c) {
    if (p==NULL || c==NULL) return false;
    if (p->zones.count==1U) {
        /* Legacy serial "speed" command controls the only active zone, too. */
        ReefZoneConfig single=p->zones;
        single.speed_deg_s[0]=c->speed_deg_s;
        return reef_motion_apply_zones_live(p,c,&single);
    }
    return reef_motion_apply_zones_live(p,c,&p->zones);
}

bool reef_motion_set_zones_live(ReefMotionPlanner *p,
                                  const ReefZoneConfig *s) {
    if (p==NULL) return false;
    return reef_motion_apply_zones_live(p,&p->config,s);
}

bool reef_motion_start(ReefMotionPlanner *p, float initial_position_deg,
                       uint32_t now_ms) {
    if (p == NULL || !p->configured || !isfinite(initial_position_deg) ||
        initial_position_deg < p->config.safety_min_deg ||
        initial_position_deg > p->config.safety_max_deg ||
        p->state != REEF_MOTION_STOPPED) return false;
    p->commanded_deg = initial_position_deg;
    p->velocity_deg_s = 0.0f;
    p->previous_tick_ms = now_ms;
    p->hold_start_ms = now_ms;
    p->state = initial_position_deg >= p->config.right_deg
                    ? REEF_MOTION_MOVING_LEFT
                    : REEF_MOTION_MOVING_RIGHT;
    return true;
}

static void complete_movement(ReefMotionPlanner *p, uint32_t now_ms,
                              bool right) {
    p->velocity_deg_s = 0.0f;
    if (p->config.dwell_ms == 0U) {
        p->state = right ? REEF_MOTION_MOVING_LEFT : REEF_MOTION_MOVING_RIGHT;
    } else {
        p->hold_start_ms = now_ms;
        p->state = right ? REEF_MOTION_HOLDING_RIGHT : REEF_MOTION_HOLDING_LEFT;
    }
}

static void zone_target(const ReefMotionPlanner *p, bool right,
                          float *target, float *speed,
                          float *arrival_speed, uint32_t *pause) {
    *target = right ? p->config.right_deg : p->config.left_deg;
    *speed = p->config.speed_deg_s;
    *arrival_speed = 0.0f;
    *pause = 0U;
    const ReefZoneConfig *s = &p->zones;
    if (s->count == 0U) return;
    const float x=p->commanded_deg;
    if (right) {
        unsigned zone=0;
        while (zone+1U<s->count &&
               x >= s->boundary_deg[zone]-REEF_MOTION_ENDPOINT_EPSILON)
            ++zone;
        *speed=s->speed_deg_s[zone];
        if (zone+1U<s->count) {
            *target=s->boundary_deg[zone];
            *pause=s->boundary_pause_ms[zone];
            if (*pause==0U) *arrival_speed=s->speed_deg_s[zone+1U];
        }
    } else {
        unsigned zone=s->count-1U;
        while (zone>0U &&
               x <= s->boundary_deg[zone-1U]+REEF_MOTION_ENDPOINT_EPSILON)
            --zone;
        *speed=s->speed_deg_s[zone];
        if (zone>0U) {
            *target=s->boundary_deg[zone-1U];
            *pause=s->boundary_pause_ms[zone-1U];
            if (*pause==0U) *arrival_speed=s->speed_deg_s[zone-1U];
        }
    }
}

void reef_motion_tick(ReefMotionPlanner *p, uint32_t now_ms) {
    if (p == NULL || !p->configured) return;
    uint32_t elapsed_ms = (uint32_t)(now_ms - p->previous_tick_ms);
    p->previous_tick_ms=now_ms;
    if (p->state == REEF_MOTION_STOPPED) return;
    if (p->state == REEF_MOTION_HOLDING_ZONE) {
        if ((uint32_t)(now_ms - p->hold_start_ms) >= p->zone_hold_duration_ms) {
            p->state = p->resume_state;
            p->velocity_deg_s=0.0f;
        }
        return;
    }
    if (p->state == REEF_MOTION_HOLDING_LEFT ||
        p->state == REEF_MOTION_HOLDING_RIGHT) {
        if ((uint32_t)(now_ms - p->hold_start_ms) >= p->config.dwell_ms) {
            p->velocity_deg_s=0.0f;
            p->state=p->state==REEF_MOTION_HOLDING_RIGHT ?
                        REEF_MOTION_MOVING_LEFT : REEF_MOTION_MOVING_RIGHT;
        }
        return;
    }
    if (elapsed_ms > REEF_MOTION_MAX_TICK_MS) elapsed_ms=REEF_MOTION_MAX_TICK_MS;
    if (elapsed_ms == 0U) return;
    const bool right = p->state == REEF_MOTION_MOVING_RIGHT;
    const float direction = right ? 1.0f : -1.0f;
    float target,speed,arrival_speed;
    uint32_t pause;
    zone_target(p,right,&target,&speed,&arrival_speed,&pause);
    const float remaining=direction*(target-p->commanded_deg);
    if (remaining <= REEF_MOTION_ENDPOINT_EPSILON) {
        p->commanded_deg=target;
    } else {
        const float dt=(float)elapsed_ms/1000.0f;
        const float accel=p->config.accel_deg_s2;
        /* Braking to zero at endpoints/pauses, or to the adjacent zone's
         * speed if no pause is requested. This avoids hard speed changes. */
        float desired=sqrtf(arrival_speed*arrival_speed+2.0f*accel*remaining);
        desired=min_f(desired,speed);
        float previous=max_f(0.0f,direction*p->velocity_deg_s);
        const float dv=accel*dt;
        float next=previous<desired ? min_f(previous+dv,desired) :
                                      max_f(previous-dv,desired);
        const float step=0.5f*(previous+next)*dt;
        if (step < remaining-REEF_MOTION_ENDPOINT_EPSILON) {
            p->commanded_deg += direction*step;
            p->velocity_deg_s=direction*next;
            return;
        }
        p->commanded_deg=target;
        p->velocity_deg_s=direction*next;
    }
    if (target==p->config.left_deg || target==p->config.right_deg) {
        complete_movement(p,now_ms,right);
    } else if (pause>0U) {
        p->velocity_deg_s=0.0f;
        p->state=REEF_MOTION_HOLDING_ZONE;
        p->resume_state=right?REEF_MOTION_MOVING_RIGHT:REEF_MOTION_MOVING_LEFT;
        p->hold_start_ms=now_ms;
        p->zone_hold_duration_ms=pause;
    }
}

void reef_motion_stop(ReefMotionPlanner *p) {
    if (p != NULL) { p->state=REEF_MOTION_STOPPED;p->velocity_deg_s=0.0f; }
}

bool reef_motion_active(const ReefMotionPlanner *p) {
    return p!=NULL && p->configured && p->state!=REEF_MOTION_STOPPED;
}

int reef_motion_current_zone(const ReefMotionPlanner *p) {
    if (p==NULL || p->zones.count==0U) return -1;
    int i=0;
    while (i<(int)p->zones.count-1 && p->commanded_deg>p->zones.boundary_deg[i]) ++i;
    return i;
}

const char *reef_motion_state_name(ReefMotionState s) {
    switch (s) {
    case REEF_MOTION_STOPPED:return "STOPPED";
    case REEF_MOTION_MOVING_RIGHT:return "MOVING_RIGHT";
    case REEF_MOTION_HOLDING_RIGHT:return "HOLD_RIGHT";
    case REEF_MOTION_MOVING_LEFT:return "MOVING_LEFT";
    case REEF_MOTION_HOLDING_LEFT:return "HOLD_LEFT";
    case REEF_MOTION_HOLDING_ZONE:return "HOLD_SECTOR";
    default:return "UNKNOWN";
    }
}
