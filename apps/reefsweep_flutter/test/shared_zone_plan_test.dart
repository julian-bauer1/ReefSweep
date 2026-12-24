import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_theme.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/profiles_models.dart';
import 'package:reefsweep/src/reef_demo.dart';
import 'package:reefsweep/src/shared_zone_editor.dart';

ReefRotationProfile sample(int id, {int count = 4, int mask = 15}) =>
  ReefRotationProfile.initial(id, ReefZones(left: -60, right: 60, count: count,
    boundaries: List.generate(count - 1, (i) => -60.0 + 120 * (i + 1) / count),
    speeds: List.generate(count, (i) => 3.0 * (i + 1)),
    pauses: List.generate(count - 1, (i) => 100 * (i + 1)),
    minSafety: -90, maxSafety: 90)).copyWith(activeMask: mask);

ReefZonePlan changed(ReefZonePlan p, {int? count, List<int>? icons, double? left,
  int? revision}) {
  final n = count ?? p.count;
  final l = left ?? p.left;
  return ReefZonePlan(left: l, right: p.right, count: n,
    boundaries: List.generate(n - 1, (i) => l + (p.right - l) * (i + 1) / n),
    iconIds: icons ?? p.iconIds, minSafety: p.minSafety, maxSafety: p.maxSafety,
    revision: revision ?? p.revision);
}

Map<String, dynamic> snapshotJson() => {
  'ok': true, 'shared_zone_plan': true, 'plan_revision': 7, 'review_mask': 0,
  'active_profile': 1, 'selected_profile': 1, 'safety_min_deg': -90, 'safety_max_deg': 90,
  'zone_plan': {'left_deg': -60, 'right_deg': 60, 'count': 1,
    'boundaries': [], 'zone_icon_ids': [0, 0, 0, 0, 0, 0]},
  'profiles': [
    {'id': 1, 'configured': true, 'name': 'Riff', 'active_mask': 1, 'icon_id': 6,
      'zone_icon_ids': [0, 0, 0, 0, 0, 0],
      'motion': {'left_deg': -60, 'right_deg': 60, 'accel_deg_s2': 40, 'dwell_ms': 500},
      'zones': {'count': 1, 'boundaries': [], 'speeds': [7], 'pauses': []}},
    for (var id = 2; id <= 4; id++) {'id': id, 'configured': false, 'name': 'Profil $id',
      'icon_id': 0, 'zone_icon_ids': [0, 0, 0, 0, 0, 0]},
  ],
  'schedule': {'enabled': false, 'entries': []},
};

void main() {
  test('shared geometry retains individual speeds, pauses and active zones', () {
    final a = sample(1, mask: 3), b = sample(2, mask: 12).withZoneSpeed(2, 2);
    final plan = changed(ReefZonePlan.fromProfile(a), left: -70, icons: [6, 7, 4, 3, 0, 0]);
    final x = plan.applyTo(a), y = plan.applyTo(b);
    expect(plan.matches(x), isTrue); expect(plan.matches(y), isTrue);
    expect(x.zones.speeds, a.zones.speeds); expect(y.zones.speeds, [3, 6, 2, 12]);
    expect(x.zones.pauses, a.zones.pauses); expect(y.activeMask, 12); expect(x.activeMask, 3);
    expect(x.zoneIconIds, y.zoneIconIds); expect(x.planRevision, plan.revision);
  });

  test('new zones are inactive with independent default values', () {
    final a = sample(1, count: 1, mask: 1);
    final expanded = changed(ReefZonePlan.fromProfile(a), count: 4).applyTo(a);
    expect(expanded.activeMask, 1); expect(expanded.zones.speeds, [3, 12, 12, 12]);
    expect(expanded.zones.pauses, [0, 0, 0]);
  });

  test('cannot remove the last active zone of any configured profile', () {
    final a = sample(1, mask: 3), b = sample(2, mask: 12);
    final plan = changed(ReefZonePlan.fromProfile(a), count: 2);
    expect(plan.applyTo(a).activeMask, 3);
    expect(() => plan.applyTo(b), throwsFormatException);
    expect(plan.applyTo(b.copyWith(configured: false)).activeMask, 1);
  });

  test('only spatial data and explicit confirmation are in shared form', () {
    final form = ReefZonePlan.fromProfile(sample(1), revision: 7).toForm();
    expect(form['plan_revision'], '7'); expect(form['confirmed'], '1');
    expect(form.keys.any((key) => key.startsWith('speed') || key.startsWith('pause')), isFalse);
    expect(form.containsKey('active_mask'), isFalse); expect(form['boundary3'], '30.0');
  });

  test('reject fractional counts, bad icons, invalid bounds and stale schema', () {
    final data = snapshotJson();
    final raw = data['zone_plan'] as Map<String, dynamic>;
    for (final bad in [0, 7, 1.5, '1']) {
      expect(() => ReefZonePlan.fromJson({...raw, 'count': bad},
        minSafety: -90, maxSafety: 90, revision: 1), throwsFormatException);
    }
    expect(changed(ReefZonePlan.fromProfile(sample(1)), left: -100).validate(), isNotNull);
    expect(changed(ReefZonePlan.fromProfile(sample(1)), icons: [8, 0, 0, 0, 0, 0]).validate(), isNotNull);
    expect(() => ReefProfileSnapshot.fromJson({...data, 'plan_revision': 1.5}), throwsFormatException);
  });

  test('atomic snapshot projects empty slots and attaches the revision', () {
    final snapshot = ReefProfileSnapshot.fromJson(snapshotJson());
    expect(snapshot.zonePlan!.revision, 7);
    for (final p in snapshot.profiles) {
      expect(snapshot.zonePlan!.matches(p), isTrue); expect(p.planRevision, 7);
    }
    expect(snapshot.profile(1)!.zones.speeds, [7]);
    expect(snapshot.profile(2)!.configured, isFalse);
  });

  test('snapshot refuses contradictory profile geometry instead of silently fixing it', () {
    final data = snapshotJson();
    ((data['profiles'] as List).first['motion'] as Map)['left_deg'] = -59;
    expect(() => ReefProfileSnapshot.fromJson(data), throwsFormatException);
  });

  test('API writes shared plan as one confirmed, revision-checked transaction', () async {
    final requests = <http.Request>[];
    final api = ReefApi(MockClient((request) async {
      requests.add(request); return http.Response(jsonEncode({'ok': true, 'pending': true}), 202);
    }));
    final plan = ReefZonePlan.fromProfile(sample(1), revision: 3);
    await api.setZonePlan('reef.local', plan);
    expect(requests.single.url.path, '/api/v1/zone-plan');
    expect(requests.single.bodyFields, plan.toForm()); api.close();
  });

  test('deleting a configured profile resets the slot and repairs selection and schedule', () {
    final demo = ReefDemoController(localTime: DateTime(2026, 1, 1, 12));
    final second = demo.profileSnapshot.profile(1)!.copyWith(
      id: 2,
      name: 'Nacht',
      configured: true,
    );
    demo.saveProfile(second);
    demo.selectProfile(2);
    demo.saveSchedule(const ReefDailySchedule(enabled: true, entries: [
      ReefScheduleEntry(startMinute: 0, endMinute: 0, profileId: 2),
    ]));
    expect(demo.profileSnapshot.selectedProfile, 2);
    expect(demo.profileSnapshot.schedule.enabled, isTrue);

    demo.saveProfile(demo.profileSnapshot.profile(2)!.copyWith(configured: false));

    final removed = demo.profileSnapshot.profile(2)!;
    expect(removed.configured, isFalse);
    expect(removed.name, 'Profil 2');
    expect(removed.iconId, 0);
    expect(demo.profileSnapshot.schedule.enabled, isFalse);
    expect(demo.profileSnapshot.schedule.entries, isEmpty);
    expect(demo.profileSnapshot.selectedProfile, 1);
    expect(demo.profileSnapshot.activeProfile, 1);
  });

  testWidgets('shared zone fields allow a temporary empty value without showing an error',
      (tester) async {
    tester.view.physicalSize = const Size(390, 844);
    tester.view.devicePixelRatio = 1;
    addTearDown(tester.view.resetPhysicalSize);
    addTearDown(tester.view.resetDevicePixelRatio);
    final profile = sample(1, count: 1);
    await tester.pumpWidget(MaterialApp(
      home: ReefSharedZoneEditor(
        initial: ReefZonePlan.fromProfile(profile),
        profiles: [profile],
      ),
    ));
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('shared-zone-arc-editor')), findsOneWidget);

    await tester.enterText(find.byKey(const Key('shared-zone-left')), '');
    await tester.pump();
    expect(find.textContaining('ungültig'), findsNothing);
    expect(
      tester.widget<FilledButton>(find.byKey(const Key('shared-plan-save'))).onPressed,
      isNull,
    );

    await tester.enterText(find.byKey(const Key('shared-zone-left')), '-55');
    await tester.pump();
    expect(
      tester.widget<FilledButton>(find.byKey(const Key('shared-plan-save'))).onPressed,
      isNotNull,
    );
    expect(tester.takeException(), isNull);
  });

  test('demo shared writes and switching never arm and preserve each profile speed', () {
    final demo = ReefDemoController();
    demo.saveZonePlan(ReefZonePlan.fromProfile(sample(1), revision: demo.profileSnapshot.zonePlan!.revision));
    demo.saveProfile(sample(1, mask: 3));
    demo.saveProfile(sample(2, mask: 12).withZoneSpeed(2, 2));
    final common = demo.profileSnapshot.zonePlan!;
    demo.selectProfile(2); expect(demo.zones.speeds, [2, 12]); expect(demo.armed, isFalse);
    demo.selectProfile(1); expect(demo.zones.speeds, [3, 6]); expect(demo.armed, isFalse);
    expect(demo.profileSnapshot.zonePlan, same(common));
  });

  test('demo rejects independent symbols/geometry and stale profile or plan writes', () {
    final demo = ReefDemoController();
    final before = demo.profileSnapshot;
    final profile = before.profile(1)!;
    expect(() => demo.saveProfile(profile.withZoneIcon(0, 6)), throwsStateError);
    demo.saveZonePlan(changed(before.zonePlan!, left: -80));
    expect(() => demo.saveZonePlan(before.zonePlan!), throwsStateError);
    expect(() => demo.saveProfile(profile), throwsStateError);
    expect(demo.profileSnapshot.zonePlan!.left, -80);
    expect(demo.armed, isFalse);
  });

  test('demo rejects destructive shared writes atomically for all profiles', () {
    final demo = ReefDemoController();
    demo.saveZonePlan(ReefZonePlan.fromProfile(sample(1)));
    demo.saveProfile(sample(1, mask: 1)); demo.saveProfile(sample(2, mask: 8));
    final before = demo.profileSnapshot;
    expect(() => demo.saveZonePlan(changed(before.zonePlan!, count: 2)), throwsFormatException);
    expect(demo.profileSnapshot.zonePlan, same(before.zonePlan));
    expect(demo.profileSnapshot.profile(2)!.activeMask, 8);
    expect(demo.profileSnapshot.profile(1)!.zones.count, 4);
  });

  test('reviewed profile explicitly confirms migration; enabled schedules cannot use drafts', () {
    final p = sample(2).copyWith(reviewRequired: true, planRevision: 3);
    expect(p.toForm()['review_confirmed'], '1'); expect(p.toForm()['plan_revision'], '3');
    final schedule = ReefDailySchedule(enabled: true, entries: [
      const ReefScheduleEntry(startMinute: 0, endMinute: 0, profileId: 2)]);
    expect(schedule.validate([p]), isNotNull);
    expect(schedule.copyWith(enabled: false).validate([p]), isNull);
  });

  test('demo calibration keeps a still-valid shared sweep and its profile speed', () {
    final demo = ReefDemoController();
    demo.saveZonePlan(const ReefZonePlan(left: -30, right: 30, count: 1,
      boundaries: [], iconIds: [0, 0, 0, 0, 0, 0], minSafety: -90, maxSafety: 90, revision: 1));
    demo.saveProfile(demo.profileSnapshot.profile(1)!.withZoneSpeed(0, 7));
    final before = demo.profileSnapshot.zonePlan!;
    demo.mode = 'CALIBRATION';
    demo.finishProfileCalibration(const ReefZones(left: -60, right: 60, count: 1,
      boundaries: [], speeds: [12], pauses: [], minSafety: -90, maxSafety: 90));
    expect(demo.profileSnapshot.zonePlan!.revision, before.revision);
    expect(demo.zones.left, -30); expect(demo.zones.right, 30);
    expect(demo.zones.speeds, [7]);
    demo.action('start');
    expect(demo.zones.speeds, [7]); expect(demo.zones.left, -30);
  });

  for (final mode in [ThemeMode.light, ThemeMode.dark]) {
    for (final count in [1, 4]) {
      testWidgets('shared editor $count zones in $mode: identity only and explicit confirmation', (tester) async {
        tester.view.physicalSize = const Size(390, 844); tester.view.devicePixelRatio = 1;
        addTearDown(tester.view.resetPhysicalSize); addTearDown(tester.view.resetDevicePixelRatio);
        ReefZonePlan? result;
        final profile = sample(1, count: count, mask: (1 << count) - 1);
        await tester.pumpWidget(MaterialApp(theme: ReefAppTheme.light(), darkTheme: ReefAppTheme.dark(),
          themeMode: mode, home: Builder(builder: (context) => Scaffold(body: Center(child:
            FilledButton(child: const Text('Open'), onPressed: () async {
              result = await Navigator.push<ReefZonePlan>(context, MaterialPageRoute(builder: (_) =>
                ReefSharedZoneEditor(initial: ReefZonePlan.fromProfile(profile), profiles: [profile])));
            }))))));
        await tester.tap(find.text('Open')); await tester.pumpAndSettle();
        expect(Theme.of(tester.element(find.byType(ReefSharedZoneEditor))).brightness,
          mode == ThemeMode.dark ? Brightness.dark : Brightness.light);
        expect(find.byType(Slider), findsNothing);
        expect(find.byKey(const Key('profile-zone-speed-1')), findsNothing);
        final scroll = find.descendant(of: find.byType(ReefSharedZoneEditor), matching: find.byType(Scrollable)).first;
        final symbol = find.byKey(ValueKey('shared-zone-symbol-$count'));
        await tester.scrollUntilVisible(symbol, 180, scrollable: scroll); await tester.pumpAndSettle();
        await tester.tap(symbol); await tester.pumpAndSettle();
        await tester.ensureVisible(find.text('Fisch').last);
        await tester.tap(find.text('Fisch').last); await tester.pumpAndSettle();
        await tester.scrollUntilVisible(find.byKey(const Key('shared-plan-save')), 180, scrollable: scroll);
        await tester.tap(find.byKey(const Key('shared-plan-save'))); await tester.pumpAndSettle();
        expect(result, isNull); expect(find.byType(AlertDialog), findsOneWidget);
        await tester.tap(find.byKey(const Key('shared-plan-confirm'))); await tester.pumpAndSettle();
        expect(result, isNotNull); expect(result!.iconIds[count - 1], 6);
        expect(result!.applyTo(profile).zones.speeds, profile.zones.speeds);
        expect(tester.takeException(), isNull);
      });
    }
  }
}
