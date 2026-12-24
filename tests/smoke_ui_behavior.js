'use strict';
/* Browser UI regression against ReefSweep M6 clean API. */
const assert=require('node:assert/strict');
const vm=require('node:vm');
const fs=require('node:fs');
const html=fs.readFileSync('docs/web_preview.html','utf8');
const script=html.split('<script>')[1].split('</script>')[0];
class Node {
 constructor(id=''){this.id=id;this.hidden=false;this.disabled=false;this.value='';this.textContent='';this.innerHTML='';this.children=[];this.dataset={};this.style={};this.attrs={};this.classes=new Set();this.classList={toggle:(c,on)=>{if(on)this.classes.add(c);else this.classes.delete(c);},contains:c=>this.classes.has(c)};}
 setAttribute(k,v){this.attrs[k]=v;}
 append(...nodes){this.children.push(...nodes);}
 appendChild(n){this.children.push(n);}
 replaceChildren(...nodes){this.children=[...nodes];}
}
function fakeDOM(){
 const nodes={};
 for(const m of html.matchAll(/\bid="([^"]+)"/g))nodes[m[1]]=new Node(m[1]);
 const document={getElementById:id=>nodes[id]||null,createElement:()=>new Node(),
  querySelectorAll(selector){if(selector==='#zoneFields input, #zoneCount, #zoneLeft, #zoneRight')return Object.keys(nodes).filter(k=>k.startsWith('zoneSpeed')||k.startsWith('zoneBoundary')||k.startsWith('zonePause')||k==='zoneCount'||k==='zoneLeft'||k==='zoneRight').map(k=>nodes[k]);return [];}};
 return {document,nodes};
}
const clone=v=>JSON.parse(JSON.stringify(v));
const cfg=()=>({left_deg:-10,right_deg:10,speed_deg_s:12,accel_deg_s2:40,dwell_ms:500});
const newStatus=()=>({ok:true,mode:'STOPPED',armed:false,position_deg:0,manual_target_deg:0,motion_state:'STOPPED',pulse_us:0,velocity_deg_s:0,feed_remaining_ms:0,free_heap:46000,uptime_ms:30000,network_mode:'AP+STA',sta_connected:true,sta_ip:'192.168.178.159',ap_active:true,ap_remaining_ms:540000,ap_clients:1,hostname:'reefsweep-123456',ip:'192.168.178.159',wifi_ssid:'Home',local_time:'2026-10-26 20:10:00 CET',time_valid:true,save_pending:false,save_failed:false,zone_count:1,zone_index:0,calibration_settled:false,connection_state:'connected',wifi_status_code:3,wifi_rssi_dbm:-53,autostart:false,last_saved_position_deg:0,config:cfg()});
function makeState(){return {zones:{count:1,boundaries:[0,0,0,0,0],speeds:[12,0,0,0,0,0],pauses:[0,0,0,0,0]},safety_min_deg:-90,safety_max_deg:90};}
async function setup(path='/', options={}){
 const {document,nodes}=fakeDOM(),status=newStatus(),profile=makeState(),actions=[],timers=[],intervals=[],requests=[];
 const fetch=async (url,opts={})=>{
  const op=url.replace(/^\/api\/v1\//,'').split('?')[0];
  requests.push(op);
  const form=new URLSearchParams(opts.body||'');const val=k=>form.get(k);
  if(op==='status')return {ok:true,json:async()=>clone(status)};
  if(op==='live')return {ok:true,json:async()=>({ok:true,position_deg:status.position_deg})};
  if(op==='zones' && !opts.method)return {ok:true,json:async()=>{if(options.brokenZones)throw Error('bad JSON');return {ok:true,...clone(profile)};}};
  if(op==='wifi/scan')return {ok:true,json:async()=>({ok:true,scanning:false,networks:[{ssid:'Home',rssi:-50,open:false,aps:4}]})};
  if(op==='action'){
   const cmd=val('cmd');actions.push(cmd);
   if(cmd==='start')Object.assign(status,{mode:'AUTO',armed:true,autostart:true});
   if(cmd==='stop')Object.assign(status,{mode:'STOPPED',autostart:false});
   if(cmd==='off')Object.assign(status,{mode:'STOPPED',armed:false,autostart:false});
   if(cmd==='feed')Object.assign(status,{mode:'FEED_PAUSE',feed_remaining_ms:300000});
   if(cmd==='manual')Object.assign(status,{mode:'MANUAL',armed:true,manual_target_deg:Number(val('angle'))});
  }
  if(op==='zones'){
   const count=Number(val('count'));
   const next={left_deg:Number(val('left')),right_deg:Number(val('right')),speed_deg_s:Number(val('speed1')),accel_deg_s2:Number(val('accel')),dwell_ms:Number(val('dwell'))};
   const boundaries=Array.from({length:count-1},(_,i)=>Number(val('boundary'+(i+1))));
   const speeds=Array.from({length:count},(_,i)=>Number(val('speed'+(i+1))));
   const pauses=Array.from({length:count-1},(_,i)=>Number(val('pause'+(i+1))));
   const edges=[next.left_deg,...boundaries,next.right_deg];
   const valid=count>=1&&count<=6&&next.left_deg>=-90&&next.right_deg<=90&&
    edges.every((e,i)=>!i||e-edges[i-1]>=1)&&status.position_deg>=next.left_deg&&
    status.position_deg<=next.right_deg&&speeds.every(v=>v>=0.2&&v<=90)&&
    pauses.every(v=>Number.isInteger(v)&&v>=0&&v<=120000);
   if(!valid)return {ok:false,status:422,json:async()=>({ok:false,error:'invalid zones or live position'})};
   actions.push('zones');status.config=next;status.zone_count=count;status.zone_index=0;
   profile.zones={count,boundaries,speeds,pauses};
  }
  if(op==='config'){
   actions.push('config');Object.assign(status.config,{accel_deg_s2:Number(val('accel')),dwell_ms:Number(val('dwell'))});
  }
  if(op==='save')actions.push('save');
  return {ok:true,json:async()=>({ok:true})};
 };
 const context=vm.createContext({document,location:{pathname:path},fetch,URLSearchParams,confirm:()=>true,console,setInterval:(fn,ms)=>{intervals.push({fn,ms});return intervals.length;},setTimeout:(fn,ms)=>{timers.push({fn,ms,canceled:false});return timers.length;},clearTimeout:id=>{if(timers[id-1])timers[id-1].canceled=true;}});
 vm.runInContext(script,context);
 const tick=async()=>{await new Promise(r=>setImmediate(r));await new Promise(r=>setImmediate(r));};
 await tick();await tick();
 return {context,nodes,status,profile,actions,timers,intervals,requests,tick,run:async command=>{await vm.runInContext(command,context);await tick();}};
}
(async()=>{
 const d=await setup('/');
 // Customer view: one light position poll, not repeated full status/zone reads.
 assert.equal(d.intervals.length,1);
 assert.equal(d.intervals[0].ms,250);
 const beforeLiveStatus=d.requests.filter(q=>q==='status').length;
 const beforeLiveZones=d.requests.filter(q=>q==='zones').length;
 d.status.position_deg=13.5;
 await d.run('liveRefresh()');
 assert.equal(vm.runInContext('lastStatus.position_deg',d.context),13.5);
 assert.equal(d.requests.filter(q=>q==='status').length,beforeLiveStatus);
 assert.equal(d.requests.filter(q=>q==='zones').length,beforeLiveZones);
 assert.equal(d.requests.filter(q=>q==='live').length,1);
 assert.equal(d.nodes.pageCustomer.hidden,false);
 assert.equal(d.nodes.pageDebug.hidden,true);
 assert.equal(d.nodes.zoneCount.value,'1');
 assert.equal(d.nodes.zoneRow1.hidden,false);
 assert.equal(d.nodes.zoneRow2.hidden,true);
 assert.equal(d.nodes.zoneBoundaryRow1.hidden,true);
 assert.equal(d.nodes.zonePauseRow1.hidden,true);
 assert.match(d.nodes.zoneArcSvg.innerHTML,/stroke="#526372"/,'mechanical range background');
 assert.match(d.nodes.zoneArcSvg.innerHTML,/>-90°<\/text>/);
 assert.match(d.nodes.zoneArcSvg.innerHTML,/>90°<\/text>/);
 assert.match(d.nodes.zoneArcSvg.innerHTML,/>-60°<\/text>/);
 assert.match(d.nodes.zoneArcSvg.innerHTML,/>60°<\/text>/);
 assert.match(d.nodes.zoneArcSvg.attrs['aria-label'],/Mechanischer Bereich -90.0 bis 90.0 Grad/);
 const left=vm.runInContext('zonePoint(-90)',d.context),mid=vm.runInContext('zonePoint(0)',d.context),right=vm.runInContext('zonePoint(90)',d.context);
 assert.ok(left[0]<mid[0]&&mid[0]<right[0],'complete left-to-right 180-degree geometry');
 assert.ok(Math.abs(mid[1]-60)<.01&&Math.abs(left[1]-180)<.01&&Math.abs(right[1]-180)<.01,'apex and both endpoints are on full semicircle');
 vm.runInContext("lastZones.safety_min_deg=-135;lastZones.safety_max_deg=135;drawZoneArc({count:1,left:-10,right:10,bounds:[],speeds:[12],pauses:[],error:''})",d.context);
 assert.match(d.nodes.zoneArcSvg.attrs['aria-label'],/Mechanischer Bereich -135.0 bis 135.0 Grad/,'270-degree range rendered dynamically');
 vm.runInContext("lastZones.safety_min_deg=-90;lastZones.safety_max_deg=90;drawZoneArc({count:1,left:-10,right:10,bounds:[],speeds:[12],pauses:[],error:''})",d.context);

 assert.match(d.nodes.zoneArcSvg.innerHTML,/#25c2ae/,'configured single zone colored');
 assert.match(d.nodes.zoneArcSvg.innerHTML,/0.0°/,'current commanded position visible in arc');
 assert.equal(d.nodes.zoneLegend.children.length,1);
 assert.equal(d.nodes.zoneSaveBtn.disabled,false);
 // Full 180-degree customer input: -90..+90 is valid in the upgraded
 // uncalibrated servo profile and can be applied while AUTO is running.
 d.nodes.zoneLeft.value='-90';d.nodes.zoneRight.value='90';
 await d.run('zoneInputs()');
 assert.equal(d.nodes.zoneSaveBtn.disabled,false,'full sweep enabled in web validator');
 assert.equal(d.nodes.zoneLeft.classes.has('invalid'),false,'valid -90 must never be red');
 // A bad draft previously left a sticky red outline on the outer angle.
 d.nodes.zoneLeft.value='-91';await d.run('zoneInputs()');
 assert.equal(d.nodes.zoneLeft.classes.has('invalid'),true,'invalid -91 highlighted');
 d.nodes.zoneLeft.value='-90';await d.run('zoneInputs()');
 assert.equal(d.nodes.zoneLeft.classes.has('invalid'),false,'red border must clear on valid -90');
 assert.equal(d.nodes.zoneSaveBtn.disabled,false,'submit re-enabled after correction');

 await d.run('toggleAuto()');
 await d.run('applyZones(false)');
 assert.equal(d.status.mode,'AUTO','full sweep live accepted without stop');
 assert.equal(d.status.config.left_deg,-90);
 assert.equal(d.status.config.right_deg,90);
 d.nodes.zoneLeft.value='-90.5';
 await d.run('zoneInputs()');
 assert.equal(d.nodes.zoneSaveBtn.disabled,true,'outside hardware sweep rejected');
 d.nodes.zoneLeft.value='-90';await d.run('zoneInputs()');
 assert.equal(d.status.mode,'AUTO');
 assert.equal(d.nodes.toggleAutoBtn.attrs['aria-pressed'],'true');
 await d.run('toggleAuto()');assert.equal(d.status.mode,'STOPPED');
 await d.run('toggleAuto()');assert.equal(d.status.mode,'AUTO');
 await d.run('toggleFeed()');assert.equal(d.status.mode,'FEED_PAUSE');
 await d.run('toggleFeed()');assert.equal(d.status.mode,'AUTO');
 // Six zones: five boundaries, five optional pauses, distinct colors, no duplicate position widget.
 d.nodes.zoneCount.value='6';await d.run('zoneCountChanged()');
 assert.equal(d.nodes.zoneRow6.hidden,false);
 assert.equal(d.nodes.zoneBoundaryRow5.hidden,false);
 assert.equal(d.nodes.zonePauseRow5.hidden,false);
 assert.equal(d.nodes.zoneBoundaryRow1.hidden,false);
 const validOne='zoneInputs()'; await d.run(validOne);
 assert.equal(d.nodes.zoneSaveBtn.disabled,false);
 for(let i=1;i<=6;i++)d.nodes['zoneSpeed'+i].value=String(2+i);
 for(let i=1;i<=5;i++)d.nodes['zonePause'+i].value='0';
 // Deliberate overlap: no HTTP writes and no running-mode changes.
 d.nodes.zoneBoundary3.value=d.nodes.zoneBoundary2.value;
 await d.run('zoneInputs()');
 assert.equal(d.nodes.zoneSaveBtn.disabled,true);
 assert.equal(d.nodes.zoneValidation.classes.has('bad'),true);
 const before=d.actions.length;
 await d.run('applyZones(true)');
 assert.equal(d.actions.length,before,'invalid form never sent');
 assert.equal(d.status.mode,'AUTO');
 // Restore evenly spaced six zones and atomically update while still running.
 d.nodes.zoneBoundary3.value='0';await d.run('zoneInputs()');
 const starts=d.actions.filter(x=>x==='start'||x==='stop').length;
 await d.run('applyZones(true)');
 assert.equal(d.status.mode,'AUTO');
 assert.equal(d.status.zone_count,6);
 assert.ok(d.actions.includes('zones'));
 assert.ok(d.actions.includes('save'));
 assert.equal(d.nodes.zoneValidation.hidden,false,'valid notice remains initially visible');
 const hide=d.timers.filter(t=>t.ms===10000&&!t.canceled).at(-1);
 assert.ok(hide,'a 10-second validity-dismiss timer is scheduled after saving');
 hide.fn();
 assert.equal(d.nodes.zoneValidation.hidden,true,'valid notice disappears after 10s');
 await d.run('zoneInputs()');
 assert.equal(d.nodes.zoneValidation.hidden,true,'polling must not reshow dismissed success');
 await d.run('zoneInputs(true)');
 assert.equal(d.nodes.zoneValidation.hidden,false,'new edit reopens zone validation');
 assert.equal(d.actions.filter(x=>x==='start'||x==='stop').length,starts);
 assert.equal(d.nodes.zoneLegend.children.length,6);
 assert.match(d.nodes.zoneArcSvg.innerHTML,/#bed667/,'sixth zone has own color');
 // Switch back to one zone while rotating; the full active sweep is one colored arc.
 d.nodes.zoneCount.value='1';await d.run('zoneCountChanged()');
 assert.equal(d.nodes.zoneRow2.hidden,true);
 assert.equal(d.nodes.zoneBoundaryRow1.hidden,true);
 assert.equal(d.nodes.zonePauseRow1.hidden,true);
 d.nodes.zoneSpeed1.value='7.5';await d.run('zoneInputs()');
 await d.run('applyZones(true)');
 assert.equal(d.status.mode,'AUTO');
 assert.equal(d.status.zone_count,1);
 assert.equal(d.profile.zones.speeds[0],7.5);
 assert.equal(d.nodes.zoneLegend.children.length,1);
 // An unsafe new swing is rejected with no motor stop.
 d.status.position_deg=15;await d.run('refresh()');
 const previous=d.actions.length;
 d.nodes.zoneLeft.value='-8';d.nodes.zoneRight.value='8';await d.run('zoneInputs()');
 assert.equal(d.nodes.zoneSaveBtn.disabled,true);
 await d.run('applyZones(true)');
 assert.equal(d.actions.length,previous);
 assert.equal(d.status.mode,'AUTO');
 // Contract regression: an invalid /zones response must not freeze the position
 // display or enable controls with invented default zone data. A later GET
 // after a short retry must fully restore the zone editor.
 const options={brokenZones:true};
 const failed=await setup('/',options);
 assert.equal(failed.nodes.zoneSaveBtn.disabled,true,'disable editing when /zones cannot be parsed');
 failed.status.position_deg=-10;
 await failed.run('refresh()');
 assert.match(failed.nodes.zoneArcSvg.innerHTML,/-10.0°/,'live position visible even if zones API is down');
 assert.match(failed.nodes.zoneArcSvg.innerHTML,/#526372/,'full arc remains visible as grey reference');
 options.brokenZones=false;
 await failed.run('zoneNextRetryAt=0; refresh()');
 assert.equal(vm.runInContext('zonesLoaded',failed.context),true,'retry restores actual saved zones');
 assert.equal(failed.nodes.zoneSaveBtn.disabled,false,'valid loaded zones re-enable editing');
 const x=await setup('/debug');
 assert.equal(x.intervals.length,0,'debug view must never auto-poll');
 const debugRequests=x.requests.length;
 await x.run('liveRefresh()');
 assert.equal(x.requests.length,debugRequests,'debug view must not fetch live position');
 assert.equal(x.nodes.pageCustomer.hidden,true);
 assert.equal(x.nodes.pageDebug.hidden,false);
 assert.ok(x.nodes.debugGrid.children.length>=15);
 assert.ok(x.nodes.wifiSelect.children[1].textContent.includes('4 APs'));
 await x.run('toggleAuto()');
 x.nodes.accel.value='60';x.nodes.dwell.value='750';
 const bef=x.actions.filter(a=>a==='start'||a==='stop').length;
 await x.run('applyConfig(true)');
 assert.equal(x.status.mode,'AUTO');
 assert.equal(x.status.config.dwell_ms,750);
 assert.equal(x.actions.filter(a=>a==='start'||a==='stop').length,bef);
 console.log('PASS: one..six zones, dynamic 180/270-degree arc, dynamic fields, overlap validation, live save without Stop/Start, customer/debug navigation');
})().catch(e=>{console.error(e);process.exitCode=1;});
