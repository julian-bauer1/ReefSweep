#ifndef REEF_APP_PROFILES_H
#define REEF_APP_PROFILES_H
#include "reef_app/controller.h"
#ifdef __cplusplus
extern "C" {
#endif
#define REEF_MAX_PROFILES 4U
#define REEF_MAX_SCHEDULE_ENTRIES 8U
#define REEF_PROFILE_NAME_BYTES 33U
/* IDs: waves, sun, moon, leaf, drop, flow, fish, star. Visual only. */
#define REEF_PROFILE_ICON_COUNT 8U

typedef struct {
    uint8_t configured;
    uint8_t active_mask;
    uint8_t icon_id;
    uint8_t zone_icon_ids[REEF_MAX_ZONES];
    char name[REEF_PROFILE_NAME_BYTES];
    ReefMotionConfig motion;
    ReefZoneConfig zones;
} ReefRotationProfile;
typedef struct {
    uint16_t start_minute;
    uint16_t end_minute;
    uint8_t profile_id;
} ReefScheduleEntry;
typedef struct {
    uint8_t enabled;
    uint8_t count;
    ReefScheduleEntry entries[REEF_MAX_SCHEDULE_ENTRIES];
} ReefDailySchedule;
/* The only editable spatial layout. Profile geometry is a validated projection
 * retained for the controller and older read clients, never independent data. */
typedef struct {
    float left_deg;
    float right_deg;
    float boundary_deg[REEF_MAX_ZONES-1U];
    uint8_t count;
    uint8_t icon_ids[REEF_MAX_ZONES];
} ReefZonePlan;
typedef struct {
    ReefRotationProfile profiles[REEF_MAX_PROFILES];
    ReefDailySchedule schedule;
    uint8_t selected_profile;
    ReefZonePlan zone_plan;
    uint32_t plan_revision;
    uint8_t review_mask; /* Migrated profiles cannot run until explicitly reviewed. */
} ReefProfileSet;

typedef struct {
    uint8_t active_profile;
    uint8_t pending_profile;
    uint32_t revision;
    bool time_valid;
    int16_t local_minute;
    bool applied;
    bool observed;
    bool observed_armed;
    ReefMode observed_mode;
    ReefMotionConfig applied_motion;
    ReefZoneConfig applied_zones;
} ReefProfileRuntime;

void reef_zone_plan_from_profile(ReefZonePlan *plan,const ReefRotationProfile *profile);
bool reef_zone_plan_valid(const ReefZonePlan *plan,float safety_min,float safety_max);
bool reef_profile_uses_plan(const ReefRotationProfile *profile,const ReefZonePlan *plan);
/* Atomic: keeps existing per-zone parameters by zone number; new zones inactive.
 * Rejects removing the last active zone of ANY configured profile. */
bool reef_profiles_change_plan(ReefProfileSet *set,const ReefZonePlan *plan,
                               float safety_min,float safety_max);
/* Boot-only v1/v2 upgrade, selected profile defines the shared layout. */
bool reef_profiles_migrate_shared(ReefProfileSet *set,float safety_min,float safety_max);
void reef_profiles_defaults(ReefProfileSet *set,const ReefMotionConfig *motion,
                            const ReefZoneConfig *zones);
bool reef_profile_valid(const ReefRotationProfile *profile,
                        float safety_min,float safety_max);
bool reef_profile_mask_valid(uint8_t mask,uint8_t count);
bool reef_profile_effective(const ReefRotationProfile *profile,
                            float safety_min,float safety_max,
                            ReefMotionConfig *motion,ReefZoneConfig *zones);
bool reef_schedule_valid(const ReefDailySchedule *schedule,
                         const ReefProfileSet *set);
bool reef_profiles_valid(const ReefProfileSet *set,float safety_min,float safety_max);
uint8_t reef_schedule_profile_at(const ReefDailySchedule *schedule,uint16_t minute);
void reef_profiles_runtime_initialize(ReefProfileRuntime *runtime);
/* Call before the controller tick. Never arms/starts or interrupts manual/feed/calibration. */
void reef_profiles_service(const ReefProfileSet *set,ReefProfileRuntime *runtime,
                           ReefController *controller,bool time_valid,uint16_t minute);
void reef_profiles_changed(ReefProfileRuntime *runtime);
#ifdef __cplusplus
}
#endif
#endif
