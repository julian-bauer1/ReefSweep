#include "reef_app/controller.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int assertions;
static void require(int yes, const char *msg) {
    ++assertions;
    if (!yes) { fprintf(stderr,"FAILED: %s\n",msg);exit(1); }
}
static int closef(float a,float b){return fabsf(a-b)<0.0001f;}
typedef struct {uint32_t ms;unsigned sent,hold,release;} Mock;
static uint32_t ticks(void *ctx){return ((Mock*)ctx)->ms;}
static bool init(void *ctx){(void)ctx;return true;}
static bool attach(void *ctx,float pos){(void)ctx;(void)pos;return true;}
static void position(void *ctx,float pos){(void)pos;((Mock*)ctx)->sent++;}
static void hold(void *ctx){((Mock*)ctx)->hold++;}
static void release(void *ctx){((Mock*)ctx)->release++;}
int main(void){
    ReefMotionConfig base=reef_motion_default_config();
    base.left_deg=-10.0f; base.right_deg=10.0f; // Narrow zone geometry regression fixture.
    ReefMotionPlanner pure={0};
    require(reef_motion_configure(&pure,&base),"initialized");
    ReefZoneConfig s=reef_zones_empty();s.count=4;
    s.boundary_deg[0]=-6;s.boundary_deg[1]=0;s.boundary_deg[2]=7;
    for(int i=0;i<4;i++)s.speed_deg_s[i]=(float)(3+i);
    s.boundary_pause_ms[0]=100;s.boundary_pause_ms[1]=0;s.boundary_pause_ms[2]=200;
    require(reef_zones_valid(&s,&base),"four contiguous zones accepted");
    ReefZoneConfig invalid=s;invalid.boundary_deg[1]=-6;
    require(!reef_zones_valid(&invalid,&base),"duplicate boundary rejected");
    invalid=s;invalid.boundary_deg[1]=-9;
    require(!reef_zones_valid(&invalid,&base),"overlap/backwards boundary rejected");
    invalid=s;invalid.boundary_deg[2]=0.5f;
    require(!reef_zones_valid(&invalid,&base),"sector shorter than 1 degree rejected");
    invalid=s;invalid.boundary_deg[0]=-15;
    require(!reef_zones_valid(&invalid,&base),"boundary outside left swing rejected");
    invalid=s;invalid.speed_deg_s[2]=NAN;
    require(!reef_zones_valid(&invalid,&base),"non-finite speed rejected");
    invalid=s;invalid.boundary_pause_ms[0]=120001;
    require(!reef_zones_valid(&invalid,&base),"pause too long rejected");
    invalid=reef_zones_single(8.0f);
    require(reef_zones_valid(&invalid,&base),"one zone is the baseline for a constant speed");
    invalid.count=0;
    require(!reef_zones_valid(&invalid,&base),"zero zones rejected");

    Mock hw={0};ReefController app={0};
    const ReefClock clock={ticks,&hw};
    const ReefMotor motor={init,attach,position,hold,release,&hw,NULL,NULL,NULL,NULL};
    require(reef_controller_initialize(&app,&base,clock,motor),"controller initialized");
    require(reef_controller_arm(&app),"servo attached");
    require(reef_controller_start(&app),"AUTO started");
    for(int i=0;i<20;i++){hw.ms+=20;reef_controller_service(&app);}
    require(app.planner.commanded_deg>0.0f,"already rotating");
    const float pos=app.planner.commanded_deg,vel=app.planner.velocity_deg_s;
    const unsigned sent=hw.sent,holds=hw.hold,releases=hw.release;
    ReefMotionConfig changed=base;changed.left_deg=-20;changed.right_deg=20;
    changed.speed_deg_s=9;changed.accel_deg_s2=30;changed.dwell_ms=1200;
    ReefZoneConfig zones=s;
    zones.boundary_deg[0]=-12;zones.boundary_deg[1]=-1;zones.boundary_deg[2]=9;
    require(reef_controller_apply_zones(&app,&changed,&zones),"geometry and zones updated live atomically");
    require(app.mode==REEF_MODE_AUTO,"AUTO preserved");
    require(closef(app.planner.commanded_deg,pos)&&closef(app.planner.velocity_deg_s,vel),"no position or velocity jump");
    require(hw.sent==sent&&hw.hold==holds&&hw.release==releases,"no direct motor side effect during commit");
    require(app.planner.zones.count==4&&closef(app.planner.config.right_deg,20),"both parts updated");
    ReefMotionConfig bad=changed;bad.right_deg=5;
    invalid=zones;
    const float preserved=app.planner.config.right_deg;
    require(!reef_controller_apply_zones(&app,&bad,&invalid),"new sweep invalidates old boundaries");
    require(closef(app.planner.config.right_deg,preserved)&&app.planner.zones.count==4,"rejected transaction preserves both structs");
    bad=changed;bad.left_deg=app.planner.commanded_deg+0.5f;
    zones.boundary_deg[0]=bad.left_deg+2;
    zones.boundary_deg[1]=bad.left_deg+4;
    zones.boundary_deg[2]=bad.left_deg+6;
    require(!reef_controller_apply_zones(&app,&bad,&zones),"new range excludes current commanded position");
    require(closef(app.planner.config.left_deg,-20),"range not partially committed");
    ReefZoneConfig single=reef_zones_single(9.0f);
    require(reef_controller_apply_zones(&app,&changed,&single),"switch to baseline one zone while running AUTO");
    require(app.mode==REEF_MODE_AUTO&&app.planner.zones.count==1,"one zone remains active during AUTO");
    ReefZoneConfig two=reef_zones_empty();two.count=2;
    two.speed_deg_s[0]=3;two.speed_deg_s[1]=8;two.boundary_deg[0]=0;
    require(reef_controller_apply_zones(&app,&changed,&two),"reactivate zones while running");
    require(reef_controller_calibration_begin(&app),"calibration can be started without pressing stop first");
    require(app.mode==REEF_MODE_CALIBRATION,"intentional safety handoff to calibration");
    require(hw.hold>holds,"calibration holds commanded position");
    require(!reef_controller_apply_zones(&app,&changed,&single),"live tuning cannot corrupt calibration session");
    reef_controller_calibration_abort(&app);
    require(app.mode==REEF_MODE_STOPPED&&!app.armed,"calibration abort safely releases motor");
    printf("PASS: %d checks of atomic live zones, overlap validation and calibration handoff\n",assertions);
    return 0;
}
