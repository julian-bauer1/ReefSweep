import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:reefsweep/src/app_theme.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/profile_editor.dart';
import 'package:reefsweep/src/profile_symbols.dart';
import 'package:reefsweep/src/profiles_models.dart';
import 'package:reefsweep/src/reef_demo.dart';

ReefZones makeZones(int count) => ReefZones(
  left: -60, right: 60, count: count,
  boundaries: List.generate(count - 1, (i) => -60 + 120 * (i + 1) / count),
  speeds: List.generate(count, (i) => 3.0 * (i + 1)),
  pauses: List.filled(count - 1, 0), minSafety: -90, maxSafety: 90,
);
Map<String, dynamic> profileJson({bool symbols = true}) => {
  'id': 2, 'configured': true, 'name': 'Riff', 'active_mask': 15,
  'motion': {'left_deg': -60, 'right_deg': 60, 'speed_deg_s': 90,
    'accel_deg_s2': 40, 'dwell_ms': 500},
  'zones': {'count': 4, 'boundaries': [-30, 0, 30],
    'speeds': [3, 6, 9, 12], 'pauses': [0, 0, 0]},
  if (symbols) 'icon_id': 6,
  if (symbols) 'zone_icon_ids': [0, 7, 3, 2, 0, 0],
};
ReefRotationProfile parse(Map<String, dynamic> data) =>
  ReefRotationProfile.fromJson(data, minSafety: -90, maxSafety: 90);

Finder editorScroll() => find.descendant(
  of: find.byType(ReefProfileEditor), matching: find.byType(Scrollable)).first;

void main() {
  test('one zone has exactly one authoritative speed', () {
    final p = ReefRotationProfile.initial(1, makeZones(1)).withZoneSpeed(0, 7.5);
    expect(p.validate(), isNull);
    expect(p.effectiveZones.speeds, [7.5]);
    expect(p.toForm()['speed1'], '7.5');
    expect(p.toForm()['speed'], '7.5'); // Compatibility only, not another setting.
    expect(p.toForm().containsKey('speed2'), isFalse);
  });

  test('four zone speeds are independent and preserve inactive selection', () {
    final p = ReefRotationProfile.initial(1, makeZones(4)).copyWith(activeMask: 6);
    final updated = p.withZoneSpeed(1, 8.5);
    expect(p.zones.speeds, [3, 6, 9, 12]);
    expect(updated.zones.speeds, [3, 8.5, 9, 12]);
    expect(updated.activeMask, 6);
    expect(updated.effectiveZones.speeds, [8.5, 9]);
    expect(updated.withZoneSpeed(1, double.nan).validate(), isNotNull);
    expect(updated.withZoneSpeed(1, 90.1).validate(), isNotNull);
  });

  test('legacy scalar speed is ignored; older responses use neutral symbols', () {
    final p = parse(profileJson(symbols: false));
    expect(p.zones.speeds, [3, 6, 9, 12]);
    expect(p.toForm()['speed'], '3.0');
    expect(p.iconId, 0);
    expect(p.zoneIconIds, [0, 0, 0, 0, 0, 0]);
  });

  test('symbols parse and serialize independently of profile ID and motion', () {
    final p = parse(profileJson());
    final changed = p.withZoneIcon(1, 4).copyWith(iconId: 7);
    expect(changed.toForm()['icon_id'], '7');
    expect(changed.toForm()['zone_icon2'], '4');
    expect(p.zoneIconIds[1], 7);
    expect(changed.zoneIconIds[2], 3);
    expect(changed.zones.speeds, p.zones.speeds);
    expect(changed.withZoneSpeed(0, 2).iconId, 7);
    expect(changed.withEditedZones(makeZones(1)).zoneIconIds, changed.zoneIconIds);
    expect(changed.copyWith(iconId: 8).validate(), isNotNull);
    expect(changed.withZoneIcon(5, -1).validate(), isNotNull);
    expect(changed.copyWith(zoneIconIds: [0]).validate(), isNotNull);
  });

  test('malformed symbol metadata is rejected rather than truncated', () {
    for (final invalid in [-1, 8, 1.5, '1']) {
      expect(() => parse({...profileJson(), 'icon_id': invalid}), throwsFormatException);
    }
    expect(() => parse({...profileJson(), 'zone_icon_ids': [0, 1]}), throwsFormatException);
    expect(() => parse({...profileJson(), 'zone_icon_ids': [0, 1, 2, 3, 4, 8]}), throwsFormatException);
  });

  test('demo saves symbol choices without starting motor or changing schedule', () {
    final demo = ReefDemoController(localTime: DateTime(2026, 10, 30, 12));
    final before = demo.profileSnapshot;
    demo.saveZonePlan(ReefZonePlan.fromProfile(before.profile(1)!.withZoneIcon(0, 7),
      revision: before.zonePlan!.revision));
    demo.saveProfile(demo.profileSnapshot.profile(1)!.copyWith(iconId: 6));
    final after = demo.profileSnapshot;
    expect(after.profile(1)!.iconId, 6);
    expect(after.profile(1)!.zoneIconIds.first, 7);
    expect(after.profile(1)!.zones.speeds, before.profile(1)!.zones.speeds);
    expect(after.schedule.toForm(), before.schedule.toForm());
    expect(after.activeProfile, before.activeProfile);
    expect(demo.armed, isFalse);
    demo.action('start');demo.advance(const Duration(milliseconds: 500));
    final moving = demo.status;
    demo.saveZonePlan(ReefZonePlan.fromProfile(demo.profileSnapshot.profile(1)!.withZoneIcon(0, 4),
      revision: demo.profileSnapshot.zonePlan!.revision));
    demo.saveProfile(demo.profileSnapshot.profile(1)!.copyWith(iconId: 3));
    expect(demo.status.angle, moving.angle);
    expect(demo.status.velocity, moving.velocity);
    expect(demo.status.motionState, moving.motionState);
    expect(demo.status.mode, 'AUTO');
    demo.advance(const Duration(milliseconds: 20));
    expect(demo.status.angle, greaterThan(moving.angle));
  });

  for (final mode in [ThemeMode.light, ThemeMode.dark]) {
    for (final count in [1, 4]) {
      testWidgets('$count zones: independent speed/profile-symbol editing with read-only zone identity in $mode at 360px', (tester) async {
        tester.view.physicalSize = const Size(360, 740);
        tester.view.devicePixelRatio = 1;
        addTearDown(tester.view.resetPhysicalSize);
        addTearDown(tester.view.resetDevicePixelRatio);
        ReefRotationProfile? saved;
        final initial = ReefRotationProfile.initial(2, makeZones(count));
        await tester.pumpWidget(MaterialApp(
          theme: ReefAppTheme.light(), darkTheme: ReefAppTheme.dark(), themeMode: mode,
          home: Builder(builder: (context) => Scaffold(body: Center(child: FilledButton(
            onPressed: () async {
              saved = await Navigator.push<ReefRotationProfile>(context,
                MaterialPageRoute(builder: (_) => ReefProfileEditor(initial: initial)));
            }, child: const Text('Open'))))),
        ));
        await tester.tap(find.text('Open'));await tester.pumpAndSettle();
        expect(find.byKey(const Key('profile-speed')), findsNothing);
        expect(find.byType(Slider), findsNothing);
        expect(Theme.of(tester.element(find.byType(ReefProfileEditor))).brightness,
          mode == ThemeMode.dark ? Brightness.dark : Brightness.light);
        final speed = find.byKey(ValueKey('profile-zone-speed-$count'));
        await tester.scrollUntilVisible(speed, 180, scrollable: editorScroll());
        await tester.pumpAndSettle();
        await tester.enterText(speed, '7,5');
        FocusManager.instance.primaryFocus?.unfocus();await tester.pumpAndSettle();
        expect(find.byKey(ValueKey('profile-zone-symbol-$count')), findsNothing);
        final profileSymbol = find.byKey(const Key('profile-symbol'));
        await tester.scrollUntilVisible(profileSymbol, -180, scrollable: editorScroll());
        await tester.pumpAndSettle();
        await tester.tap(profileSymbol);await tester.pumpAndSettle();
        await tester.ensureVisible(find.text('Stern').last);
        await tester.tap(find.text('Stern').last);await tester.pumpAndSettle();
        await tester.scrollUntilVisible(find.byKey(const Key('profile-save')), 180,
          scrollable: editorScroll());
        await tester.pumpAndSettle();
        await tester.tap(find.byKey(const Key('profile-save')));await tester.pumpAndSettle();
        expect(saved, isNotNull);
        expect(saved!.zones.speeds.last, 7.5);
        expect(saved!.zones.speeds.take(count - 1), initial.zones.speeds.take(count - 1));
        expect(saved!.iconId, 7);
        expect(saved!.zoneIconIds, initial.zoneIconIds);
        expect(saved!.activeMask, initial.activeMask);
        expect(tester.takeException(), isNull);
      });
    }
  }

  testWidgets('older firmware disables unsupported symbol choices', (tester) async {
    await tester.pumpWidget(MaterialApp(home: ReefProfileEditor(
      initial: ReefRotationProfile.initial(1, makeZones(1)), allowSymbols: false)));
    await tester.pumpAndSettle();
    expect(tester.widget<ReefSymbolPicker>(find.byKey(const Key('profile-symbol'))).enabled, isFalse);
    expect(find.byKey(const Key('profile-zone-symbol-1')), findsNothing);
    expect(find.textContaining('Firmware 0.8.1'), findsOneWidget);
    expect(tester.takeException(), isNull);
  });
}
