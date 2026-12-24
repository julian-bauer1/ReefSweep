#include "reef_app/controller.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static unsigned checks = 0;
static void check(int yes, const char *name) {
    checks++;
    if (!yes) { fprintf(stderr, "FAIL [%u]: %s\n", checks, name); exit(1); }
}

typedef struct {
    uint32_t ms;
    unsigned cmds;
    float motor_deg;
    unsigned releases;
} Fake;
static uint32_t ticks(void *ctx) {return ((Fake*)ctx)->ms;}
static bool init(void *ctx) {(void)ctx;return true;}
static bool arm(void *ctx, float a) {((Fake*)ctx)->motor_deg=a;return true;}
static void pos(void *ctx, float a) {Fake *f=(Fake*)ctx; f->cmds++;f->motor_deg=a;}
static void hold(void *ctx) {(void)ctx;}
static void release(void *ctx) {((Fake*)ctx)->releases++;}

int main(void) {
    ReefController c={0};
    Fake f={0};
    ReefClock clock={ticks,&f};
    ReefMotor motor={init,arm,pos,hold,release,&f,NULL,NULL,NULL,NULL};
    ReefMotionConfig cfg=reef_motion_default_config();
    check(reef_controller_initialize(&c,&cfg,clock,motor),"controller init");
    check(!c.armed && c.mode==REEF_MODE_STOPPED,"disarmed after boot");
    check(!reef_controller_manual_move(&c,25.0f),"no manual while off");
    check(reef_controller_arm(&c),"arm");
    check(!reef_controller_manual_move(&c,91.0f),"hard bound +");
    check(!reef_controller_manual_move(&c,-91.0f),"hard bound -");
    check(!reef_controller_manual_move(&c,NAN),"NaN rejected");
    check(reef_controller_manual_move(&c,20.0f),"set target +20");
    check(c.mode==REEF_MODE_MANUAL,"manual mode");
    check(fabsf(c.planner.commanded_deg)<0.001f,"target does not instantly jump");
    float prev=0.0f;
    for (int i=0;i<150;++i) {
        f.ms+=20;
        reef_controller_service(&c);
        check(c.planner.commanded_deg>=prev-0.0001f,"monotonic forward");
        check(c.planner.commanded_deg<=20.0001f,"no overshoot target");
        check(c.planner.commanded_deg-prev<=cfg.speed_deg_s*0.020001f+0.0001f,
              "per tick bounded by max speed");
        prev=c.planner.commanded_deg;
    }
    check(fabsf(c.planner.commanded_deg-20.0f)<0.005f,"reached +20");
    check(reef_controller_manual_move(&c,-30.0f),"reverse target");
    for (int i=0;i<230;++i) {
        f.ms+=20;
        reef_controller_service(&c);
        check(c.planner.commanded_deg>=-30.0001f && c.planner.commanded_deg<=20.0001f,
              "reverse within targets");
    }
    check(fabsf(c.planner.commanded_deg+30.0f)<0.005f,"reached -30");
    check(reef_controller_start(&c),"transition manual -> automatic");
    check(c.mode==REEF_MODE_AUTO,"auto after start");
    check(reef_controller_feed_pause(&c,2000),"pause 2s");
    check(c.mode==REEF_MODE_FEED,"in feeding pause");
    check(reef_controller_feed_remaining_ms(&c)==2000,"pause duration");
    const float waiting=c.planner.commanded_deg;
    f.ms+=1000; reef_controller_service(&c);
    check(c.planner.commanded_deg==waiting,"feeding holds position");
    f.ms+=1020; reef_controller_service(&c);
    check(c.mode==REEF_MODE_AUTO,"feed resumes automatically");
    check(!reef_controller_feed_pause(&c,0),"reject 0 feed duration");
    reef_controller_stop(&c);
    check(c.mode==REEF_MODE_STOPPED,"stop cancels auto");
    ReefMotionConfig too_narrow = cfg;
    too_narrow.left_deg = -10.0f; too_narrow.right_deg = 10.0f;
    check(!reef_controller_set_config(&c,&too_narrow), "cannot configure sweep that excludes current parked angle");
    ReefMotionConfig wide = cfg;
    wide.left_deg=-40.0f;
    wide.right_deg=20.0f;
    check(reef_controller_set_config(&c,&wide),"wide config allowed while stopped");
    check(reef_controller_start(&c),"restart works");
    wide.speed_deg_s=6.0f;
    check(reef_controller_set_config(&c,&wide),"config accepted while moving when angle is inside limits");
    check(c.mode==REEF_MODE_AUTO && fabsf(c.planner.config.speed_deg_s-6.0f)<0.01f,
          "live speed update keeps AUTO active");
    reef_controller_off(&c);
    check(!c.armed && c.mode==REEF_MODE_STOPPED,"off disarms");
    check(f.releases==1,"driver released");
    check(reef_controller_arm(&c),"re-arm works");
    check(c.planner.commanded_deg==0.0f,"re-arm returns to center");
    puts("PASS: manual/feed controller checks");
    printf("CHECKS=%u\n",checks);
    return 0;
}
