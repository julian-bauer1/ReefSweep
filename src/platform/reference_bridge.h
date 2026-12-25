#pragma once
#include "reef_motor/reference.h"
#include "reef_app/controller.h"
#include <math.h>

namespace reef_motor {
// Service before planner ticks. During a sequence only the reference executor
// owns STEP. The caller cancels on profile edits, OTA, manual mode or stop.
class TurnBridge {
    bool active_=false;
    ReefMotionState state_=REEF_MOTION_STOPPED;
    float angle_=0;
    uint32_t started_=0;
public:
    bool active()const{return active_;}
    bool begin(ReefController &c,Reference &ref,const Policy &policy,
               uint32_t now,int32_t estimated_steps,bool axis_still){
        if(active_ || !c.initialized || !c.armed || c.mode!=REEF_MODE_AUTO ||
           !axis_still || ref.phase()!=Phase::Ready || c.center_trim_deg!=0)return false;
        const ReefMotorCapabilities cap=reef_controller_motor_capabilities(&c);
        const ReefMotorFeedback fb=reef_controller_motor_feedback(&c);
        if(cap.kind!=REEF_MOTOR_STEPPER || !cap.can_hold || !fb.position_valid ||
           !fb.referenced || fb.fault)return false;
        const auto &p=c.planner;
        const bool right=p.state==REEF_MOTION_HOLDING_RIGHT || p.state==REEF_MOTION_MOVING_LEFT;
        const bool left=p.state==REEF_MOTION_HOLDING_LEFT || p.state==REEF_MOTION_MOVING_RIGHT;
        if(!right && !left)return false;
        const float end=right?p.config.right_deg:p.config.left_deg;
        if(!isfinite(end) || !isfinite(p.commanded_deg) || fabsf(p.commanded_deg-end)>0.0001f ||
           fabsf(float(estimated_steps)-end*(3200.0f/360.0f))>1.0f)return false;
        Policy local=policy;
        if(!p.zones.count || p.zones.count>REEF_MAX_ZONES)return false;
        const float speed=p.zones.speed_deg_s[right?p.zones.count-1:0];
        if(!isfinite(speed) || speed<0.2f || speed>90.0f)return false;
        const uint32_t zone_limit=uint32_t(speed*1000.0f);
        if(local.slow_millideg_s>zone_limit)local.slow_millideg_s=zone_limit;
        if(!ref.at_turn(now,estimated_steps,right?1:-1,local)){
            if(ref.phase()==Phase::Fault)reef_controller_off(&c);
            return false;
        }
        c.motor.hold(c.motor.context);
        state_=p.state;angle_=p.commanded_deg;started_=now;
        active_=true;return true;
    }
    void abort(ReefController &c,Reference &ref){
        if(!active_)return;
        ref.cancel(); if(ref.phase()!=Phase::Fault)ref.invalidate();
        active_=false;reef_controller_off(&c);
    }
    // true means suppress ordinary planner ticks on this pass.
    bool service(ReefController &c,Reference &ref,uint32_t now){
        if(!active_)return false;
        const auto fb=reef_controller_motor_feedback(&c);
        if(!c.armed || c.mode!=REEF_MODE_AUTO || c.planner.state!=state_ ||
           c.planner.commanded_deg!=angle_ || fb.fault || !fb.referenced ||
           !fb.position_valid || !ref.check_time(now) || (!ref.busy() && ref.phase()!=Phase::Ready)){
            abort(c,ref);return true;
        }
        if(ref.phase()==Phase::Ready){
            c.planner.previous_tick_ms=now;
            c.planner.hold_start_ms+=uint32_t(now-started_);
            active_=false;
        }
        return true;
    }
};
}
