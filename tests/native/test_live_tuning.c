#include "reef_app/controller.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned checks;
static void check(int pass,const char *msg) {
    checks++;
    if (!pass) {fprintf(stderr,"FAIL [%u] %s\n",checks,msg);exit(1);}
}
static int near(float a,float b) {return fabsf(a-b)<0.0001f;}

typedef struct {uint32_t now;float angle;unsigned commands,holds,releases;} Hardware;
static uint32_t clock_ms(void *ctx){return ((Hardware*)ctx)->now;}
static bool motor_init(void *ctx){(void)ctx;return true;}
static bool motor_arm(void *ctx,float p){((Hardware*)ctx)->angle=p;return true;}
static void motor_position(void *ctx,float p){Hardware *h=(Hardware*)ctx;h->commands++;h->angle=p;}
static void motor_hold(void *ctx){((Hardware*)ctx)->holds++;}
static void motor_release(void *ctx){((Hardware*)ctx)->releases++;}
static void run_for(ReefController *a,Hardware *h,unsigned ms){
    for(unsigned i=0;i<ms;i+=20){h->now+=20;reef_controller_service(a);}
}

static void live_controller(void){
    Hardware hw={0};ReefController app={0};
    ReefClock clock={clock_ms,&hw};
    ReefMotor motor={motor_init,motor_arm,motor_position,motor_hold,motor_release,&hw,NULL,NULL,NULL,NULL};
    ReefMotionConfig initial=reef_motion_default_config();
    initial.left_deg=-10.0f; initial.right_deg=10.0f; // Narrow profile for live endpoint extension test.
    check(reef_controller_initialize(&app,&initial,clock,motor),"init");
    check(reef_controller_arm(&app),"arm");
    check(reef_controller_start(&app),"start");
    run_for(&app,&hw,500);
    check(app.mode==REEF_MODE_AUTO && app.planner.state==REEF_MOTION_MOVING_RIGHT,"moving");
    const float x=app.planner.commanded_deg,v=app.planner.velocity_deg_s;
    const unsigned commands=hw.commands,holds=hw.holds,releases=hw.releases;
    ReefMotionConfig change=app.planner.config;
    change.left_deg=-20;change.right_deg=20;
    change.speed_deg_s=4;change.accel_deg_s2=30;change.dwell_ms=200;
    check(reef_controller_set_config(&app,&change),"live widen and slow");
    check(app.mode==REEF_MODE_AUTO && app.planner.state==REEF_MOTION_MOVING_RIGHT,"no stop during edit");
    check(near(app.planner.commanded_deg,x) && near(app.planner.velocity_deg_s,v),"no position or velocity jump during edit");
    check(hw.commands==commands && hw.holds==holds && hw.releases==releases,"live edit has no motor side effects");
    run_for(&app,&hw,20);
    check(app.planner.commanded_deg>=x,"continued in same direction");
    check(app.planner.velocity_deg_s<=v+0.001f,"ramps speed down instead of accelerating");
    check(app.planner.velocity_deg_s >=v-30.0f*0.02f-0.001f,"deceleration bounded by accel");
    check(hw.releases==releases,"servo still attached");

    /* Current angle would fall outside a proposed narrower range: reject and
     * leave the live sweep running and its configuration unchanged. */
    const float before=app.planner.commanded_deg;
    ReefMotionConfig rejected=change;
    rejected.right_deg=before-1.0f;
    check(!reef_controller_set_config(&app,&rejected),"reject new range that excludes current angle");
    check(app.mode==REEF_MODE_AUTO && near(app.planner.config.right_deg,20),"rejection is atomic, no stop");
    rejected=change;rejected.safety_min_deg=-44;
    check(!reef_controller_set_config(&app,&rejected),"cannot live-change calibrated hard limits");
    check(near(app.planner.config.safety_min_deg,-90),"hard bounds unchanged");

    ReefZoneConfig zones=reef_zones_empty();zones.count=2;
    zones.boundary_deg[0]=0;zones.speed_deg_s[0]=4;
    zones.speed_deg_s[1]=6;zones.boundary_pause_ms[0]=300;
    check(reef_controller_set_zones(&app,&zones),"enable zones while moving");
    check(app.mode==REEF_MODE_AUTO && app.planner.zones.count==2,"sector edit preserves auto");
    ReefMotionConfig invalid=change;invalid.left_deg=1.0f;
    check(!reef_controller_set_config(&app,&invalid),"sector outside narrowed range rejected");
    check(app.mode==REEF_MODE_AUTO,"invalid sector/range edit does not stop");
    ReefZoneConfig one=reef_zones_single(9.0f);
    check(reef_controller_set_zones(&app,&one),"return to one-zone baseline live");

    /* Change live endpoints and speed while holding, then move directly to
     * the extended endpoint instead of leaving AUTO or jumping. */
    run_for(&app,&hw,15000);
    check(app.mode==REEF_MODE_AUTO,"long-running AUTO kept");
    /* Feed pause still allows a safe profile edit and resumes AUTO. */
    check(reef_controller_feed_pause(&app,2000),"feed pause");
    ReefMotionConfig feed_config=app.planner.config;
    feed_config.speed_deg_s=9;
    check(reef_controller_set_config(&app,&feed_config),"update speed during feed hold");
    check(app.mode==REEF_MODE_FEED,"feed remains active");
    run_for(&app,&hw,2040);
    check(app.mode==REEF_MODE_AUTO,"feed resumes with new config");
    check(near(app.planner.config.speed_deg_s,9),"new speed kept");
    reef_controller_stop(&app);
    check(app.mode==REEF_MODE_STOPPED,"user stop works");
    check(reef_controller_set_config(&app,&feed_config),"still can modify while stopped");
    reef_controller_off(&app);
}

static void holding_endpoint(void){
    ReefMotionPlanner p={0};ReefMotionConfig c=reef_motion_default_config();
    c.left_deg=-10.0f;c.right_deg=10.0f;
    c.speed_deg_s=30;c.accel_deg_s2=200;c.dwell_ms=5000;
    check(reef_motion_configure(&p,&c),"configure holds");
    check(reef_motion_start(&p,0,0),"start holds");
    uint32_t now=0;
    for(unsigned i=0;i<2000 && p.state!=REEF_MOTION_HOLDING_RIGHT;++i){now+=20;reef_motion_tick(&p,now);}
    check(p.state==REEF_MOTION_HOLDING_RIGHT,"reached right hold");
    const float was=p.commanded_deg;
    c.right_deg=25;
    check(reef_motion_update_live(&p,&c),"extend endpoint during hold");
    check(p.state==REEF_MOTION_MOVING_RIGHT && near(p.commanded_deg,was),"resume in right direction without jump");
    now+=20;reef_motion_tick(&p,now);
    check(p.commanded_deg>was && p.commanded_deg<25,"moving toward new endpoint gradually");
    check(!reef_motion_update_live(&p,&(ReefMotionConfig){0}),"invalid config rejected safely");
}

static void zone_hold(void){
    ReefMotionPlanner p={0};ReefMotionConfig c=reef_motion_default_config();
    check(reef_motion_configure(&p,&c),"configure sector hold");
    ReefZoneConfig s=reef_zones_empty();s.count=2;
    s.boundary_deg[0]=0;s.speed_deg_s[0]=10;s.speed_deg_s[1]=6;s.boundary_pause_ms[0]=900;
    check(reef_motion_set_zones_live(&p,&s),"set sector profile");
    check(reef_motion_start(&p,-8,0),"start sector sweep");
    uint32_t now=0;
    for(unsigned i=0;i<2000&&p.state!=REEF_MOTION_HOLDING_ZONE;++i){now+=20;reef_motion_tick(&p,now);}
    check(p.state==REEF_MOTION_HOLDING_ZONE,"sector pause active");
    const float was=p.commanded_deg;
    s.boundary_deg[0]=2;s.speed_deg_s[0]=3;
    check(reef_motion_set_zones_live(&p,&s),"edit sector during sector hold");
    check(p.state==REEF_MOTION_MOVING_RIGHT && near(p.commanded_deg,was),"sector pause reset safely, no servo jump");
    now+=20;reef_motion_tick(&p,now);
    check(p.commanded_deg>was && p.commanded_deg<2,"resume gradually to new boundary");
}

int main(void){live_controller();holding_endpoint();zone_hold();printf("PASS: live tuning safety and continuity, checks=%u\n",checks);return 0;}
