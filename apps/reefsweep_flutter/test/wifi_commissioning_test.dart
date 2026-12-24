import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/wifi_models.dart';

void main() {
  ReefWifiStatus wifiState(String code, String phase, {String ssid = ''}) =>
    ReefWifiStatus.fromJson(<String, dynamic>{
      'device_id': 'reefsweep-123456',
      'sta_connected': phase == 'connected',
      'sta_ip': '192.168.178.45',
      'wifi_ssid': ssid,
      'sta_ssid': ssid,
      'wifi_join_error': code,
      'wifi_join_phase': phase,
    });

  test('authentication failure is not reported as confirmed connection', () {
    final state = wifiState('auth_failed', 'failed', ssid: 'ReefHome');
    expect(state.connectedTo('ReefHome'), isFalse);
    expect(state.failureDescription, contains('Authentifizierung'));
    expect(state.failureDescription, contains('Passwort'));
  });

  test('SSID not found, timeout, EEPROM save failure have distinct messages', () {
    expect(wifiState('ssid_not_found', 'failed').failureDescription,
      contains('WLAN nicht gefunden'));
    expect(wifiState('timeout', 'failed').failureDescription,
      contains('Zeitüberschreitung'));
    expect(wifiState('save_failed', 'failed').failureDescription,
      contains('dauerhaft gespeichert'));
  });

  test('successful join must be for the requested network, not old WLAN', () {
    final old = wifiState('', 'connected', ssid: 'OldHome');
    expect(old.connectedTo('NewHome'), isFalse);
    final newHome = wifiState('', 'connected', ssid: 'NewHome');
    expect(newHome.connectedTo('NewHome'), isTrue);
    final mismatchedActual = ReefWifiStatus.fromJson({
      'sta_connected': true,
      'wifi_ssid': 'NewHome',
      'sta_ssid': 'OldHome',
      'wifi_join_phase': 'connected',
    });
    expect(mismatchedActual.connectedTo('NewHome'), isFalse);
  });

  test('AP shutdown confirmation verifies stable device identity', () async {
    var confirmed = 0;
    final api = ReefApi(MockClient((request) async {
      if (request.url.path.endsWith('/device')) {
        return http.Response('''{"ok":true,"device_id":"reefsweep-123456",
          "api_version":1}''', 200);
      }
      if (request.url.path.endsWith('/wifi/confirm')) {
        expect(request.method, 'POST');
        expect(request.bodyFields['device_id'], 'reefsweep-123456');
        confirmed++;
        return http.Response('{"ok":true,"confirmed":true}', 200);
      }
      return http.Response('{"ok":false,"error":"not found"}', 404);
    }));
    await expectLater(api.confirmWifi('192.168.178.45', 'reefsweep-999999'),
      throwsA(isA<ReefApiException>()));
    expect(confirmed, 0);
    await api.confirmWifi('192.168.178.45', 'reefsweep-123456');
    expect(confirmed, 1);
    api.close();
  });
}
