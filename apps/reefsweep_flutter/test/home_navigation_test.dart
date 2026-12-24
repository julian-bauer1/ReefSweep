import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_state.dart';
import 'package:reefsweep/src/device_store.dart';
import 'package:reefsweep/src/home.dart';
import 'package:reefsweep/src/models.dart';

class _NoStorage extends ReefDeviceStore {
  @override Future<List<ReefDevice>> load() async => [];
  @override Future<void> save(List<ReefDevice> devices) async {}
}

class _ScreenState extends ReefAppState {
  _ScreenState() : super(ReefApi(MockClient((_) async =>
    http.Response('{"ok":false,"error":"offline"}', 404))), _NoStorage());
  @override Future<void> initialize() async {}
  @override Future<void> scan() async {}
  @override Future<void> rescan() async {}
  @override Future<void> stopDiscovery() async {}
}

void main() {
  testWidgets('Empty overview retains Wi-Fi placeholder and offers demo', (tester) async {
    final state = _ScreenState();
    await tester.pumpWidget(MaterialApp(home: ReefHome(state: state)));
    await tester.pumpAndSettle();
    expect(find.text('Noch keine Dreheinheit gefunden'), findsOneWidget);
    expect(find.byIcon(Icons.wifi_find_rounded), findsWidgets);
    expect(find.text('Demo-Modus'), findsOneWidget);
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox.shrink());
    state.dispose();
  });

  testWidgets('Registered but offline unit hides demo and settings uses gear', (tester) async {
    final state = _ScreenState();
    const unit = ReefDevice(id: 'reefsweep-000001',
      name: 'Mein Riff', host: '192.168.1.20');
    state.devices[unit.id] = unit;
    await tester.pumpWidget(MaterialApp(home: ReefHome(state: state)));
    await tester.pumpAndSettle();
    expect(find.text('Mein Riff'), findsOneWidget);
    expect(find.text('● Offline'), findsOneWidget);
    expect(find.text('Demo-Modus'), findsNothing);
    expect(find.byTooltip('Einstellungen'), findsOneWidget);
    await tester.tap(find.byTooltip('Einstellungen'));
    await tester.pumpAndSettle();
    expect(find.text('Automatische Gerätesuche'), findsOneWidget);
    await tester.scrollUntilVisible(find.text('Kontakt & Support'), 200,
      scrollable: find.byType(Scrollable).last);
    expect(find.text('Kontakt & Support'), findsOneWidget);
    await tester.pageBack();
    await tester.pumpAndSettle();
    expect(find.text('Demo-Modus'), findsNothing);
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox.shrink());
    state.dispose();
  });
}
