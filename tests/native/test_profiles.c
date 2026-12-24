#include "reef_app/profiles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static uint32_t now_ms;
static float last_command;
static unsigned commands,arms,releases;
static void ck(bool ok,const char *m){if(!ok){fprintf(stderr,"FAIL: %s\n",m);exit(1);}}
static uint32_t clock_ms(void *p){(void)p;return now_ms;}
static bool init(void *p){(void)p;return true;}
static bool arm(void *p,float x){(void)p;++arms;last_command=x;return true;}
static void command(void *p,float x){(void)p;++commands;last_command=x;}
static void hold(void *p){(void)p;}
static void release(void *p){(void)p;++releases;}
static ReefController controller(void){
 ReefController a={0};ReefMotionConfig m=reef_motion_default_config();
 ReefClock c={clock_ms,NULL};ReefMotor motor={0};
 motor.initialize=init;motor.arm=arm;motor.command_position_deg=command;
 motor.hold=hold;motor.release=release;
 ck(reef_controller_initialize(&a,&m,c,motor),"initialize motor");return a;
}
static ReefProfileSet profiles(void){
 ReefMotionConfig m=reef_motion_default_config();ReefZoneConfig z=reef_zones_empty();
 z.count=6;for(unsigned i=0;i<6;++i){z.speed_deg_s[i]=12;if(i<5){z.boundary_deg[i]=-60.0f+30.0f*i;z.boundary_pause_ms[i]=100;}}
 ReefProfileSet s;reef_profiles_defaults(&s,&m,&z);
 s.profiles[1]=s.profiles[0];strcpy(s.profiles[1].name,"Nacht");
 s.profiles[0].active_mask=7;s.profiles[1].active_mask=56;
 s.profiles[1].motion.speed_deg_s=6;
 for(unsigned i=0;i<6;++i)s.profiles[1].zones.speed_deg_s[i]=6;
 s.schedule.enabled=1;s.schedule.count=2;
 s.schedule.entries[0]=(ReefScheduleEntry){480,1200,1};
 s.schedule.entries[1]=(ReefScheduleEntry){1200,480,2};
 return s;
}
static void test_validation(void){
 ReefProfileSet s=profiles();ck(reef_profiles_valid(&s,-90,90),"day/night valid");
 ck(reef_schedule_profile_at(&s.schedule,479)==2,"before 08 night");
 ck(reef_schedule_profile_at(&s.schedule,480)==1,"08 inclusive day");
 ck(reef_schedule_profile_at(&s.schedule,1199)==1,"before20 day");
 ck(reef_schedule_profile_at(&s.schedule,1200)==2,"20 inclusive night");
 ck(reef_schedule_profile_at(&s.schedule,0)==2,"midnight night");
 ck(reef_schedule_profile_at(&s.schedule,1439)==2,"23:59 night");
 ck(reef_schedule_profile_at(&s.schedule,1440)==0,"invalid minute");
 for(unsigned m=0;m<1440;++m)ck(reef_schedule_profile_at(&s.schedule,(uint16_t)m)==(m>=480&&m<1200?1:2),"all minutes deterministic");
 s.schedule.entries[0].end_minute=1201;ck(!reef_schedule_valid(&s.schedule,&s),"overlap rejected");
 s.schedule.entries[0].end_minute=1199;ck(!reef_schedule_valid(&s.schedule,&s),"enabled gap rejected");
 s.schedule.enabled=0;ck(reef_schedule_valid(&s.schedule,&s),"disabled gap draft allowed");
 s.schedule.count=0;ck(reef_schedule_valid(&s.schedule,&s),"disabled empty allowed");
 s.schedule.enabled=1;ck(!reef_schedule_valid(&s.schedule,&s),"enabled empty rejected");
 s.schedule.count=1;s.schedule.entries[0]=(ReefScheduleEntry){500,500,1};
 ck(reef_schedule_valid(&s.schedule,&s),"single full day");
 for(unsigned m=0;m<1440;++m)ck(reef_schedule_profile_at(&s.schedule,(uint16_t)m)==1,"full day all minutes");
 s.schedule.count=2;ck(!reef_schedule_valid(&s.schedule,&s),"full day plus other rejected");
 s=profiles();s.profiles[1].configured=0;ck(!reef_profiles_valid(&s,-90,90),"unconfigured reference rejected");
 s=profiles();s.schedule.entries[0].profile_id=0;ck(!reef_profiles_valid(&s,-90,90),"profile0 rejected");
 s=profiles();s.schedule.entries[0].start_minute=1440;ck(!reef_profiles_valid(&s,-90,90),"minute1440 rejected");
 for(unsigned n=1;n<=6;++n)for(unsigned mask=0;mask<64;++mask){
  unsigned transitions=0;bool on=false;for(unsigned b=0;b<6;++b){bool next=(mask&(1U<<b))!=0;if(next&&!on)++transitions;on=next;}
  ck(reef_profile_mask_valid((uint8_t)mask,(uint8_t)n)==(mask>0&&mask<(1U<<n)&&transitions==1),"all masks validated");
 }
 s=profiles();ReefMotionConfig m;ReefZoneConfig z;
 ck(reef_profile_effective(&s.profiles[1],-90,90,&m,&z),"effective night");
 ck(m.left_deg==0 && m.right_deg==90 && z.count==3 && z.boundary_deg[0]==30 && z.boundary_deg[1]==60,"inactive outside zones absent");
 ck(z.speed_deg_s[0]==6 && m.speed_deg_s==6,"zone speed projected");
 s.profiles[1].active_mask=5;ck(!reef_profile_effective(&s.profiles[1],-90,90,&m,&z),"hole mask rejected");
 s=profiles();strcpy(s.profiles[0].name,"\"Tag\\Nacht\"");ck(reef_profiles_valid(&s,-90,90),"JSON special chars valid name");
 strcpy(s.profiles[0].name,"   ");ck(!reef_profiles_valid(&s,-90,90),"blank name rejected");
 s.profiles[0].name[0]=(char)0xC0;s.profiles[0].name[1]=(char)0xAF;s.profiles[0].name[2]=0;ck(!reef_profiles_valid(&s,-90,90),"invalid UTF8 rejected");
 s=profiles();ck(!reef_profiles_valid(&s,-45,45),"old profile cannot escape new calibration");
 s.profiles[0].motion.speed_deg_s=NAN;
 ck(reef_profiles_valid(&s,-90,90),"unused scalar speed never overrides zone speeds");
 ck(reef_profile_effective(&s.profiles[0],-90,90,&m,&z)&&m.speed_deg_s==12,"effective speed comes from zone");
 s.profiles[0].zones.speed_deg_s[0]=NAN;ck(!reef_profiles_valid(&s,-90,90),"NaN zone speed rejected");
 s=profiles();s.profiles[0].icon_id=REEF_PROFILE_ICON_COUNT;
 ck(!reef_profiles_valid(&s,-90,90),"unknown profile symbol rejected");
 s=profiles();s.profiles[0].zone_icon_ids[5]=REEF_PROFILE_ICON_COUNT;
 ck(!reef_profiles_valid(&s,-90,90),"unknown zone symbol rejected even outside active range");
 s=profiles();s.profiles[0].zones.count=4;s.profiles[0].active_mask=15;
 for(unsigned i=0;i<4;++i)s.profiles[0].zones.speed_deg_s[i]=(float)(3+4*i);
 s.profiles[0].motion.speed_deg_s=90;
 ck(reef_profile_effective(&s.profiles[0],-90,90,&m,&z)&&z.count==4,"four-zone profile");
 for(unsigned i=0;i<4;++i)ck(z.speed_deg_s[i]==(float)(3+4*i),"each zone keeps its speed");
 s.profiles[0].zones.count=1;s.profiles[0].active_mask=1;s.profiles[0].zones.speed_deg_s[0]=7.5f;
 ck(reef_profile_effective(&s.profiles[0],-90,90,&m,&z)&&m.speed_deg_s==7.5f&&z.count==1,"single zone is sole speed source");
}
static void test_boot_disjoint(void){
 ReefController a={0};ReefMotionConfig m=reef_motion_default_config();m.left_deg=45;m.right_deg=90;
 ReefZoneConfig z=reef_zones_single(10);ReefClock c={clock_ms,NULL};ReefMotor motor={0};
 motor.initialize=init;motor.arm=arm;motor.command_position_deg=command;motor.hold=hold;motor.release=release;
 ck(reef_controller_initialize(&a,&m,c,motor),"boot range excludes zero");
 ck(reef_motion_set_zones_stopped(&a.planner,&z),"boot loads disjoint zones disarmed");
 ck(!a.armed && a.planner.commanded_deg==0,"boot does not clamp or command angle");
 ck(reef_controller_arm_at(&a,-15)&&reef_controller_start(&a),"resume from stored angle outside span");
 const float previous=a.planner.commanded_deg;now_ms+=20;reef_controller_service(&a);
 ck(a.planner.commanded_deg>=previous&&a.planner.commanded_deg<previous+0.1f,"boot transit starts bounded");
}
static void test_runtime(void){
 ReefController a=controller();ReefProfileSet s=profiles();ReefProfileRuntime r;
 reef_profiles_runtime_initialize(&r);
 unsigned oldarms=arms,oldcommands=commands;
 reef_profiles_service(&s,&r,&a,false,0);
 ck(r.active_profile==1&&!a.armed&&a.mode==REEF_MODE_STOPPED,"invalid time selected fallback, never arm");
 ck(arms==oldarms&&commands==oldcommands,"select stopped no hardware command");
 reef_profiles_service(&s,&r,&a,true,1200);
 ck(r.active_profile==2&&!a.armed,"time selects while off without arm");
 ck(reef_controller_arm_at(&a,-50),"arm outside new sweep but inside calibrated bounds");
 ck(reef_controller_start(&a),"start from last angle");
 float previous=a.planner.commanded_deg;bool entered=false;
 for(unsigned i=0;i<3000;++i){
  now_ms+=10;reef_profiles_service(&s,&r,&a,true,1200);reef_controller_service(&a);
  ck(fabsf(a.planner.commanded_deg-previous)<=0.061f,"bounded transit speed, no angle jump");
  ck(a.planner.commanded_deg>=-90&&a.planner.commanded_deg<=90,"calibrated transit bounds");
  if(a.planner.commanded_deg>=0)entered=true;
  if(entered)ck(a.planner.commanded_deg>=0,"night remains inside active zones");
  previous=a.planner.commanded_deg;
 }
 ck(entered,"night span reached");
 const ReefMotionPlanner before_icon=a.planner;
 const unsigned icon_commands=commands,icon_arms=arms;
 s.profiles[1].icon_id=6;
 ReefZonePlan symbols=s.zone_plan;symbols.icon_ids[4]=7;
 ck(reef_profiles_change_plan(&s,&symbols,-90,90),"shared symbol change");reef_profiles_changed(&r);
 reef_profiles_service(&s,&r,&a,true,1200);
 ck(memcmp(&before_icon,&a.planner,sizeof(before_icon))==0,"symbols do not reset ongoing planner");
 ck(commands==icon_commands&&arms==icon_arms,"symbols do not command or arm motor");
 const uint32_t stable_revision=r.revision;
 reef_profiles_service(&s,&r,&a,true,1201);ck(r.revision==stable_revision,"no change every minute");
 previous=a.planner.commanded_deg;
 reef_profiles_service(&s,&r,&a,true,480);
 ck(r.active_profile==1&&a.mode==REEF_MODE_AUTO&&a.planner.commanded_deg==previous,"schedule switch no jump no stop");
 uint32_t token=r.revision;
 reef_profiles_service(&s,&r,&a,false,0);ck(r.active_profile==1,"clock loss retains active");
 ck(r.revision!=token,"clock validity edge changes live token");
 token=r.revision;reef_profiles_service(&s,&r,&a,false,1);
 ck(r.revision==token,"invalid clock minute does not churn token");
 ck(reef_controller_manual_move(&a,20),"manual");
 token=r.revision;reef_profiles_service(&s,&r,&a,true,1200);
 ck(a.mode==REEF_MODE_MANUAL&&r.active_profile==1&&r.pending_profile==2,"manual takes precedence");
 ck(r.revision!=token,"pending/manual edges change live token");
 token=r.revision;reef_profiles_service(&s,&r,&a,true,1201);
 ck(r.revision==token,"unchanged pending state no churn");
 reef_profiles_service(&s,&r,&a,true,480);ck(r.pending_profile==0,"obsolete pending cleared on next time window");
 reef_profiles_service(&s,&r,&a,true,1200);
 ck(reef_controller_start(&a),"explicit resume");
 reef_profiles_service(&s,&r,&a,true,1200);ck(r.active_profile==2&&r.pending_profile==0,"pending applied on auto resume");
 ck(reef_controller_feed_pause(&a,1000),"feed pause");
 reef_profiles_service(&s,&r,&a,true,480);ck(r.pending_profile==1&&a.mode==REEF_MODE_FEED,"feed not overridden");
 previous=a.planner.commanded_deg;now_ms+=1000;reef_controller_service(&a);
 ck(a.mode==REEF_MODE_AUTO&&a.planner.commanded_deg==previous,"feed resumes with no old profile tick");
 token=r.revision;reef_profiles_service(&s,&r,&a,true,480);ck(r.active_profile==1,"latest profile after feed");
 ck(r.revision!=token,"automatic resume changes live token");
 ck(reef_controller_calibration_begin(&a),"calibration begins");
 reef_profiles_service(&s,&r,&a,true,1200);
 ck(a.mode==REEF_MODE_CALIBRATION&&r.active_profile==1&&r.pending_profile==2,"schedule defers throughout calibration");
 reef_controller_calibration_abort(&a);
 ck(!a.armed&&a.mode==REEF_MODE_STOPPED,"calibration abort remains off");
 reef_profiles_service(&s,&r,&a,true,1200);
 ck(r.active_profile==2&&!a.armed,"latest profile applied after calibration without arming");
 reef_controller_off(&a);oldarms=arms;oldcommands=commands;
 reef_profiles_service(&s,&r,&a,true,1200);
 ck(!a.armed&&a.mode==REEF_MODE_STOPPED&&arms==oldarms&&commands==oldcommands,"schedule never restarts off motor");
 s.schedule.enabled=0;s.selected_profile=1;reef_profiles_changed(&r);
 reef_profiles_service(&s,&r,&a,true,1200);ck(r.active_profile==1,"manual select overrides schedule");
 ck(last_command>=-90&&last_command<=90&&releases>0,"motor output bounded");
}
int main(void){test_validation();test_boot_disjoint();test_runtime();puts("PASS: profile masks, all 1440 minutes, schedule validation, pending priority and safe transitions");return 0;}
