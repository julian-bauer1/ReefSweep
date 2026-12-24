#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define REEFSWEEP_BOARD_D1_MINI 1
#include "../../src/platform/settings.cpp"
HardwareSerial Serial;
EEPROMClass EEPROM;
static void ck(bool x,const char *m){if(!x){fprintf(stderr,"FAIL: %s\n",m);exit(1);}}
int main(){
 /* Seed precisely the OLD record, no profile extension, as found after upgrade. */
 Persisted legacy={};legacy.magic=MAGIC;legacy.version=VERSION;
 legacy.motion=reef_motion_default_config();legacy.motion.left_deg=-60;legacy.motion.right_deg=60;
 legacy.zones=reef_zones_single(9);legacy.motion.speed_deg_s=9;
 legacy.zones.count=2;legacy.zones.boundary_deg[0]=0;legacy.zones.speed_deg_s[1]=7;
 legacy.center_trim_deg=0;legacy.last_commanded_deg=37;legacy.auto_resume=1;
 strcpy(legacy.wifi_ssid,"Known WLAN");strcpy(legacy.wifi_pass,"KeptPassword123");
 ReefServiceConfig service=reef_service_defaults();service.sg_threshold=42;service_encode(legacy.reserved_device_data,service);
 legacy.crc=checksum(reinterpret_cast<const uint8_t*>(&legacy),offsetof(Persisted,crc));
 EEPROM.seed(&legacy,sizeof(legacy));
 ReefMotionConfig motion={};ck(reef_settings_begin(&motion),"migrate legacy record");
 ck(strcmp(reef_settings_wifi_ssid(),"Known WLAN")==0 && strcmp(reef_settings_wifi_pass(),"KeptPassword123")==0,"migration preserves credentials");
 ck(reef_settings_service_config().sg_threshold==42,"migration preserves service data");
 ck(reef_settings_autostart()&&reef_settings_last_commanded_deg()==37,"migration preserves boot choice and position");
 ck(motion.left_deg==-60&&motion.right_deg==60,"migration preserves range");
 const ReefProfileSet &initial=reef_settings_profiles();
 ck(initial.selected_profile==1 && !initial.schedule.enabled && initial.schedule.count==0,"schedule initially disabled");
 ck(initial.profiles[0].configured && initial.profiles[0].zones.count==2&&initial.profiles[0].zones.speed_deg_s[1]==7,"existing geometry cloned");
 ck(!initial.profiles[1].configured&&!initial.profiles[2].configured&&!initial.profiles[3].configured,"only first slot configured");
 ReefProfileSet next=initial;next.profiles[1]=next.profiles[0];strcpy(next.profiles[1].name,"Nacht");next.profiles[1].active_mask=2;
 next.profiles[1].icon_id=6;
 ReefZonePlan shared=next.zone_plan;shared.icon_ids[1]=7;
 ck(reef_profiles_change_plan(&next,&shared,-90,90),"shared symbols update all profiles");
 next.schedule.enabled=1;next.schedule.count=2;
 next.schedule.entries[0]={480,1200,1};next.schedule.entries[1]={1200,480,2};
 const unsigned before=EEPROM.commitCount();
 ck(reef_settings_set_profiles(next)&&reef_settings_save_pending(),"valid mutation queued");
 ck(EEPROM.commitCount()==before,"configuration not synchronously flashed");
 ck(reef_settings_save(),"persist profiles");
 ck(reef_settings_begin(&motion),"reboot profiles");
 ck(reef_settings_profiles().profiles[1].active_mask==2 && reef_settings_profiles().schedule.enabled,"profile/schedule survive reboot");
 ck(strcmp(reef_settings_wifi_ssid(),"Known WLAN")==0,"new bank saves keep WiFi");
 ck(reef_settings_profiles().profiles[1].icon_id==6 && reef_settings_profiles().profiles[1].zone_icon_ids[1]==7,"symbols survive reboot");
 next=reef_settings_profiles();next.profiles[1].active_mask=0;
 ck(!reef_settings_set_profiles(next),"invalid write rejected");
 ck(reef_settings_profiles().profiles[1].active_mask==2,"rejected write atomic");
 next=reef_settings_profiles();strcpy(next.profiles[1].name,"Unsaved");
 ck(reef_settings_set_profiles(next),"RAM update");
 ck(reef_settings_begin(&motion),"power loss before deferred save");
 ck(strcmp(reef_settings_profiles().profiles[1].name,"Nacht")==0,"uncommitted state not falsely durable");
 next=reef_settings_profiles();strcpy(next.profiles[1].name,"Failed save");
 ck(reef_settings_set_profiles(next),"queue failed mutation");EEPROM.setCommitResult(false);
 reef_settings_service(true);ck(reef_settings_save_failed()&&!reef_settings_save_pending(),"save failure exposed");
 EEPROM.setCommitResult(true);ck(reef_settings_begin(&motion),"reboot after failed write");
 ck(strcmp(reef_settings_profiles().profiles[1].name,"Nacht")==0,"failed commit retains flash");
 /* Recreate the exact v1 profile bank used by releases 023 and 024. */
 LegacyProfilePersistedV1 v1={};v1.magic=PROFILE_MAGIC;v1.version=1;
 const ReefProfileSet &old_set=reef_settings_profiles();
 v1.config.selected_profile=2;v1.config.schedule=old_set.schedule;
 for(unsigned i=0;i<REEF_MAX_PROFILES;++i){
  const ReefRotationProfile &src=old_set.profiles[i];LegacyRotationProfileV1 &dst=v1.config.profiles[i];
  dst.configured=src.configured;dst.active_mask=src.active_mask;
  memcpy(dst.name,src.name,sizeof(dst.name));dst.motion=src.motion;dst.zones=src.zones;
 }
 v1.config.profiles[1].active_mask=15;v1.config.profiles[1].zones.count=4;
 for(unsigned i=0;i<4;++i){
  v1.config.profiles[1].zones.speed_deg_s[i]=(float)(2+4*i);
  if(i<3)v1.config.profiles[1].zones.boundary_deg[i]=-30.0f+30.0f*(float)i;
 }
 v1.crc=checksum(reinterpret_cast<const uint8_t*>(&v1),offsetof(LegacyProfilePersistedV1,crc));
 EEPROM.put(PROFILE_OFFSET,v1);ck(EEPROM.commit(),"seed v1 profile record");
 EEPROM.setCommitResult(false);ck(!reef_settings_begin(&motion),"failed migration commit is not reported successful");
 EEPROM.setCommitResult(true);ck(reef_settings_begin(&motion),"retry migration from intact v1 flash");
 ck(profile_stored.version==3 && reef_settings_profiles().selected_profile==2,"schema and selection migrated");
 ck(!reef_settings_profiles().schedule.enabled && reef_settings_profiles().schedule.count==2,"different old layouts pause but retain schedule draft");
 ck(reef_settings_profiles().review_mask==1 && !reef_settings_autostart(),"changed profile requires review and startup disabled");
 LegacyProfilePersistedV1 backup={};EEPROM.get(LEGACY_PROFILE_BACKUP_OFFSET,backup);
 ck(memcmp(&backup,&v1,sizeof(v1))==0,"exact old v1 bank backed up before migration");
 ck(reef_settings_profiles().schedule.entries[1].start_minute==1200 &&
    reef_settings_profiles().schedule.entries[1].end_minute==480,"overnight window retained");
 const ReefRotationProfile &migrated=reef_settings_profiles().profiles[1];
 ck(strcmp(migrated.name,"Nacht")==0 && migrated.active_mask==15,"name and zone mask retained");
 for(unsigned i=0;i<4;++i)ck(migrated.zones.speed_deg_s[i]==(float)(2+4*i),"all four v1 speeds retained");
 ck(migrated.icon_id==0,"v1 receives neutral profile symbol");
 for(unsigned i=0;i<REEF_MAX_ZONES;++i)ck(migrated.zone_icon_ids[i]==0,"v1 receives neutral zone symbols");
 ck(strcmp(reef_settings_wifi_ssid(),"Known WLAN")==0 && reef_settings_service_config().sg_threshold==42,"v1 upgrade keeps independent settings");
 ck(reef_settings_begin(&motion) && reef_settings_profiles().profiles[1].zones.count==4,"v2 bank survives next reboot");
 /* Exact release-025 bank, common layout: preserve all profile settings. */
 LegacyProfilePersistedV2 v2={};v2.magic=PROFILE_MAGIC;v2.version=2;
 v2.config.selected_profile=2;v2.config.schedule=reef_settings_profiles().schedule;
 v2.config.schedule.enabled=1;
 memcpy(v2.config.profiles,reef_settings_profiles().profiles,sizeof(v2.config.profiles));
 v2.crc=checksum(reinterpret_cast<const uint8_t*>(&v2),offsetof(LegacyProfilePersistedV2,crc));
 EEPROM.put(PROFILE_OFFSET,v2);ck(EEPROM.commit(),"seed exact v2 bank");
 ck(reef_settings_begin(&motion),"upgrade v2 identical layouts");
 ck(reef_settings_profiles().schedule.enabled && reef_settings_profiles().review_mask==0,"identical v2 layout retains enabled schedule");
 ck(reef_settings_profiles().profiles[0].zones.speed_deg_s[1]==7,"v2 independent speed preserved");
 ck(reef_settings_profiles().plan_revision==1,"new shared revision starts at one");
 LegacyProfilePersistedV2 backup2={};EEPROM.get(LEGACY_PROFILE_BACKUP_OFFSET,backup2);
 ck(memcmp(&backup2,&v2,sizeof(v2))==0,"exact original v2 bank retained");
 /* A second v2 upgrade with a different spatial layout is deliberately gated. */
 v2.config.profiles[0].motion.left_deg=-50;
 v2.crc=checksum(reinterpret_cast<const uint8_t*>(&v2),offsetof(LegacyProfilePersistedV2,crc));
 EEPROM.put(PROFILE_OFFSET,v2);ck(EEPROM.commit(),"seed differing v2 bank");
 ck(reef_settings_begin(&motion),"upgrade divergent v2 layout");
 ck(reef_settings_profiles().review_mask==1 && !reef_settings_profiles().schedule.enabled,"v2 review gate and schedule pause");
 ck(reef_settings_profiles().profiles[0].motion.left_deg==reef_settings_profiles().zone_plan.left_deg,"only one geometry after v2 upgrade");
 ck(reef_settings_begin(&motion) && reef_settings_profiles().review_mask==1,"review gate survives reboot");
 /* Calibration is still device-wide: tighter limits produce one common plan
  * and require review of the other configured profiles, not silent deletion. */
 profile_runtime.active_profile=2;
 ReefController calibrated={};calibrated.planner.config=motion;
 calibrated.planner.config.left_deg=-30;calibrated.planner.config.right_deg=30;
 calibrated.planner.config.safety_min_deg=-30;calibrated.planner.config.safety_max_deg=30;
 calibrated.planner.zones=reef_zones_single(12);
 reef_settings_reconcile_calibration(calibrated);
 const ReefProfileSet &calibrated_set=reef_settings_profiles();
 ck(reef_profiles_valid(&calibrated_set,-30,30),"calibrated shared bank valid");
 ck(calibrated_set.zone_plan.count==1 && calibrated_set.zone_plan.left_deg==-30 &&
    calibrated_set.zone_plan.right_deg==30,"calibration creates common safe geometry");
 ck(calibrated_set.profiles[0].configured && calibrated_set.review_mask==1 &&
    !calibrated_set.schedule.enabled && calibrated_set.schedule.count==2,"calibration retains blocked profile and schedule draft");
 for(unsigned i=0;i<REEF_MAX_PROFILES;++i){
  ck(reef_profile_uses_plan(&calibrated_set.profiles[i],&calibrated_set.zone_plan),"all slots share calibrated geometry");
  ck(calibrated_set.profiles[i].motion.safety_min_deg==-30,"all profiles use device safety limits");
 }
 const uint32_t calibrated_revision=calibrated_set.plan_revision;
 calibrated.planner.config.safety_min_deg=-60;calibrated.planner.config.safety_max_deg=60;
 reef_settings_reconcile_calibration(calibrated);
 ck(reef_settings_profiles().plan_revision==calibrated_revision &&
    reef_settings_profiles().zone_plan.left_deg==-30,"wider calibration preserves still-valid geometry");
 ck(reef_profiles_valid(&reef_settings_profiles(),-60,60),"retained plan valid within wider calibration");
 ck(reef_settings_save() && reef_settings_begin(&motion),"calibrated shared state persists");
 /* A corrupt extension must not destroy the independent validated legacy record. */
 ProfilePersisted broken;EEPROM.get(PROFILE_OFFSET,broken);broken.crc^=1;
 EEPROM.put(PROFILE_OFFSET,broken);ck(EEPROM.commit(),"inject bad profile CRC");
 ck(reef_settings_begin(&motion),"recover bad profile CRC");
 ck(strcmp(reef_settings_wifi_ssid(),"Known WLAN")==0&&reef_settings_profiles().profiles[0].configured&&!reef_settings_profiles().schedule.enabled,"bad extension safe fallback keeps WiFi");
 puts("PASS: v1/v2-to-v3 migration, shared plan, review gates, original-bank backup, independent speeds, reboot and failed commit recovery");
 return 0;
}
