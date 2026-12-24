import 'package:flutter_test/flutter_test.dart';
import 'package:reefsweep/src/models.dart';

void main() {
  test('stable device identity across changed IP', () {
    const doc={'ok':true,'api_version':1,'device_id':'reefsweep-1e7159','device_name':'ReefSweep',
      'capabilities':{'zones_max':6,'position_feedback':false}};
    final a=ReefDevice.fromJson(doc,'192.168.178.159');
    final b=ReefDevice.fromJson(doc,'192.168.178.176');
    expect(a.id,b.id); expect(a.host,isNot(b.host));
  });
  test('one zone is valid even at complete 180 degree travel', () {
    const z=ReefZones(left:-90,right:90,count:1,boundaries:[],speeds:[12],pauses:[],
      minSafety:-90,maxSafety:90);
    expect(z.validate(),isNull);expect(z.toForm()['count'],'1');
  });
  test('ordered six zones, no overlap', () {
    const z=ReefZones(left:-90,right:90,count:6,
      boundaries:[-60,-30,0,30,60],speeds:[10,11,12,13,14,15],
      pauses:[0,10,20,30,40],minSafety:-90,maxSafety:90);
    expect(z.validate(),isNull);
    expect(z.toForm()['boundary5'],'60.0');
  });
  test('overlap and bad limits rejected', () {
    const z=ReefZones(left:-40,right:40,count:3,boundaries:[10,5],
      speeds:[10,10,10],pauses:[0,0],minSafety:-90,maxSafety:90);
    expect(z.validate(),isNotNull);
  });
  test('zones parse actual firmware response shape', () {
    final z=ReefZones.fromJson({'ok':true,'safety_min_deg':-90,'safety_max_deg':90,
      'zones':{'count':1,'boundaries':[0,0,0,0,0],'speeds':[12,0,0,0,0,0],
      'pauses':[0,0,0,0,0]}}).withLimits(-10,10);
    expect(z.count,1);expect(z.validate(),isNull);
  });
}
