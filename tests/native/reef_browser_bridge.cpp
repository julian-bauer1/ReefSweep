// Test-only stdin/stdout transport for the real production HTTP handlers.
// No network or motor hardware; web UI -> local HTTP proxy -> these handlers.
#include <time.h>
#include <iostream>
#include <map>
#include <string>
#include <cstdlib>
static time_t test_epoch=0;
static time_t reef_test_time(time_t *value){if(value)*value=test_epoch;return test_epoch;}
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
struct Sim {uint32_t now=0;unsigned arms=0;};
static uint32_t ticks(void *p){return static_cast<Sim*>(p)->now;}
static bool init(void*){return true;}
static bool arm(void *p,float){++static_cast<Sim*>(p)->arms;return true;}
static void write(void*,float){}
static void hold(void*){}
static void release(void*){}
static std::string decode(const std::string &s){
    std::string out;
    for(size_t i=0;i<s.size();++i){
        if(s[i]=='+')out+=' ';
        else if(s[i]=='%' && i+2<s.size()){
            const std::string hex=s.substr(i+1,2);char *end=nullptr;
            const long v=strtol(hex.c_str(),&end,16);
            if(end==hex.c_str()+2){out+=(char)v;i+=2;}else out+=s[i];
        }else out+=s[i];
    }
    return out;
}
int main(){
    Sim sim;ReefController app={};
    const auto boot=[&](){
        ReefMotionConfig motion={};
        if(!reef_settings_begin(&motion))return false;
        ReefMotor motor={init,arm,write,hold,release,&sim,nullptr,nullptr,nullptr,nullptr};
        ReefClock clock={ticks,&sim};
        if(!reef_controller_initialize(&app,&motion,clock,motor) ||
           !reef_controller_set_zones(&app,reef_settings_zones()))return false;
        reef_profiles_service(&reef_settings_profiles(),&reef_settings_profile_runtime(),&app,false,0);
        reef_network_begin(&app);return true;
    };
    if(!boot())return 2;
    std::string line;
    while(std::getline(std::cin,line)){
        if(line=="REBOOT"){
            std::cout<<(boot()?"200\t{\"ok\":true}":"500\t{\"ok\":false}")<<std::endl;
            continue;
        }
        const size_t a=line.find('\t'),b=line.find('\t',a==std::string::npos?0:a+1);
        if(a==std::string::npos || b==std::string::npos){std::cout<<"400\t{\"ok\":false}"<<std::endl;continue;}
        const std::string method=line.substr(0,a),path=line.substr(a+1,b-a-1),query=line.substr(b+1);
        std::map<std::string,std::string> args;
        for(size_t pos=0;pos<query.size();){
            const size_t end=query.find('&',pos);
            const std::string pair=query.substr(pos,end==std::string::npos?end:end-pos);
            const size_t eq=pair.find('=');
            args[decode(pair.substr(0,eq))]=eq==std::string::npos?"":decode(pair.substr(eq+1));
            if(end==std::string::npos)break;
            pos=end+1;
        }
        server.request(path.c_str(),method=="POST"?HTTP_POST:HTTP_GET,args);
        std::cout<<server.response_code<<'\t'<<server.response_body<<std::endl;
        reef_settings_service(true);
    }
}
