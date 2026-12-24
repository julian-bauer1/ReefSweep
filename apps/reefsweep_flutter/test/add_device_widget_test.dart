import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_state.dart';
import 'package:reefsweep/src/device_store.dart';
import 'package:reefsweep/src/home.dart';
import 'package:reefsweep/src/device.dart';
import 'package:reefsweep/src/models.dart';

class _MemoryStore extends ReefDeviceStore {
  @override Future<List<ReefDevice>> load() async => [];
  @override Future<void> save(List<ReefDevice> devices) async {}
}

class _OfflineTestState extends ReefAppState {
  _OfflineTestState() : super(ReefApi(MockClient((_) async =>
    http.Response('{"ok":false,"error":"offline"}', 404))), _MemoryStore());
  String? enteredHost;
  @override Future<void> initialize() async {}
  @override Future<void> scan() async {}
  @override Future<void> rescan() async {}
  @override Future<void> addIp(String ip) async { enteredHost = ip; }
}

void main() {
  testWidgets('manual fallback OK and Cancel close without Flutter lifecycle exception',
      (tester) async {
    final state = _OfflineTestState();
    await tester.pumpWidget(MaterialApp(home: ReefHome(state: state)));
    await tester.tap(find.byTooltip('Dreheinheit hinzufügen'));
    await tester.pumpAndSettle();
    expect(find.text('Im Heim-WLAN gefunden'), findsOneWidget);
    await tester.ensureVisible(find.text('IP/Hostname manuell (Fallback)'));
    await tester.tap(find.text('IP/Hostname manuell (Fallback)'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('Abbrechen'));
    await tester.pumpAndSettle();
    expect(tester.takeException(), isNull);
    await tester.ensureVisible(find.text('IP/Hostname manuell (Fallback)'));
    await tester.tap(find.text('IP/Hostname manuell (Fallback)'));
    await tester.pumpAndSettle();
    await tester.enterText(find.byType(TextField).last, '192.168.178.71');
    await tester.tap(find.text('Verbinden'));
    await tester.pumpAndSettle();
    expect(state.enteredHost, '192.168.178.71');
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox.shrink());
    state.dispose();
  });

  testWidgets('rename Cancel and OK release dialog controller safely', (tester) async {
    final state = _OfflineTestState();
    const unit = ReefDevice(id: 'reefsweep-010101',
      name: 'ReefSweep Eins', host: '192.168.178.44');
    state.devices[unit.id] = unit;
    await tester.pumpWidget(MaterialApp(home: ReefDevicePage(state: state, id: unit.id)));
    await tester.tap(find.byTooltip('Name ändern'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('Abbrechen'));
    await tester.pumpAndSettle();
    expect(tester.takeException(), isNull);
    await tester.tap(find.byTooltip('Name ändern'));
    await tester.pumpAndSettle();
    await tester.enterText(find.byType(TextField).last, 'Aquarium Links');
    await tester.tap(find.text('Speichern'));
    await tester.pumpAndSettle();
    expect(state.devices[unit.id]!.name, 'Aquarium Links');
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox.shrink());
    state.dispose();
  });
}
