// Production HTTP route integration: real settings, controller and serializers.
#include <time.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <cstring>
static time_t test_epoch=0;
static time_t reef_test_time(time_t *result){if(result)*result=test_epoch;return test_epoch;}
#define time reef_test_time
#include "../../src/platform/network.cpp"
#undef time
#include "EEPROM.h"
HardwareSerial Serial;
ESPClass ESP;
ESP8266WiFiClass WiFi;
MDNSResponder MDNS;
UpdateClass Update;
EEPROMClass EEPROM;

static void check(bool value,const char *why){if(!value){std::fprintf(stderr,"FAIL HTTP: %s (%d %s)\n",why,server.response_code,server.response_body.c_str());std::exit(1);}}
struct FakeMotor {uint32_t now=0;unsigned arms=0,writes=0;float angle=0;};
static uint32_t clock_ms(void *context){return static_cast<FakeMotor*>(context)->now;}
static bool init(void*){return true;}
static bool arm_motor(void *context,float value){auto f=static_cast<FakeMotor*>(context);++f->arms;f->angle=value;return true;}
static void write_motor(void *context,float value){auto f=static_cast<FakeMotor*>(context);++f->writes;f->angle=value;}
static void hold_motor(void*){}
static void release_motor(void*){}
using Form=std::map<std::string,std::string>;
static Form profile(unsigned id,unsigned mask){
    Form fields={{"id",std::to_string(id)},{"configured","1"},{"name","Profil "+std::to_string(id)},
      {"left","-60"},{"right","60"},{"speed","12"},{"accel","40"},{"dwell","500"},
      {"count","6"},{"active_mask",std::to_string(mask)}};
    for(unsigned i=1;i<=6;++i){
        fields["speed"+std::to_string(i)]=std::to_string(i+6);
        if(i<6){fields["boundary"+std::to_string(i)]=std::to_string(-60+20*static_cast<int>(i));fields["pause"+std::to_string(i)]="100";}
    }
    return fields;
}
static void request(const char *route,HTTPMethod method,const Form &args,int expected){
    server.request(route,method,args);check(server.response_code==expected,route);
}
static void emit(const char *name,const char *route){request(route,HTTP_GET,{},200);std::printf("%s\t%s\n",name,server.response_body.c_str());}
int main(){
    ReefMotionConfig motion={};check(reef_settings_begin(&motion),"boot settings");
    FakeMotor motor;
    ReefMotor hal={init,arm_motor,write_motor,hold_motor,release_motor,&motor,nullptr,nullptr,nullptr,nullptr};
    ReefController controller={};ReefClock clock={clock_ms,&motor};
    check(reef_controller_initialize(&controller,&motion,clock,hal),"controller init");
    check(reef_controller_set_zones(&controller,reef_settings_zones()),"boot zones");
    reef_network_begin(&controller);
    emit("initial","/api/v1/profiles");
    check(!controller.armed && motor.arms==0,"reads never arm");
    Form shared=profile(1,1);shared["plan_revision"]="1";shared["confirmed"]="1";
    for(unsigned i=1;i<=6;++i)shared["zone_icon"+std::to_string(i)]=i==5?"7":"0";
    request("/api/v1/zone-plan",HTTP_POST,shared,202);
    check(reef_settings_profiles().plan_revision==2,"shared plan revision advanced");
    request("/api/v1/zone-plan",HTTP_POST,shared,409);
    check(!controller.armed && motor.writes==0,"shared plan never arms or moves motor");
    for(unsigned i=1;i<=4;++i){
        Form f=profile(i,i==2?56:7);
        if(i==3)f["name"]="Nacht \"blau\" \\ \xC3\xA4";
        if(i==4)f["name"]=std::string(32,'"');
        request("/api/v1/profiles",HTTP_POST,f,202);
    }
    check(!controller.armed && motor.writes==0,"profile writes never move motor");
    Form appearance=profile(2,56);appearance.erase("speed");
    appearance["icon_id"]="6";appearance["zone_icon5"]="7";
    request("/api/v1/profiles",HTTP_POST,appearance,202);
    check(reef_settings_profiles().profiles[1].icon_id==6 &&
          reef_settings_profiles().profiles[1].zone_icon_ids[4]==7,"appearance stored without scalar speed");
    check(reef_settings_profiles().profiles[1].motion.speed_deg_s==7 &&
          reef_settings_profiles().profiles[1].zones.speed_deg_s[4]==11,"zone speeds authoritative");
    appearance["speed"]="90";request("/api/v1/profiles",HTTP_POST,appearance,202);
    check(reef_settings_profiles().profiles[1].motion.speed_deg_s==7 &&
          reef_settings_profiles().profiles[1].zones.speed_deg_s[4]==11,"legacy scalar cannot overwrite zone speed");
    const ReefProfileSet before=reef_settings_profiles();
    Form invalid=appearance;invalid["zone_icon5"]="2";
    request("/api/v1/profiles",HTTP_POST,invalid,409);
    invalid=appearance;invalid["left"]="-59";request("/api/v1/profiles",HTTP_POST,invalid,409);
    invalid=appearance;invalid["plan_revision"]="1";request("/api/v1/profiles",HTTP_POST,invalid,409);
    check(std::memcmp(&before,&reef_settings_profiles(),sizeof(before))==0,"stale/independent geometry writes atomic");
    invalid=profile(2,5);
    request("/api/v1/profiles",HTTP_POST,invalid,422);
    check(std::memcmp(&before,&reef_settings_profiles(),sizeof(before))==0,"rejected mask is atomic");
    invalid=profile(2,0);request("/api/v1/profiles",HTTP_POST,invalid,422);
    invalid=profile(2,56);invalid["speed1"]="NaN";request("/api/v1/profiles",HTTP_POST,invalid,400);
    invalid=profile(2,56);invalid["name"]=std::string(33,'a');request("/api/v1/profiles",HTTP_POST,invalid,400);
    invalid=profile(2,56);invalid["dwell"]="1.5";request("/api/v1/profiles",HTTP_POST,invalid,400);
    invalid=profile(2,56);invalid["name"]="  ";request("/api/v1/profiles",HTTP_POST,invalid,422);
    invalid=profile(2,56);invalid["name"]=std::string("\xC0\xAF");request("/api/v1/profiles",HTTP_POST,invalid,422);
    invalid=profile(2,56);invalid["name"]=std::string("Hidden\0suffix",13);request("/api/v1/profiles",HTTP_POST,invalid,400);
    invalid=profile(2,56);invalid["right"]="91";request("/api/v1/profiles",HTTP_POST,invalid,422);
    invalid=profile(2,56);invalid.erase("speed6");request("/api/v1/profiles",HTTP_POST,invalid,400);
    invalid=appearance;invalid["icon_id"]="8";request("/api/v1/profiles",HTTP_POST,invalid,400);
    invalid=appearance;invalid["zone_icon6"]="8";request("/api/v1/profiles",HTTP_POST,invalid,400);
    invalid=appearance;invalid["zone_icon1"]="-1";request("/api/v1/profiles",HTTP_POST,invalid,400);
    invalid=appearance;invalid["icon_id"]="1.5";request("/api/v1/profiles",HTTP_POST,invalid,400);
    check(std::memcmp(&before,&reef_settings_profiles(),sizeof(before))==0,"all invalid profile writes are atomic");
    Form rejected_plan=shared;rejected_plan["plan_revision"]="2";rejected_plan["count"]="1";
    request("/api/v1/zone-plan",HTTP_POST,rejected_plan,422);
    check(std::memcmp(&before,&reef_settings_profiles(),sizeof(before))==0,"removing last active zone rejected atomically");
    rejected_plan=shared;rejected_plan["plan_revision"]="2";rejected_plan["boundary2"]="-50";
    request("/api/v1/zone-plan",HTTP_POST,rejected_plan,422);
    rejected_plan=shared;rejected_plan["plan_revision"]="2";rejected_plan["zone_icon6"]="8";
    request("/api/v1/zone-plan",HTTP_POST,rejected_plan,400);
    Form day={{"enabled","1"},{"count","2"},{"start0","480"},{"end0","1200"},{"profile0","1"},
      {"start1","1200"},{"end1","480"},{"profile1","2"}};
    request("/api/v1/schedule",HTTP_POST,day,202);
    check(reef_settings_profiles().schedule.enabled,"daily schedule enabled");
    check(!controller.armed && motor.arms==0,"enabled schedule never arms");
    check(!reef_settings_profile_runtime().time_valid,"clock remains invalid before NTP");
    Form broken=day;broken["end0"]="1201";request("/api/v1/schedule",HTTP_POST,broken,422);
    broken=day;broken["end0"]="1199";request("/api/v1/schedule",HTTP_POST,broken,422);
    broken=day;broken["start1"]="1440";request("/api/v1/schedule",HTTP_POST,broken,400);
    broken=day;broken["count"]="9";request("/api/v1/schedule",HTTP_POST,broken,400);
    request("/api/v1/profiles",HTTP_POST,{{"id","2"},{"configured","0"}},202);
    check(!reef_settings_profiles().profiles[1].configured &&
          !reef_settings_profiles().schedule.enabled && reef_settings_profiles().schedule.count==0,
          "scheduled profile deletion clears dependent schedule");
    check(std::strcmp(reef_settings_profiles().profiles[1].name,"Profil 2")==0 &&
          reef_settings_profiles().profiles[1].icon_id==0,"deleted slot returns to default identity");
    request("/api/v1/profiles",HTTP_POST,profile(2,56),202);
    request("/api/v1/schedule",HTTP_POST,day,202);
    request("/api/v1/config",HTTP_POST,{{"accel","30"},{"dwell","0"}},409);
    request("/api/v1/zones",HTTP_POST,profile(1,7),409);
    emit("daily","/api/v1/profiles");
    ReefProfileSet review=reef_settings_profiles();review.review_mask=2;review.schedule.enabled=0;
    check(reef_settings_set_profiles(review),"seed migration review state");
    request("/api/v1/profiles/select",HTTP_POST,{{"id","2"}},422);
    request("/api/v1/schedule",HTTP_POST,day,422);
    request("/api/v1/profiles",HTTP_POST,appearance,409);
    Form reviewed=appearance;reviewed["plan_revision"]="2";reviewed["review_confirmed"]="1";
    request("/api/v1/profiles",HTTP_POST,reviewed,202);
    check(reef_settings_profiles().review_mask==0,"only explicit review clears block");
    request("/api/v1/schedule",HTTP_POST,day,202);
    emit("schedule","/api/v1/schedule");
    request("/api/v1/profiles/select",HTTP_POST,{{"id","2"}},202);
    check(!reef_settings_profiles().schedule.enabled,"manual profile disables scheduler");
    check(!controller.armed && motor.arms==0,"manual profile selection does not arm");
    request("/api/v1/profiles",HTTP_POST,{{"id","2"},{"configured","0"}},202);
    check(reef_settings_profiles().selected_profile==1 &&
          !reef_settings_profiles().profiles[1].configured,"selected profile deletion chooses fallback");
    request("/api/v1/profiles",HTTP_POST,profile(2,56),202);
    request("/api/v1/profiles/select",HTTP_POST,{{"id","2"}},202);
    const ReefProfileSet partial_before=reef_settings_profiles();
    request("/api/v1/zones",HTTP_POST,profile(2,56),409);
    check(std::memcmp(&partial_before,&reef_settings_profiles(),sizeof(partial_before))==0,"legacy geometry cannot discard inactive zones");
    request("/api/v1/config",HTTP_POST,{{"accel","30"},{"dwell","0"}},200);
    check(reef_settings_profiles().profiles[1].zones.count==6 && reef_settings_profiles().profiles[1].active_mask==56,
      "legacy accel/dwell preserves inactive zones");
    emit("active_zones","/api/v1/zones");
    request("/api/v1/action",HTTP_POST,{{"cmd","start"}},200);
    float previous=controller.planner.commanded_deg;
    for(unsigned i=0;i<1000;++i){
        motor.now+=20;
        reef_profiles_service(&reef_settings_profiles(),&reef_settings_profile_runtime(),&controller,false,0);
        reef_controller_service(&controller);
        check(std::fabs(controller.planner.commanded_deg-previous)<2.0f,"profile transfer never jumps position");
        previous=controller.planner.commanded_deg;
    }
    check(controller.planner.commanded_deg>=0 && controller.planner.commanded_deg<=60,"night remains inside projected active span");
    emit("live","/api/v1/live");
    request("/api/v1/save",HTTP_POST,{},202);
    check(reef_settings_profiles().profiles[1].zones.count==6 && reef_settings_profiles().profiles[1].active_mask==56,"ordinary save preserves full profile and mask");
    request("/api/v1/action",HTTP_POST,{{"cmd","off"}},200);
    request("/api/v1/profiles/select",HTTP_POST,{{"id","1"}},202);
    check(!controller.armed,"profile select respects OFF");
    Form largest={{"enabled","1"},{"count","8"}};
    for(unsigned i=0;i<8;++i){largest["start"+std::to_string(i)]=std::to_string(i*180);largest["end"+std::to_string(i)]=std::to_string(((i+1)*180)%1440);largest["profile"+std::to_string(i)]=std::to_string(i%4+1);}
    request("/api/v1/schedule",HTTP_POST,largest,202);
    emit("maximum","/api/v1/profiles");
    check(reef_settings_save(),"flush profiles");
    check(reef_settings_begin(&motion),"reboot");
    check(reef_settings_profiles().schedule.count==8 && reef_settings_profiles().profiles[3].configured,"four profiles and eight intervals persisted");
    Form fractional=shared;fractional["plan_revision"]=std::to_string(reef_settings_profiles().plan_revision);
    fractional["boundary1"]="-40.123456";
    request("/api/v1/zone-plan",HTTP_POST,fractional,202);
    Form rounded=profile(1,7);rounded["boundary1"]="-40.123";
    rounded["plan_revision"]=std::to_string(reef_settings_profiles().plan_revision);
    request("/api/v1/profiles",HTTP_POST,rounded,202);
    check(reef_profile_uses_plan(&reef_settings_profiles().profiles[0],&reef_settings_profiles().zone_plan),"JSON rounded geometry restored to exact canonical projection");
    std::fprintf(stderr,"PASS: real profile/schedule HTTP routes, JSON, atomic rejection, legacy guards, no implicit start, bounded transit and persistence\n");
}
