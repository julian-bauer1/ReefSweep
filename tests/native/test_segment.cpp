#include "reef_motor/segment.h"
#include <cassert>
#include <cstdio>
using namespace reef_motor;
struct Pair {int release,right,left,center;};
static const Pair pairs[]={
#include "sg115_pairs.inc"
};
static_assert(sizeof(pairs)/sizeof(Pair)==50,"50 measured cycles required");
struct Fake {
    Command c{};
    Completion e{};
    unsigned starts=0, syncs=0;
    bool enabled=false,ready=false,allow=true,sync_ok=true;
    bool start(Command request){++starts;c=request;enabled=allow;return allow;}
    bool poll(Completion &out){if(!ready)return false;out=e;ready=false;return true;}
    void disable(){enabled=false;}
    bool sync(int32_t pos){assert(pos==0);++syncs;return sync_ok;}
};
int main(){
    for(const Pair &p:pairs){
        Fake d; Executor<Fake> x(d);Reference r;
        assert(r.calibrate(0,true,p.release));
        int sent[]={1532,p.release,p.right,p.release,p.left,p.center};
        int command[]={-1640,p.release,3120-p.release,-p.release,p.release-3120,p.center};
        uint32_t now=0;
        for(int i=0;i<6;i++){
            assert(x.service(r,now) && x.service(r,now));
            assert(d.enabled && d.starts==unsigned(i+1) && d.c.pulses==command[i]);
            assert(d.syncs==0 && r.span()==0);
            bool seek=i==0 || i==2 || i==4;
            assert(bool(d.c.earliest)==seek);
            d.e={d.c.token,unsigned(sent[i]),seek?Outcome::SettledZero:Outcome::Limit,true,true,true};
            d.ready=true;now+=unsigned(sent[i])*833/1000+60;
            assert(x.service(r,now));
        }
        assert(d.enabled && d.syncs==1 && r.phase()==Phase::Ready);
        assert(r.span()==p.release+(p.right+p.left+1)/2);
    }
    for(int fault=0;fault<9;++fault){
        Fake d;Executor<Fake> x(d);Reference r;
        assert(!r.calibrate(0,true,129) && r.calibrate(0,true));
        if(fault==0){d.allow=false;assert(!x.service(r,0));}
        else {
            assert(x.service(r,0));
            d.e={d.c.token,1532,Outcome::SettledZero,true,true,true};
            d.ready=true;
            switch(fault){
                case 1:d.e.enabled=false;break;
                case 2:d.e.settled=false;break;
                case 3:d.e.uart_ok=false;break;
                case 4:d.e.token++;break;
                case 5:d.e.sent=1279;break;
                case 6:d.e.sent=1621;break;
                case 7:d.e.outcome=Outcome::Limit;break;
                case 8:d.ready=false;break;
            }
            assert(!x.service(r,fault==8?d.c.timeout_ms:1000));
        }
        assert(!d.enabled && !d.syncs && !r.span() && r.phase()==Phase::Fault);
    }
    puts("PASS 50 measured SGbench pairs, 9 driver faults");
}
