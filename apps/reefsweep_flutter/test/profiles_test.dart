import 'dart:convert';

import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/profiles_models.dart';
import 'package:reefsweep/src/reef_demo.dart';

const zones = ReefZones(
    left: -90,
    right: 90,
    count: 6,
    boundaries: [-60, -30, 0, 30, 60],
    speeds: [12, 12, 12, 12, 12, 12],
    pauses: [0, 0, 0, 0, 0],
    minSafety: -90,
    maxSafety: 90);
ReefRotationProfile profile(int id, {int mask = 63}) =>
    ReefRotationProfile.initial(id, zones).copyWith(activeMask: mask);
const dayNight = ReefDailySchedule(enabled: true, entries: [
  ReefScheduleEntry(startMinute: 480, endMinute: 1200, profileId: 1),
  ReefScheduleEntry(startMinute: 1200, endMinute: 480, profileId: 2),
]);

void main() {
  test('day/night schedule covers every minute exactly, including edges', () {
    expect(dayNight.validate([profile(1), profile(2)]), isNull);
    expect(dayNight.profileAt(0), 2);
    expect(dayNight.profileAt(479), 2);
    expect(dayNight.profileAt(480), 1);
    expect(dayNight.profileAt(1199), 1);
    expect(dayNight.profileAt(1200), 2);
    expect(dayNight.profileAt(1439), 2);
    for (var minute = 0; minute < 1440; minute++) {
      expect(dayNight.entries.where((e) => e.containsMinute(minute)).length, 1);
    }
  });

  test('gap is allowed only in disabled draft, overlap never', () {
    final gap = dayNight.copyWith(entries: [dayNight.entries.first]);
    expect(gap.validate([profile(1)]), contains('lückenlos'));
    expect(gap.copyWith(enabled: false).validate([profile(1)]), isNull);
    final overlap = dayNight.copyWith(enabled: false, entries: [
      dayNight.entries.first,
      dayNight.entries.last.copyWith(startMinute: 1199),
    ]);
    expect(
        overlap.validate([profile(1), profile(2)]), contains('überschneiden'));
  });

  test('whole day is explicit equal endpoints and cannot overlap other entries',
      () {
    const allDay =
        ReefScheduleEntry(startMinute: 615, endMinute: 615, profileId: 1);
    expect(allDay.durationMinutes, 1440);
    expect(allDay.containsMinute(614), isTrue);
    expect(
        ReefDailySchedule(enabled: true, entries: [allDay])
            .validate([profile(1)]),
        isNull);
    expect(
        ReefDailySchedule(
            enabled: false,
            entries: [allDay, dayNight.entries.first]).validate([profile(1)]),
        contains('allein'));
  });

  test('minute range, unconfigured profile and capacity rejected', () {
    expect(dayNight.validate([profile(1)]), contains('inaktives Profil'));
    expect(
        ReefDailySchedule(enabled: false, entries: [
          const ReefScheduleEntry(startMinute: -1, endMinute: 20, profileId: 1),
        ]).validate([profile(1)]),
        contains('Uhrzeiten'));
    expect(
        ReefDailySchedule(
                enabled: false, entries: List.filled(9, dayNight.entries.first))
            .validate([profile(1)]),
        contains('acht'));
    expect(profile(5).validate(), isNotNull);
  });

  test('active block crops original zone geometry and preserves speeds/pauses',
      () {
    final p = profile(1, mask: 0x1c);
    expect(p.validate(), isNull);
    expect(p.enabledZones, [2, 3, 4]);
    expect(p.effectiveZones.left, -30);
    expect(p.effectiveZones.right, 60);
    expect(p.effectiveZones.boundaries, [0, 30]);
    expect(p.effectiveZones.count, 3);
    expect(p.zonesLabel, 'Zonen 3–5');
    expect(profile(1, mask: 0).validate(), isNotNull);
    expect(profile(1, mask: 0x45).validate(), isNotNull);
    expect(profile(1, mask: 0x15).validate(), contains('zusammenhängend'));
  });

  test(
      'individual zone tuning preserves excluded zones and cards show effective speed',
      () {
    final p = profile(1, mask: 0x38);
    const modified = ReefZones(
        left: -90,
        right: 90,
        count: 6,
        boundaries: [-60, -30, 0, 30, 60],
        speeds: [12, 12, 12, 5, 7, 6],
        pauses: [0, 0, 0, 100, 200],
        minSafety: -90,
        maxSafety: 90);
    final edited = p.withEditedZones(modified);
    expect(edited.activeMask, 0x38);
    expect(edited.enabledZones, [3, 4, 5]);
    expect(edited.speedLabel, '5.0–7.0 °/s');
    expect(edited.effectiveZones.left, 0);
    expect(edited.effectiveZones.pauses, [100, 200]);
  });

  test('profile validates names by UTF8 bytes and numeric operating limits',
      () {
    expect(profile(1).copyWith(name: List.filled(16, 'ä').join()).validate(),
        isNull);
    expect(profile(1).copyWith(name: List.filled(17, 'ä').join()).validate(),
        isNotNull);
    expect(profile(1).copyWith(name: 'a\nb').validate(), isNotNull);
    expect(profile(1).copyWith(name: '   ').validate(), isNotNull);
    expect(profile(1).withZoneSpeed(0, double.nan).validate(), isNotNull);
    expect(profile(1).copyWith(acceleration: .99).validate(), isNotNull);
    expect(profile(1).copyWith(dwellMs: 120001).validate(), isNotNull);
  });

  test('profile parser consumes canonical firmware and empty slots', () {
    final snapshot = ReefProfileSnapshot.fromJson({
      'ok': true,
      'safety_min_deg': -90,
      'safety_max_deg': 90,
      'active_profile': 1,
      'selected_profile': 1,
      'pending_profile': 0,
      'time_valid': true,
      'local_minute': 480,
      'revision': 4,
      'save_pending': true,
      'save_failed': false,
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
            'count': 2,
            'boundaries': [0],
            'speeds': [12, 8],
            'pauses': [100]
          },
          'active_mask': 2
        },
        for (var i = 2; i <= 4; i++)
          {'id': i, 'configured': false, 'name': 'Profil $i'},
      ],
      'schedule': {
        'enabled': true,
        'entries': [
          {'start_minute': 0, 'end_minute': 0, 'profile_id': 1},
        ]
      },
    });
    expect(snapshot.profiles.length, 4);
    expect(snapshot.profile(1)!.effectiveZones.left, 0);
    expect(snapshot.profile(1)!.effectiveZones.speeds, [8]);
    expect(snapshot.profile(4)!.configured, isFalse);
    expect(snapshot.schedule.profileAt(1439), 1);
    expect(snapshot.savePending, isTrue);
    expect(snapshot.supportsSymbols, isFalse);
  });

  test('canonical profile form contains all geometry and exact integer mask',
      () {
    final form = profile(2, mask: 0x18).toForm();
    expect(form['id'], '2');
    expect(form['active_mask'], '24');
    expect(form['boundary5'], '60.0');
    expect(form['speed6'], '12.0');
    expect(form['pause5'], '0');
    expect(dayNight.toForm(), {
      'enabled': '1',
      'count': '2',
      'start0': '480',
      'end0': '1200',
      'profile0': '1',
      'start1': '1200',
      'end1': '480',
      'profile1': '2',
    });
  });

  test('API uses exact firmware endpoints and does not require legacy save',
      () async {
    final requests = <http.Request>[];
    final api = ReefApi(MockClient((request) async {
      requests.add(request);
      return http.Response(jsonEncode({'ok': true, 'pending': true}), 202);
    }));
    await api.setProfile('reef.local', profile(2));
    await api.setSchedule('reef.local', dayNight, [profile(1), profile(2)]);
    await api.selectProfile('reef.local', 2);
    expect(requests.map((r) => r.url.path).toList(), [
      '/api/v1/profiles',
      '/api/v1/schedule',
      '/api/v1/profiles/select',
    ]);
    expect(requests.first.bodyFields['configured'], '1');
    expect(requests[1].bodyFields['end1'], '480');
    expect(requests[2].bodyFields, {'id': '2'});
    await expectLater(
        api.setSchedule(
            'reef.local', dayNight.copyWith(entries: []), [profile(1)]),
        throwsA(isA<ReefApiException>()));
    expect(requests.length, 3);
    api.close();
  });

  test('capability and live revision are additive and survive registry storage',
      () {
    final device = ReefDevice.fromJson({
      'ok': true,
      'device_id': 'reef-1',
      'api_version': 1,
      'capabilities': {'profiles': true, 'schedule': true}
    }, 'reef.local');
    expect(
        ReefDevice.fromStorage(device.toStorage()).profilesSupported, isTrue);
    final live = ReefLiveSnapshot.fromJson(
        {'position_deg': -17.5, 'profile_revision': 21, 'active_profile': 2});
    expect(live.profileRevision, 21);
    expect(live.activeProfile, 2);
    expect(
        ReefLiveSnapshot.fromJson({'position_deg': 0}).profileRevision, isNull);
  });

  group('autonomous demo', () {
    late ReefDemoController demo;
    setUp(() {
      demo = ReefDemoController(localTime: DateTime(2026, 1, 1, 7, 59));
      demo.saveZonePlan(ReefZonePlan.fromProfile(profile(1),
          revision: demo.profileSnapshot.zonePlan!.revision));
      demo.saveProfile(profile(1, mask: 7));
      demo.saveProfile(profile(2, mask: 0x38));
    });
    test('select while off updates config, preserves angle and does not arm',
        () {
      final angle = demo.angle;
      demo.selectProfile(2);
      expect(demo.profileSnapshot.activeProfile, 2);
      expect(demo.zones.left, 0);
      expect(demo.angle, angle);
      expect(demo.mode, 'STOPPED');
      expect(demo.armed, isFalse);
    });
    test('schedule advances while off and resolves exact 08 and 20 edges', () {
      demo.saveSchedule(dayNight);
      expect(demo.profileSnapshot.activeProfile, 2);
      demo.advance(const Duration(minutes: 1));
      expect(demo.profileSnapshot.activeProfile, 1);
      expect(demo.armed, isFalse);
      demo.setProfileClock(20, 0);
      expect(demo.profileSnapshot.activeProfile, 2);
    });
    test('manual mode defers latest profile and start applies pending', () {
      demo.action('manual', target: -80);
      demo.saveSchedule(dayNight);
      expect(demo.mode, 'MANUAL');
      expect(demo.profileSnapshot.activeProfile, 1);
      expect(demo.profileSnapshot.pendingProfile, 2);
      demo.setProfileClock(8, 0);
      expect(demo.profileSnapshot.pendingProfile, 0);
      demo.setProfileClock(20, 0);
      expect(demo.profileSnapshot.pendingProfile, 2);
      demo.action('start');
      expect(demo.profileSnapshot.activeProfile, 2);
      expect(demo.mode, 'AUTO');
    });
    test('feed pause continues to its deadline before applying pending profile',
        () {
      demo.setProfileClock(12, 0);
      demo.saveSchedule(dayNight);
      demo.action('start');
      demo.action('feed', seconds: 2);
      demo.setProfileClock(20, 0);
      demo.advance(const Duration(milliseconds: 1800));
      expect(demo.mode, 'FEED_PAUSE');
      expect(demo.profileSnapshot.activeProfile, 1);
      demo.advance(const Duration(milliseconds: 200));
      expect(demo.mode, 'AUTO');
      expect(demo.profileSnapshot.activeProfile, 2);
    });
    test('disjoint switch traverses smoothly then stays in target active span',
        () {
      demo.angle = -70;
      demo.action('start');
      demo.selectProfile(2);
      expect(demo.angle, -70);
      demo.advance(const Duration(milliseconds: 20));
      expect(demo.angle, greaterThan(-70));
      expect(demo.angle, lessThan(-69));
      demo.advance(const Duration(seconds: 20));
      expect(demo.angle, inInclusiveRange(0, 90));
      for (var i = 0; i < 100; i++) {
        demo.advance(const Duration(milliseconds: 200));
        expect(demo.angle, inInclusiveRange(0, 90));
      }
    });
    test('invalid schedule is atomic and manual selection disables schedule',
        () {
      demo.saveSchedule(dayNight);
      expect(() => demo.saveSchedule(dayNight.copyWith(entries: [])),
          throwsStateError);
      expect(demo.profileSnapshot.schedule.enabled, isTrue);
      demo.selectProfile(1);
      expect(demo.profileSnapshot.schedule.enabled, isFalse);
    });
    test('unknown wall clock uses selected fallback without guessing', () {
      demo.selectProfile(1);
      demo.setProfileClock(23, 0, valid: false);
      demo.saveSchedule(dayNight);
      expect(demo.profileSnapshot.activeProfile, 1);
      expect(demo.profileSnapshot.localMinute, -1);
      demo.setProfileClock(23, 0);
      expect(demo.profileSnapshot.activeProfile, 2);
    });
    test('clock fault after synchronization retains last scheduled profile', () {
      demo.saveSchedule(dayNight);
      expect(demo.profileSnapshot.activeProfile, 2);
      demo.setProfileClock(12, 0, valid: false);
      expect(demo.profileSnapshot.activeProfile, 2);
      demo.setProfileClock(12, 0);
      expect(demo.profileSnapshot.activeProfile, 1);
    });
    test('calibration locks writes and reconciles profiles to new global limits', () {
      demo.setProfileClock(12, 0);
      demo.saveSchedule(dayNight);
      demo.mode = 'CALIBRATION';
      demo.armed = true;
      expect(() => demo.saveProfile(profile(3)), throwsStateError);
      expect(() => demo.selectProfile(2), throwsStateError);
      expect(() => demo.saveSchedule(dayNight), throwsStateError);
      demo.finishProfileCalibration(const ReefZones(left: -30, right: 30, count: 1,
        boundaries: [], speeds: [12], pauses: [], minSafety: -30, maxSafety: 30));
      expect(demo.profileSnapshot.profiles.first.zones.minSafety, -30);
      expect(demo.profileSnapshot.profile(2)!.configured, isTrue);
      expect(demo.profileSnapshot.profile(2)!.reviewRequired, isTrue);
      expect(demo.profileSnapshot.schedule.enabled, isFalse);
      expect(demo.profileSnapshot.schedule.entries.length, 2);
      expect(() => demo.selectProfile(2), throwsStateError);
      final reviewed = demo.profileSnapshot.profile(2)!;
      demo.saveProfile(reviewed);
      expect(demo.profileSnapshot.profile(2)!.reviewRequired, isFalse);
      expect(demo.mode, 'STOPPED');
    });
    test('legacy editor cannot erase masked-out zones even with scheduler off', () {
      demo.selectProfile(2);
      final before = demo.zones;
      expect(() => demo.applyZones(zones), throwsStateError);
      expect(identical(before, demo.zones), isTrue);
    });

    test('legacy zone edits cannot overwrite scheduled profile geometry', () {
      demo.saveSchedule(dayNight);
      final before = demo.zones;
      expect(() => demo.applyZones(zones), throwsStateError);
      expect(identical(before, demo.zones), isTrue);
    });
  });
}
