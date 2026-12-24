import 'dart:math' as math;
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_state.dart';
import 'package:reefsweep/src/device_store.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/profile_editor.dart';
import 'package:reefsweep/src/profiles_models.dart';
import 'package:reefsweep/src/profiles_page.dart';
import 'package:reefsweep/src/reef_demo.dart';

class _NoStore extends ReefDeviceStore {
  @override
  Future<List<ReefDevice>> load() async => [];
  @override
  Future<void> save(List<ReefDevice> devices) async {}
}

void main() {
  late ReefAppState state;
  late ReefDemoController demo;
  late int requests;
  setUp(() {
    requests = 0;
    state = ReefAppState(ReefApi(MockClient((_) async {
      requests++;
      return http.Response('{"ok":false}', 500);
    })), _NoStore());
    demo = ReefDemoController(localTime: DateTime(2026, 1, 1, 12));
  });
  tearDown(() => state.dispose());

  Finder editorScroll() => find
      .descendant(
          of: find
              .descendant(
                  of: find.byType(ReefProfileEditor),
                  matching: find.byType(ListView))
              .first,
          matching: find.byType(Scrollable))
      .first;

  testWidgets('four slots, new profile editor and navigation work without HTTP',
      (tester) async {
    await tester.pumpWidget(MaterialApp(
        home: ReefProfilesPage(
            state: state, deviceId: 'demo', demoController: demo)));
    await tester.pumpAndSettle();
    final profile4 = find.byKey(const Key('profile-card-4'));
    await tester.scrollUntilVisible(profile4, 160);
    await tester.ensureVisible(profile4);
    await tester.pumpAndSettle();
    expect(profile4, findsOneWidget);
    await tester.tap(profile4);
    await tester.pumpAndSettle();
    expect(find.byType(ReefProfileEditor), findsOneWidget);
    await tester.enterText(find.byKey(const Key('profile-name')), 'Abend');
    FocusManager.instance.primaryFocus?.unfocus();
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(find.byKey(const Key('profile-save')), 180,
        scrollable: editorScroll());
    await Scrollable.ensureVisible(
        tester.element(find.byKey(const Key('profile-save'))),
        alignment: .5);
    await tester.pumpAndSettle();
    await tester.tap(find.byKey(const Key('profile-save')));
    await tester.pumpAndSettle();
    expect(demo.profileSnapshot.profile(4)!.name, 'Abend');
    expect(demo.profileSnapshot.profile(4)!.configured, isTrue);
    expect(demo.profileSnapshot.activeProfile, 1);
    expect(requests, 0);
    expect(tester.takeException(), isNull);
  });

  testWidgets('configured profiles can be deleted back to an empty slot',
      (tester) async {
    demo.saveProfile(demo.profileSnapshot.profile(1)!.copyWith(
      id: 2,
      name: 'Fallback',
      configured: true,
    ));
    await tester.pumpWidget(MaterialApp(
      home: ReefProfilesPage(
        state: state,
        deviceId: 'demo',
        demoController: demo,
      ),
    ));
    await tester.pumpAndSettle();
    await tester.tap(find.byKey(const Key('profile-card-1')));
    await tester.pumpAndSettle();
    expect(find.byTooltip('Profil löschen'), findsOneWidget);
    await tester.tap(find.byTooltip('Profil löschen'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('Profil löschen').last);
    await tester.pumpAndSettle();
    expect(demo.profileSnapshot.profile(1)!.configured, isFalse);
    expect(demo.profileSnapshot.profile(1)!.name, 'Profil 1');
    expect(demo.profileSnapshot.selectedProfile, 2);
    expect(demo.profileSnapshot.activeProfile, 2);
    expect(tester.takeException(), isNull);
  });

  testWidgets(
      'Tag Nacht template saves exact overnight schedule and never starts motor',
      (tester) async {
    demo.saveProfile(
        demo.profileSnapshot.profile(1)!.copyWith(id: 2, name: 'Nacht'));
    await tester.pumpWidget(MaterialApp(
        home: ReefProfilesPage(
            state: state,
            deviceId: 'demo',
            demoController: demo,
            showSchedule: true)));
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(
        find.text('Vorlage: Tag 08–20 Uhr / Nacht 20–08 Uhr'), 150);
    await tester.tap(find.text('Vorlage: Tag 08–20 Uhr / Nacht 20–08 Uhr'));
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(
        find.byKey(const Key('schedule-enabled')), -160);
    await tester.tap(find.byKey(const Key('schedule-enabled')));
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(
        find.byKey(const Key('schedule-save')), 170);
    await tester.tap(find.byKey(const Key('schedule-save')));
    await tester.pumpAndSettle();
    expect(demo.profileSnapshot.schedule.enabled, isTrue);
    expect(demo.profileSnapshot.schedule.entries.length, 2);
    expect(demo.profileSnapshot.schedule.profileAt(0), 2);
    expect(demo.profileSnapshot.schedule.profileAt(480), 1);
    expect(demo.armed, isFalse);
    expect(requests, 0);
    expect(tester.takeException(), isNull);
  });

  testWidgets('schedule boundary remains draggable from a finger-sized hit area at 3 oclock',
      (tester) async {
    tester.view.physicalSize = const Size(390, 844);
    tester.view.devicePixelRatio = 1;
    addTearDown(tester.view.resetPhysicalSize);
    addTearDown(tester.view.resetDevicePixelRatio);
    demo.saveProfile(demo.profileSnapshot.profile(1)!.copyWith(
      id: 2,
      name: 'Nacht',
      configured: true,
    ));
    demo.saveSchedule(const ReefDailySchedule(enabled: true, entries: [
      ReefScheduleEntry(startMinute: 0, endMinute: 360, profileId: 1),
      ReefScheduleEntry(startMinute: 360, endMinute: 0, profileId: 2),
    ]));
    await tester.pumpWidget(MaterialApp(
      home: ReefProfilesPage(
        state: state,
        deviceId: 'demo',
        demoController: demo,
        showSchedule: true,
      ),
    ));
    await tester.pumpAndSettle();
    final clock = find.byKey(const Key('schedule-clock-editor'));
    await tester.ensureVisible(clock);
    await tester.pumpAndSettle();
    final rect = tester.getRect(clock);
    final center = rect.center;
    final radius = rect.shortestSide * .38;
    // 06:00 is the visual 3-o'clock position. Start 45 px inside the visible
    // dot: outside the previous 34 px hit target, inside the new >=52 px one.
    final gesture = await tester.startGesture(center + Offset(radius - 45, 0));
    await tester.pump();
    const targetMinute = 420; // 07:00
    final angle = targetMinute / 1440 * 2 * math.pi - math.pi / 2;
    await gesture.moveTo(center + Offset(math.cos(angle), math.sin(angle)) * radius);
    await tester.pump();
    await gesture.up();
    await tester.pumpAndSettle();

    await tester.scrollUntilVisible(find.byKey(const Key('schedule-save')), 180);
    await tester.tap(find.byKey(const Key('schedule-save')));
    await tester.pumpAndSettle();
    expect(demo.profileSnapshot.schedule.entries[0].endMinute, targetMinute);
    expect(demo.profileSnapshot.schedule.entries[1].startMinute, targetMinute);
    expect(tester.takeException(), isNull);
  });

  testWidgets('incomplete enabled schedule cannot be saved', (tester) async {
    await tester.pumpWidget(MaterialApp(
        home: ReefProfilesPage(
            state: state,
            deviceId: 'demo',
            demoController: demo,
            showSchedule: true)));
    await tester.pumpAndSettle();
    await tester.tap(find.byKey(const Key('schedule-enabled')));
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(
        find.byKey(const Key('schedule-save')), 180);
    expect(
        tester
            .widget<FilledButton>(find.byKey(const Key('schedule-save')))
            .onPressed,
        isNull);
    expect(find.textContaining('lückenlos'), findsOneWidget);
    expect(demo.profileSnapshot.schedule.enabled, isFalse);
    expect(requests, 0);
  });

  testWidgets('small phone profile form and timeline have no overflows',
      (tester) async {
    tester.view.physicalSize = const Size(360, 740);
    tester.view.devicePixelRatio = 1;
    addTearDown(tester.view.resetPhysicalSize);
    addTearDown(tester.view.resetDevicePixelRatio);
    await tester.pumpWidget(MaterialApp(
        home: ReefProfilesPage(
            state: state,
            deviceId: 'demo',
            demoController: demo,
            showSchedule: true)));
    await tester.pumpAndSettle();
    await tester.tap(find.text('Zeitstrahl'));
    await tester.pumpAndSettle();
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(MaterialApp(
        home: ReefProfileEditor(
            initial: ReefRotationProfile.initial(1, demo.zones))));
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(find.byKey(const Key('profile-save')), 170,
        scrollable: editorScroll());
    expect(tester.takeException(), isNull);
  });
}
