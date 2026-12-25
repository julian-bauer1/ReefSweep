#pragma once
#include "reference.h"

namespace reef_motor {
// One driver transaction at a time. Never use scheduled steps as feedback.
// poll() and start() must return immediately. The backend owns the hardware
// timeout and physical cutoff even if the application loop stops running.
struct Completion {
    uint32_t token;
    uint32_t sent;
    Outcome outcome;
    bool enabled;
    bool settled;
    bool uart_ok;
};

template<class Driver>
class Executor {
    Driver &driver_;
    uint32_t active_=0;
    bool stop(Reference &r){
        driver_.disable();
        active_=0;
        if(r.busy())r.cancel();
        if(r.phase()!=Phase::Fault)r.invalidate();
        return false;
    }
public:
    explicit Executor(Driver &driver):driver_(driver){}
    bool abort(Reference &r){return stop(r);}
    bool service(Reference &r,uint32_t now){
        if(!r.check_time(now))return stop(r);
        if(!r.busy())return active_ ? stop(r) : r.phase()==Phase::Ready;
        const Command c=r.command();
        if(!active_){
            if(!driver_.start(c)){
                r.complete(c.token,0,Outcome::DriverError,now);
                return stop(r);
            }
            active_=c.token;
            return true;
        }
        if(active_!=c.token)return stop(r);
        Completion e{};
        if(!driver_.poll(e))return true;
        active_=0;
        // A zero is admissible only after ramp and blanking with a valid read.
        const bool valid=e.enabled && e.uart_ok &&
            (e.outcome!=Outcome::SettledZero || e.settled);
        if(!r.complete(e.token,e.sent,valid?e.outcome:Outcome::DriverError,now))
            return stop(r);
        if(c.sync_on_success){
            if(r.phase()!=Phase::Ready || !driver_.sync(c.sync_position))return stop(r);
        }
        return true;
    }
};
}
