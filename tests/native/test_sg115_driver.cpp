// Timer callbacks are invoked explicitly. This does not model WiFi, mechanics or UART latency.
#include "../../src/platform/stepper_tmc2209.cpp"
ReefStats reefStats{};
void reef_settings_set_last_commanded_deg(float){}
static unsigned saved=0;
bool reef_save_span(uint16_t value){saved=value;return true;}
static uint32_t clockNow(void*){return nowMs;}
static void stepBlock(ReefController &c){
    if(running){
        const unsigned callbacks=fast?16:2;
        for(unsigned j=0;j<callbacks && running;j++){
            nowMs+=fast?(j%2):lastTimer/5000;
            tick();
        }
    }
    reef_reference_service(c);
}
static void run(ReefController &c){
    unsigned budget=12000;
    do{
        stepBlock(c);
        assert(--budget);
    }while(reef_stepper_report().referencing);
}
int main(){
    ReefController c{};
    auto cfg=reef_motion_default_config();
    assert(reef_controller_initialize(&c,&cfg,{clockNow,nullptr},reef_tmc2209_motor()));
    assert(!enabled() && !ref.busy() && !reef_controller_arm(&c));
    pos=1464;farStop=2936;
    for(unsigned event : {1U,2U,3U,4U}){
        pos=1464;assert(reef_stepper_begin_reference(true));
        driver.inject=event;
        if(event==1){
            for(int j=0;j<8 && !recoveredSG;++j)stepBlock(c);
            assert(recoveredSG==1 && running && !fault);
            driver.inject=1; // second timeout must abort even if retried
        }
        run(c);
        if(event==4)assert(tripCode==4 && tripInRead && tripGap==41 && tripReadPulses==25);
        assert(!enabled() && fault && !trusted);
        driver.CRCerror=false;
        reef_controller_off(&c);
    }
    pos=1464;
    assert(reef_stepper_begin_reference());
    driver.inject=1;
    run(c);
    assert(recoveredSG==1 && reefStats.timeouts==1);
    assert(c.armed && trusted && enabled() && saved==2936 && pos==1464+4);
    assert(!reef_stepper_begin_reference() && !reef_stepper_probe());
    tick();assert(enabled() && early==1 && lastTimer==937500);
    assert(reef_reference_minutes()==60 && reef_reference_side()==-1 && reef_reference_speed()==5);
    assert(!reef_reference_options(60,0,1) && !reef_reference_options(60,11,1));
    assert(reef_reference_interval(1) && !reef_reference_interval(1441));
    assert(reef_controller_start(&c));
    c.planner.state=REEF_MOTION_HOLDING_LEFT;c.planner.commanded_deg=-90;
    position=target=-800;pos=668;
    nowMs+=60000;
    assert(reef_reference_service(c) && bridge.active());run(c);
    assert(!bridge.active() && c.armed && trusted && enabled() && position==-800);
    assert(pos==668 && reef_reference_residual()==0 && reef_reference_interval(0));
    nowMs+=3000;tick();assert(!enabled() && !reef_stepper_report().referenced);
    reef_controller_off(&c);
    assert(reef_stepper_begin_reference());
    stepBlock(c);assert(running);reef_stepper_cancel_reference();
    assert(!running && !enabled() && !trusted);
    pos=1464;farStop=2936;
    assert(reef_stepper_begin_reference());
    stepBlock(c);driver.CRCerror=true;
    for(int j=0;j<5;j++)stepBlock(c);
    assert(!enabled() && !trusted && fault);
    driver.CRCerror=false;
    pos=1464;assert(reef_stepper_begin_reference());stepBlock(c);
    for(int j=0;j<100 && running;j++)tick();
    assert(expired && !enabled() && sent<=41 && tripCode==4 && !tripInRead && tripGap==41);
    stepBlock(c);
    pos=1000;assert(reef_stepper_begin_reference());run(c);
    assert(!enabled() && fault && !trusted);
    reef_controller_off(&c);
    for(int start : {0,8,64,80,128,154,256,752,1464,2312,2928,2936}){
        pos=start;farStop=2936;
        assert(reef_stepper_begin_reference(true));run(c);
        fprintf(stderr,"start=%d pos=%d span=%u state=%s\n",start,pos,saved,state);
        // The mock samples SG every eight pulses, including non-grid starts.
        assert(c.armed && trusted && enabled() && saved>=2936 && saved<=2944 && pos>=1460 && pos<=1476);
        int middle=pos;
        for(int angle : {-90,90,-90,0}){
            command(nullptr,float(angle));
            for(int j=0;j<1800;++j){
                nowMs+=8;reef_stepper_service(micros(),millis());
                assert(enabled() && pos>=middle-800 && pos<=middle+800);
            }
            assert(pos==middle+angle*800/90);
        }
        reef_controller_off(&c);
    }
    assert(reef_service_defaults().travel_deg==325);
    assert(reef_service_axis_max_deg(reef_service_defaults())==157.5f);
    pos=1464;assert(reef_stepper_begin_reference(true));run(c);
    command(nullptr,157.5f);assert(target==1400);
    command(nullptr,-157.5f);assert(target==-1400);
    command(nullptr,-158);assert(!enabled() && fault);
    reef_controller_off(&c);
    // With only 68 pulses left to the stop, back off before the fast touch.
    for(int side : {-1,1}){
        pos=1464;assert(reef_stepper_begin_reference(true));run(c);
        assert(reef_reference_options(1,5,side));
        assert(reef_controller_start(&c));
        c.planner.config.safety_min_deg=c.planner.config.left_deg=-157.5f;
        c.planner.config.safety_max_deg=c.planner.config.right_deg=157.5f;
        c.planner.state=side<0?REEF_MOTION_HOLDING_LEFT:REEF_MOTION_HOLDING_RIGHT;
        c.planner.commanded_deg=side*157.5f;position=target=side*1400;
        pos=1468+position;nowMs+=60000;
        assert(reef_reference_service(c) && bridge.active());
        assert(ref.command().pulses==-side*92);
        run(c);
        assert(!bridge.active() && c.armed && trusted && enabled() && position==side*1400);
        assert(pos==1468+position);
        driver.CRCerror=true;nowMs+=1100;reef_stepper_service(micros(),millis());
        assert(fault && !enabled() && !strcmp(reef_last_stop(),"UART_HEALTH"));
        driver.CRCerror=false;reef_controller_off(&c);
    }
    puts("PASS wide reversals both sides, approach clearance and UART shutdown");
    pos=4000;farStop=5000;
    assert(reef_stepper_begin_reference(true));run(c);
    assert(!enabled() && !trusted && fault);
    puts("PASS free starts including both ends, bounded +/-90 degrees and missing stop");
    puts("PASS SG115 adapter: SG sequence, hold IRQ, expiry, abort, UART fault, stalled loop and early stop");
}
