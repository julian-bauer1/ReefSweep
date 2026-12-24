#include "reef_app/cli.h"
#include "reef_app/controller.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks = 0U;
static void require(bool condition, const char *message) {
    ++checks;
    if (!condition) {
        fprintf(stderr, "FAIL [%u]: %s\n", checks, message);
        exit(1);
    }
}
static bool near(float a, float b, float tolerance) {
    return fabsf(a - b) <= tolerance;
}

typedef struct {
    uint32_t now;
    bool init_allowed;
    bool arm_allowed;
    unsigned commands;
    unsigned arms;
    unsigned holds;
    unsigned releases;
    float angle;
} FakeHardware;

static uint32_t fake_millis(void *p) { return ((FakeHardware *)p)->now; }
static bool fake_init(void *p) { return ((FakeHardware *)p)->init_allowed; }
static bool fake_arm(void *p, float initial) {
    FakeHardware *hw = (FakeHardware *)p;
    ++hw->arms;
    hw->angle = initial;
    return hw->arm_allowed;
}
static void fake_position(void *p, float a) {
    FakeHardware *hw = (FakeHardware *)p;
    ++hw->commands;
    hw->angle = a;
}
static void fake_hold(void *p) { ++((FakeHardware *)p)->holds; }
static void fake_release(void *p) { ++((FakeHardware *)p)->releases; }

static void test_config_validation(void) {
    ReefMotionConfig c = reef_motion_default_config();
    require(reef_motion_config_valid(&c), "default valid");
    require(c.schema_version == REEF_MOTION_SCHEMA_VERSION, "schema v2");
    require(c.safety_min_deg==-90.0f && c.safety_max_deg==90.0f, "full +/-90 hardware command envelope");
    c.left_deg=-90.0f;c.right_deg=90.0f;
    require(reef_motion_config_valid(&c), "full 180 degree sweep accepted");
    c.left_deg=-90.5f;
    require(!reef_motion_config_valid(&c), "outside configured safety range rejected");
    c=reef_motion_default_config();
    c.safety_min_deg=-135.0f;c.safety_max_deg=135.0f;
    c.left_deg=-135.0f;c.right_deg=135.0f;
    require(reef_motion_config_valid(&c), "270 degree stepper envelope accepted");
    c.safety_min_deg=-180.0f;c.safety_max_deg=180.0f;
    c.left_deg=-180.0f;c.right_deg=180.0f;
    require(reef_motion_config_valid(&c), "360 degree stepper envelope accepted");
    c.safety_min_deg=-181.0f;
    require(!reef_motion_config_valid(&c), "beyond 360 degree product envelope rejected");
    c=reef_motion_default_config();
    require(near(c.left_deg, -90.0f, 0.0001f), "default left is full sweep");
    require(near(c.right_deg, 90.0f, 0.0001f), "default right is full sweep");
    c.right_deg = -90.0f;
    require(!reef_motion_config_valid(&c), "equal endpoints rejected");
    c = reef_motion_default_config(); c.left_deg = -91.0f;
    require(!reef_motion_config_valid(&c), "outside hard envelope");
    c = reef_motion_default_config(); c.speed_deg_s = 0.0f;
    require(!reef_motion_config_valid(&c), "zero speed rejected");
    c = reef_motion_default_config(); c.speed_deg_s = 100.0f;
    require(!reef_motion_config_valid(&c), "excess speed rejected");
    c = reef_motion_default_config(); c.speed_deg_s = NAN;
    require(!reef_motion_config_valid(&c), "NaN speed rejected");
    c = reef_motion_default_config(); c.accel_deg_s2 = 0.0f;
    require(!reef_motion_config_valid(&c), "zero accel rejected");
    c = reef_motion_default_config(); c.accel_deg_s2 = INFINITY;
    require(!reef_motion_config_valid(&c), "INF accel rejected");
    c = reef_motion_default_config(); c.schema_version = 1;
    require(!reef_motion_config_valid(&c), "old schema rejected");
    c = reef_motion_default_config(); c.dwell_ms = 120001;
    require(!reef_motion_config_valid(&c), "excess dwell rejected");
    require(!reef_motion_config_valid(NULL), "null rejected");
}

static void test_motion_trapezoid_and_dwell(void) {
    ReefMotionPlanner p = {0};
    ReefMotionConfig c = reef_motion_default_config();
    c.dwell_ms = 100U;
    c.left_deg = -10.0f; c.right_deg = 10.0f; // Explicit narrow test profile.
    require(reef_motion_configure(&p, &c), "planner configured");
    require(!reef_motion_start(&p, 100, 0), "unsafe start rejected");
    require(reef_motion_start(&p, 0.0f, 0U), "planner started");
    require(!reef_motion_start(&p, 0.0f, 0U), "double start rejected");
    uint32_t now = 0U;
    float previous = p.commanded_deg;
    float max_velocity = 0.0f;
    int got_right_hold = 0;
    int got_left_hold = 0;
    int got_left_direction = 0;
    float first_velocity = 0.0f;
    for (unsigned i = 0; i < 500U; ++i) {
        now += 20U;
        reef_motion_tick(&p, now);
        require(p.commanded_deg >= -10.001f && p.commanded_deg <= 10.001f,
                "never leaves configured range");
        require(fabsf(p.commanded_deg - previous) <= 12.0f * 0.02f + 0.001f,
                "per-step motion <= configured speed");
        require(fabsf(p.velocity_deg_s) <= 12.001f, "velocity bounded");
        if (i == 0) {
            first_velocity = p.velocity_deg_s;
            require(p.commanded_deg > 0.0f && p.commanded_deg < 1.0f,
                    "starts slowly");
        }
        if (p.state == REEF_MOTION_HOLDING_RIGHT) {
            ++got_right_hold;
            require(near(p.commanded_deg, 10.0f, 0.001f),
                    "right endpoint exactly commanded");
            require(near(p.velocity_deg_s, 0.0f, 0.0001f),
                    "zero velocity during right hold");
        }
        if (p.state == REEF_MOTION_MOVING_LEFT) ++got_left_direction;
        if (p.state == REEF_MOTION_HOLDING_LEFT) {
            ++got_left_hold;
            require(near(p.commanded_deg, -10.0f, 0.001f),
                    "left endpoint exactly commanded");
        }
        if (fabsf(p.velocity_deg_s) > max_velocity) max_velocity = fabsf(p.velocity_deg_s);
        previous = p.commanded_deg;
    }
    require(first_velocity > 0 && first_velocity < c.speed_deg_s,
            "soft acceleration at start");
    require(max_velocity > c.speed_deg_s - 0.1f,
            "maximum requested speed reached");
    require(got_right_hold >= 5, "right dwell occurs");
    require(got_left_direction > 0, "moves left after dwell");
    require(got_left_hold >= 5, "left dwell occurs");

    reef_motion_stop(&p);
    const float stopped_at = p.commanded_deg;
    require(!reef_motion_active(&p), "stopped motion inactive");
    now += 100;
    reef_motion_tick(&p, now);
    require(near(stopped_at, p.commanded_deg, 0.0001f),
            "stop does not change commanded angle");
    c.left_deg = -5.0f;
    c.right_deg = 5.0f;
    p.commanded_deg = 8.0f;
    require(!reef_motion_update_stopped(&p, &c),
            "cannot narrow range around a position that is now outside it");
    p.commanded_deg = stopped_at;
    require(reef_motion_update_stopped(&p, &c), "config can update stopped");
    require(near(stopped_at, p.commanded_deg, 0.0001f),
            "config update preserves current commanded position");
    require(reef_motion_start(&p, stopped_at, now),
            "restart begins at previous commanded position");
    require(!reef_motion_update_stopped(&p, &c), "update while running rejected");
}

static void test_wraparound_and_pause(void) {
    ReefMotionPlanner p = {0};
    ReefMotionConfig c = reef_motion_default_config();
    c.dwell_ms = 0;
    c.left_deg = -10.0f; c.right_deg = 10.0f; // Reach the endpoint in the test interval.
    require(reef_motion_configure(&p, &c), "wrap config");
    uint32_t now = 0xFFFFFFF0U;
    require(reef_motion_start(&p, 0.0f, now), "start near millis rollover");
    now = 0x00000004U;
    reef_motion_tick(&p, now);
    require(p.commanded_deg > 0 && p.commanded_deg < 0.05f,
            "rollover moves only 20ms worth");
    now += 5000U;
    reef_motion_tick(&p, now);
    require(p.commanded_deg < 0.5f, "long scheduling delay capped to 100ms");
    /* Run past endpoint: 0ms hold causes immediate direction reversal. */
    bool left = false;
    for (int i = 0; i < 300; ++i) {
        now += 20U;
        reef_motion_tick(&p, now);
        if (p.state == REEF_MOTION_MOVING_LEFT) {
            left = true;
            break;
        }
    }
    require(left, "zero dwell immediately reverses at endpoint");
}

static void cli(ReefController *app, const char *cmd, char *reply, size_t len) {
    reef_cli_execute(app, cmd, reply, len);
}
static void starts_with(const char *s, const char *prefix) {
    require(strncmp(s, prefix, strlen(prefix)) == 0, prefix);
}

static void test_controller_and_cli(void) {
    FakeHardware hw = {0};
    ReefClock clock = {fake_millis, &hw};
    ReefMotor motor = {fake_init, fake_arm, fake_position,
                       fake_hold, fake_release, &hw, NULL,NULL,NULL,NULL};
    ReefMotionConfig config = reef_motion_default_config();
    ReefController app = {0};
    char reply[640];
    require(!reef_controller_initialize(&app, &config, clock, motor),
            "invalid motor initialization propagated");
    hw.init_allowed = true;
    require(reef_controller_initialize(&app, &config, clock, motor),
            "motor initialization succeeded");
    require(!reef_controller_start(&app), "cannot start disarmed");
    cli(&app, "start", reply, sizeof(reply));
    starts_with(reply, "ERR:");
    cli(&app, "help", reply, sizeof(reply));
    require(strstr(reply, "range -90 90") != NULL, "help returned");
    cli(&app, "status", reply, sizeof(reply));
    require(strstr(reply, "armed=no") != NULL, "status disarmed");
    cli(&app, "arm", reply, sizeof(reply));
    starts_with(reply, "ERR:");
    require(!app.armed, "arm failure leaves controller disarmed");
    hw.arm_allowed = true;
    cli(&app, "arm", reply, sizeof(reply));
    starts_with(reply, "OK:");
    require(app.armed, "arm succeeds");
    require(near(hw.angle, 0.0f, 0.0001f), "first pulse center");
    cli(&app, "range -20 20", reply, sizeof(reply));
    starts_with(reply, "OK:");
    require(near(app.planner.config.left_deg, -20, 0.001f), "range left changed");
    cli(&app, "speed 15", reply, sizeof(reply));
    starts_with(reply, "OK:");
    cli(&app, "accel 50", reply, sizeof(reply));
    starts_with(reply, "OK:");
    cli(&app, "dwell 750", reply, sizeof(reply));
    starts_with(reply, "OK:");
    require(app.planner.config.dwell_ms == 750, "dwell updated");
    cli(&app, "start", reply, sizeof(reply));
    starts_with(reply, "OK:");
    // 2^32 + 1 must be rejected instead of becoming a one-second pause.
    cli(&app, "feed 4294967297", reply, sizeof(reply));
    starts_with(reply, "ERR:");
    require(app.mode == REEF_MODE_AUTO,
            "overflowing feed duration must not change motor mode");
    hw.now += 20U;
    reef_controller_service(&app);
    require(hw.commands == 1, "driver gets angle");
    require(hw.angle > 0, "servo commanded forward");
    const float live_angle=app.planner.commanded_deg;
    cli(&app, "speed 2", reply, sizeof(reply));
    starts_with(reply, "OK:");
    require(app.planner.config.speed_deg_s == 2, "running config updated");
    require(app.mode==REEF_MODE_AUTO && near(app.planner.commanded_deg,live_angle,0.0001f),
            "live CLI speed update does not interrupt motion or move servo");
    cli(&app, "stop", reply, sizeof(reply));
    starts_with(reply, "OK:");
    require(hw.holds == 1, "stop keeps holding");
    require(!reef_motion_active(&app.planner), "stop ends sweep");
    const float held_angle = app.planner.commanded_deg;
    cli(&app, "dwell 0", reply, sizeof(reply));
    starts_with(reply, "OK:");
    cli(&app, "range -44 44", reply, sizeof(reply));
    starts_with(reply, "OK:");
    require(near(app.planner.commanded_deg, held_angle, 0.0001f),
            "update does not reset servo position");
    cli(&app, "off", reply, sizeof(reply));
    starts_with(reply, "OK:");
    require(hw.releases == 1, "off releases servo");
    require(!app.armed, "off disarms");
    cli(&app, "start", reply, sizeof(reply));
    starts_with(reply, "ERR:");
    cli(&app, "arm", reply, sizeof(reply));
    starts_with(reply, "OK:");
    require(near(app.planner.commanded_deg, 0, 0.0001f),
            "rearming starts from center command");

    struct { const char *command; } bad[] = {
        {"range 20 -20"}, {"range -91 20"}, {"range nan 10"},
        {"range -5 inf"}, {"range -1 -1"}, {"range -1 2 junk"},
        {"speed 0"}, {"speed -3"}, {"speed 200"}, {"speed notnumber"},
        {"speed 1 2"}, {"accel 0"}, {"accel 1001"}, {"accel nan"},
        {"dwell -1"}, {"dwell 120001"}, {"dwell 999999999999999999"},
        {"dwell 4294967296"}, {"dwell 4294967297"},
        {"dwell 1.4"}, {"open"}, {"start anything"}, {"arm too"}
    };
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        cli(&app, bad[i].command, reply, sizeof(reply));
        starts_with(reply, "ERR:");
    }
    require(app.planner.config.dwell_ms == 0, "invalid values not applied");
    const char *huge = "speed 123456789012345678901234567890123456789012345678901234567890"
                       "123456789012345678901234567890123456789";
    cli(&app, huge, reply, sizeof(reply));
    starts_with(reply, "ERR:");
}

int main(void) {
    test_config_validation();
    test_motion_trapezoid_and_dwell();
    test_wraparound_and_pause();
    test_controller_and_cli();
    printf("PASS ReefSweep M1 portable C core: %u assertions\n", checks);
    return 0;
}
