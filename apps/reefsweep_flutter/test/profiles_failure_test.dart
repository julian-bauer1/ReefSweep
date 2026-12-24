import 'dart:convert';

import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/app_state.dart';
import 'package:reefsweep/src/device.dart';
import 'package:reefsweep/src/device_store.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/profiles_page.dart';

class _MemoryStore extends ReefDeviceStore {
  @override
  Future<List<ReefDevice>> load() async => [];
  @override
  Future<void> save(List<ReefDevice> devices) async {}
}

const _identity = {
  'ok': true,
  'device_id': 'reef-test',
  'device_name': 'ReefSweep',
  'api_version': 1,
  'capabilities': {'profiles': true, 'schedule': true, 'live_position': true}
};
Map<String, dynamic> profileDocument(
        {bool failed = false, bool enabled = false}) =>
    {
      'ok': true,
      'active_profile': 1,
      'selected_profile': 1,
      'pending_profile': 0,
      'revision': 1,
      'shared_zone_plan': true,
      'plan_revision': 1,
      'review_mask': 0,
      'zone_plan': {'left_deg': -90, 'right_deg': 90, 'count': 1,
        'boundaries': [], 'zone_icon_ids': [0, 0, 0, 0, 0, 0]},
      'time_valid': true,
      'local_minute': 720,
      'safety_min_deg': -90,
      'safety_max_deg': 90,
      'save_pending': false,
      'save_failed': failed,
      'profiles': [
        {
          'id': 1,
          'configured': true,
          'name': 'Tag',
          'motion': {
            'left_deg': -90,
            'right_deg': 90,
            'speed_deg_s': 12,
            'accel_deg_s2': 40,
            'dwell_ms': 500
          },
          'zones': {
            'count': 1,
            'boundaries': [],
            'speeds': [12],
            'pauses': []
          },
          'active_mask': 1
        },
        for (var i = 2; i <= 4; i++)
          {'id': i, 'configured': false, 'name': 'Profil $i'},
      ],
      'schedule': {
        'enabled': enabled,
        'entries': [
          {'start_minute': 0, 'end_minute': 0, 'profile_id': 1}
        ]
      },
    };
http.Response json(Map<String, dynamic> value, [int status = 200]) =>
    http.Response(jsonEncode(value), status,
        headers: {'content-type': 'application/json'});
ReefAppState makeState(MockClient client) {
  final state = ReefAppState(ReefApi(client), _MemoryStore());
  state.devices['reef-test'] = ReefDevice.fromJson(_identity, 'reef.local');
  return state;
}

void main() {
  testWidgets(
      'POST accepted then confirmation GET fails never claims durable save',
      (tester) async {
    var accepted = false;
    final state = makeState(MockClient((request) async {
      if (request.url.path.endsWith('/device')) return json(_identity);
      if (request.method == 'POST') {
        accepted = true;
        return json({'ok': true, 'pending': true}, 202);
      }
      if (accepted) {
        return json({'ok': false, 'error': 'connection interrupted'}, 500);
      }
      return json(profileDocument());
    }));
    await tester.pumpWidget(MaterialApp(
        home: ReefProfilesPage(state: state, deviceId: 'reef-test')));
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(find.text('Manuell wählen'), 150);
    await tester.tap(find.text('Manuell wählen'));
    await tester.pumpAndSettle();
    expect(accepted, isTrue);
    expect(find.text('Dauerhaft im Gerät gespeichert.'), findsNothing);
    expect(find.byKey(const Key('save-confirmation-awaiting')), findsOneWidget);
    expect(find.textContaining('Speicherbestätigung noch nicht erreichbar'),
        findsOneWidget);
    await tester.pumpWidget(const SizedBox());
    state.dispose();
  });

  testWidgets(
      'failed flash commit leaves explicit save retry available after clean reload',
      (tester) async {
    var writes = 0;
    final state = makeState(MockClient((request) async {
      if (request.url.path.endsWith('/device')) return json(_identity);
      if (request.method == 'POST') {
        writes++;
        return json({'ok': true, 'pending': true}, 202);
      }
      return json(profileDocument(failed: writes > 0, enabled: writes > 0));
    }));
    await tester.pumpWidget(MaterialApp(
        home: ReefProfilesPage(
            state: state, deviceId: 'reef-test', showSchedule: true)));
    await tester.pumpAndSettle();
    await tester.tap(find.byKey(const Key('schedule-enabled')));
    await tester.pumpAndSettle();
    await tester.scrollUntilVisible(
        find.byKey(const Key('schedule-save')), 180);
    await tester.tap(find.byKey(const Key('schedule-save')));
    await tester.pumpAndSettle();
    expect(writes, 1);
    await tester.scrollUntilVisible(
        find.byKey(const Key('schedule-save')), 180);
    expect(
        tester
            .widget<FilledButton>(find.byKey(const Key('schedule-save')))
            .onPressed,
        isNotNull);
    expect(find.text('Speichern erneut versuchen'), findsOneWidget);
    await tester.tap(find.byKey(const Key('schedule-save')));
    await tester.pumpAndSettle();
    expect(writes, 2);
    expect(find.text('Dauerhaft im Gerät gespeichert.'), findsNothing);
    await tester.pumpWidget(const SizedBox());
    state.dispose();
  });

  testWidgets(
      'live revision retries failed zone refresh without requiring another revision',
      (tester) async {
    var revision = 1;
    var zoneReads = 0;
    var failNextZones = false;
    final state = makeState(MockClient((request) async {
      final path = request.url.path;
      if (path.endsWith('/device')) return json(_identity);
      if (path.endsWith('/live')) {
        return json({
          'ok': true,
          'position_deg': 0,
          'active_profile': revision,
          'profile_revision': revision
        });
      }
      if (path.endsWith('/status')) {
        return json({
          'ok': true,
          'position_deg': 0,
          'profile_revision': revision,
          'mode': 'AUTO',
          'zone_count': 1,
          'zone_index': 0,
          'config': {'left_deg': -90, 'right_deg': 90}
        });
      }
      if (path.endsWith('/zones')) {
        zoneReads++;
        if (failNextZones) {
          failNextZones = false;
          return json({'ok': false, 'error': 'temporary'}, 500);
        }
        return json({
          'ok': true,
          'safety_min_deg': -90,
          'safety_max_deg': 90,
          'config': {'left_deg': revision == 1 ? -90 : 0, 'right_deg': 90},
          'zones': {
            'count': 1,
            'boundaries': [],
            'speeds': [12],
            'pauses': []
          }
        });
      }
      return json({'ok': false, 'error': 'unexpected endpoint'}, 404);
    }));
    await tester.pumpWidget(
        MaterialApp(home: ReefDevicePage(state: state, id: 'reef-test')));
    await tester.pump();
    await tester.pump();
    expect(zoneReads, 1);
    revision = 2;
    failNextZones = true;
    await tester.pump(const Duration(milliseconds: 300));
    await tester.pump();
    expect(zoneReads, 2);
    // Device's production backoff uses monotonic real elapsed time. Advance
    // that source as well as widget timers to verify an actual retry.
    await tester.runAsync(
        () => Future<void>.delayed(const Duration(milliseconds: 1300)));
    await tester.pump(const Duration(milliseconds: 300));
    await tester.pump();
    expect(zoneReads, 3);
    await tester.scrollUntilVisible(find.textContaining('0° bis 90°'), 160,
        scrollable: find.byType(Scrollable).first);
    expect(find.textContaining('0° bis 90°'), findsOneWidget);
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox());
    state.dispose();
  });

  test(
      'atomic zones bounds take priority over an older status at profile boundary',
      () async {
    final paths = <String>[];
    final api = ReefApi(MockClient((request) async {
      paths.add(request.url.path);
      return json({
        'ok': true,
        'safety_min_deg': -90,
        'safety_max_deg': 90,
        'config': {'left_deg': 30, 'right_deg': 90},
        'zones': {
          'count': 2,
          'boundaries': [60],
          'speeds': [5, 7],
          'pauses': [0]
        }
      });
    }));
    final zones = await api.zones('reef.local', statusDocument: {
      'config': {'left_deg': -90, 'right_deg': 0}
    });
    expect(zones.left, 30);
    expect(zones.right, 90);
    expect(zones.validate(), isNull);
    expect(paths, ['/api/v1/zones']);
    api.close();
  });
}
