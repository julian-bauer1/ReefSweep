#include "reef_app/controller.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static int checks=0;
static void ok(int yes,const char *why){checks++;if(!yes){fprintf(stderr,"FAILED: %s\n",why);exit(1);}}
static int near(float a,float b){return fabsf(a-b)<0.0001f;}
typedef struct {uint32_t time;int sent,hold,release;} Mock;
static uint32_t now(void *ctx){return ((Mock*)ctx)->time;}
static bool init(void *ctx){(void)ctx;return true;}
static bool arm(void *ctx,float x){(void)ctx;(void)x;return true;}
static void cmd(void *ctx,float x){(void)x;((Mock*)ctx)->sent++;}
static void hold(void *ctx){((Mock*)ctx)->hold++;}
static void off(void *ctx){((Mock*)ctx)->release++;}
int main(void){
 ReefMotionConfig c=reef_motion_default_config();
 ReefMotionPlanner p={0};ok(reef_motion_configure(&p,&c),"planner initialized");
 ok(p.zones.count==1,"one zone is canonical default");
 ok(near(p.zones.speed_deg_s[0],c.speed_deg_s),"one zone inherits baseline speed");
 ReefZoneConfig empty=reef_zones_empty();
 ok(!reef_zones_valid(&empty,&c),"zero zones disallowed");
 ReefZoneConfig one=reef_zones_single(6.5f);
 ok(reef_zones_valid(&one,&c),"one zone accepted");
 ok(reef_motion_set_zones_live(&p,&one),"one zone committed");
 ok(near(p.config.speed_deg_s,6.5f),"one-zone speed reflected as canonical config speed");
 ReefMotionConfig changed_speed=p.config;changed_speed.speed_deg_s=7.5f;
 ok(reef_motion_update_live(&p,&changed_speed),"legacy speed setting retunes single zone");
 ok(near(p.zones.speed_deg_s[0],7.5f),"single-zone setting is not shadowed by legacy speed field");
 ok(reef_motion_start(&p,0,0),"sweep started");
 for(int i=0;i<20;i++)reef_motion_tick(&p,(uint32_t)((i+1)*20));
 const float old_position=p.commanded_deg;
 const float old_velocity=p.velocity_deg_s;
 ReefZoneConfig six={0};six.count=6;
 for(int i=0;i<6;i++)six.speed_deg_s[i]=(float)(3+i);
 for(int i=0;i<5;i++){six.boundary_deg[i]=-7+(float)(i*3);six.boundary_pause_ms[i]=(uint32_t)(i*100);}
 ok(reef_zones_valid(&six,&c),"six adjacent zones accepted");
 ok(reef_motion_apply_zones_live(&p,&c,&six),"running one-to-six transition");
 ok(p.zones.count==6 && near(p.commanded_deg,old_position) && near(p.velocity_deg_s,old_velocity),"commit without movement interruption");
 ReefZoneConfig bad=six;bad.boundary_deg[2]=bad.boundary_deg[1];
 ok(!reef_zones_valid(&bad,&c),"duplicated border rejected");
 ok(!reef_motion_apply_zones_live(&p,&c,&bad),"overlap rejected atomically");
 ok(p.zones.count==6&&near(p.zones.boundary_deg[2],six.boundary_deg[2]),"old live zones stay intact");
 bad=six;bad.boundary_deg[3]=c.right_deg+1.0f;
 ok(!reef_zones_valid(&bad,&c),"out of range rejected");
 bad=six;bad.speed_deg_s[5]=NAN;
 ok(!reef_zones_valid(&bad,&c),"invalid last speed rejected");
 bad=six;bad.boundary_pause_ms[4]=120001;
 ok(!reef_zones_valid(&bad,&c),"invalid last pause rejected");
 bad=six;bad.count=7;
 ok(!reef_zones_valid(&bad,&c),"seventh zone rejected without accessing arrays");
 Mock hw={0};ReefController app={0};ReefClock clock={now,&hw};ReefMotor motor={init,arm,cmd,hold,off,&hw,NULL,NULL,NULL,NULL};
 ok(reef_controller_initialize(&app,&c,clock,motor),"controller initialized");
 ok(reef_controller_arm(&app)&&reef_controller_start(&app),"controller auto running");
 for(int i=0;i<20;i++){hw.time+=20;reef_controller_service(&app);}
 const int sent_before=hw.sent,holds_before=hw.hold,releases_before=hw.release;
 const float pos_before=app.planner.commanded_deg;
 ok(reef_controller_apply_zones(&app,&c,&six),"six-zone live commit on running servo");
 ok(app.mode==REEF_MODE_AUTO&&hw.sent==sent_before&&hw.hold==holds_before&&hw.release==releases_before&&near(pos_before,app.planner.commanded_deg),"no stop, extra PWM, hold or servo release");
 ok(reef_controller_apply_zones(&app,&c,&one),"return to one-zone live");
 ok(app.mode==REEF_MODE_AUTO&&app.planner.zones.count==1,"running single zone remains active");
 printf("PASS: %d checks for 1..6 zones and live transitions\n",checks);
 return 0;
}
