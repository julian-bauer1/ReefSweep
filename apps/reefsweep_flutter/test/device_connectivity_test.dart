import 'dart:convert';

import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:package_info_plus/package_info_plus.dart';
import 'package:reefsweep/src/version_label.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_state.dart';
import 'package:reefsweep/src/device.dart';
import 'package:reefsweep/src/device_store.dart';
import 'package:reefsweep/src/models.dart';

class _MemoryStore extends ReefDeviceStore {
  @override
  Future<List<ReefDevice>> load() async => [];

  @override
  Future<void> save(List<ReefDevice> devices) async {}
}

http.Response _json(Map<String, dynamic> value, [int status = 200]) =>
    http.Response(jsonEncode(value), status,
        headers: const {'content-type': 'application/json'});

void main() {
  test('network errors are readable and identity errors remain visible', () {
    final message = deviceConnectionMessage(
      'ClientException with SocketException: No route to host', '192.168.178.101');
    expect(message, contains('192.168.178.101'));
    expect(message, isNot(contains('SocketException')));
    expect(deviceConnectionMessage('Geräte-ID stimmt nicht', 'host'), 'Geräte-ID stimmt nicht');
  });

  testWidgets('opened device shows Online and changes to Offline after refresh failure',
      (tester) async {
    PackageInfo.setMockInitialValues(
      appName: 'ReefSweep', packageName: 'io.reefsweep.reefsweep',
      version: '0.2.10', buildNumber: '20', buildSignature: '',
    );
    var fail = false;
    const id = 'reefsweep-connectivity-test';
    final api = ReefApi(MockClient((request) async {
      if (fail) return _json({'ok': false, 'error': 'offline'}, 503);
      switch (request.url.path) {
        case '/api/v1/device':
          return _json({
            'ok': true,
            'device_id': id,
            'device_name': 'Test Reef',
            'api_version': 1,
            'api_minor': 4,
          });
        case '/api/v1/status':
          return _json({
            'ok': true,
            'firmware': '0.9.5-dev',
            'position_deg': 0,
            'mode': 'OFF',
            'motion_state': 'IDLE',
            'zone_index': 0,
            'zone_count': 1,
            'config': {'left_deg': -45, 'right_deg': 45},
          });
        case '/api/v1/zones':
          return _json({
            'ok': true,
            'safety_min_deg': -90,
            'safety_max_deg': 90,
            'config': {'left_deg': -45, 'right_deg': 45},
            'zones': {
              'count': 1,
              'boundaries': <double>[],
              'speeds': [5],
              'pauses': <int>[],
            },
          });
        default:
          return _json({'ok': false, 'error': 'unexpected'}, 404);
      }
    }));
    final state = ReefAppState(api, _MemoryStore());
    state.devices[id] = const ReefDevice(
      id: id,
      name: 'Test Reef',
      host: 'reef-test.local',
    );

    await tester.pumpWidget(
      MaterialApp(home: ReefDevicePage(state: state, id: id)),
    );
    await tester.pump();
    await tester.pump(const Duration(milliseconds: 20));
    await tester.pump();

    expect(find.text('Online'), findsOneWidget);
    expect(state.offline.contains(id), isFalse);
    expect(find.text('Firmware: 0.9.5-dev'), findsOneWidget);

    fail = true;
    await tester.tap(find.byTooltip('Status aktualisieren'));
    await tester.pump();
    await tester.pump(const Duration(milliseconds: 20));
    await tester.pump();

    expect(find.text('Offline'), findsOneWidget);
    expect(state.offline.contains(id), isTrue);
    expect(find.text('App 0.2.10 · Build 20'), findsOneWidget);
    expect(find.text('Firmware zuletzt bekannt: 0.9.5-dev'), findsOneWidget);
    expect(find.text('Motorstatus unbekannt'), findsOneWidget);
    expect(find.textContaining('Referenzierung erforderlich'), findsNothing);
    fail = false;
    await tester.tap(find.text('Erneut verbinden'));
    await tester.pump();
    await tester.pump(const Duration(milliseconds: 20));
    expect(find.text('Online'), findsOneWidget);
    expect(tester.takeException(), isNull);

    await tester.pumpWidget(const SizedBox.shrink());
    state.dispose();
  });
}
