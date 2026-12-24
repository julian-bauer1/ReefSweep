#include "reef_app/controller.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;
static void check(int condition, const char *message) {
    ++checks;
    if (!condition) {
        fprintf(stderr,"FAIL %u: %s\n",checks,message);
        exit(1);
    }
}

typedef struct { uint32_t now; float physical_command; float trim; unsigned released; } Fake;
static uint32_t ticks(void *ctx) {return ((Fake*)ctx)->now;}
static bool init(void *ctx) {(void)ctx;return true;}
static bool arm(void *ctx,float x) {((Fake*)ctx)->physical_command=x;return true;}
static void pos(void *ctx,float x) {((Fake*)ctx)->physical_command=x;}
static void hold(void *ctx) {(void)ctx;}
static void release(void *ctx) {((Fake*)ctx)->released++;}
static bool set_zero(void *ctx,float x) {if (x < -8 || x > 8) return false;((Fake*)ctx)->trim=x;return true;}
static void service_for(ReefController *c,Fake *f,unsigned ms) {
    for (unsigned t=0;t<ms;t+=20) {f->now+=20;reef_controller_service(c);}
}

int main(void) {
    ReefMotionConfig cfg=reef_motion_default_config();
    cfg.left_deg=-10.0f; cfg.right_deg=10.0f; // Custom profile for the small-zone timing and calibration cases.
    ReefZoneConfig s=reef_zones_empty();
    check(!reef_zones_valid(&s,&cfg),"zero zones rejected: one zone is minimum");
    s.count=3;
    s.boundary_deg[0]=-3;
    s.boundary_deg[1]=4;
    s.speed_deg_s[0]=8;
    s.speed_deg_s[1]=3;
    s.speed_deg_s[2]=10;
    s.boundary_pause_ms[0]=200;
    s.boundary_pause_ms[1]=0;
    check(reef_zones_valid(&s,&cfg),"3 zones valid");
    s.boundary_deg[1]=-4;
    check(!reef_zones_valid(&s,&cfg),"descending boundary invalid");
    s.boundary_deg[1]=4;
    ReefMotionPlanner p={0};
    check(reef_motion_configure(&p,&cfg),"planner configured");
    check(reef_motion_set_zones_stopped(&p,&s),"accept stopped zones");
    check(reef_motion_start(&p,-10,0),"start zones");
    check(!reef_motion_set_zones_stopped(&p,&s),"deny sector update while moving");
    int pause_seen=0, second_sector_seen=0;
    for (uint32_t t=20;t<50000;t+=20) {
        reef_motion_tick(&p,t);
        check(p.commanded_deg>=-10.001f && p.commanded_deg<=10.001f,
              "sector position safely bounded");
        if (p.state==REEF_MOTION_HOLDING_ZONE) pause_seen++;
        if (reef_motion_current_zone(&p)==1) second_sector_seen++;
        if (pause_seen>0 && second_sector_seen>0)break;
    }
    check(pause_seen>0,"sector dwell reached");
    check(second_sector_seen>0,"second sector encountered");

    Fake f={0};
    ReefController c={0};
    const ReefClock clock={ticks,&f};
    const ReefMotor motor={init,arm,pos,hold,release,&f,set_zero,NULL,NULL,NULL};
    check(reef_controller_initialize(&c,&cfg,clock,motor),"controller initialized");
    check(!reef_controller_calibration_begin(&c),"deny calibration while off");
    check(reef_controller_arm(&c),"arm servo");
    check(reef_controller_calibration_begin(&c),"enter calibration");
    check(!reef_controller_start(&c),"prevent start during calibration");
    check(!reef_controller_manual_move(&c,10),"prevent manual outside calibration");
    check(!reef_controller_calibration_jog(&c,2.5f),"reject too large jog");
    check(reef_controller_calibration_jog(&c,2),"jog center");
    service_for(&c,&f,2000);
    check(reef_controller_calibration_settled(&c),"jog settled");
    check(reef_controller_calibration_capture_center(&c),"capture center");
    check(fabsf(c.center_trim_deg-2.0f)<0.02f,"trim rebased to +2");
    check(fabsf(c.planner.commanded_deg)<0.02f,"logical position rebased to zero");
    check(!reef_controller_calibration_capture_center(&c),"center only once");
    for (int k=0;k<5;++k) {
        check(reef_controller_calibration_jog(&c,-2),"jog left step");
        service_for(&c,&f,1000);
    }
    check(reef_controller_calibration_capture_left(&c),"capture safe left");
    for (int k=0;k<11;++k) {
        check(reef_controller_calibration_jog(&c,2),"jog right step");
        service_for(&c,&f,1000);
    }
    check(reef_controller_calibration_capture_right(&c),"capture safe right");
    check(reef_controller_calibration_finish(&c),"finish calibration");
    check(c.mode==REEF_MODE_STOPPED,"stop after finish");
    check(fabsf(c.planner.config.safety_min_deg+10)<0.1f,"left safe end set");
    check(fabsf(c.planner.config.safety_max_deg-12)<0.1f,"right safe end set");
    check(!reef_controller_manual_move(&c,30),"calibration limit enforced");
    reef_controller_off(&c);
    check(!c.armed,"servo off");
    check(reef_controller_set_center_trim_off(&c,1),"can set trim when off");
    check(fabsf(f.trim-1)<0.01f,"driver trimmed");
    check(reef_controller_arm(&c),"rearm");
    check(reef_controller_calibration_begin(&c),"reenter calibration");
    reef_controller_calibration_abort(&c);
    check(!c.armed && c.mode==REEF_MODE_STOPPED,"abort stops and disarms");
    // Hardware-independent regression for start at the last checkpointed angle.
    ReefController fresh={0};
    Fake fresh_fake={0};
    ReefClock fresh_clock={ticks,&fresh_fake};
    ReefMotor fresh_motor={init,arm,pos,hold,release,&fresh_fake,set_zero,NULL,NULL,NULL};
    check(reef_controller_initialize(&fresh,&cfg,fresh_clock,fresh_motor),"fresh init");
    check(!reef_controller_arm_at(&fresh,100.0f),"reject unsafe boot position");
    check(!reef_controller_arm_at(&fresh,-100.0f),"reject unsafe negative position");
    check(reef_controller_arm_at(&fresh,5.0f),"arm at stored target");
    check(fabsf(fresh.planner.commanded_deg-5.0f)<0.01f,"restored logical command");
    check(fabsf(fresh_fake.physical_command-5.0f)<0.01f,"motor receives restored command");
    check(reef_controller_start(&fresh),"resume automatic sweep");
    printf("PASS: zone, calibration and resume tests; checks=%u\n", checks);
    return 0;
}
