/* Deterministic 30-minute host soak with live zone reconfiguration and tick rollover. */
#include "reef_core/motion_planner.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static void require(bool ok,const char *reason){if(!ok){fprintf(stderr,"FAIL: %s\n",reason);exit(1);}}
int main(void){
 ReefMotionPlanner p={0};ReefMotionConfig c=reef_motion_default_config();
 ReefZoneConfig initial=reef_zones_single(12.0f);
 require(reef_motion_configure(&p,&c),"configure planner");
 require(reef_motion_set_zones_stopped(&p,&initial),"configure one zone");
 uint32_t t=UINT32_MAX-1000U;
 require(reef_motion_start(&p,0.0f,t),"start");
 int successful_updates=0;
 for(unsigned i=1;i<=90000U;++i){
   t+=20U;
   reef_motion_tick(&p,t);
   require(isfinite(p.commanded_deg)&&isfinite(p.velocity_deg_s),"finite state");
   require(p.commanded_deg>=c.left_deg-0.005f && p.commanded_deg<=c.right_deg+0.005f,
           "within sweep limits");
   if(i%3000U==0U){
      const unsigned count=1U+((i/3000U)%6U);
      ReefZoneConfig z=reef_zones_single(10.0f);
      z.count=(uint8_t)count;
      for(unsigned j=0;j<count;++j)z.speed_deg_s[j]=3.0f+(float)j*1.5f;
      for(unsigned j=0;j+1U<count;++j){
          z.boundary_deg[j]=c.left_deg+(c.right_deg-c.left_deg)*(float)(j+1U)/(float)count;
          z.boundary_pause_ms[j]=j%2U?40U:0U;
      }
      require(reef_motion_apply_zones_live(&p,&c,&z),"atomic zone update");
      require(p.zones.count==count,"applied exact zone count");
      ++successful_updates;
   }
 }
 require(successful_updates==30,"thirty successful online reconfigurations");
 printf("PASS: 30-minute simulated motion (%u ticks), rollover and %d live zone edits\n",90000U,successful_updates);
 return 0;
}
