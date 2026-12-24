#include "reef_app/profiles.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
static void ck(bool value,const char *why){++checks;if(!value){fprintf(stderr,"FAIL shared plan: %s\n",why);exit(1);}}
static ReefProfileSet initial(unsigned count){
    ReefMotionConfig m=reef_motion_default_config();m.left_deg=-60;m.right_deg=60;
    ReefZoneConfig z=reef_zones_empty();z.count=(uint8_t)count;
    for(unsigned i=0;i<count;++i){z.speed_deg_s[i]=(float)(3*(i+1));if(i+1<count)z.boundary_deg[i]=-60+120.0f*(float)(i+1)/(float)count;}
    ReefProfileSet s;reef_profiles_defaults(&s,&m,&z);
    for(unsigned i=0;i<4;++i){s.profiles[i].configured=1;s.profiles[i].icon_id=(uint8_t)i;for(unsigned j=0;j<count;++j)s.profiles[i].zones.speed_deg_s[j]=(float)(3+i+j);}
    return s;
}
int main(void){
    ReefProfileSet s=initial(4);
    s.profiles[0].active_mask=3;s.profiles[1].active_mask=12;s.profiles[2].active_mask=6;s.profiles[3].active_mask=15;
    ReefProfileSet before=s;ReefZonePlan plan=s.zone_plan;
    plan.boundary_deg[1]=5;plan.icon_ids[0]=6;plan.icon_ids[3]=7;
    ck(reef_profiles_change_plan(&s,&plan,-90,90),"shared boundaries and symbols accepted");
    ck(s.plan_revision==2,"revision changes exactly once");
    ck(reef_profiles_valid(&s,-90,90),"full shared bank valid");
    for(unsigned i=0;i<4;++i){
        ck(reef_profile_uses_plan(&s.profiles[i],&plan),"all profiles have same spatial plan");
        ck(s.profiles[i].active_mask==before.profiles[i].active_mask,"independent active masks preserved");
        ck(s.profiles[i].icon_id==before.profiles[i].icon_id,"profile icon independent of zone symbols");
        ck(memcmp(s.profiles[i].zones.speed_deg_s,before.profiles[i].zones.speed_deg_s,sizeof(s.profiles[i].zones.speed_deg_s))==0,"every profile keeps its own speeds");
    }
    ReefMotionConfig m;ReefZoneConfig z;
    ck(reef_profile_effective(&s.profiles[1],-90,90,&m,&z),"project active shared zones");
    ck(m.left_deg==5 && m.right_deg==60 && z.count==2,"profile mask applied against updated common boundary");
    ck(z.speed_deg_s[0]==6 && z.speed_deg_s[1]==7,"projected speeds from this profile only");
    before=s;plan.count=1;
    ck(!reef_profiles_change_plan(&s,&plan,-90,90),"reject deleting last active zone of other profile");
    ck(memcmp(&before,&s,sizeof(s))==0,"whole-bank rollback on invalid reduction");
    plan=before.zone_plan;plan.boundary_deg[0]=NAN;
    ck(!reef_profiles_change_plan(&s,&plan,-90,90),"reject NaN boundary");
    plan=before.zone_plan;plan.icon_ids[5]=8;
    ck(!reef_profiles_change_plan(&s,&plan,-90,90),"validate unused icon slots too");
    plan=before.zone_plan;plan.left_deg=-91;
    ck(!reef_profiles_change_plan(&s,&plan,-90,90),"cannot widen past calibration");
    ck(memcmp(&before,&s,sizeof(s))==0,"all invalid geometry leaves bank untouched");
    s.profiles[0].zones.boundary_deg[0]+=1;
    ck(!reef_profiles_valid(&s,-90,90),"independent geometry drift rejected");
    s=before;s.profiles[0].zone_icon_ids[0]=0;
    ck(!reef_profiles_valid(&s,-90,90),"independent zone symbol drift rejected");
    /* Exhaust every valid contiguous activation mask and target zone count. */
    for(unsigned count=1;count<=6;++count)for(unsigned mask=1;mask<(1U<<count);++mask){
        if(!reef_profile_mask_valid((uint8_t)mask,(uint8_t)count))continue;
        for(unsigned next_count=1;next_count<=6;++next_count){
            s=initial(count);for(unsigned i=0;i<4;++i)s.profiles[i].active_mask=(uint8_t)mask;
            before=s;plan=s.zone_plan;plan.count=(uint8_t)next_count;
            for(unsigned i=0;i+1<next_count;++i)plan.boundary_deg[i]=-60+120.0f*(float)(i+1)/(float)next_count;
            const unsigned retained=mask&((1U<<next_count)-1U);
            const bool ok=reef_profiles_change_plan(&s,&plan,-90,90);
            ck(ok==(retained!=0),"exhaustive count/mask acceptance");
            if(!ok){ck(memcmp(&s,&before,sizeof(s))==0,"exhaustive rejection atomic");continue;}
            ck(reef_profiles_valid(&s,-90,90),"all accepted count changes valid");
            for(unsigned i=0;i<4;++i){
                ck(s.profiles[i].active_mask==retained,"new slots never implicitly activate");
                for(unsigned j=0;j<next_count;++j)
                    ck(s.profiles[i].zones.speed_deg_s[j]==(j<count?before.profiles[i].zones.speed_deg_s[j]:12),"preserve surviving per-zone speeds, default new slots");
            }
        }
    }
    s=initial(4);before=s;s.selected_profile=2;
    s.profiles[0].zones.count=1;s.profiles[0].active_mask=1;
    s.schedule.enabled=1;s.schedule.count=1;s.schedule.entries[0]=(ReefScheduleEntry){0,0,1};
    ck(reef_profiles_migrate_shared(&s,-90,90),"different old layouts become valid review drafts");
    ck(s.review_mask==1&&!s.schedule.enabled,"only differing old profile blocked and schedule paused");
    ck(s.profiles[0].zones.count==4 && s.profiles[0].active_mask==1,"migration uses selected spatial plan without enabling new zones");
    ck(s.profiles[0].zones.speed_deg_s[0]==before.profiles[0].zones.speed_deg_s[0],"numbered legacy value retained for review");
    s.schedule.enabled=1;ck(!reef_schedule_valid(&s.schedule,&s),"automatic use of unreviewed draft prohibited");
    s.schedule.enabled=0;s.selected_profile=1;ck(!reef_profiles_valid(&s,-90,90),"manual use of unreviewed draft prohibited");
    s=initial(4);s.plan_revision=0xffffffffU;plan=s.zone_plan;
    ck(reef_profiles_change_plan(&s,&plan,-90,90)&&s.plan_revision==1,"revision wrap never zero");
    printf("PASS: shared plan, independent profile parameters, migration review and %u invariant checks\n",checks);
    return 0;
}
