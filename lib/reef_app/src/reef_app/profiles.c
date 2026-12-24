#include "reef_app/profiles.h"
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static bool name_valid(const char *name) {
    const char *end=(const char *)memchr(name,0,REEF_PROFILE_NAME_BYTES);
    if (!end || end==name) return false;
    bool nonblank=false;
    for (const unsigned char *p=(const unsigned char *)name; *p; ++p) {
        if (*p<32U || *p==127U) return false;
        if (*p!=' ') nonblank=true;
        /* UTF-8 validation prevents invalid names being emitted as JSON. */
        if (*p>=128U) {
            unsigned n; uint32_t code;
            if (*p>=0xC2U && *p<=0xDFU) {n=1U;code=*p&0x1FU;}
            else if (*p>=0xE0U && *p<=0xEFU) {n=2U;code=*p&0x0FU;}
            else if (*p>=0xF0U && *p<=0xF4U) {n=3U;code=*p&7U;}
            else return false;
            for (unsigned j=0;j<n;++j) {
                ++p;
                if ((const char *)p>=end || (*p&0xC0U)!=0x80U) return false;
                code=(code<<6U)|(*p&0x3FU);
            }
            if ((n==1U && code<0x80U) || (n==2U && code<0x800U) ||
                (n==3U && code<0x10000U) || code>0x10FFFFU ||
                (code>=0xD800U && code<=0xDFFFU)) return false;
        }
    }
    return nonblank;
}

bool reef_profile_mask_valid(uint8_t mask,uint8_t count) {
    if (count<1U || count>REEF_MAX_ZONES || mask==0U ||
        (mask & ~((1U<<count)-1U))!=0U) return false;
    unsigned m=mask;
    while (!(m&1U)) m>>=1U;
    return (m&(m+1U))==0U;
}

bool reef_profile_valid(const ReefRotationProfile *p,float lo,float hi) {
    if (!p || p->configured>1U || !isfinite(lo) || !isfinite(hi)) return false;
    if (p->icon_id>=REEF_PROFILE_ICON_COUNT) return false;
    for (unsigned i=0;i<REEF_MAX_ZONES;++i)
        if (p->zone_icon_ids[i]>=REEF_PROFILE_ICON_COUNT) return false;
    if (!p->configured) return name_valid(p->name);
    ReefMotionConfig m=p->motion;
    /* The legacy scalar is not an independent profile setting. */
    m.speed_deg_s=p->zones.speed_deg_s[0];
    m.safety_min_deg=lo;m.safety_max_deg=hi;
    return name_valid(p->name) && reef_motion_config_valid(&m) &&
        reef_zones_valid(&p->zones,&m) &&
        reef_profile_mask_valid(p->active_mask,p->zones.count);
}

bool reef_profile_effective(const ReefRotationProfile *p,float lo,float hi,
                            ReefMotionConfig *motion,ReefZoneConfig *zones) {
    if (!motion || !zones || !p || !p->configured || !reef_profile_valid(p,lo,hi))
        return false;
    unsigned first=0,last=p->zones.count-1U;
    while (!(p->active_mask&(1U<<first))) ++first;
    while (!(p->active_mask&(1U<<last))) --last;
    *motion=p->motion;
    motion->safety_min_deg=lo;motion->safety_max_deg=hi;
    motion->left_deg=first?p->zones.boundary_deg[first-1U]:p->motion.left_deg;
    motion->right_deg=last+1U<p->zones.count?p->zones.boundary_deg[last]:p->motion.right_deg;
    *zones=reef_zones_empty();
    zones->count=(uint8_t)(last-first+1U);
    for (unsigned i=0;i<zones->count;++i) {
        zones->speed_deg_s[i]=p->zones.speed_deg_s[first+i];
        if (i+1U<zones->count) {
            zones->boundary_deg[i]=p->zones.boundary_deg[first+i];
            zones->boundary_pause_ms[i]=p->zones.boundary_pause_ms[first+i];
        }
    }
    motion->speed_deg_s=zones->speed_deg_s[0];
    return reef_motion_config_valid(motion) && reef_zones_valid(zones,motion);
}

void reef_profiles_defaults(ReefProfileSet *set,const ReefMotionConfig *motion,
                            const ReefZoneConfig *zones) {
    if (!set || !motion || !zones) return;
    memset(set,0,sizeof(*set));
    set->selected_profile=1U;
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i) {
        ReefRotationProfile *p=&set->profiles[i];
        (void)snprintf(p->name,sizeof(p->name),"Profil %u",i+1U);
        p->motion=*motion;p->zones=*zones;
        p->motion.speed_deg_s=zones->speed_deg_s[0];
        p->active_mask=(uint8_t)((1U<<zones->count)-1U);
    }
    set->profiles[0].configured=1U;
    reef_zone_plan_from_profile(&set->zone_plan,&set->profiles[0]);
    set->plan_revision=1U;
}

void reef_zone_plan_from_profile(ReefZonePlan *plan,const ReefRotationProfile *p) {
    if (!plan || !p) return;
    memset(plan,0,sizeof(*plan));
    plan->left_deg=p->motion.left_deg;plan->right_deg=p->motion.right_deg;
    plan->count=p->zones.count;
    for (unsigned i=0;i+1U<plan->count && i+1U<REEF_MAX_ZONES;++i)
        plan->boundary_deg[i]=p->zones.boundary_deg[i];
    memcpy(plan->icon_ids,p->zone_icon_ids,sizeof(plan->icon_ids));
}
bool reef_zone_plan_valid(const ReefZonePlan *plan,float lo,float hi) {
    if (!plan || plan->count<1U || plan->count>REEF_MAX_ZONES) return false;
    ReefMotionConfig m=reef_motion_default_config();
    m.left_deg=plan->left_deg;m.right_deg=plan->right_deg;
    m.safety_min_deg=lo;m.safety_max_deg=hi;
    ReefZoneConfig z=reef_zones_empty();z.count=plan->count;
    for (unsigned i=0;i<REEF_MAX_ZONES;++i) {
        if (plan->icon_ids[i]>=REEF_PROFILE_ICON_COUNT) return false;
        z.speed_deg_s[i]=12.0f;
        if (i+1U<plan->count) z.boundary_deg[i]=plan->boundary_deg[i];
    }
    return reef_motion_config_valid(&m) && reef_zones_valid(&z,&m);
}
bool reef_profile_uses_plan(const ReefRotationProfile *p,const ReefZonePlan *plan) {
    if (!p || !plan || p->motion.left_deg!=plan->left_deg ||
        p->motion.right_deg!=plan->right_deg || p->zones.count!=plan->count ||
        memcmp(p->zone_icon_ids,plan->icon_ids,sizeof(plan->icon_ids))!=0) return false;
    for (unsigned i=0;i+1U<plan->count;++i)
        if (p->zones.boundary_deg[i]!=plan->boundary_deg[i]) return false;
    return true;
}
static void use_plan(ReefRotationProfile *p,const ReefZonePlan *plan) {
    const unsigned old_count=p->zones.count;
    p->motion.left_deg=plan->left_deg;p->motion.right_deg=plan->right_deg;
    p->zones.count=plan->count;
    memcpy(p->zone_icon_ids,plan->icon_ids,sizeof(plan->icon_ids));
    p->active_mask&=(uint8_t)((1U<<plan->count)-1U);
    if (!p->active_mask) p->active_mask=1U; /* only unconfigured/migration slots */
    for (unsigned i=0;i<REEF_MAX_ZONES;++i) {
        if (i>=old_count && i<plan->count) p->zones.speed_deg_s[i]=12.0f;
        if (i+1U<REEF_MAX_ZONES) {
            p->zones.boundary_deg[i]=i+1U<plan->count?plan->boundary_deg[i]:0.0f;
            if (i+1U>=old_count || i+1U>=plan->count) p->zones.boundary_pause_ms[i]=0U;
        }
    }
    p->motion.speed_deg_s=p->zones.speed_deg_s[0];
}
bool reef_profiles_change_plan(ReefProfileSet *set,const ReefZonePlan *plan,float lo,float hi) {
    if (!set || !reef_zone_plan_valid(plan,lo,hi)) return false;
    const uint8_t valid_mask=(uint8_t)((1U<<plan->count)-1U);
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i)
        if (set->profiles[i].configured && !(set->profiles[i].active_mask&valid_mask)) return false;
    /* Validation above completes before modifying any byte. */
    set->zone_plan=*plan;
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i) use_plan(&set->profiles[i],plan);
    if (++set->plan_revision==0U) ++set->plan_revision;
    return true;
}
bool reef_profiles_migrate_shared(ReefProfileSet *set,float lo,float hi) {
    if (!set || set->selected_profile<1U || set->selected_profile>REEF_MAX_PROFILES ||
        !set->profiles[set->selected_profile-1U].configured) return false;
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i)
        if (!reef_profile_valid(&set->profiles[i],lo,hi)) return false;
    reef_zone_plan_from_profile(&set->zone_plan,&set->profiles[set->selected_profile-1U]);
    if (!reef_zone_plan_valid(&set->zone_plan,lo,hi)) return false;
    set->plan_revision=1U;set->review_mask=0U;
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i) {
        ReefRotationProfile *p=&set->profiles[i];
        if (p->configured && !reef_profile_uses_plan(p,&set->zone_plan)) {
            /* No automatic angular remapping: keep numbered speed values as a
             * review draft. This slot is blocked from manual/automatic use. */
            set->review_mask|=(uint8_t)(1U<<i);
        }
        use_plan(p,&set->zone_plan);
    }
    if (set->review_mask) set->schedule.enabled=0U;
    return reef_profiles_valid(set,lo,hi);
}

static bool covers(const ReefScheduleEntry *e,uint16_t minute) {
    if (e->start_minute==e->end_minute) return true;
    if (e->start_minute<e->end_minute)
        return minute>=e->start_minute && minute<e->end_minute;
    return minute>=e->start_minute || minute<e->end_minute;
}
uint8_t reef_schedule_profile_at(const ReefDailySchedule *schedule,uint16_t minute) {
    if (!schedule || !schedule->enabled || minute>=1440U ||
        schedule->count>REEF_MAX_SCHEDULE_ENTRIES) return 0U;
    for (unsigned i=0;i<schedule->count;++i)
        if (covers(&schedule->entries[i],minute)) return schedule->entries[i].profile_id;
    return 0U;
}
bool reef_schedule_valid(const ReefDailySchedule *s,const ReefProfileSet *set) {
    if (!s || !set || s->enabled>1U || s->count>REEF_MAX_SCHEDULE_ENTRIES ||
        (s->enabled && !s->count)) return false;
    for (unsigned i=0;i<s->count;++i) {
        const ReefScheduleEntry *e=&s->entries[i];
        if (e->start_minute>=1440U || e->end_minute>=1440U ||
            e->profile_id<1U || e->profile_id>REEF_MAX_PROFILES ||
            !set->profiles[e->profile_id-1U].configured ||
            (s->enabled && (set->review_mask&(1U<<(e->profile_id-1U)))) ||
            (e->start_minute==e->end_minute && s->count!=1U)) return false;
    }
    /* Small constant work (1440*8) only on configuration writes/boot. */
    for (unsigned minute=0;minute<1440U;++minute) {
        unsigned covered=0;
        for (unsigned i=0;i<s->count;++i) if (covers(&s->entries[i],(uint16_t)minute)) ++covered;
        if (covered>1U || (s->enabled && covered!=1U)) return false;
    }
    return true;
}
bool reef_profiles_valid(const ReefProfileSet *set,float lo,float hi) {
    if (!set || set->selected_profile<1U || set->selected_profile>REEF_MAX_PROFILES ||
        !set->profiles[set->selected_profile-1U].configured || !set->plan_revision ||
        (set->review_mask&~15U) || (set->review_mask&(1U<<(set->selected_profile-1U))) ||
        !reef_zone_plan_valid(&set->zone_plan,lo,hi)) return false;
    for (unsigned i=0;i<REEF_MAX_PROFILES;++i)
        if (!reef_profile_valid(&set->profiles[i],lo,hi) ||
            !reef_profile_uses_plan(&set->profiles[i],&set->zone_plan)) return false;
    return reef_schedule_valid(&set->schedule,set);
}
void reef_profiles_runtime_initialize(ReefProfileRuntime *r) {
    if (!r) return;
    memset(r,0,sizeof(*r));
    r->active_profile=1U;r->revision=1U;r->local_minute=-1;
}
void reef_profiles_changed(ReefProfileRuntime *r) {
    if (r) {++r->revision;if (!r->revision) ++r->revision;}
}

static void set_pending(ReefProfileRuntime *r,uint8_t id) {
    if (r->pending_profile!=id) {r->pending_profile=id;reef_profiles_changed(r);}
}

void reef_profiles_service(const ReefProfileSet *set,ReefProfileRuntime *r,
                           ReefController *app,bool time_valid,uint16_t minute) {
    if (!set || !r || !app || !app->initialized) return;
    const bool clock_valid=time_valid && minute<1440U;
    if (r->observed && (r->time_valid!=clock_valid || r->observed_mode!=app->mode ||
                        r->observed_armed!=app->armed)) reef_profiles_changed(r);
    r->observed=true;r->observed_mode=app->mode;r->observed_armed=app->armed;
    r->time_valid=clock_valid;
    r->local_minute=r->time_valid?(int16_t)minute:-1;
    uint8_t desired=set->selected_profile;
    if (set->schedule.enabled && r->time_valid) {
        const uint8_t scheduled=reef_schedule_profile_at(&set->schedule,minute);
        if (scheduled) desired=scheduled;
    } else if (set->schedule.enabled && r->applied) {
        /* Hold last valid active profile during a clock fault; never guess. */
        desired=r->active_profile;
    }
    if (desired<1U || desired>REEF_MAX_PROFILES ||
        (set->review_mask&(1U<<(desired-1U)))) return;
    ReefMotionConfig motion;ReefZoneConfig zones;
    if (!reef_profile_uses_plan(&set->profiles[desired-1U],&set->zone_plan) ||
        !reef_profile_effective(&set->profiles[desired-1U],
        app->planner.config.safety_min_deg,app->planner.config.safety_max_deg,
        &motion,&zones)) {set_pending(r,desired);return;}
    const bool changed=!r->applied || desired!=r->active_profile ||
        memcmp(&motion,&r->applied_motion,sizeof(motion))!=0 ||
        memcmp(&zones,&r->applied_zones,sizeof(zones))!=0;
    if (!changed) {set_pending(r,0U);return;}
    if (app->mode==REEF_MODE_MANUAL || app->mode==REEF_MODE_FEED ||
        app->mode==REEF_MODE_CALIBRATION) {set_pending(r,desired);return;}
    if (!reef_controller_apply_profile(app,&motion,&zones)) {set_pending(r,desired);return;}
    r->active_profile=desired;r->pending_profile=0U;r->applied=true;
    r->applied_motion=motion;r->applied_zones=zones;
    ++r->revision;if (!r->revision) ++r->revision;
}
