#include "reef_app/controller.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {uint32_t now; unsigned writes, arms, releases; float angle;} Fake;
static uint32_t clock_ms(void *ctx){return ((Fake*)ctx)->now;}
static bool init(void *ctx){(void)ctx;return true;}
static bool arm(void *ctx,float a){Fake *f=(Fake*)ctx;f->arms++;f->angle=a;return true;}
static void write_pos(void *ctx,float a){Fake *f=(Fake*)ctx;f->angle=a;f->writes++;}
static void hold(void *ctx){(void)ctx;}
static void release(void *ctx){((Fake*)ctx)->releases++;}
static void check(int yes,const char *why){if(!yes){fprintf(stderr,"FAIL %s\n",why);exit(1);}}
static void tick(ReefController *c,Fake *f,unsigned n){
    while(n--){f->now+=20;reef_controller_service(c);}
}
int main(void){
    Fake fake={0};ReefController controller={0};
    ReefMotionConfig initial=reef_motion_default_config();
    ReefMotor motor={init,arm,write_pos,hold,release,&fake,NULL,NULL,NULL,NULL};
    ReefClock clock={clock_ms,&fake};
    check(reef_controller_initialize(&controller,&initial,clock,motor),"default boot initialization");
    check(controller.planner.zones.count==1,"default 1-zone configuration");
    check(reef_zones_valid(&controller.planner.zones,&controller.planner.config),"default zones valid");
    check(reef_controller_arm_at(&controller,0),"browser Start auto arms servo");
    check(reef_controller_start(&controller),"browser Start auto begins motion");
    tick(&controller,&fake,70);
    check(fake.writes>=60&&fake.angle>1.0f,"auto calls motor and actually advances position");
    check(controller.mode==REEF_MODE_AUTO,"auto mode");
    reef_controller_stop(&controller);
    check(controller.mode==REEF_MODE_STOPPED,"pause holds");
    const float paused=fake.angle;
    check(reef_controller_manual_move(&controller,-20),"browser Manual accepts target -20");
    check(controller.mode==REEF_MODE_MANUAL,"manual mode");
    tick(&controller,&fake,180);
    check(fake.angle<paused-10,"manual writes progress toward target");
    check(fabsf(controller.planner.commanded_deg+20)<0.05f,"manual reaches exact -20");
    check(reef_controller_start(&controller),"restart auto directly after Manual");
    tick(&controller,&fake,120);
    check(fake.angle>-20+0.05f,"auto moves back toward configured sweep");
    check(controller.mode==REEF_MODE_AUTO,"auto mode after manual");
    check(reef_controller_manual_move(&controller,15),"manual switches from auto");
    tick(&controller,&fake,210);
    check(fabsf(fake.angle-15)<0.05f,"manual reaches positive target");
    printf("PASS: default zones, Start, Pause, Manual, Auto resume, real motor command callback (writes=%u)\n",fake.writes);
}
