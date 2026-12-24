// Optional visual QA: flutter test tool/capture_profiles_test.dart
// Generates actual Flutter renders under build/profile-previews/.
import 'dart:io';
import 'dart:ui' as ui;

import 'package:flutter/material.dart';
import 'package:flutter/rendering.dart';
import 'package:flutter/services.dart';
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
  testWidgets('capture profile overview, editor and 24-hour clock',
      (tester) async {
    tester.view.physicalSize = const Size(390, 900);
    tester.view.devicePixelRatio = 1;
    addTearDown(tester.view.resetPhysicalSize);
    addTearDown(tester.view.resetDevicePixelRatio);
    final sdk = Platform.environment['REEFSWEEP_FLUTTER_SDK'] ??
        Platform.environment['FLUTTER_ROOT'];
    if (sdk == null) {
      throw StateError('Set REEFSWEEP_FLUTTER_SDK to the Flutter SDK path');
    }
    await tester.runAsync(() async {
      for (final font in {
        'Roboto': 'Roboto-Regular.ttf',
        'Ahem': 'Roboto-Regular.ttf',
        'MaterialIcons': 'MaterialIcons-Regular.otf'
      }.entries) {
        final loader = FontLoader(font.key);
        loader.addFont(
            File('$sdk/bin/cache/artifacts/material_fonts/${font.value}')
                .readAsBytes()
                .then((bytes) => bytes.buffer.asByteData()));
        await loader.load();
      }
    });
    final demo = ReefDemoController(localTime: DateTime(2026, 1, 1, 15, 10));
    const geometry = ReefZones(
        left: -90,
        right: 90,
        count: 5,
        boundaries: [-54, -18, 18, 54],
        speeds: [14, 14, 14, 14, 14],
        pauses: [0, 0, 0, 0],
        minSafety: -90,
        maxSafety: 90);
    demo.saveProfile(ReefRotationProfile.initial(1, geometry)
        .copyWith(name: 'Tagbetrieb', activeMask: 7));
    demo.saveProfile(ReefRotationProfile.initial(2, geometry).copyWith(
        name: 'Nachtbetrieb',
        activeMask: 24,
        zones: const ReefZones(
            left: -90,
            right: 90,
            count: 5,
            boundaries: [-54, -18, 18, 54],
            speeds: [7, 7, 7, 7, 7],
            pauses: [0, 0, 0, 0],
            minSafety: -90,
            maxSafety: 90)));
    demo.saveSchedule(const ReefDailySchedule(enabled: true, entries: [
      ReefScheduleEntry(startMinute: 480, endMinute: 1200, profileId: 1),
      ReefScheduleEntry(startMinute: 1200, endMinute: 480, profileId: 2),
    ]));
    final state = ReefAppState(
        ReefApi(MockClient((_) async => http.Response('{"ok":false}', 500))),
        _NoStore());
    final key = GlobalKey();
    Future<void> capture(Widget page, String name) async {
      await tester.pumpWidget(RepaintBoundary(
          key: key,
          child: MaterialApp(debugShowCheckedModeBanner: false, home: page)));
      await tester.pumpAndSettle();
      expect(tester.takeException(), isNull);
      await tester.runAsync(() async {
        final boundary =
            key.currentContext!.findRenderObject()! as RenderRepaintBoundary;
        final image = await boundary.toImage(pixelRatio: 2);
        final bytes = await image.toByteData(format: ui.ImageByteFormat.png);
        final target = File('build/profile-previews/$name.png');
        await target.parent.create(recursive: true);
        await target.writeAsBytes(bytes!.buffer.asUint8List());
        image.dispose();
      });
    }

    await capture(
        ReefProfilesPage(state: state, deviceId: 'demo', demoController: demo),
        'profiles');
    await capture(
        ReefProfileEditor(initial: demo.profileSnapshot.profiles.first),
        'editor');
    await capture(
        ReefProfilesPage(
            state: state,
            deviceId: 'demo',
            demoController: demo,
            showSchedule: true),
        'schedule');
    await tester.pumpWidget(const SizedBox());
    state.dispose();
  });
}
