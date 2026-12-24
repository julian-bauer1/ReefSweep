import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_state.dart';
import 'package:reefsweep/src/app_theme.dart';
import 'package:reefsweep/src/device_store.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/profile_editor.dart';
import 'package:reefsweep/src/profiles_page.dart';
import 'package:reefsweep/src/reef_demo.dart';

class _NoStore extends ReefDeviceStore {
  @override
  Future<List<ReefDevice>> load() async => [];
  @override
  Future<void> save(List<ReefDevice> devices) async {}
}

void main() {
  for (final mode in <ThemeMode>[ThemeMode.light, ThemeMode.dark]) {
    testWidgets('profile cards, schedule clock and editor inherit $mode',
        (tester) async {
      final state = ReefAppState(ReefApi(MockClient((_) async =>
          http.Response('{"ok":false}', 500))), _NoStore());
      final demo = ReefDemoController(localTime: DateTime(2026, 10, 30, 9));
      await tester.pumpWidget(MaterialApp(
        theme: ReefAppTheme.light(),
        darkTheme: ReefAppTheme.dark(),
        themeMode: mode,
        home: ReefProfilesPage(
          state: state, deviceId: 'demo', demoController: demo),
      ));
      await tester.pumpAndSettle();
      final targetBrightness = mode == ThemeMode.dark ? Brightness.dark : Brightness.light;
      expect(Theme.of(tester.element(find.byType(Scaffold).last)).brightness,
          targetBrightness);
      expect(find.text('Profile'), findsWidgets);
      // Profile editor must not override a dark app with a light-only theme.
      final firstProfile = find.text(demo.profileSnapshot.profiles.first.name).first;
      await tester.scrollUntilVisible(firstProfile, 120);
      await tester.tap(firstProfile);
      await tester.pumpAndSettle();
      expect(find.byType(ReefProfileEditor), findsOneWidget);
      expect(Theme.of(tester.element(find.byType(ReefProfileEditor))).brightness,
          targetBrightness);
      expect(tester.takeException(), isNull);
      await tester.pumpWidget(const SizedBox.shrink());
      state.dispose();
    });
    testWidgets('24-hour schedule visualization inherits $mode', (tester) async {
      final state = ReefAppState(ReefApi(MockClient((_) async =>
          http.Response('{"ok":false}', 500))), _NoStore());
      final demo = ReefDemoController(localTime: DateTime(2026, 10, 30, 9));
      await tester.pumpWidget(MaterialApp(
        theme: ReefAppTheme.light(),
        darkTheme: ReefAppTheme.dark(),
        themeMode: mode,
        home: ReefProfilesPage(
          state: state, deviceId: 'demo', demoController: demo,
          showSchedule: true),
      ));
      await tester.pumpAndSettle();
      expect(find.text('Zeitplan'), findsWidgets);
      expect(Theme.of(tester.element(find.byType(ReefProfilesPage))).brightness,
          mode == ThemeMode.dark ? Brightness.dark : Brightness.light);
      expect(tester.takeException(), isNull);
      await tester.pumpWidget(const SizedBox.shrink());
      state.dispose();
    });
  }
}
