#include "reef_app/controller.h"
#include "reef_app/zone_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(int condition, const char *name) {
    if (!condition) {fprintf(stderr,"FAIL: %s\n",name);exit(1);}
}
int main(void) {
    ReefMotionConfig config = reef_motion_default_config();
    ReefController c = {0};
    check(reef_motion_configure(&c.planner,&config),"default motion config");
    char response[2600];
    check(reef_zones_status_json(&c,response,sizeof(response)),"serialize single zone");
    check(strncmp(response,"{\"ok\":true,",11)==0,"json root start");
    check(strlen(response)>3 && strcmp(response+strlen(response)-3,"]}}") == 0,
          "root + zones must both close");
    check(strstr(response,"\"config\":{\"left_deg\":-90.00,\"right_deg\":90.00,")!=NULL,
          "range comes from the same snapshot as zone geometry");
    printf("JSON_ONE %s\n",response);
    ReefZoneConfig zones = reef_zones_empty();
    zones.count = 6U;
    for (unsigned i=0;i<6U;i++) zones.speed_deg_s[i]=1.0f+(float)i;
    for (unsigned i=0;i<5U;i++) {
        zones.boundary_deg[i]=-8.0f+(float)i*3.0f;
        zones.boundary_pause_ms[i]=i*100U;
    }
    check(reef_motion_set_zones_stopped(&c.planner,&zones),"six valid zones");
    check(reef_zones_status_json(&c,response,sizeof(response)),"serialize six zones");
    printf("JSON_SIX %s\n",response);
    check(!reef_zones_status_json(&c,response,30U),"small response buffer rejected");
    puts("PASS zone JSON responses");
}
