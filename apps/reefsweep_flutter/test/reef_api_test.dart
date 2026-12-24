import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/models.dart';

void main() {
  test('uses actual ReefSweep endpoints and form fields', () async {
    final seen=<String>[];
    final api=ReefApi(MockClient((req) async {
      seen.add('${req.method} ${req.url.path}');
      if (req.url.path.endsWith('/device')) {
        return http.Response('''{"ok":true,"api_version":1,
        "device_id":"reefsweep-123456","device_name":"ReefSweep",
        "capabilities":{"zones_max":6}}''',200);
      }
      if(req.url.path.endsWith('/zones') && req.method=='POST') {
        expect(req.bodyFields['speed1'],'14.0');
        return http.Response('{"ok":true}',200);
      }
      return http.Response('{"ok":false,"error":"Not found"}',404);
    }));
    final device=await api.identify('192.168.4.1');
    expect(device.id,'reefsweep-123456');
    await api.setZones(device.host,const ReefZones(left:-10,right:10,count:1,
      speeds:[14],boundaries:[],pauses:[],minSafety:-90,maxSafety:90));
    expect(seen,['GET /api/v1/device','POST /api/v1/zones']);
    api.close();
  });
}
