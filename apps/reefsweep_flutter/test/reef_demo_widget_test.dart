import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_state.dart';
import 'package:reefsweep/src/device.dart';
import 'package:reefsweep/src/device_settings.dart';
import 'package:reefsweep/src/device_store.dart';
import 'package:reefsweep/src/firmware_update_page.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/reef_demo.dart';

class _NoStorage extends ReefDeviceStore {
  @override Future<List<ReefDevice>> load() async => [];
  @override Future<void> save(List<ReefDevice> devices) async {}
}

void main() {
  testWidgets('demo uses firmware defaults and supports stop/off/feed states',
      (tester) async {
    final client = MockClient((request) async =>
      http.Response('{"ok":false,"error":"demo must not send HTTP"}', 500));
    final state = ReefAppState(ReefApi(client), _NoStorage());
    await tester.pumpWidget(MaterialApp(
      home: ReefDevicePage(state: state, id: 'demo', demo: true)));
    await tester.pump();
    expect(find.textContaining('DEMO'), findsOneWidget);
    expect(find.text('STOPPED \u00b7 Zone 1 von 1'), findsOneWidget);
    // The zone card is below the fold in the scrolling device page.
    // Scroll until it is built before asserting its firmware defaults.
    await tester.scrollUntilVisible(find.textContaining('-90° bis 90°'), 160,
      scrollable: find.byType(Scrollable).first);
    expect(find.textContaining('-90° bis 90°'), findsOneWidget);
    await tester.scrollUntilVisible(find.text('Start'), -160,
      scrollable: find.byType(Scrollable).first);
    await tester.tap(find.text('Start'));
    await tester.pump(const Duration(milliseconds: 300));
    await tester.scrollUntilVisible(
      find.text('AUTO \u00b7 Zone 1 von 1'), -150,
      scrollable: find.byType(Scrollable).first);
    expect(find.text('AUTO \u00b7 Zone 1 von 1'), findsOneWidget);
    await tester.scrollUntilVisible(
      find.text('F\u00fctterungspause \u00b7 2 min'), 150,
      scrollable: find.byType(Scrollable).first);
    await tester.tap(find.text('F\u00fctterungspause \u00b7 2 min'));
    await tester.pump(const Duration(milliseconds: 150));
    await tester.scrollUntilVisible(
      find.text('FEED_PAUSE \u00b7 Zone 1 von 1'), -150,
      scrollable: find.byType(Scrollable).first);
    expect(find.text('FEED_PAUSE \u00b7 Zone 1 von 1'), findsOneWidget);
    await tester.scrollUntilVisible(find.text('Start'), -160,
      scrollable: find.byType(Scrollable).first);
    await tester.tap(find.text('Start'));
    await tester.pump();
    await tester.scrollUntilVisible(
      find.text('AUTO \u00b7 Zone 1 von 1'), -150,
      scrollable: find.byType(Scrollable).first);
    expect(find.text('AUTO \u00b7 Zone 1 von 1'), findsOneWidget);
    await tester.scrollUntilVisible(find.text('Motor AUS'), 150,
      scrollable: find.byType(Scrollable).first);
    await tester.tap(find.text('Motor AUS'));
    await tester.pump();
    await tester.scrollUntilVisible(
      find.text('STOPPED \u00b7 Zone 1 von 1'), -150,
      scrollable: find.byType(Scrollable).first);
    expect(find.text('STOPPED \u00b7 Zone 1 von 1'), findsOneWidget);
    // The zone card is below the fold in the scrolling device page.
    // Scroll until it is built before asserting its firmware defaults.
    await tester.scrollUntilVisible(find.textContaining('-90° bis 90°'), 160,
      scrollable: find.byType(Scrollable).first);
    expect(find.textContaining('-90° bis 90°'), findsOneWidget);
    // Firmware update and service diagnostics are on a distinct settings page,
    // available in demo without any attached ESP8266.
    expect(find.byTooltip('Geräteeinstellungen'), findsOneWidget);
    await tester.tap(find.byTooltip('Geräteeinstellungen'));
    // First frame builds the pushed route; the next one advances the route
    // animation. pumpAndSettle cannot be used with the demo's periodic tick.
    await tester.pump();
    await tester.pump(const Duration(milliseconds: 400));
    expect(find.byType(ReefDeviceSettingsPage), findsOneWidget);
    expect(find.text('Geräteeinstellungen'), findsOneWidget);
    // The gear action has opened the correct route. Check the long settings
    // page independently below so the old, periodically updating demo route
    // cannot be mistaken for the currently visible scrollable.
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox.shrink());
    state.dispose();
  });

  testWidgets('demo settings show diagnostics and signed OTA simulation',
      (tester) async {
    var httpRequests = 0;
    final client = MockClient((request) async {
      httpRequests += 1;
      return http.Response('{"ok":false,"error":"demo must not send HTTP"}', 500);
    });
    final state = ReefAppState(ReefApi(client), _NoStorage());
    final demo = ReefDemoController();

    // Mount the settings route directly at the actual test viewport size.
    // All scrolling must be performed on this *visible* ListView, never on a
    // Scrollable belonging to a covered route or an off-screen widget.
    await tester.pumpWidget(MaterialApp(home: ReefDeviceSettingsPage(
      state: state, deviceId: 'demo', demoController: demo,
      initialStatus: demo.status,
    )));
    await tester.pump();
    expect(find.text('Geräteeinstellungen'), findsOneWidget);

    // SelectableText values also contain internal Scrollable widgets. Select
    // the page ListView first, then *its* outer Scrollable (not the last
    // Scrollable of the route, which can be below the test viewport).
    final settingsList = find.descendant(
      of: find.byType(ReefDeviceSettingsPage),
      matching: find.byType(ListView),
    ).first;
    final settingsScroll = find.descendant(
      of: settingsList,
      matching: find.byType(Scrollable),
    ).first;
    expect(settingsScroll, findsOneWidget);
    await tester.scrollUntilVisible(find.text('Service & Diagnose'), 180,
      scrollable: settingsScroll, maxScrolls: 20);
    expect(find.text('Service & Diagnose'), findsOneWidget);
    await tester.scrollUntilVisible(find.text('Firmware-Update'), 180,
      scrollable: settingsScroll, maxScrolls: 20);
    final firmwareLink = find.text('Firmware-Update');
    expect(firmwareLink, findsOneWidget);
    await tester.ensureVisible(firmwareLink);
    await tester.pump();
    await tester.tap(firmwareLink);
    await tester.pump();
    await tester.pump(const Duration(milliseconds: 400));
    expect(find.byType(ReefFirmwareUpdatePage), findsOneWidget);
    expect(find.text('DEMO · signierter Update-Ablauf'), findsOneWidget);

    final otaList = find.descendant(
      of: find.byType(ReefFirmwareUpdatePage),
      matching: find.byType(ListView),
    ).first;
    final otaScroll = find.descendant(
      of: otaList,
      matching: find.byType(Scrollable),
    ).first;
    expect(otaScroll, findsOneWidget);
    await tester.scrollUntilVisible(find.text('Demo-Update durchspielen'), 150,
      scrollable: otaScroll, maxScrolls: 12);
    expect(find.text('Demo-Update durchspielen'), findsOneWidget);
    // The demo must never make real HTTP requests, even when both pages open.
    expect(httpRequests, 0);
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox.shrink());
    state.dispose();
  });
}
