#pragma once
#include <stdint.h>

// No pin access. A bounded driver must execute one request at a time.
// The driver owns STEP limits, ramp, UART validation, enable and independent timeout.
namespace reef_motor {
enum class Phase { Unknown, First, ClearLeft, VerifyLeft, ReleaseRight, Across, ReleaseLeft, Back, Center, Ready, Approach, Touch, Return, Fault };
enum class Outcome { Limit, SettledZero, DriverError };
enum class Error { None, Abort, Timeout, Driver, Stale, Count, Miss, Early, Geometry };
struct Command {
    uint32_t token;
    int32_t pulses;               // signed cap, never an absolute angle
    uint32_t period_us;           // cruise period; ramp handled by the driver
    uint32_t timeout_ms;
    uint16_t earliest, latest;    // accepted settled SG zero window; 0/0 = free move
    Phase phase;
    bool keep_enabled;
    bool sync_on_success;         // only apply after successful completion
    int32_t sync_position;        // logical offset in pulses, never sensor feedback
};
struct Policy {
    uint32_t interval_ms=0;       // opt in; based on time since last success
    uint32_t slow_millideg_s=5000;
    bool allow_left=false, allow_right=false, allow_backoff=false;
};
class Reference {
    Phase phase_=Phase::Unknown;
    Error error_=Error::None;
    Command cmd_{};
    uint32_t seq_=0, since_=0, last_=0, slow_=0;
    int32_t release_=128, width_=0, across_=0, distance_=0, side_=0;
    int32_t residual_=0, resume_pos_=0;
    static constexpr int32_t lead=160;  // 18 deg at 3200 pulses/rev
    void issue(Phase p,int32_t delta,uint32_t period,uint32_t now,
               uint16_t lo=0,uint16_t hi=0){
        if(++seq_==0)++seq_;
        phase_=p;
        since_=now;
        uint32_t count=uint32_t(delta<0?-delta:delta);
        uint32_t timeout=uint32_t((uint64_t(count)*period+999)/1000)+750;
        const bool sync=p==Phase::Center || p==Phase::Return;
        const int32_t goal=p==Phase::Return?resume_pos_:0;
        cmd_={seq_,delta,period,timeout,lo,hi,p,true,sync,goal};
    }
    void fast(Phase p,int32_t delta,uint32_t now,uint16_t lo=0,uint16_t hi=0){
        issue(p,delta,833,now,lo,hi);
    }
    bool fail(Error e){
        error_=e; phase_=Phase::Fault; width_=0; cmd_={}; return false;
    }
    void ready(uint32_t now){
        phase_=Phase::Ready; last_=now; cmd_={};
    }
    void start_touch(uint32_t now){
        // 64 ramp pulses + 16 blanking pulses, then 40 pulses before earliest hit.
        fast(Phase::Touch,side_*(lead+128),now,lead-40,lead+96);
    }
public:
    Phase phase() const{return phase_;}
    Error error() const{return error_;}
    bool busy() const{return cmd_.token!=0;}
    Command command() const{return cmd_;}
    int32_t span() const{return phase_==Phase::Center ? 0 : width_;}
    uint32_t elapsed(uint32_t now) const {return uint32_t(now-last_);}
    int32_t last_residual() const{return residual_;}
    void invalidate(){phase_=Phase::Unknown;cmd_={};width_=0;error_=Error::None;}
    void cancel(){if(busy())fail(Error::Abort);}
    bool check_time(uint32_t now){
        if(busy() && uint32_t(now-since_)>=cmd_.timeout_ms)return fail(Error::Timeout);
        return phase_!=Phase::Fault;
    }
    bool calibrate(uint32_t now,bool centered,int32_t release=128){
        if(busy() || !centered || release<128 || release>256 || release%32)return false;
        release_=release;
        invalidate(); across_=0; residual_=0;
        fast(Phase::First,-1640,now,1280,1620);
        return true;
    }
    // First hit is only a candidate. Validate through two full traversals.
    bool calibrate_from_here(uint32_t now){
        if(busy())return false;
        invalidate(); release_=128; across_=0; residual_=0;
        fast(Phase::First,-3120,now,80,3096);
        return true;
    }
    // Position is the adapter's estimated pulse offset from the calibrated center.
    bool at_turn(uint32_t now,int32_t pos,int side,const Policy &p){
        if(phase_!=Phase::Ready || !p.interval_ms || p.interval_ms>0x7fffffffU ||
           uint32_t(now-last_)<p.interval_ms || (side!=-1 && side!=1) ||
           !(side<0?p.allow_left:p.allow_right) ||
           p.slow_millideg_s<100 || p.slow_millideg_s>10000)return false;
        const int32_t half=(width_+1)/2;
        if(pos<=-half || pos>=half)return fail(Error::Geometry);
        if(side*pos<0)return false; // wait for the nearer side
        const int32_t remaining=(side<0?half:width_-half)-side*pos;
        // Near a stop, first move back into the usable range for the SG ramp.
        if(remaining<=lead && !p.allow_backoff)return false;
        distance_=remaining; side_=side; resume_pos_=pos;
        slow_=uint32_t((112500000ULL+p.slow_millideg_s/2)/p.slow_millideg_s);
        if(distance_==lead)start_touch(now);
        else issue(Phase::Approach,side*(distance_-lead),slow_,now);
        return true;
    }
    bool complete(uint32_t token,uint32_t sent,Outcome outcome,uint32_t now){
        if(!busy() || token!=cmd_.token)return fail(Error::Stale);
        if(!check_time(now))return false;
        if(outcome==Outcome::DriverError)return fail(Error::Driver);
        const uint32_t cap=uint32_t(cmd_.pulses<0?-cmd_.pulses:cmd_.pulses);
        if(!sent || sent>cap)return fail(Error::Count);
        if(cmd_.earliest){
            if(outcome!=Outcome::SettledZero)return fail(Error::Miss);
            if(sent<cmd_.earliest)return fail(Error::Early);
            if(sent>cmd_.latest)return fail(Error::Geometry);
        }else{
            if(outcome!=Outcome::Limit)return fail(Error::Early);
            if(sent!=cap)return fail(Error::Count);
        }
        switch(phase_){
        case Phase::First:
            // Starting on the stop can hide contact during the initial ramp.
            // Back away once and reacquire it from a known minimum distance.
            if(sent<160)fast(Phase::ClearLeft,256,now);
            else fast(Phase::ReleaseRight,release_,now);
            break;
        case Phase::ClearLeft:fast(Phase::VerifyLeft,-384,now,96,352);break;
        case Phase::VerifyLeft:fast(Phase::ReleaseRight,release_,now);break;
        case Phase::ReleaseRight:
            fast(Phase::Across,3120-release_,now,2760-release_,3096-release_);break;
        case Phase::Across:
            across_=release_+int32_t(sent);
            fast(Phase::ReleaseLeft,-release_,now);break;
        case Phase::ReleaseLeft:
            fast(Phase::Back,release_-3120,now,2760-release_,3096-release_);break;
        case Phase::Back:{
            const int32_t back=release_+int32_t(sent);
            int32_t diff=across_-back;
            if(diff>96 || diff< -96)return fail(Error::Geometry);
            width_=(across_+back+1)/2;
            fast(Phase::Center,(across_+back+2)/4,now);break;
        }
        case Phase::Center:ready(now);break;
        case Phase::Approach:start_touch(now);break;
        case Phase::Touch:
            residual_=int32_t(sent)-lead;
            // Do not feed contact delay into the return command or change the span.
            issue(Phase::Return,-side_*distance_,slow_,now);break;
        case Phase::Return:ready(now);break;
        default:return fail(Error::Stale);
        }
        return true;
    }
};
}
