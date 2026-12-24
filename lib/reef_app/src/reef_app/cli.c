#include "reef_app/cli.h"

#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REEF_CLI_MAX_LINE 95U

static bool parse_float(const char *token, float *out) {
    if (token == NULL || out == NULL) return false;
    errno = 0;
    char *end = NULL;
    const float value = strtof(token, &end);
    if (errno == ERANGE || end == token || *end != '\0' || !isfinite(value)) {
        return false;
    }
    *out = value;
    return true;
}

static bool parse_u32(const char *token, uint32_t *out) {
    if (token == NULL || out == NULL || *token == '\0') return false;
    // Parse without unsigned long: it is 32-bit on Windows and 64-bit on
    // many Linux hosts. Reject overflow before multiplication on both.
    uint32_t value = 0U;
    for (const char *p = token; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') return false;
        const uint32_t digit = (uint32_t)(*p - '0');
        if (value > (UINT32_MAX - digit) / 10U) return false;
        value = value * 10U + digit;
    }
    *out = value;
    return true;
}

void reef_cli_execute(ReefController *app, const char *line,
                      char *reply, size_t reply_size) {
    if (reply == NULL || reply_size == 0U) return;
    reply[0] = '\0';
    if (app == NULL || line == NULL || !app->initialized) {
        (void)snprintf(reply, reply_size, "ERR: controller not initialized");
        return;
    }
    const size_t len = strlen(line);
    if (len > REEF_CLI_MAX_LINE) {
        (void)snprintf(reply, reply_size, "ERR: line too long");
        return;
    }
    char copy[REEF_CLI_MAX_LINE + 1U];
    memcpy(copy, line, len + 1U);
    char *cmd = strtok(copy, " \t\r\n");
    if (cmd == NULL) return;
    char *arg1 = strtok(NULL, " \t\r\n");
    char *arg2 = strtok(NULL, " \t\r\n");
    char *extra = strtok(NULL, " \t\r\n");

    if (strcmp(cmd, "help") == 0 && arg1 == NULL) {
        (void)snprintf(reply, reply_size,
            "Commands:\n"
            "  status           show state and settings\n"
            "  arm              ATTENTION: move servo to center (1500us)\n"
            "  start            start endless left/right sweep\n"
            "  stop             stop at current position, KEEP torque\n"
            "  off              detach PWM, NO holding torque\n"
            "  range -90 90     set end positions, degrees\n"
            "  speed 12         degrees per second\n"
            "  accel 40         degrees per second squared\n"
            "  dwell 500        endpoint pause, milliseconds\n"
            "  manual -15       move safely to angle (-90..90), requires arm\n"
            "  feed 300         pause SWEEP 300 seconds, pump continues\n"
            "  help             show commands\n"
            "Settings can change while sweeping if current angle is inside the new range.");
        return;
    }
    if (strcmp(cmd, "status") == 0 && arg1 == NULL) {
        const ReefMotionPlanner *p = &app->planner;
        (void)snprintf(reply, reply_size,
            "armed=%s mode=%s state=%s position=%.2fdeg velocity=%.2fdeg/s\n"
            "range=%.1f..%.1fdeg hard_limit=%.0f..%.0fdeg\n"
            "speed=%.1fdeg/s accel=%.1fdeg/s2 dwell=%lums",
            app->armed ? "yes" : "no", reef_controller_mode_name(app->mode),
            reef_motion_state_name(p->state),
            (double)p->commanded_deg, (double)p->velocity_deg_s,
            (double)p->config.left_deg, (double)p->config.right_deg,
            (double)p->config.safety_min_deg, (double)p->config.safety_max_deg,
            (double)p->config.speed_deg_s, (double)p->config.accel_deg_s2,
            (unsigned long)p->config.dwell_ms);
        return;
    }
    if (arg1 == NULL && strcmp(cmd, "arm") == 0) {
        (void)snprintf(reply, reply_size,
                       reef_controller_arm(app)
                           ? "OK: servo armed at center. Use 'start'."
                           : "ERR: servo arm failed / board unsupported");
        return;
    }
    if (arg1 == NULL && (strcmp(cmd, "start") == 0 || strcmp(cmd, "sweep") == 0)) {
        (void)snprintf(reply, reply_size,
                       reef_controller_start(app)
                           ? "OK: sweep started"
                           : "ERR: not armed or already running. Use 'arm' first.");
        return;
    }
    if (arg1 == NULL && strcmp(cmd, "stop") == 0) {
        reef_controller_stop(app);
        (void)snprintf(reply, reply_size, "OK: stopped (holding torque if armed)");
        return;
    }
    if (arg1 == NULL && strcmp(cmd, "off") == 0) {
        reef_controller_off(app);
        (void)snprintf(reply, reply_size, "OK: pulses detached; position NOT held");
        return;
    }

    if (strcmp(cmd, "manual") == 0 && arg1 != NULL && arg2 == NULL) {
        float angle = 0.0f;
        if (!parse_float(arg1, &angle) ||
            !reef_controller_manual_move(app, angle)) {
            (void)snprintf(reply, reply_size,
                           "ERR: arm first; manual angle must be within -90..90");
            return;
        }
        (void)snprintf(reply, reply_size, "OK: moving to %.1f degrees", (double)angle);
        return;
    }
    if (strcmp(cmd, "feed") == 0 && arg1 != NULL && arg2 == NULL) {
        uint32_t seconds = 0U;
        if (!parse_u32(arg1, &seconds) || seconds == 0U || seconds > 1800U ||
            !reef_controller_feed_pause(app, seconds * 1000U)) {
            (void)snprintf(reply, reply_size,
                           "ERR: feed needs active sweep and 1..1800 seconds");
            return;
        }
        (void)snprintf(reply, reply_size, "OK: sweep paused for %lu s (pump remains ON)",
                       (unsigned long)seconds);
        return;
    }

    if (strcmp(cmd, "range") == 0 || strcmp(cmd, "speed") == 0 ||
        strcmp(cmd, "accel") == 0 || strcmp(cmd, "dwell") == 0) {
        if (app->mode == REEF_MODE_CALIBRATION) {
            (void)snprintf(reply, reply_size,
                           "ERR: finish calibration before changing settings");
            return;
        }
        ReefMotionConfig candidate = app->planner.config;
        float value = 0.0f;
        if (strcmp(cmd, "range") == 0) {
            if (arg1 == NULL || arg2 == NULL || extra != NULL ||
                !parse_float(arg1, &candidate.left_deg) ||
                !parse_float(arg2, &candidate.right_deg)) {
                (void)snprintf(reply, reply_size, "ERR: use range -90 90");
                return;
            }
        } else if (arg1 == NULL || arg2 != NULL) {
            (void)snprintf(reply, reply_size, "ERR: missing/extra argument");
            return;
        } else if (strcmp(cmd, "dwell") == 0) {
            if (!parse_u32(arg1, &candidate.dwell_ms)) {
                (void)snprintf(reply, reply_size, "ERR: dwell must be an integer ms");
                return;
            }
        } else {
            if (!parse_float(arg1, &value)) {
                (void)snprintf(reply, reply_size, "ERR: numeric value required");
                return;
            }
            if (strcmp(cmd, "speed") == 0) candidate.speed_deg_s = value;
            else candidate.accel_deg_s2 = value;
        }
        if (!reef_controller_set_config(app, &candidate)) {
            (void)snprintf(reply, reply_size,
                "ERR: invalid setting (range within -90..90, speed 0.2..90, "
                "accel 1..1000, dwell 0..120000, current position within range)");
            return;
        }
        (void)snprintf(reply, reply_size, "OK: %s updated", cmd);
        return;
    }
    (void)snprintf(reply, reply_size, "ERR: unknown command; type 'help'");
}
