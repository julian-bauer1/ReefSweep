'use strict';
/* Executable browser-controller tests, no DOM or network dependencies. The
 * firmware's C tests verify execution; here verify client validation/writes. */
const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const html=fs.readFileSync('web/index.html','utf8');
const script=html.split('<script>')[1].split('</script>')[0];
const clone=v=>JSON.parse(JSON.stringify(v));
class Node {
 constructor(id=''){this.id=id;this.hidden=false;this.disabled=false;this.checked=false;this.value='';this.textContent='';this.innerHTML='';this.children=[];this.attrs={};this.style={setProperty(k,v){this[k]=v;}};this.classes=new Set();this.classList={toggle:(k,v)=>v?this.classes.add(k):this.classes.delete(k),contains:k=>this.classes.has(k)};}
 setAttribute(k,v){this.attrs[k]=v;}
 append(...v){this.children.push(...v);}
 appendChild(v){this.children.push(v);}
 replaceChildren(...v){this.children=v;}
}
function fixture(){
 const profile=(id,name,speed,mask)=>({id,configured:true,name,icon_id:0,zone_icon_ids:[0,0,0,0,7,0],review_required:false,motion:{left_deg:-90,right_deg:90,speed_deg_s:speed,accel_deg_s2:40,dwell_ms:500},zones:{count:5,boundaries:[-54,-18,18,54],speeds:Array(5).fill(speed),pauses:Array(4).fill(0)},active_mask:mask});
 return {ok:true,shared_zone_plan:true,plan_revision:1,zone_plan:{left_deg:-90,right_deg:90,count:5,boundaries:[-54,-18,18,54],zone_icon_ids:[0,0,0,0,7,0]},profiles:[profile(1,'Tag',12,7),profile(2,'Nacht',6,24),{id:3,configured:false,name:'Profil 3'},{id:4,configured:false,name:'Profil 4'}],active_profile:1,selected_profile:1,pending_profile:0,revision:1,time_valid:true,local_minute:600,timezone:'Europe/Berlin',safety_min_deg:-90,safety_max_deg:90,save_pending:false,save_failed:false,schedule:{enabled:false,entries:[{start_minute:480,end_minute:1200,profile_id:1},{start_minute:1200,end_minute:480,profile_id:2}]}};
}
async function setup(options={}){
 const nodes={};for(const m of html.matchAll(/\bid="([^"]+)"/g))nodes[m[1]]=new Node(m[1]);
 const doc=fixture(),requests=[],posts=[],intervals=[],dialogs=[],timers=[];
 const status={ok:true,firmware:'0.8.0-dev',mode:'AUTO',armed:true,position_deg:0,manual_target_deg:0,motion_state:'MOVING_RIGHT',pulse_us:1500,velocity_deg_s:12,feed_remaining_ms:0,free_heap:38000,network_mode:'AP+STA',sta_connected:true,sta_ip:'192.0.2.1',ap_active:false,ap_remaining_ms:0,ap_clients:0,hostname:'reef',ip:'192.0.2.1',wifi_ssid:'Home',local_time:'2026-10-30 10:00:00 CET',time_valid:true,save_pending:false,save_failed:false,zone_count:5,zone_index:1,autostart:true,config:clone(doc.profiles[0].motion)};
 const document={hidden:false,getElementById:id=>nodes[id]||null,createElement:()=>new Node(),querySelectorAll:()=>[]};
 const result=data=>({ok:true,json:async()=>clone(data)});
 const fetch=async (url,opts={})=>{
  const path=url.replace('/api/v1/','').split('?')[0];requests.push(path);
  if(opts.method==='POST'){
   const f=Object.fromEntries(new URLSearchParams(opts.body));posts.push({path,form:f});
   if(options.rejectWrites)return {ok:false,status:422,json:async()=>({ok:false,error:'firmware validation rejected'})};
   if(path==='profiles'){
    const id=Number(f.id),count=Number(f.count);doc.profiles[id-1]={id,configured:true,name:f.name,icon_id:Number(f.icon_id),zone_icon_ids:Array.from({length:6},(_,i)=>Number(f['zone_icon'+(i+1)])),motion:{left_deg:Number(f.left),right_deg:Number(f.right),speed_deg_s:Number(f.speed),accel_deg_s2:Number(f.accel),dwell_ms:Number(f.dwell)},zones:{count,boundaries:Array.from({length:count-1},(_,i)=>Number(f['boundary'+(i+1)])),speeds:Array.from({length:count},(_,i)=>Number(f['speed'+(i+1)])),pauses:Array.from({length:count-1},(_,i)=>Number(f['pause'+(i+1)]))},active_mask:Number(f.active_mask)};
   }
   if(path==='zone-plan'){
    if(Number(f.plan_revision)!==doc.plan_revision)return {ok:false,status:409,json:async()=>({ok:false,error:'stale plan'})};
    const count=Number(f.count),p={left_deg:Number(f.left),right_deg:Number(f.right),count,
     boundaries:Array.from({length:count-1},(_,i)=>Number(f['boundary'+(i+1)])),zone_icon_ids:Array.from({length:6},(_,i)=>Number(f['zone_icon'+(i+1)]))};
    doc.zone_plan=p;doc.plan_revision++;
    for(const profile of doc.profiles){
     profile.zone_icon_ids=[...p.zone_icon_ids];if(!profile.configured)continue;
     const old=profile.zones;profile.motion.left_deg=p.left_deg;profile.motion.right_deg=p.right_deg;
     profile.zones={count,boundaries:[...p.boundaries],speeds:Array.from({length:count},(_,i)=>i<old.count?old.speeds[i]:12),pauses:Array.from({length:count-1},(_,i)=>old.pauses[i]??0)};
     profile.active_mask&=(1<<count)-1;
    }
   }
   if(path==='profiles/select'){doc.schedule.enabled=false;doc.selected_profile=Number(f.id);doc.pending_profile=Number(f.id);}
   if(path==='schedule'){doc.schedule={enabled:f.enabled==='1',entries:Array.from({length:Number(f.count)},(_,i)=>({start_minute:Number(f['start'+i]),end_minute:Number(f['end'+i]),profile_id:Number(f['profile'+i])}))};}
   doc.save_pending=true;return result({ok:true,pending:true});
  }
  if(path==='status')return options.brokenStatus?{ok:false,status:503,json:async()=>({ok:false,error:'temporary status failure'})}:result(status);
  if(path==='live')return result({ok:true,position_deg:status.position_deg,active_profile:doc.active_profile,profile_revision:doc.revision});
  if(path==='zones')return options.brokenZones?{ok:false,status:503,json:async()=>({ok:false,error:'temporary zones failure'})}:result({ok:true,safety_min_deg:-90,safety_max_deg:90,config:options.atomicConfig||doc.profiles[doc.active_profile-1].motion,zones:doc.profiles[doc.active_profile-1].zones});
  if(path==='profiles')return result((options.brokenProfiles||(options.brokenProfilesAfterWrite&&posts.length))?{ok:true}:doc);
  if(path==='schedule')return result({ok:true,save_pending:doc.save_pending,save_failed:doc.save_failed});
  return result({ok:true});
 };
 const context=vm.createContext({document,location:{pathname:'/'},fetch,URLSearchParams,console,confirm:s=>{dialogs.push(s);return options.confirm!==false;},setInterval:(fn,ms)=>{intervals.push({fn,ms});},setTimeout:(fn,ms)=>{timers.push({fn,ms});return timers.length;},clearTimeout:()=>{}});
 vm.runInContext(script,context);
 const tick=async()=>{for(let i=0;i<4;i++)await new Promise(r=>setImmediate(r));};await tick();
 const run=async source=>{const r=await vm.runInContext(source,context);await tick();return r;};
 return {nodes,doc,status,requests,posts,context,run,tick,options,intervals,dialogs,timers};
}
(async()=>{
 const d=await setup();
 assert.equal(d.nodes.profileCards.children.length,4,'four visible slots');
 assert.match(d.nodes.profilesActive.textContent,/Tag/);
 assert.equal(d.intervals.length,1,'one lightweight overview interval only');
 assert.equal(d.intervals[0].ms,250);
 assert.equal(d.nodes.profilesUnavailable.hidden,true);
 assert.equal(d.nodes.zoneApplyBtn.disabled,true,'partial zone mask locks geometry editor to preserve hidden zones');
 await d.run('openProfileEditor(3)');
 assert.equal(d.nodes.profileName.value,'Profil 3');
 assert.equal(d.nodes.profileCount.value,'5');
 assert.equal(d.nodes.profileSaveBtn.disabled,false);
 assert.equal(d.posts.length,0,'opening editor has no write side effects');
 await d.run('profileMask=0;profileInputs()');assert.equal(d.nodes.profileSaveBtn.disabled,true,'no active zones rejected');
 await d.run('profileMask=5;profileInputs()');assert.equal(d.nodes.profileSaveBtn.disabled,true,'noncontiguous active zones rejected');
 await d.run('profileMask=24;profileInputs()');assert.equal(d.nodes.profileSaveBtn.disabled,false,'zones4+5 accepted');
 d.nodes.profileName.value='Ü'.repeat(17);await d.run('profileInputs()');assert.equal(d.nodes.profileSaveBtn.disabled,true,'UTF8 byte length enforced');
 d.nodes.profileName.value='Abend';
 assert.equal(d.nodes.profileSpeed,undefined,'no global speed control');
 const originalFirst=d.nodes.profileZoneSpeed1.value;
 d.nodes.profileZoneSpeed5.value='7.5';d.nodes.profileIcon.value='6';d.nodes.profileZoneIcon5.value='7';
 await d.run('profileInputs()');
 assert.equal(d.nodes.profileZoneSpeed1.value,originalFirst,'editing zone 5 preserves zone 1');
 await d.run('saveProfile()');
 assert.equal(d.posts.length,1);assert.equal(d.posts[0].path,'profiles');
 assert.equal(d.posts[0].form.id,'3');assert.equal(d.posts[0].form.configured,'1');
 assert.equal(d.posts[0].form.active_mask,'24');assert.equal(d.posts[0].form.speed5,'7.5');
 assert.equal(d.posts[0].form.boundary4,'54');
 assert.equal(d.doc.profiles[2].name,'Abend');
 assert.equal(d.posts[0].form.icon_id,'6');assert.equal(d.posts[0].form.zone_icon5,'7');
 assert.equal(d.doc.profiles[2].icon_id,6);assert.equal(d.doc.profiles[2].zone_icon_ids[4],7);
 assert.equal(d.nodes.profileEditor.hidden,true);
 assert.ok(!d.posts.some(p=>p.path==='action'||p.path==='save'),'profile storage never arms or calls legacy save');
 console.log('PASS: four slots, independent profile edit, UTF8, masks, concrete zone speed form, no motor side effects');

 const independent=await setup();await independent.run('openSharedPlan()');
 independent.nodes.sharedPlanCount.value='4';await independent.run('sharedPlanCountChanged()');
 for(let i=1;i<=4;i++)independent.nodes['sharedPlanIcon'+i].value=String(i);
 await independent.run('sharedPlanInputs();saveSharedPlan()');
 assert.equal(independent.posts[0].path,'zone-plan');
 assert.equal(independent.posts[0].form.confirmed,'1');
 assert.equal(independent.doc.plan_revision,2);
 assert.deepEqual(independent.doc.profiles[0].zones.speeds,[12,12,12,12]);
 assert.deepEqual(independent.doc.profiles[1].zones.speeds,[6,6,6,6]);
 assert.equal(independent.doc.profiles[1].active_mask,8);
 await independent.run('openProfileEditor(1);profileMask=15;profileInputs()');
 for(let i=1;i<=4;i++)independent.nodes['profileZoneSpeed'+i].value=String(i*3);
 independent.nodes.profileIcon.value='7';await independent.run('profileInputs();saveProfile()');
 assert.deepEqual(independent.doc.profiles[0].zones.speeds,[3,6,9,12]);
 assert.deepEqual(independent.doc.profiles[1].zones.speeds,[6,6,6,6]);
 assert.deepEqual(independent.doc.profiles[0].zone_icon_ids,[1,2,3,4,7,0]);
 assert.deepEqual(independent.doc.profiles[1].zone_icon_ids,independent.doc.profiles[0].zone_icon_ids);
 await independent.run('openProfileEditor(1)');assert.equal(independent.nodes.profileIcon.value,'7');
 assert.equal(independent.nodes.profileZoneIcon4.value,'4');assert.equal(independent.nodes.profileZoneSpeed2.value,6);
 independent.nodes.profileIcon.value='8';await independent.run('profileInputs()');assert.equal(independent.nodes.profileSaveBtn.disabled,true);
 await independent.run('openSharedPlan()');independent.nodes.sharedPlanCount.value='1';
 await independent.run('sharedPlanCountChanged()');
 assert.equal(independent.nodes.sharedPlanSave.disabled,true,'cannot remove night profile last active zone');
 const rejectedCount=independent.posts.length;await independent.run('saveSharedPlan()');assert.equal(independent.posts.length,rejectedCount);
 await independent.run('closeSharedPlan();openProfileEditor(2);profileMask=1;profileInputs();saveProfile()');
 await independent.run('openSharedPlan()');independent.nodes.sharedPlanCount.value='1';
 await independent.run('sharedPlanCountChanged();saveSharedPlan()');
 await independent.run('openProfileEditor(1)');
 independent.nodes.profileZoneSpeed1.value='17.5';await independent.run('profileInputs();saveProfile()');
 assert.deepEqual(independent.doc.profiles[0].zones.speeds,[17.5]);
 assert.deepEqual(independent.doc.profiles[1].zones.speeds,[6]);
 assert.equal(independent.posts.at(-1).form.speed,'17.5');
 assert.equal(independent.doc.profiles[0].active_mask,1);
 console.log('PASS: shared geometry and symbols, per-profile speeds, explicit confirmation, atomic last-active-zone guard');

 await d.run('showFlowPane("schedule")');
 assert.equal(d.nodes.schedulePanel.hidden,false);assert.equal(d.nodes.profilesPanel.hidden,true);
 assert.equal(d.nodes.scheduleClock.attrs['aria-label'].includes('20:00 bis 08:00 Nacht'),true);
 d.nodes.scheduleEnabled.checked=true;await d.run('scheduleInputs(true)');
 assert.equal(d.nodes.scheduleSaveBtn.disabled,false);
 assert.equal(await d.run('scheduleDraft().covered'),1440,'overnight day/night covers entire day');
 await d.run('saveSchedule()');
 const schedulePost=d.posts.at(-1);assert.equal(schedulePost.path,'schedule');
 assert.equal(schedulePost.form.start0,'480');assert.equal(schedulePost.form.end0,'1200');
 assert.equal(schedulePost.form.start1,'1200');assert.equal(schedulePost.form.end1,'480');
 assert.equal(schedulePost.form.profile1,'2');assert.equal(schedulePost.form.enabled,'1');
 assert.equal(d.nodes.zoneApplyBtn.disabled,true,'legacy zone write locked when schedule enabled');
 const beforeLock=d.posts.length;await d.run('applyZones(true)');assert.equal(d.posts.length,beforeLock);
 await d.run('scheduleRows[1].start_minute=1199;scheduleInputs(true)');assert.equal(d.nodes.scheduleSaveBtn.disabled,true,'one minute overlap rejected');
 const beforeInvalid=d.posts.length;await d.run('saveSchedule()');assert.equal(d.posts.length,beforeInvalid);
 await d.run('scheduleRows[1].start_minute=1201;scheduleInputs(true)');assert.equal(d.nodes.scheduleSaveBtn.disabled,true,'one minute gap rejected while enabled');
 d.nodes.scheduleEnabled.checked=false;await d.run('scheduleInputs(true)');assert.equal(d.nodes.scheduleSaveBtn.disabled,false,'disabled incomplete draft allowed');
 await d.run('saveSchedule()');assert.equal(d.doc.schedule.enabled,false);
 console.log('PASS: overnight schedule form, exact coverage, overlap/gap checks, disabled drafts, legacy write lock');

 await d.run('scheduleRows=[{start_minute:480,end_minute:480,profile_id:1}];scheduleInputs(true)');
 d.nodes.scheduleEnabled.checked=true;await d.run('scheduleInputs(true)');
 assert.equal(await d.run('scheduleDraft().covered'),1440,'equal endpoints allow sole full-day entry');
 await d.run('addScheduleEntry()');assert.equal(d.nodes.scheduleSaveBtn.disabled,true,'full-day plus second row rejected');
 await d.run('scheduleRows=[{start_minute:0,end_minute:0,profile_id:4}];scheduleInputs(true)');assert.equal(d.nodes.scheduleSaveBtn.disabled,true,'unconfigured profile rejected');
 await d.run('scheduleRows=Array.from({length:8},(_,i)=>({start_minute:i*180,end_minute:(i+1)*180%1440,profile_id:1}));scheduleInputs(true)');
 assert.equal(d.nodes.scheduleAddBtn.disabled,true);assert.equal(d.nodes.scheduleSaveBtn.disabled,false);
 await d.run('addScheduleEntry()');assert.equal(await d.run('scheduleRows.length'),8);
 await d.run('scheduleView("timeline")');assert.equal(d.nodes.scheduleTimeline.hidden,false);assert.equal(d.nodes.scheduleClock.hidden,true);
 assert.equal(d.nodes.scheduleTrack.children.length,8);
 await d.run('scheduleView("circle")');assert.equal(d.nodes.scheduleClock.hidden,false);
 console.log('PASS: all-day semantics, eight-window limit, configured-profile validation, both visualizations');

 await d.run('scheduleRows=[{start_minute:0,end_minute:360,profile_id:3}];scheduleInputs(true)');
 d.doc.local_minute=1215;d.doc.time_valid=false;
 await d.run('loadProfiles(false)');
 assert.equal(await d.run('scheduleRows[0].end_minute'),360,'metadata refresh preserves dirty editor');
 assert.match(d.nodes.scheduleClockState.textContent,/noch nicht synchronisiert/);
 d.options.confirm=false;await d.run('reloadFlowDraft()');assert.equal(await d.run('scheduleRows[0].end_minute'),360);
 d.options.confirm=true;await d.run('reloadFlowDraft()');assert.equal(await d.run('scheduleDirty'),false);
 d.doc.schedule.enabled=true;await d.run('loadProfiles(true)');
 d.options.confirm=false;const noSelect=d.posts.length;await d.run('selectProfile(2)');assert.equal(d.posts.length,noSelect);
 d.options.confirm=true;await d.run('selectProfile(2)');assert.equal(d.posts.at(-1).path,'profiles/select');assert.equal(d.doc.schedule.enabled,false);
 assert.equal(d.doc.pending_profile,2);assert.match(d.nodes.profilesActive.textContent,/vorgemerkt/);
 assert.equal(d.nodes.zoneApplyBtn.disabled,true,'pending selection also locks stale legacy writes');
 console.log('PASS: dirty schedule retained, fallback shown, manual override requires confirmation, pending state exposed');

 // An actual revision change refreshes expensive state once; stable revisions
 // do not introduce status/config polling at four Hertz.
 d.doc.pending_profile=0;d.doc.active_profile=2;d.doc.revision++;
 const reads=path=>d.requests.filter(p=>p===path).length;
 const statusBefore=reads('status'),profilesBefore=reads('profiles');
 await d.run('liveRefresh()');await d.tick();
 assert.equal(reads('status'),statusBefore+1);assert.equal(reads('profiles'),profilesBefore+1);
 assert.match(d.nodes.profilesActive.textContent,/Nacht/);
 const after=reads('status');await d.run('liveRefresh()');await d.run('liveRefresh()');assert.equal(reads('status'),after);
 assert.equal(reads('profiles'),profilesBefore+1);
 console.log('PASS: profile switch refreshes snapshot once, stable /live tokens preserve small request budget');

 const broken=await setup({brokenProfiles:true});assert.equal(broken.nodes.profilesUnavailable.hidden,false);assert.equal(broken.nodes.profileCards.children.length,0);
 const rejected=await setup({rejectWrites:true});await rejected.run('openProfileEditor(3);saveProfile()');
 assert.equal(rejected.nodes.profileEditor.hidden,false,'server rejection retains editor for correction');
 assert.match(rejected.nodes.message.textContent,/firmware validation rejected/);
 console.log('PASS: unsupported firmware, invalid server response, server validation errors retain user draft');
 const persisted=await setup();await persisted.run('openProfileEditor(3);saveProfile()');
 assert.match(persisted.nodes.profilesSaveState.textContent,/ausstehend/);
 persisted.doc.save_pending=false;
 await persisted.timers.filter(t=>t.ms===1000).at(-1).fn();await persisted.tick();
 assert.match(persisted.nodes.profilesSaveState.textContent,/Im Gerät gespeichert/);
 persisted.doc.save_failed=true;await persisted.run('refreshProfileSaveStatus()');
 assert.match(persisted.nodes.profilesSaveState.textContent,/fehlgeschlagen/);
 console.log('PASS: bounded post-save confirmation and explicit flash-failure feedback');
 const lostReply=await setup({brokenProfilesAfterWrite:true});
 await lostReply.run('openProfileEditor(3)');lostReply.nodes.profileName.value='Nicht verlieren';
 await lostReply.run('saveProfile()');
 assert.equal(lostReply.posts[0].path,'profiles','POST accepted');
 assert.equal(lostReply.nodes.profileEditor.hidden,false,'accepted write with failed GET retains editor');
 assert.equal(lostReply.nodes.profileName.value,'Nicht verlieren','draft retained after failed GET');
 assert.match(lostReply.nodes.profilesSaveState.textContent,/nicht bestätigt|ausstehend/);
 assert.doesNotMatch(lostReply.nodes.profilesSaveState.textContent,/Im Gerät gespeichert/);
 assert.equal(await lostReply.run('profileWriteUnconfirmed'),true);
 assert.ok(lostReply.timers.some(t=>t.ms===1000),'confirmation still runs when follow-up GET fails');
 const lostSchedule=await setup({brokenProfilesAfterWrite:true});
 lostSchedule.nodes.scheduleEnabled.checked=true;await lostSchedule.run('scheduleInputs(true);saveSchedule()');
 assert.equal(await lostSchedule.run('scheduleDirty'),true,'schedule draft remains dirty until read-back');
 assert.equal(lostSchedule.nodes.scheduleEnabled.checked,true);
 assert.match(lostSchedule.nodes.profilesSaveState.textContent,/nicht bestätigt|ausstehend/);
 console.log('PASS: accepted POST plus failed GET never reports durable save and retains profile/schedule drafts');
 const retry=await setup();retry.doc.revision=2;retry.options.brokenStatus=true;
 await retry.run('liveRefresh()');assert.equal(await retry.run('lastProfileRevision'),1,'failed status does not consume revision');
 retry.options.brokenStatus=false;await retry.run('profileReloadAfter=0;liveRefresh()');
 assert.equal(await retry.run('lastProfileRevision'),2,'later status retry recovers');
 retry.doc.revision=3;retry.options.brokenZones=true;await retry.run('liveRefresh()');
 assert.equal(await retry.run('lastProfileRevision'),2,'failed zones does not consume revision');
 assert.equal(await retry.run('zonesLoaded'),false,'failed reload marks old geometry stale');
 retry.options.brokenZones=false;await retry.run('profileReloadAfter=0;zoneNextRetryAt=0;liveRefresh()');
 assert.equal(await retry.run('lastProfileRevision'),3);assert.equal(await retry.run('zonesLoaded'),true);
 console.log('PASS: transient status/zone failure keeps revision pending and recovers coherent geometry on retry');
 const atomic=await setup({atomicConfig:{left_deg:-60,right_deg:75,speed_deg_s:12,accel_deg_s2:40,dwell_ms:500}});
 assert.equal(atomic.nodes.zoneLeft.value,-60);assert.equal(atomic.nodes.zoneRight.value,75);
 assert.equal(await atomic.run('lastStatus.config.left_deg'),-60,'same-snapshot bounds win over earlier /status');
 assert.equal(await atomic.run('lastStatus.config.right_deg'),75);
 console.log('PASS: /zones atomic geometry is preferred over stale /status at a schedule boundary');
})().catch(e=>{console.error(e);process.exitCode=1;});
