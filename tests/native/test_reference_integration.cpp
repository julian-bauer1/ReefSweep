#include <initializer_list>
#include "platform/reference_bridge.h"
#include <cassert>
#include <cstdio>
using namespace reef_motor;

struct Sim {
    uint32_t now=0;
    bool enabled=false,fault=false;
    int off=0,holds=0;
    float angle=0;
};
static uint32_t tick(void *p){return static_cast<Sim*>(p)->now;}
static bool init(void*){return true;}
static bool arm(void *p,float){static_cast<Sim*>(p)->enabled=true;return true;}
static void command(void *p,float a){static_cast<Sim*>(p)->angle=a;}
static void hold(void *p){++static_cast<Sim*>(p)->holds;}
static void off(void *p){auto &s=*static_cast<Sim*>(p);s.enabled=false;++s.off;}
static ReefMotorCapabilities caps(void*){return {REEF_MOTOR_STEPPER,-90,90,false,true,true};}
static ReefMotorFeedback feedback(void *p){
    auto &s=*static_cast<Sim*>(p);
    return {true,s.angle,true,s.fault,0};
}
static void finish(Reference &r,unsigned steps,uint32_t now){
    auto m=r.command();
    assert(m.keep_enabled && m.token && m.timeout_ms>0);
    assert(r.complete(m.token,steps,m.earliest?Outcome::SettledZero:Outcome::Limit,now));
}
static Reference calibrated(uint32_t now){
    Reference r;
    assert(!r.calibrate(now,false));
    assert(r.calibrate(now,true));
    assert(r.command().pulses==-1640 && r.command().period_us==833);
    finish(r,1460,now);
    assert(r.command().pulses==128);finish(r,128,now);
    assert(r.command().pulses==2992);
    finish(r,2792,now);finish(r,128,now);finish(r,2792,now);
    assert(r.phase()==Phase::Center && r.command().pulses==1460);
    assert(r.command().sync_on_success && r.command().sync_position==0);
    finish(r,1460,now);
    assert(r.phase()==Phase::Ready && r.span()==2920);
    return r;
}
static Policy allowed(){
    Policy p;p.allow_left=p.allow_right=true;p.interval_ms=1000;return p;
}
static void run_controller(bool right,unsigned dwell,float speed,bool aborting){
    Sim s;ReefController c={};
    ReefMotor m={init,arm,command,hold,off,&s,nullptr,caps,feedback,nullptr};
    auto cfg=reef_motion_default_config();cfg.dwell_ms=dwell;cfg.speed_deg_s=speed;
    assert(reef_controller_initialize(&c,&cfg,{tick,&s},m));
    auto r=calibrated(0);TurnBridge b;auto p=allowed();
    p.allow_left=!right;p.allow_right=right;
    assert(reef_controller_arm(&c));
    assert(reef_controller_start(&c));
    for(unsigned i=0;i<20000 && !b.active();i++){
        s.now+=20;
        reef_controller_service(&c);
        int est=int(lroundf(s.angle*(3200.0f/360.0f)));
        b.begin(c,r,p,s.now,est,true);
    }
    assert(b.active() && s.enabled && s.holds==1);
    int sign=right?1:-1;
    auto slow=r.command();
    assert(slow.pulses==sign*500 && slow.period_us==(speed<5?112500U:22500U));
    assert(b.service(c,r,s.now));
    if(aborting){
        s.fault=true;
        assert(b.service(c,r,s.now) && !s.enabled && !b.active() && !c.armed);
        assert(r.phase()==Phase::Fault);return;
    }
    s.now+=slow.period_us/2;
    finish(r,500,s.now);
    assert(r.phase()==Phase::Touch && r.command().pulses==sign*288);
    assert(r.command().period_us==833 && r.command().earliest==120);
    assert(!r.command().sync_on_success);
    finish(r,224,s.now+=220);
    assert(r.last_residual()==64 && r.span()==2920);
    assert(r.command().pulses==-sign*660 && r.command().period_us==slow.period_us);
    assert(r.command().sync_on_success && r.command().sync_position==sign*800);
    s.now+=slow.period_us*660/1000;
    finish(r,660,s.now);
    assert(b.service(c,r,s.now) && !b.active() && s.off==0 && s.enabled);
    assert(c.planner.commanded_deg==sign*90 && c.planner.previous_tick_ms==s.now);
    assert(!b.begin(c,r,p,s.now,sign*800,true));
    reef_controller_stop(&c);
    assert(!b.begin(c,r,p,s.now+5000,sign*800,true));
    assert(s.enabled && s.off==0);
    reef_controller_off(&c);assert(!s.enabled);
}
int main(){
    for(bool right:{false,true})for(unsigned dwell:{0u,500u})
        for(float speed:{1.f,12.f})run_controller(right,dwell,speed,false);
    run_controller(true,500,12,true);
    auto p=allowed();auto r=calibrated(0);
    assert(!r.at_turn(999,800,1,p));
    assert(!r.at_turn(1000,800,1,Policy{}));
    assert(!r.at_turn(1000,1350,1,p));
    assert(!r.at_turn(1000,-800,1,p));
    assert(r.at_turn(1000,800,1,p));
    r.cancel();assert(!r.busy() && r.span()==0);
    assert(!r.at_turn(2000,800,1,p));
    r=calibrated(UINT32_MAX-499);assert(r.at_turn(500,-800,-1,p));
    assert(!r.check_time(500+r.command().timeout_ms));
    assert(r.error()==Error::Timeout);
    r=calibrated(0);
    assert(r.at_turn(1000,-800,-1,p));
    assert(!r.complete(r.command().token,400,Outcome::SettledZero,1100));
    assert(r.error()==Error::Early);
    for(unsigned n:{119u,120u,160u,224u,256u,257u,288u}){
        r=calibrated(0);assert(r.at_turn(1000,800,1,p));
        finish(r,500,12000);
        assert(r.complete(r.command().token,n,n==288?Outcome::Limit:Outcome::SettledZero,12200)
               ==(n>=120 && n<=256));
    }
    r=calibrated(0);assert(r.at_turn(1000,800,1,p));
    assert(!r.complete(999,500,Outcome::Limit,1100) && r.error()==Error::Stale);
    r.invalidate();assert(r.calibrate(0,true));finish(r,1460,1000);finish(r,128,1200);finish(r,2672,3500);finish(r,128,3700);
    assert(!r.complete(r.command().token,2872,Outcome::SettledZero,6000));
    assert(r.error()==Error::Geometry);
    r=calibrated(0);p.slow_millideg_s=200;
    assert(r.at_turn(1000,800,1,p));
    assert(r.command().period_us==562500U && r.command().timeout_ms==282000U);
    assert(!r.complete(r.command().token,500,Outcome::DriverError,1500));
    assert(r.error()==Error::Driver);
    p=allowed();r=calibrated(0);uint32_t t=0;
    for(int i=0;i<100;++i){
        int side=i%2?-1:1;
        assert(!r.at_turn(t+999,side*800,side,p));
        assert(r.at_turn(t+=1000,side*800,side,p));
        finish(r,500,t+=11250);finish(r,160+i%65,t+=200);finish(r,660,t+=14850);
        assert(r.phase()==Phase::Ready && r.span()==2920);
    }
    puts("PASS 100 cyclic references without applying residual to span");
    puts("PASS reference: calibration, cyclic approach, both sides, hold, timeout, SG windows and recovery");
}
