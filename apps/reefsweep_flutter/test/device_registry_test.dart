import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_state.dart';
import 'package:reefsweep/src/device_store.dart';
import 'package:reefsweep/src/models.dart';

class _Store extends ReefDeviceStore {
  List<ReefDevice> persisted;
  _Store(this.persisted);
  @override Future<List<ReefDevice>> load() async => [...persisted];
  @override Future<void> save(List<ReefDevice> devices) async {
    persisted = [...devices];
  }
}

void main() {
  test('second unit and DHCP changes keep distinct IDs and local aliases', () async {
    const first = ReefDevice(id: 'reefsweep-111111',
      name: 'Pumpe links', host: '192.168.178.20');
    const second = ReefDevice(id: 'reefsweep-222222',
      name: 'Pumpe rechts', host: '192.168.178.21');
    final store = _Store([first, second]);
    final state = ReefAppState(ReefApi(MockClient((request) async {
      if (request.url.path.endsWith('/device')) {
        final id = request.url.host == '192.168.178.21'
            ? 'reefsweep-222222' : 'reefsweep-111111';
        return http.Response('{"ok":true,"device_id":"$id","api_version":1}', 200);
      }
      return http.Response('{"ok":true,"mode":"STOPPED","position_deg":0}', 200);
    })), store);
    await state.initialize();
    expect(state.devices.length, 2);
    state.discovery.onDevice?.call(first.copyWith(host: '192.168.178.99'));
    await Future<void>.delayed(const Duration(milliseconds: 50));
    expect(state.devices.length, 2);
    expect(state.devices[first.id]!.host, '192.168.178.99');
    expect(state.devices[first.id]!.name, 'Pumpe links');
    expect(state.devices[second.id]!.host, second.host);
    expect(store.persisted.length, 2);
    state.dispose();
  });

  test('legacy AP address is migrated, so another unit cannot be controlled', () async {
    const legacy = ReefDevice(id: 'reefsweep-333333',
      name: 'Alte Einheit', host: '192.168.4.1');
    final store = _Store([legacy]);
    final state = ReefAppState(ReefApi(MockClient((_) async =>
      http.Response('{"ok":false,"error":"offline"}', 404))), store);
    await state.initialize();
    expect(state.devices[legacy.id]!.host, 'reefsweep-333333.local');
    expect(store.persisted.single.host, 'reefsweep-333333.local');
    await expectLater(state.addDevice(legacy), throwsA(isA<ReefApiException>()));
    state.dispose();
  });
}
