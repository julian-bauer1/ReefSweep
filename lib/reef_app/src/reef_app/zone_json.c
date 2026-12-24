#include "reef_app/zone_json.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>

static bool add(char *buf, size_t capacity, size_t *used, const char *fmt, ...) {
    if (*used >= capacity) return false;
    va_list ap;
    va_start(ap, fmt);
    const int written = vsnprintf(buf + *used, capacity - *used, fmt, ap);
    va_end(ap);
    if (written < 0 || (size_t)written >= capacity - *used) return false;
    *used += (size_t)written;
    return true;
}

bool reef_zones_status_json(const ReefController *app, char *output, size_t capacity) {
    if (app == NULL || output == NULL || capacity < 8U) return false;
    output[0] = '\0';
    size_t used = 0U;
    const ReefZoneConfig *s = &app->planner.zones;
    const ReefMotionConfig *c = &app->planner.config;
    if (!reef_zones_valid(s, c) || !isfinite(app->center_trim_deg)) return false;
    if (!add(output, capacity, &used,
        "{\"ok\":true,\"center_trim_deg\":%.2f,"
        "\"safety_min_deg\":%.2f,\"safety_max_deg\":%.2f,"
        "\"calibration_left_set\":%s,\"calibration_right_set\":%s,"
        "\"calibration_left_deg\":%.2f,\"calibration_right_deg\":%.2f,"
        "\"config\":{\"left_deg\":%.2f,\"right_deg\":%.2f,"
        "\"speed_deg_s\":%.2f,\"accel_deg_s2\":%.2f,\"dwell_ms\":%lu},"
        "\"zones\":{\"count\":%u,\"boundaries\":[",
        (double)app->center_trim_deg, (double)c->safety_min_deg,
        (double)c->safety_max_deg,
        app->calibration_left_set ? "true" : "false",
        app->calibration_right_set ? "true" : "false",
        (double)app->calibration_left_deg, (double)app->calibration_right_deg,
        (double)c->left_deg, (double)c->right_deg, (double)c->speed_deg_s,
        (double)c->accel_deg_s2, (unsigned long)c->dwell_ms,
        (unsigned)s->count)) return false;
    for (unsigned i = 0U; i < REEF_MAX_ZONES - 1U; ++i)
        if (!add(output, capacity, &used, "%s%.2f", i ? "," : "",
                 (double)s->boundary_deg[i])) return false;
    if (!add(output, capacity, &used, "],\"speeds\":[")) return false;
    for (unsigned i = 0U; i < REEF_MAX_ZONES; ++i)
        if (!add(output, capacity, &used, "%s%.2f", i ? "," : "",
                 (double)s->speed_deg_s[i])) return false;
    if (!add(output, capacity, &used, "],\"pauses\":[")) return false;
    for (unsigned i = 0U; i < REEF_MAX_ZONES - 1U; ++i)
        if (!add(output, capacity, &used, "%s%lu", i ? "," : "",
                 (unsigned long)s->boundary_pause_ms[i])) return false;
    /* Both objects must close: zones and root. This was broken in 0.6.1-dev. */
    return add(output, capacity, &used, "]}}");
}
