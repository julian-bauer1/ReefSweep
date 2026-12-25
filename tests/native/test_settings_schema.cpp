/* M6 prerelease EEPROM schema: CRC, zones, Wi-Fi and cold reset. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define REEFSWEEP_BOARD_D1_MINI 1
#include "../../src/platform/settings.cpp"
HardwareSerial Serial;
EEPROMClass EEPROM;
static void ck(bool x,const char *m){if(!x){fprintf(stderr,"FAIL: %s\n",m);exit(1);}}
int main(){
 ReefMotionConfig m={};
 ck(reef_settings_begin(&m),"initialize fresh EEPROM");
 ck(!reef_saved_span() && !reef_save_span(2759) && !reef_save_span(3097),"reject invalid span");
 ck(reef_save_span(2938) && reef_saved_span()==2938,"save span");
 EEPROM.begin(2048); ck(reef_saved_span()==2938,"retain span");
 EEPROM.setCommitResult(false);ck(!reef_save_span(2936) && reef_saved_span()==2938,"rollback span");
 EEPROM.setCommitResult(true);
 SpanRecord bad={};EEPROM.get(spanOffset,bad);bad.span++;EEPROM.put(spanOffset,bad);
 ck(!reef_saved_span(),"bad span CRC"); EEPROM.begin(2048);
 ck(m.left_deg<0&&m.right_deg>0,"default motion valid");
 ck(reef_settings_zones()->count==1U,"one zone default");
 ck(reef_settings_set_wifi("Home 2.4", "PrivatePassword0123"),"persist WLAN");
 ReefZoneConfig z=reef_zones_single(12.0f);
 z.count=3U;z.boundary_deg[0]=-3.0f;z.boundary_deg[1]=3.0f;
 z.speed_deg_s[1]=14.0f;z.speed_deg_s[2]=16.0f;
 ck(reef_settings_set_runtime(&m,&z,0),"set zones");
 ck(reef_settings_save(),"commit zones");
 // Service settings use the M6 reserved bytes, never an incompatible schema.
 const ReefServiceConfig defaults=reef_settings_service_config();
 ck(!defaults.auto_home && defaults.sg_threshold==5U && defaults.home_pps==3200U &&
    defaults.travel_deg==180U,"safe service defaults");
 ck(reef_service_valid(defaults),"default service valid");
 ReefServiceConfig speed_limit=defaults; speed_limit.home_pps=6400U;
 ck(reef_service_valid(speed_limit),"6400 STEP/s homing accepted");
 speed_limit.home_pps=6401U;
 ck(!reef_service_valid(speed_limit),"homing speed above 6400 rejected");
 ReefServiceConfig advanced=defaults;
 advanced.sg_threshold=60U;advanced.home_pps=700U;advanced.travel_deg=270U;
 ck(reef_settings_apply_service(advanced),"apply runtime service");
 ck(reef_settings_save(),"ordinary save preserves old service bytes");
 ck(reef_settings_begin(&m),"reload after ordinary save");
 ck(reef_settings_service_config().sg_threshold==5U,"unsaved service not persisted");
 ck(reef_settings_apply_service(advanced),"apply service again");
 ck(reef_settings_save_service(),"explicit service save");
 ck(reef_settings_begin(&m),"reload after explicit service save");
 ck(reef_settings_service_config().sg_threshold==60U &&
    reef_settings_service_config().home_pps==700U &&
    reef_settings_service_config().travel_deg==270U,"persisted service survives reboot");
 Persisted old_image={};EEPROM.get(0,old_image);
 memset(old_image.reserved_device_data,'X',sizeof(old_image.reserved_device_data));
 old_image.crc=checksum(reinterpret_cast<const uint8_t*>(&old_image),offsetof(Persisted,crc));
 EEPROM.seed(&old_image,sizeof(old_image));
 ck(reef_settings_begin(&m),"reboot reads record");
 ck(reef_settings_zones()->count==3U,"zones survive");
 ck(strcmp(reef_settings_wifi_ssid(),"Home 2.4")==0,"wifi survives");
 Persisted broken={};EEPROM.get(0,broken);broken.crc^=1U;
 EEPROM.seed(&broken,sizeof(broken));
 ck(reef_settings_begin(&m),"bad crc recovers");
 ck(!reef_settings_has_wifi()&&reef_settings_zones()->count==1U,"bad config resets");
 puts("PASS: clean EEPROM schema CRC, zones and wifi persistence");
 return 0;
}
