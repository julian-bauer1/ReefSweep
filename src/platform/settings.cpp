#include "settings.h"
#include "../board/board_profile.h"
#include <Arduino.h>
#include <math.h>
#include <stddef.h>
#include <string.h>
#if defined(REEFSWEEP_BOARD_D1_MINI)
#include <EEPROM.h>
#endif

namespace {
constexpr uint32_t MAGIC=0x52535732UL; /* RSW2: one intentionally new format */
constexpr uint16_t VERSION=1U;
constexpr size_t EEPROM_BYTES=2048U;
constexpr size_t PROFILE_OFFSET=512U;
constexpr uint32_t PROFILE_MAGIC=0x52535031UL;
constexpr uint16_t PROFILE_VERSION=3U;
constexpr size_t LEGACY_PROFILE_BACKUP_OFFSET=1408U; /* 640-byte v2 backup */
struct Persisted {
    uint32_t magic;
    uint16_t version;
    uint16_t reserved;
    ReefMotionConfig motion;
    ReefZoneConfig zones;
    float center_trim_deg;
    float last_commanded_deg;
    uint8_t auto_resume;
    char wifi_ssid[33];
    char wifi_pass[65];
    uint8_t reserved_device_data[17]; /* preserve existing M6 EEPROM record layout */
    uint32_t crc;
};
static_assert(sizeof(Persisted)<=EEPROM_BYTES,"ReefSweep EEPROM record too large");
/* Exact v1 layout (releases 023/024). Never modify these migration types. */
struct LegacyRotationProfileV1 {
    uint8_t configured;
    uint8_t active_mask;
    char name[REEF_PROFILE_NAME_BYTES];
    ReefMotionConfig motion;
    ReefZoneConfig zones;
};
struct LegacyProfileSetV1 {
    LegacyRotationProfileV1 profiles[REEF_MAX_PROFILES];
    ReefDailySchedule schedule;
    uint8_t selected_profile;
};
struct LegacyProfilePersistedV1 {
    uint32_t magic;
    uint16_t version;
    uint16_t reserved;
    LegacyProfileSetV1 config;
    uint32_t crc;
};
static_assert(sizeof(LegacyRotationProfileV1)==136U,"v1 profile migration layout changed");
static_assert(offsetof(LegacyRotationProfileV1,motion)==36U,"v1 motion offset changed");
static_assert(sizeof(LegacyProfilePersistedV1)==608U,"v1 profile bank layout changed");
/* Exact release-025 (v2) disk layout. ReefRotationProfile itself is unchanged. */
struct LegacyProfileSetV2 {
    ReefRotationProfile profiles[REEF_MAX_PROFILES];
    ReefDailySchedule schedule;
    uint8_t selected_profile;
};
struct LegacyProfilePersistedV2 {
    uint32_t magic;
    uint16_t version;
    uint16_t reserved;
    LegacyProfileSetV2 config;
    uint32_t crc;
};
static_assert(sizeof(LegacyProfilePersistedV2)==640U,"v2 bank migration layout changed");
struct ProfilePersisted {
    uint32_t magic;
    uint16_t version;
    uint16_t reserved;
    ReefProfileSet config;
    uint32_t crc;
};
static_assert(sizeof(Persisted)<=PROFILE_OFFSET,"Legacy settings overlap profiles");
static_assert(PROFILE_OFFSET+sizeof(ProfilePersisted)<=LEGACY_PROFILE_BACKUP_OFFSET,"Profile bank overlaps migration backup");
static_assert(LEGACY_PROFILE_BACKUP_OFFSET+sizeof(LegacyProfilePersistedV2)<=EEPROM_BYTES,"Migration backup too large");
Persisted stored={};
ProfilePersisted profile_stored={};
ReefProfileRuntime profile_runtime={};
ReefServiceConfig service_runtime=reef_service_defaults();

uint16_t service_read16(const uint8_t *v, unsigned i) {
    return (uint16_t)((unsigned)v[i] | ((unsigned)v[i+1] << 8));
}
void service_write16(uint8_t *v, unsigned i, uint16_t n) {
    v[i]=(uint8_t)n; v[i+1]=(uint8_t)(n >> 8);
}
void service_encode(uint8_t *v, const ReefServiceConfig &c) {
    memset(v,0,17);
    v[0]=0xE1U; v[1]=2U;
    v[2]=c.auto_home?1U:0U;
    v[3]=c.home_direction>0?1U:0U;
    service_write16(v,4,c.home_pps);
    service_write16(v,6,c.motor_current_ma);
    service_write16(v,8,c.steps_per_rev);
    service_write16(v,10,c.home_max_steps);
    v[12]=c.sg_threshold;
    service_write16(v,13,c.travel_deg);
}
ReefServiceConfig service_decode(const uint8_t *v) {
    if (v[0]!=0xE1U || (v[1]!=1U && v[1]!=2U)) return reef_service_defaults();
    ReefServiceConfig c={v[2]!=0U,v[3]!=0U?int8_t(1):int8_t(-1),
        service_read16(v,4),service_read16(v,6),service_read16(v,8),
        service_read16(v,10),v[12],
        v[1]>=2U ? service_read16(v,13) : uint16_t(180U)};
    // Older images used 0 as the default and therefore blocked SmartCalibration.
    // Upgrade that legacy value in RAM to the current usable default.
    if (c.sg_threshold==0U) c.sg_threshold=reef_service_defaults().sg_threshold;
    return reef_service_valid(c) ? c : reef_service_defaults();
}
bool ready=false;
bool pending=false;
bool failed=false;
uint32_t request_time_ms=0;

uint32_t checksum(const uint8_t *bytes,size_t count) {
    uint32_t crc=0xFFFFFFFFU;
    for(size_t i=0;i<count;++i) {
        crc^=bytes[i];
        for(unsigned j=0;j<8;++j) crc=(crc>>1U)^((crc&1U)?0xEDB88320U:0U);
    }
    return ~crc;
}
bool profile_record_valid(const ProfilePersisted &p) {
    return p.magic==PROFILE_MAGIC && p.version==PROFILE_VERSION &&
        reef_profiles_valid(&p.config,stored.motion.safety_min_deg,stored.motion.safety_max_deg) &&
        p.crc==checksum(reinterpret_cast<const uint8_t*>(&p),offsetof(ProfilePersisted,crc));
}
bool migrate_profiles_v1(const LegacyProfilePersistedV1 &old) {
    if (old.magic!=PROFILE_MAGIC || old.version!=1U ||
        old.crc!=checksum(reinterpret_cast<const uint8_t*>(&old),offsetof(LegacyProfilePersistedV1,crc))) return false;
    /* Boot-only migration: build directly into RAM, before any controller runs.
     * The caller resets defaults on validation failure. No extra permanent bank. */
    ProfilePersisted &next=profile_stored;
    memset(&next,0,sizeof(next));
    next.magic=PROFILE_MAGIC;next.version=PROFILE_VERSION;
    next.config.selected_profile=old.config.selected_profile;
    next.config.schedule=old.config.schedule;
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i) {
        const LegacyRotationProfileV1 &src=old.config.profiles[i];
        ReefRotationProfile &dst=next.config.profiles[i];
        dst.configured=src.configured;dst.active_mask=src.active_mask;
        memcpy(dst.name,src.name,sizeof(dst.name));
        dst.motion=src.motion;dst.zones=src.zones;
        dst.motion.speed_deg_s=dst.zones.speed_deg_s[0];
        /* No user-selected icons existed in v1: migrate to neutral waves. */
    }
    if (!reef_profiles_migrate_shared(&next.config,stored.motion.safety_min_deg,stored.motion.safety_max_deg)) return false;
    if (next.config.review_mask) stored.auto_resume=0U;
#if defined(REEFSWEEP_BOARD_D1_MINI)
    EEPROM.put(LEGACY_PROFILE_BACKUP_OFFSET,old);
#endif
    return true;
}
bool migrate_profiles_v2(const LegacyProfilePersistedV2 &old) {
    if (old.magic!=PROFILE_MAGIC || old.version!=2U ||
        old.crc!=checksum(reinterpret_cast<const uint8_t*>(&old),offsetof(LegacyProfilePersistedV2,crc))) return false;
    memset(&profile_stored,0,sizeof(profile_stored));
    profile_stored.magic=PROFILE_MAGIC;profile_stored.version=PROFILE_VERSION;
    ReefProfileSet &next=profile_stored.config;
    memcpy(next.profiles,old.config.profiles,sizeof(next.profiles));
    next.schedule=old.config.schedule;next.selected_profile=old.config.selected_profile;
    if (!reef_profiles_migrate_shared(&next,stored.motion.safety_min_deg,stored.motion.safety_max_deg)) return false;
    if (next.review_mask) stored.auto_resume=0U;
#if defined(REEFSWEEP_BOARD_D1_MINI)
    EEPROM.put(LEGACY_PROFILE_BACKUP_OFFSET,old);
#endif
    return true;
}
void reset_profile_defaults() {
    memset(&profile_stored,0,sizeof(profile_stored));
    profile_stored.magic=PROFILE_MAGIC;profile_stored.version=PROFILE_VERSION;
    reef_profiles_defaults(&profile_stored.config,&stored.motion,&stored.zones);
}
bool well_terminated(const char *value,size_t capacity) {
    return memchr(value,0,capacity)!=nullptr;
}
bool valid(const Persisted &p) {
    return p.magic==MAGIC && p.version==VERSION &&
        well_terminated(p.wifi_ssid,sizeof(p.wifi_ssid)) &&
        well_terminated(p.wifi_pass,sizeof(p.wifi_pass)) &&
        reef_motion_config_valid(&p.motion) &&
        reef_zones_valid(&p.zones,&p.motion) &&
        isfinite(p.center_trim_deg) && fabsf(p.center_trim_deg)<=8.0f &&
        isfinite(p.last_commanded_deg) &&
        p.last_commanded_deg>=p.motion.safety_min_deg &&
        p.last_commanded_deg<=p.motion.safety_max_deg &&
        p.auto_resume<=1U &&
        p.crc==checksum(reinterpret_cast<const uint8_t*>(&p),offsetof(Persisted,crc));
}
void reset_defaults() {
    memset(&stored,0,sizeof(stored));
    stored.magic=MAGIC;stored.version=VERSION;
    stored.motion=reef_motion_default_config();
    stored.zones=reef_zones_single(stored.motion.speed_deg_s);
    stored.last_commanded_deg=0;
    stored.auto_resume=0;
}
}

bool reef_settings_begin(ReefMotionConfig *loaded) {
    if(loaded==nullptr) return false;
#if defined(REEFSWEEP_BOARD_D1_MINI)
    EEPROM.begin(EEPROM_BYTES);
    ready=EEPROM.length()>=EEPROM_BYTES;
    if(!ready) return false;
    Persisted disk={};EEPROM.get(0,disk);
    if(valid(disk)) stored=disk;
    else {
        reset_defaults();
        reset_profile_defaults();
        if(!reef_settings_save()) return false;
        Serial.println("Settings: new schema initialized. Prior prototype config not imported.");
    }
#else
    ready=true;reset_defaults();reset_profile_defaults();
#endif
#if defined(REEFSWEEP_BOARD_D1_MINI)
    static union {
        ProfilePersisted current;
        LegacyProfilePersistedV1 legacy;
        LegacyProfilePersistedV2 legacy_v2;
    } profile_disk;
    EEPROM.get(PROFILE_OFFSET,profile_disk.current);
    if (profile_record_valid(profile_disk.current)) profile_stored=profile_disk.current;
    else {
        EEPROM.get(PROFILE_OFFSET,profile_disk.legacy_v2);
        if (!migrate_profiles_v2(profile_disk.legacy_v2)) {
            EEPROM.get(PROFILE_OFFSET,profile_disk.legacy);
            if (!migrate_profiles_v1(profile_disk.legacy)) reset_profile_defaults();
        }
        if (!reef_settings_save()) return false;
    }
#endif
    reef_profiles_runtime_initialize(&profile_runtime);
    pending=false;failed=false;
    service_runtime=service_decode(stored.reserved_device_data);
#if defined(REEFSWEEP_MOTOR_TMC2209)
    // Keep an explicitly stored, smaller service envelope. Migrate only the
    // old implicit default and never expand the actual profile endpoints.
    if(service_runtime.travel_deg==325 &&
       (stored.motion.safety_min_deg!=-157.5f || stored.motion.safety_max_deg!=157.5f)){
        if(!reef_settings_apply_stepper_travel_bounds(-157.5f,157.5f))return false;
    }
#endif
    *loaded=stored.motion;
    return true;
}
bool reef_settings_set_runtime(const ReefMotionConfig *motion,const ReefZoneConfig *zones,float trim) {
    if(motion==nullptr||zones==nullptr||!reef_motion_config_valid(motion)||
       !reef_zones_valid(zones,motion)||!isfinite(trim)||fabsf(trim)>8.0f) return false;
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if (motion->safety_min_deg < reef_service_axis_min_deg(service_runtime) ||
        motion->safety_max_deg > reef_service_axis_max_deg(service_runtime)) return false;
#else
    if (motion->safety_min_deg+trim < -90.0f ||
        motion->safety_max_deg+trim > 90.0f) return false;
#endif
    stored.motion=*motion;
    stored.zones=*zones;
    stored.center_trim_deg=trim;
    if(stored.last_commanded_deg<motion->safety_min_deg) stored.last_commanded_deg=motion->safety_min_deg;
    if(stored.last_commanded_deg>motion->safety_max_deg) stored.last_commanded_deg=motion->safety_max_deg;
    return true;
}
const ReefZoneConfig *reef_settings_zones(void){return &stored.zones;}
float reef_settings_center_trim_deg(void){return stored.center_trim_deg;}
bool reef_settings_save(void){
    if(!ready) return false;
    stored.crc=checksum(reinterpret_cast<const uint8_t*>(&stored),offsetof(Persisted,crc));
#if defined(REEFSWEEP_BOARD_D1_MINI)
    profile_stored.crc=checksum(reinterpret_cast<const uint8_t*>(&profile_stored),offsetof(ProfilePersisted,crc));
    EEPROM.put(0,stored);
    EEPROM.put(PROFILE_OFFSET,profile_stored);
    const bool ok=EEPROM.commit();
#else
    const bool ok=true;
#endif
    if(ok){pending=false;failed=false;}else failed=true;
    return ok;
}
bool reef_settings_set_wifi(const char *ssid,const char *pass){
    if(ssid==nullptr||pass==nullptr) return false;
    const size_t n=strlen(ssid),m=strlen(pass);
    if(n==0||n>32||m>64||(m>0&&m<8)) return false;
    Persisted previous=stored;
    memset(stored.wifi_ssid,0,sizeof(stored.wifi_ssid));
    memset(stored.wifi_pass,0,sizeof(stored.wifi_pass));
    memcpy(stored.wifi_ssid,ssid,n);memcpy(stored.wifi_pass,pass,m);
    if(reef_settings_save()) return true;
    stored=previous;return false;
}
bool reef_settings_clear_wifi(void){
    Persisted previous=stored;
    memset(stored.wifi_ssid,0,sizeof(stored.wifi_ssid));
    memset(stored.wifi_pass,0,sizeof(stored.wifi_pass));
    if(reef_settings_save()) return true;
    stored=previous;return false;
}
const char *reef_settings_wifi_ssid(void){return stored.wifi_ssid;}
const char *reef_settings_wifi_pass(void){return stored.wifi_pass;}
bool reef_settings_has_wifi(void){return stored.wifi_ssid[0]!=0;}
bool reef_settings_autostart(void){return stored.auto_resume==1U;}
float reef_settings_last_commanded_deg(void){return stored.last_commanded_deg;}
void reef_settings_set_autostart(bool enabled){stored.auto_resume=enabled?1U:0U;}
void reef_settings_set_last_commanded_deg(float deg){
    if(isfinite(deg)&&deg>=stored.motion.safety_min_deg&&deg<=stored.motion.safety_max_deg)
        stored.last_commanded_deg=deg;
}
bool reef_settings_request_save(void){
    pending=true;failed=false;request_time_ms=millis();return true;
}
void reef_settings_service(bool suitable_moment){
    if(pending&&(suitable_moment||(uint32_t)(millis()-request_time_ms)>15000U))
        if(!reef_settings_save()) pending=false;
}
bool reef_settings_save_pending(void){return pending;}
bool reef_settings_save_failed(void){return failed;}

const ReefServiceConfig &reef_settings_service_config(void) {return service_runtime;}
bool reef_settings_apply_service(const ReefServiceConfig &next) {
    if (!reef_service_valid(next)) return false;
    service_runtime=next;
    return true;
}

bool reef_settings_apply_stepper_travel_bounds(float lo,float hi) {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if (!isfinite(lo) || !isfinite(hi) || lo>=hi ||
        !reef_zone_plan_valid(&profile_stored.config.zone_plan,lo,hi) ||
        stored.motion.left_deg<lo || stored.motion.right_deg>hi ||
        stored.last_commanded_deg<lo || stored.last_commanded_deg>hi) return false;
    ReefMotionConfig motion_candidate=stored.motion;
    motion_candidate.safety_min_deg=lo;motion_candidate.safety_max_deg=hi;
    if (!reef_motion_config_valid(&motion_candidate) ||
        !reef_zones_valid(&stored.zones,&motion_candidate)) return false;
    ReefProfileSet profiles_candidate=profile_stored.config;
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i) {
        profiles_candidate.profiles[i].motion.safety_min_deg=lo;
        profiles_candidate.profiles[i].motion.safety_max_deg=hi;
    }
    if (!reef_profiles_valid(&profiles_candidate,lo,hi)) return false;
    stored.motion=motion_candidate;
    profile_stored.config=profiles_candidate;
    reef_profiles_changed(&profile_runtime);
    return true;
#else
    (void)lo;(void)hi;return false;
#endif
}
bool reef_settings_save_service(void) {
    if (!ready || !reef_service_valid(service_runtime)) return false;
    uint8_t prev[17];
    memcpy(prev,stored.reserved_device_data,sizeof(prev));
    service_encode(stored.reserved_device_data,service_runtime);
    if (reef_settings_save()) return true;
    memcpy(stored.reserved_device_data,prev,sizeof(prev));
    return false;
}

const ReefProfileSet &reef_settings_profiles(void) {return profile_stored.config;}
ReefProfileRuntime &reef_settings_profile_runtime(void) {return profile_runtime;}
bool reef_settings_set_profiles(const ReefProfileSet &next) {
    if (!reef_profiles_valid(&next,stored.motion.safety_min_deg,stored.motion.safety_max_deg))
        return false;
    profile_stored.config=next;
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i)
        profile_stored.config.profiles[i].motion.speed_deg_s=next.profiles[i].zones.speed_deg_s[0];
    reef_profiles_changed(&profile_runtime);
    reef_settings_request_save();
    return true;
}
bool reef_settings_capture_profile(const ReefController &app) {
    if (app.mode==REEF_MODE_CALIBRATION || !reef_settings_profile_geometry_editable()) return false;
    unsigned id=profile_runtime.active_profile;
    if (id<1U || id>REEF_MAX_PROFILES) return false;
    ReefRotationProfile &p=profile_stored.config.profiles[id-1U];
    ReefRotationProfile candidate=p;
    candidate.motion=app.planner.config;candidate.zones=app.planner.zones;
    if (!reef_profile_uses_plan(&candidate,&profile_stored.config.zone_plan)) return false;
    p.motion=app.planner.config;p.zones=app.planner.zones;
    p.motion.speed_deg_s=p.zones.speed_deg_s[0];
    p.active_mask=(uint8_t)((1U<<p.zones.count)-1U);
    p.configured=1U;
    reef_profiles_changed(&profile_runtime);
    return true;
}
void reef_settings_reconcile_calibration(const ReefController &app) {
    (void)reef_settings_set_runtime(&app.planner.config,&app.planner.zones,app.center_trim_deg);
    ReefProfileSet &set=profile_stored.config;
    const unsigned active=profile_runtime.active_profile>=1U &&
        profile_runtime.active_profile<=REEF_MAX_PROFILES?profile_runtime.active_profile:1U;
    const float lo=app.planner.config.safety_min_deg,hi=app.planner.config.safety_max_deg;
    if (!reef_zone_plan_valid(&set.zone_plan,lo,hi)) {
        /* Tighter calibration invalidates the old spatial plan. Use the new
         * calibrated sweep for every slot, with explicit review on other slots. */
        ReefRotationProfile &p=set.profiles[active-1U];
        p.configured=1U;p.motion=app.planner.config;p.zones=app.planner.zones;
        p.active_mask=(uint8_t)((1U<<p.zones.count)-1U);
        set.selected_profile=(uint8_t)active;set.schedule.enabled=0U;
        ReefZonePlan plan;reef_zone_plan_from_profile(&plan,&p);
        /* Avoid silently enabling arbitrary zones on removed layouts. */
        for (unsigned i=0;i<REEF_MAX_PROFILES;++i) {
            if (i+1U!=active && set.profiles[i].configured)
                set.review_mask|=(uint8_t)(1U<<i);
            set.profiles[i].active_mask&=(uint8_t)((1U<<plan.count)-1U);
            if (!set.profiles[i].active_mask) set.profiles[i].active_mask=1U;
        }
        (void)reef_profiles_change_plan(&set,&plan,lo,hi);
    }
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i) {
        set.profiles[i].motion.safety_min_deg=lo;
        set.profiles[i].motion.safety_max_deg=hi;
    }
    set.review_mask&=(uint8_t)~(1U<<(active-1U));
    set.selected_profile=(uint8_t)active;set.schedule.enabled=0U;
    reef_profiles_changed(&profile_runtime);
    reef_settings_request_save();
}

bool reef_settings_capture_profile_parameters(const ReefController &app) {
    if (app.mode==REEF_MODE_CALIBRATION || profile_runtime.pending_profile ||
        profile_runtime.active_profile<1U || profile_runtime.active_profile>REEF_MAX_PROFILES) return false;
    ReefRotationProfile &p=profile_stored.config.profiles[profile_runtime.active_profile-1U];
    p.motion.accel_deg_s2=app.planner.config.accel_deg_s2;
    p.motion.dwell_ms=app.planner.config.dwell_ms;
    reef_profiles_changed(&profile_runtime);
    return true;
}

bool reef_settings_profile_geometry_editable(void) {
    if (profile_stored.config.schedule.enabled || profile_runtime.pending_profile ||
        profile_runtime.active_profile<1U || profile_runtime.active_profile>REEF_MAX_PROFILES) return false;
    const ReefRotationProfile &p=profile_stored.config.profiles[profile_runtime.active_profile-1U];
    return p.configured && p.zones.count>=1U && p.zones.count<=REEF_MAX_ZONES &&
        p.active_mask==(uint8_t)((1U<<p.zones.count)-1U);
}

// Dedicated record in the gap before the profile bank. No absolute position.
namespace {
struct SpanRecord { uint32_t magic; uint16_t span, steps; uint32_t crc; };
constexpr unsigned spanOffset=480;
static_assert(sizeof(Persisted)<=spanOffset && spanOffset+sizeof(SpanRecord)<=PROFILE_OFFSET,
              "SG calibration record overlaps other settings");
}
uint16_t reef_saved_span(){
#if defined(REEFSWEEP_BOARD_D1_MINI)
    if(!ready)return 0;
    SpanRecord data{};
    EEPROM.get(spanOffset,data);
    if(data.magic==0x53473135U && data.steps==3200 && data.span>=2760 && data.span<=3096 &&
       data.crc==checksum(reinterpret_cast<const uint8_t*>(&data),offsetof(SpanRecord,crc)))return data.span;
#endif
    return 0;
}
bool reef_save_span(uint16_t n){
#if defined(REEFSWEEP_BOARD_D1_MINI)
    if(!ready || n<2760 || n>3096)return false;
    if(reef_saved_span()==n)return true;
    SpanRecord data{0x53473135U,n,3200,0},before{};
    data.crc=checksum(reinterpret_cast<const uint8_t*>(&data),offsetof(SpanRecord,crc));
    EEPROM.get(spanOffset,before);
    EEPROM.put(spanOffset,data);
    if(EEPROM.commit())return true;
    EEPROM.put(spanOffset,before);
#else
    (void)n;
#endif
    return false;
}
