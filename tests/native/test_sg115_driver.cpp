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
    assert(reef_stepper_begin_reference());
    run(c);
    assert(c.armed && trusted && enabled() && saved==2936 && pos==1464+4);
    assert(!reef_stepper_begin_reference() && !reef_stepper_probe());
    tick();assert(enabled() && early==1 && lastTimer==937500);
    assert(reef_reference_interval(1) && !reef_reference_interval(1441));
    assert(reef_controller_start(&c));
    c.planner.state=REEF_MOTION_HOLDING_LEFT;c.planner.commanded_deg=-90;
    position=target=-800;pos=668;
    nowMs+=60000;
    assert(reef_reference_service(c) && bridge.active());
    run(c);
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
    assert(expired && !enabled() && sent<=41);
    stepBlock(c);
    pos=1000;assert(reef_stepper_begin_reference());run(c);
    assert(!enabled() && fault && !trusted);
    puts("PASS SG115 adapter: SG sequence, hold IRQ, expiry, abort, UART fault, stalled loop and early stop");
}
