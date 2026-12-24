import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:reefsweep/src/arc.dart';
import 'package:reefsweep/src/models.dart';
import 'package:reefsweep/src/reef_demo.dart';

void main() {
  const identity = <String, dynamic>{
    'ok': true, 'device_id': 'reefsweep-123456', 'api_version': 1,
    'device_name': 'ReefSweep', 'firmware': '0.7.0-dev',
  };

  test('ESP8266 servo profile parsed and survives offline storage', () {
    final device = ReefDevice.fromJson({
      ...identity,
      'board': 'esp8266-d1-mini', 'motor_kind': 1,
      'motor_min_deg': -90, 'motor_max_deg': 90,
      'capabilities': {
        'zones_max': 6, 'position_feedback': false,
        'reference_required': false, 'calibration': true, 'can_hold': true,
      },
    }, '192.168.178.40');
    expect(device.motorKind, ReefMotorKind.servo);
    expect(device.extendedTravel, isFalse);
    expect(device.calibrationSupported, isTrue);
    expect(device.referenceRequired, isFalse);
    final restored = ReefDevice.fromStorage(device.toStorage());
    expect(restored.motorKind, ReefMotorKind.servo);
    expect(restored.board, 'esp8266-d1-mini');
    expect(restored.motorMinDeg, -90);
    expect(restored.calibrationSupported, isTrue);
  });

  test('stepper identifies wide absolute angles without modulo wrap', () {
    final device = ReefDevice.fromJson({
      ...identity,
      'board': 'stepper-prototype', 'motor_kind': 2,
      'motor_min_deg': -135.0, 'motor_max_deg': 135.0,
      'capabilities': {
        'position_feedback': true, 'reference_required': true,
        'calibration': false,
      },
    }, '10.0.0.15');
    expect(device.motorKind, ReefMotorKind.stepper);
    expect(device.extendedTravel, isTrue);
    expect(device.referenceRequired, isTrue);
    expect(device.calibrationSupported, isFalse);
    expect(ReefDevice.fromStorage(device.toStorage()).motorMaxDeg, 135);
    const zones = ReefZones(left: -135, right: 135, count: 1,
      boundaries: [], speeds: [12], pauses: [],
      minSafety: -135, maxSafety: 135);
    expect(zones.validate(), isNull);
  });

  testWidgets('extended travel uses absolute scale without wrapping', (tester) async {
    const z = ReefZones(left: -135, right: 135, count: 1,
      boundaries: [], speeds: [12], pauses: [],
      minSafety: -135, maxSafety: 135);
    await tester.pumpWidget(const MaterialApp(home: Scaffold(
      body: ReefTravelScale(zones: z, position: 120))));
    expect(find.text('120.0°'), findsOneWidget);
    expect(find.text('-135°'), findsOneWidget);
    expect(find.text('135°'), findsOneWidget);
  });

  test('old stored records do not silently default to servo', () {
    final old = ReefDevice.fromStorage({
      'id': 'reefsweep-legacy', 'name': 'Alt', 'host': 'reef.local',
    });
    expect(old.motorKind, ReefMotorKind.unknown);
    expect(old.calibrationSupported, isFalse);
    expect(old.extendedTravel, isFalse);
  });

  test('demo stepper requires referencing and uses 270 degree default travel', () {
    final demo = ReefDemoController();
    expect(demo.motorKind, ReefMotorKind.servo);
    expect(demo.zones.left, -90);
    demo.chooseMotor(ReefMotorKind.stepper);
    expect(demo.zones.left, -135);
    expect(demo.zones.right, 135);
    expect(demo.referenceRequired, isTrue);
    expect(demo.status.referenced, isFalse);
    expect(() => demo.action('start'), throwsStateError);
    demo.simulateReference();
    expect(demo.status.referenced, isTrue);
    demo.action('manual', target: 120);
    demo.advance(const Duration(seconds: 60));
    expect(demo.angle, closeTo(120, .1));
    demo.action('off');
    demo.chooseMotor(ReefMotorKind.servo);
    expect(demo.zones.right, 90);
    expect(demo.status.referenced, isTrue);
  });
}
