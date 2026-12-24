/* Motor abstraction contract: servo open loop, encoder-equipped stepper guarded. */
#include "reef_app/controller.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct {uint32_t now;float last_deg;bool reference;bool fault;bool measurable;unsigned arm_count;float min_deg,max_deg;} FakeMotor;
static uint32_t ticks(void *c){return ((FakeMotor*)c)->now;}
static bool init(void *c){(void)c;return true;}
static bool arm(void *c,float deg){FakeMotor *f=(FakeMotor*)c;f->last_deg=deg;f->arm_count++;return true;}
static void pos(void *c,float deg){((FakeMotor*)c)->last_deg=deg;}
static void hold(void *c){(void)c;}
static void off(void *c){(void)c;}
static ReefMotorCapabilities caps(void *c){FakeMotor *f=(FakeMotor*)c;ReefMotorCapabilities m={REEF_MOTOR_STEPPER,f->min_deg,f->max_deg,true,true,true};return m;}
static ReefMotorFeedback feedback(void *c){FakeMotor *f=(FakeMotor*)c;ReefMotorFeedback r={f->measurable,f->last_deg,f->reference,f->fault,0};return r;}
static bool reference(void *c){((FakeMotor*)c)->reference=true;((FakeMotor*)c)->measurable=true;return true;}
static void ck(bool ok,const char *msg){if(!ok){fprintf(stderr,"FAIL: %s\n",msg);exit(1);}}
int main(void){
 FakeMotor f={0};f.min_deg=-180.0f;f.max_deg=180.0f;ReefController controller={0};ReefClock clock={ticks,&f};
 ReefMotor motor={init,arm,pos,hold,off,&f,NULL,caps,feedback,reference};
 ReefMotionConfig motion=reef_motion_default_config();
 ck(reef_controller_initialize(&controller,&motion,clock,motor),"stepper controller init");
 ck(!reef_controller_arm_at(&controller,0),"unreferenced stepper disallowed");
 ck(f.arm_count==0U,"never energize unreferenced stepper");
 ck(motor.reference(motor.context),"external reference operation");
 ck(reef_controller_arm_at(&controller,0),"referenced stepper allowed");
 ck(reef_controller_motor_feedback(&controller).position_valid,"feedback valid");
 ck(reef_controller_motor_capabilities(&controller).kind==REEF_MOTOR_STEPPER,"stepper kind");
 ReefMotionConfig wide=motion;wide.safety_min_deg=-135.0f;wide.safety_max_deg=135.0f;
 wide.left_deg=-120.0f;wide.right_deg=120.0f;
 ck(reef_motion_update_stopped(&controller.planner,&wide),"service layer can widen stopped stepper envelope");
 ReefZoneConfig one=reef_zones_single(12.0f);
 ck(reef_controller_apply_profile(&controller,&wide,&one),"270-degree stepper profile accepted by controller");
 ck(controller.planner.config.safety_min_deg==-135.0f && controller.planner.config.safety_max_deg==135.0f,"extended stepper envelope retained");
 f.fault=true;
 reef_controller_service(&controller);
 ck(!controller.armed && controller.mode==REEF_MODE_STOPPED,"fault disarms active drive");
 ck(!reef_controller_arm_at(&controller,0),"fault inhibits re-arm");
 ReefMotorCapabilities capabilities=reef_controller_motor_capabilities(&controller);
 ck(capabilities.min_deg==-180.0f && capabilities.max_deg==180.0f,"caps range");
 ReefController generic={0};
 ReefMotor no_encoder={init,arm,pos,hold,off,&f,NULL,NULL,NULL,NULL};
 ck(reef_controller_initialize(&generic,&motion,clock,no_encoder),"no encoder motor can be initialized");
 ck(!reef_controller_motor_feedback(&generic).position_valid,"no encoder never reports measurement");
 puts("PASS: motor-neutral servo/stepper capabilities, reference gate, fault gate and feedback");
 return 0;
}
