import 'package:flutter_test/flutter_test.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/profiles_models.dart';
import 'package:reefsweep/src/reef_demo.dart';

void main() {
  test('demo starts with actual D1 mini firmware motion defaults', () {
    final demo = ReefDemoController();
    expect(demo.zones.count, 1);
    expect(demo.zones.left, -90);
    expect(demo.zones.right, 90);
    expect(demo.zones.speeds, [12]);
    expect(demo.zones.minSafety, -90);
    expect(demo.zones.maxSafety, 90);
    expect(ReefDemoController.endpointDwellMs, 500);
    expect(ReefDemoController.accelerationDegS2, 40);
    expect(demo.status.mode, 'STOPPED');
    expect(demo.status.motionState, 'STOPPED');
    expect(demo.status.armed, false);
    expect(demo.status.feedback, false);
    expect(demo.status.measuredAngle, null);
    expect(demo.status.zoneCount, 1);
  });

  test('start accelerates, stop retains servo hold, off disarms', () {
    final demo = ReefDemoController();
    demo.action('start');
    expect(demo.status.mode, 'AUTO');
    expect(demo.autostart, true);
    expect(demo.status.motionState, 'MOVING_RIGHT');
    expect(demo.status.armed, true);
    demo.advance(const Duration(milliseconds: 500));
    final angle = demo.status.angle;
    expect(angle, greaterThan(0));
    expect(angle, lessThan(90));
    demo.action('stop');
    demo.advance(const Duration(seconds: 3));
    expect(demo.status.angle, closeTo(angle, 0.00001));
    expect(demo.status.mode, 'STOPPED');
    expect(demo.status.armed, true); // STOP is not PWM OFF.
    demo.action('off');
    expect(demo.autostart, false);
    expect(demo.status.armed, false);
    expect(demo.isOff, true);
    expect(demo.status.angle, closeTo(angle, 0.00001));
  });

  test('feed only allowed in AUTO, holds position then resumes sweep', () {
    final demo = ReefDemoController();
    expect(() => demo.action('feed', seconds: 120), throwsStateError);
    demo.action('start');
    demo.advance(const Duration(milliseconds: 400));
    final before = demo.status.angle;
    demo.action('feed', seconds: 2);
    expect(demo.status.mode, 'FEED_PAUSE');
    expect(demo.status.motionState, 'STOPPED');
    demo.advance(const Duration(milliseconds: 1900));
    expect(demo.status.angle, closeTo(before, 0.000001));
    expect(demo.feedRemainingMs, 100);
    demo.advance(const Duration(milliseconds: 100));
    expect(demo.status.mode, 'AUTO');
    demo.advance(const Duration(milliseconds: 200));
    expect(demo.status.angle, greaterThan(before));
  });

  test('manual target ramps within safe limits and can start again', () {
    final demo = ReefDemoController();
    demo.action('manual', target: 17.5);
    expect(demo.status.armed, true);
    expect(demo.status.mode, 'MANUAL');
    expect(demo.status.motionState, 'MOVING_TO_TARGET');
    demo.advance(const Duration(seconds: 5));
    expect(demo.status.angle, closeTo(17.5, 0.01));
    expect(demo.status.motionState, 'HOLDING_TARGET');
    expect(() => demo.action('manual', target: 95), throwsStateError);
    demo.action('start');
    expect(demo.status.mode, 'AUTO');
    expect(demo.status.motionState, 'MOVING_RIGHT');
  });

  test('zone boundaries, per-zone speed and holds match firmware states', () {
    final demo = ReefDemoController();
    final tuned = ReefRotationProfile.initial(1, const ReefZones(
      left: -10, right: 10, count: 3, boundaries: [-5, 5],
      speeds: [4, 12, 18], pauses: [300, 600],
      minSafety: -90, maxSafety: 90,
    ));
    demo.saveZonePlan(ReefZonePlan.fromProfile(tuned,
      revision: demo.profileSnapshot.zonePlan!.revision));
    demo.saveProfile(tuned);
    expect(demo.status.zoneCount, 3);
    expect(demo.status.activeZone, 1);
    demo.action('start');
    final seen = <String>{};
    for (var t = 0; t < 1000; t++) {
      demo.advance(const Duration(milliseconds: 20));
      seen.add(demo.status.motionState);
      expect(demo.status.angle, inInclusiveRange(-10, 10));
      expect(demo.status.activeZone, inInclusiveRange(0, 2));
    }
    expect(seen, contains('MOVING_RIGHT'));
    expect(seen, contains('HOLD_SECTOR'));
    expect(seen, contains('HOLD_RIGHT'));
    expect(seen, contains('MOVING_LEFT'));
    expect(seen, contains('HOLD_LEFT'));
  });

  test('unsafe live-zone edits rejected without altering the configuration', () {
    final demo = ReefDemoController();
    demo.action('manual', target: 35);
    demo.advance(const Duration(seconds: 5));
    expect(demo.status.angle, closeTo(35, 0.01));
    final original = demo.zones;
    expect(() => demo.applyZones(const ReefZones(
      left: -20, right: 20, count: 1, boundaries: [], speeds: [5], pauses: [],
      minSafety: -90, maxSafety: 90,
    )), throwsStateError);
    expect(identical(demo.zones, original), true);
    expect(demo.status.mode, 'MANUAL');
  });

  test('demo never acts as a connected or real-feedback sensor', () {
    final demo = ReefDemoController();
    demo.action('start');
    demo.advance(const Duration(seconds: 2));
    expect(demo.status.connected, false);
    expect(demo.status.feedback, false);
    expect(demo.status.measuredAngle, null);
    expect(demo.status.freeHeap, 0);
  });
}
