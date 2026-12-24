import 'dart:convert';
import 'dart:typed_data';

import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_state.dart';
import 'package:reefsweep/src/device_store.dart';
import 'package:reefsweep/src/firmware_update_page.dart';
import 'package:reefsweep/src/firmware_update_service.dart';
import 'package:reefsweep/src/models.dart';

const deviceId = 'reefsweep-123456';
const deviceHost = '192.168.1.42';

class _NoDeviceStore extends ReefDeviceStore {
  @override Future<List<ReefDevice>> load() async => [];
  @override Future<void> save(List<ReefDevice> devices) async {}
}

class _ReleaseRepo extends ReefFirmwareRepository {
  _ReleaseRepo(super.client) : super(repository: 'reef-test/releases');
  @override Future<ReefFirmwareRelease> latest(String board) async =>
      ReefFirmwareRelease(board: board, version: '0.6.4',
        asset: 'reefsweep-d1-mini-v0.6.4-signed.bin', size: 300,
        checksum: List<String>.filled(64, '0').join(),
        downloadUrl: Uri.parse('https://github.com/reef-test/releases/download/v0.6.4/fw.bin'));
  @override Future<Uint8List> downloadVerified(ReefFirmwareRelease release) async =>
      throw StateError('No download should happen before serial unlock');
}

class _Scenario {
  String mode;
  bool armed;
  bool autostart;
  bool savePending = false;
  bool saveFailed = false;
  int offCount = 0;
  int uploadCount = 0;
  late final MockClient client;
  late final ReefAppState app;
  late final _ReleaseRepo repo;

  _Scenario({this.mode = 'AUTO', this.armed = true, this.autostart = true}) {
    client = MockClient((request) async {
      if (request.url.path.endsWith('/device')) {
        return http.Response(jsonEncode({
          'ok': true, 'api_version': 1, 'device_id': deviceId,
          'device_name': 'Dreheinheit 1',
        }), 200);
      }
      if (request.url.path.endsWith('/firmware/info')) {
        return http.Response(jsonEncode({
          'ok': true, 'board': 'esp8266-d1-mini', 'firmware': '0.6.4-dev',
          'signature_required': true, 'ota_protocol': 1,
          'signing_key_installed': true, 'ota_ready': false,
          'blocked_reason': 'serial_unlock_required', 'max_upload_bytes': 800000,
        }), 200);
      }
      if (request.url.path.endsWith('/status')) {
        return http.Response(jsonEncode({
          'ok': true, 'mode': mode, 'armed': armed,
          'autostart': autostart, 'save_pending': savePending,
          'save_failed': saveFailed,
        }), 200);
      }
      if (request.url.path.endsWith('/action') && request.method == 'POST') {
        if (request.bodyFields['cmd'] == 'off') {
          offCount++;
          mode = 'STOPPED';
          armed = false;
          autostart = false;
          return http.Response('{"ok":true}', 200);
        }
      }
      if (request.method == 'POST' && request.url.path.endsWith('/firmware')) {
        uploadCount++;
      }
      return http.Response('{"ok":false,"error":"not allowed"}', 403);
    });
    app = ReefAppState(ReefApi(client), _NoDeviceStore());
    app.devices[deviceId] = const ReefDevice(
      id: deviceId, name: 'Dreheinheit 1', host: deviceHost);
    repo = _ReleaseRepo(client);
  }

  Widget page() => MaterialApp(home: ReefFirmwareUpdatePage(
    state: app, deviceId: deviceId, httpClient: client, releaseRepository: repo));
}

Future<void> _tapUpdate(WidgetTester tester) async {
  await tester.scrollUntilVisible(find.text('Firmware-Update starten'), 150,
    scrollable: find.byType(Scrollable).first);
  await tester.tap(find.text('Firmware-Update starten'));
  // A busy OTA flow has an indeterminate LinearProgressIndicator while the
  // confirmation dialog is open. pumpAndSettle() would time out indefinitely.
  // Advance a bounded number of frames until the dialog is actually built.
  for (var frame = 0; frame < 20; frame++) {
    await tester.pump(const Duration(milliseconds: 20));
    if (find.byType(AlertDialog).evaluate().isNotEmpty) {
      return;
    }
  }
  expect(find.byType(AlertDialog), findsOneWidget);
}

void main() {
  testWidgets('Cancel keeps running motor unchanged and prevents OTA', (tester) async {
    final s = _Scenario();
    await tester.pumpWidget(s.page());
    await tester.pumpAndSettle();
    await _tapUpdate(tester);
    expect(find.text('Motor f\u00fcr das Update ausschalten?'), findsOneWidget);
    expect(find.text('Abbrechen'), findsOneWidget);
    expect(find.text('OK'), findsOneWidget);
    await tester.tap(find.text('Abbrechen'));
    await tester.pumpAndSettle();
    expect(s.offCount, 0);
    expect(s.uploadCount, 0);
    expect(s.armed, true);
    expect(find.textContaining('Update abgebrochen'), findsWidgets);
    await tester.pumpWidget(const SizedBox.shrink());
    s.app.dispose();
  });

  testWidgets('OK turns motor off, waits for saved state, then checks OTA gate', (tester) async {
    final s = _Scenario();
    await tester.pumpWidget(s.page());
    await tester.pumpAndSettle();
    await _tapUpdate(tester);
    await tester.tap(find.text('OK'));
    await tester.pumpAndSettle();
    expect(s.offCount, 1);
    expect(s.mode, 'STOPPED');
    expect(s.armed, false);
    expect(s.autostart, false);
    expect(s.uploadCount, 0); // No unlock => no firmware transfer.
    expect(find.textContaining('ota'), findsWidgets);
    await tester.pumpWidget(const SizedBox.shrink());
    s.app.dispose();
  });

  testWidgets('STOPPED but armed still requests explicit consent', (tester) async {
    final s = _Scenario(mode: 'STOPPED', armed: true, autostart: false);
    await tester.pumpWidget(s.page());
    await tester.pumpAndSettle();
    await _tapUpdate(tester);
    expect(find.text('Motor f\u00fcr das Update ausschalten?'), findsOneWidget);
    await tester.tap(find.text('Abbrechen'));
    await tester.pumpAndSettle();
    expect(s.offCount, 0);
    await tester.pumpWidget(const SizedBox.shrink());
    s.app.dispose();
  });

  testWidgets('Already fully off asks only for update confirmation', (tester) async {
    final s = _Scenario(mode: 'STOPPED', armed: false, autostart: false);
    await tester.pumpWidget(s.page());
    await tester.pumpAndSettle();
    await _tapUpdate(tester);
    expect(find.text('Signiertes Firmware-Update starten?'), findsOneWidget);
    expect(find.text('Motor f\u00fcr das Update ausschalten?'), findsNothing);
    await tester.tap(find.text('Abbrechen'));
    await tester.pumpAndSettle();
    expect(s.offCount, 0);
    await tester.pumpWidget(const SizedBox.shrink());
    s.app.dispose();
  });
}
