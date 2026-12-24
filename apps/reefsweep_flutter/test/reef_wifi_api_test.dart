import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/wifi_models.dart';

void main() {
  test('network scan, Wi-Fi onboarding and status use local firmware API', () async {
    final seen = <String>[];
    final api = ReefApi(MockClient((request) async {
      seen.add('${request.method} ${request.url}');
      if (request.url.path.endsWith('/wifi/scan')) {
        expect(request.url.queryParameters['refresh'], '1');
        return http.Response('''{"ok":true,"scanning":false,"networks":[
          {"ssid":"Aquarium 2.4","rssi":-46,"open":false,"aps":2},
          {"ssid":"Guest","rssi":-65,"open":true,"aps":1}]}''', 200);
      }
      if (request.url.path.endsWith('/wifi') && request.method == 'POST') {
        expect(request.bodyFields['ssid'], 'Aquarium 2.4');
        expect(request.bodyFields['password'], 'secretpass123');
        return http.Response('{"ok":true,"connecting":true}', 202);
      }
      if (request.url.path.endsWith('/wifi/status')) {
        return http.Response('''{"ok":true,"device_id":"reefsweep-abcdef",
          "ap_active":true,"ap_ip":"192.168.4.1","ap_remaining_ms":450000,
          "sta_connected":true,"sta_ip":"192.168.178.65",
          "wifi_ssid":"Aquarium 2.4","connection_state":"connected"}''', 200);
      }
      return http.Response('{"ok":false,"error":"not found"}', 404);
    }));

    final ReefWifiScan scan = await api.wifiScan('192.168.4.1', refresh: true);
    expect(scan.networks.length, 2);
    expect(scan.networks.first.accessPoints, 2);
    await api.configureWifi('192.168.4.1', 'Aquarium 2.4', 'secretpass123');
    final ReefWifiStatus status = await api.wifiStatus('192.168.4.1');
    expect(status.deviceId, 'reefsweep-abcdef');
    expect(status.stationIp, '192.168.178.65');
    expect(status.stationConnected, isTrue);
    expect(seen.length, 3);
    api.close();
  });

  test('wifiStatus falls back to firmware /status; rejects invalid credentials', () async {
    final paths = <String>[];
    final api = ReefApi(MockClient((request) async {
      paths.add(request.url.path);
      if (request.url.path.endsWith('/wifi/status')) {
        return http.Response('{"ok":false,"error":"not found"}', 404);
      }
      return http.Response('''{"ok":true,"ap_active":true,
        "ap_ip":"192.168.4.1","sta_connected":false,
        "connection_state":"not_configured"}''', 200);
    }));
    final status = await api.wifiStatus('192.168.4.1');
    expect(status.accessPointActive, true);
    expect(paths, ['/api/v1/wifi/status', '/api/v1/status']);
    await expectLater(api.configureWifi('192.168.4.1', 'Home', 'short'),
      throwsA(isA<ReefApiException>()));
    api.close();
  });

  test('refuses identity mismatch before sending a motor command', () async {
    var actions = 0;
    final api = ReefApi(MockClient((request) async {
      if (request.url.path.endsWith('/device')) {
        return http.Response('{"ok":true,"device_id":"reefsweep-222222","api_version":1}', 200);
      }
      if (request.url.path.endsWith('/action')) actions++;
      return http.Response('{"ok":true}', 200);
    }));
    await expectLater(
      api.assertIdentity('192.168.178.50', 'reefsweep-111111'),
      throwsA(isA<ReefApiException>()));
    expect(actions, 0);
    api.close();
  });

  test('device identity, not IP, separates two units', () {
    final first = ReefDevice.fromJson(const {
      'ok': true, 'device_id': 'reefsweep-111111', 'api_version': 1,
    }, '192.168.178.31');
    final second = ReefDevice.fromJson(const {
      'ok': true, 'device_id': 'reefsweep-222222', 'api_version': 1,
    }, '192.168.178.32');
    final updated = first.copyWith(host: '192.168.178.99');
    expect(first.id, isNot(second.id));
    expect(updated.id, first.id);
    expect(updated.host, '192.168.178.99');
  });
}
