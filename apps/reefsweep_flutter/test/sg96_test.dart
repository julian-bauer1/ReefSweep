import 'dart:convert';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/profiles_models.dart';

void main() {
  test('SG96 live exposes faults and due times without breaking older units', () {
    final s = ReefLiveSnapshot.fromJson({'position_deg': -90, 'm':'STOPPED','f':4,'d':-1});
    expect(s.flags, 4);
    expect(s.mode, 'STOPPED');
    expect(s.due, -1);
    expect(ReefLiveSnapshot.fromJson({'position_deg': 0}).flags, isNull);
  });
  test('wide working range checks signed endpoints and prevents overtravel', () {
    final z = ReefZones(left:-157.5, right:157.5, count:1, speeds:[5], pauses:[],
        boundaries:[],minSafety:-157.5,maxSafety:157.5);
    expect(z.validate(), isNull);
    expect(z.withLimits(-158,90).validate(), isNotNull);
    expect(z.withLimits(double.nan,90).validate(), isNotNull);
  });
  test('home from current position is explicit and bound to the unit ID', () async {
    final api = ReefApi(MockClient((request) async {
      expect(request.url.path, '/api/v1/service');
      expect(request.bodyFields, {'cmd':'home','free_start':'1','device_id':'reefsweep-test'});
      return http.Response(jsonEncode({'ok':true}), 200);
    }));
    await api.serviceCommand('reef.local','home',{'free_start':'1','device_id':'reefsweep-test'});
    api.close();
  });
}
