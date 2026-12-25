import 'dart:math' as math;

import 'models.dart';
import 'profiles_models.dart';

/// Offline simulation of the current ReefSweep motion API (firmware 0.9.4-dev).
///
/// Matches the firmware defaults (motion_planner.c) and controller actions:
/// STOPPED/disarmed at startup; START arms and sweeps; STOP holds (still armed);
/// OFF releases; MANUAL ramps to a target; FEED_PAUSE holds and resumes AUTO;
/// 1..6 contiguous zones with individual speed and transition pauses.
/// This does not simulate real motor mechanics, faults or measured position.
class ReefDemoController {
  static const String firmwareBaseline = '0.9.5-dev';
  static const double accelerationDegS2 = 40.0;
  static const int endpointDwellMs = 500;
  static const int tickMs = 20;

  ReefMotorKind motorKind = ReefMotorKind.servo;
  bool referenced = true;

  ReefZones zones = const ReefZones(
    left: -90,
    right: 90,
    count: 1,
    boundaries: [],
    speeds: [12],
    pauses: [],
    minSafety: -90,
    maxSafety: 90,
  );

  String mode = 'STOPPED';
  bool armed = false;
  // Mirrors firmware 'autostart': START enables it; STOP/OFF/MANUAL clear it.
  bool autostart = false;
  double angle = 0;
  double velocity = 0;
  double _manualTarget = 0;
  double _manualVelocity = 0;
  int _feedRemainingMs = 0;
  int _holdRemainingMs = 0;
  _DemoMotion _motion = _DemoMotion.stopped;
  _DemoMotion _resumeAfterZone = _DemoMotion.stopped;

  late List<ReefRotationProfile> _profiles;
  late ReefZonePlan _zonePlan;
  ReefDailySchedule _schedule = const ReefDailySchedule(
    enabled: false,
    entries: [],
  );
  int _selectedProfile = 1;
  int _activeProfile = 1;
  int _pendingProfile = 0;
  int _profileRevision = 1;
  bool _profileReapply = false;
  bool _clockValid = true;
  bool _everSynchronized = true;
  int _localDayMs = 0;
  double? _profileTransitTarget;
  double _activeAcceleration = accelerationDegS2;
  int _activeDwellMs = endpointDwellMs;

  ReefDemoController({DateTime? localTime, bool timeValid = true}) {
    _clockValid = timeValid;
    _everSynchronized = timeValid;
    final now = localTime ?? DateTime.now();
    _localDayMs = ((now.hour * 60 + now.minute) * 60 + now.second) * 1000;
    _resetProfiles();
  }

  void _resetProfiles() {
    _profiles = List.generate(
      4,
      (index) => ReefRotationProfile.initial(
        index + 1,
        zones,
      ).copyWith(configured: index == 0),
    );
    _zonePlan = ReefZonePlan.fromProfile(_profiles.first);
    _profiles = _profiles.map(_zonePlan.applyTo).toList();
    _schedule = const ReefDailySchedule(enabled: false, entries: []);
    _selectedProfile = 1;
    _activeProfile = 1;
    _pendingProfile = 0;
    _profileTransitTarget = null;
    _profileReapply = false;
    _activeAcceleration = accelerationDegS2;
    _activeDwellMs = endpointDwellMs;
    _profileRevision++;
  }

  ReefProfileSnapshot get profileSnapshot => ReefProfileSnapshot(
        profiles: List.unmodifiable(_profiles),
        zonePlan: _zonePlan,
        schedule: _schedule,
        activeProfile: _activeProfile,
        selectedProfile: _selectedProfile,
        pendingProfile: _pendingProfile,
        revision: _profileRevision,
        timeValid: _clockValid,
        localMinute: _clockValid ? _localDayMs ~/ 60000 : -1,
        timezone: 'Europe/Berlin (Demo)',
      );

  void setProfileClock(int hour, int minute, {bool valid = true}) {
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
      throw ArgumentError('Ungültige Demo-Uhrzeit');
    }
    _localDayMs = (hour * 60 + minute) * 60000;
    _clockValid = valid;
    _everSynchronized |= valid;
    _reconcileProfile();
  }

  void saveZonePlan(ReefZonePlan plan) {
    if (mode == 'CALIBRATION') throw StateError('Kalibrierung abschließen');
    if (plan.revision != _zonePlan.revision) throw StateError('Zonenplan geändert: neu laden');
    if (plan.minSafety != _zonePlan.minSafety || plan.maxSafety != _zonePlan.maxSafety) {
      throw StateError('Zonenplan darf die Kalibrierung nicht ändern');
    }
    final issue = plan.validate();
    if (issue != null) throw StateError(issue);
    final next = ReefZonePlan(left: plan.left, right: plan.right, count: plan.count,
      boundaries: List.unmodifiable(plan.boundaries), iconIds: List.unmodifiable(plan.iconIds),
      minSafety: plan.minSafety, maxSafety: plan.maxSafety,
      revision: plan.revision == 0xffffffff ? 1 : plan.revision + 1);
    // Project and validate ALL slots before changing any live state.
    final updated = _profiles.map(next.applyTo).toList();
    for (final p in updated) {
      final error = p.validate();
      if (error != null) throw StateError(error);
    }
    if (!updated[_activeProfile - 1].hasSameMotionAs(_profiles[_activeProfile - 1])) {
      _profileReapply = true;
    }
    _zonePlan = next; _profiles = updated;
    _profileRevision++;
    _reconcileProfile();
  }

  void saveProfile(ReefRotationProfile profile) {
    if (mode == 'CALIBRATION') {
      throw StateError('Profile während Kalibrierung gesperrt');
    }
    final issue = profile.validate();
    if (issue != null) throw StateError(issue);
    if (!profile.configured) {
      final fallback = _profiles.where((p) => p.configured && p.id != profile.id).toList();
      if (fallback.isEmpty) {
        throw StateError('Mindestens ein konfiguriertes Profil muss erhalten bleiben');
      }
      if (_schedule.entries.any((e) => e.profileId == profile.id)) {
        _schedule = const ReefDailySchedule(enabled: false, entries: []);
      }
      if (_selectedProfile == profile.id) _selectedProfile = fallback.first.id;
      final reset = ReefRotationProfile.initial(profile.id, _zonePlan.preview).copyWith(
        configured: false,
        planRevision: _zonePlan.revision,
        zoneIconIds: _zonePlan.iconIds,
      );
      _profiles[profile.id - 1] = reset;
      _profileRevision++;
      _reconcileProfile();
      return;
    }
    if (profile.zones.minSafety != zones.minSafety ||
        profile.zones.maxSafety != zones.maxSafety) {
      throw StateError('Profile dürfen die Kalibrierung nicht ändern');
    }
    if (!_zonePlan.matches(profile) ||
        (profile.planRevision != null && profile.planRevision != _zonePlan.revision)) {
      throw StateError('Grenzen und Zonensymbole sind gemeinsam; Zonenplan neu laden');
    }
    final previous = _profiles[profile.id - 1];
    if (previous.reviewRequired && (!profile.reviewRequired ||
        profile.planRevision != _zonePlan.revision)) {
      throw StateError('Zonenübernahme muss ausdrücklich geprüft werden');
    }
    _profiles[profile.id - 1] = profile.copyWith(reviewRequired: false, planRevision: _zonePlan.revision);
    if (profile.id == _activeProfile && !profile.hasSameMotionAs(previous)) {
      _profileReapply = true;
    }
    _profileRevision++;
    _reconcileProfile();
  }

  void selectProfile(int id) {
    if (mode == 'CALIBRATION') {
      throw StateError('Profile während Kalibrierung gesperrt');
    }
    if (id < 1 || id > 4 || !_profiles[id - 1].configured || _profiles[id - 1].reviewRequired) {
      throw StateError('Profil ist nicht eingerichtet');
    }
    _selectedProfile = id;
    _schedule = _schedule.copyWith(enabled: false);
    _reconcileProfile();
  }

  void saveSchedule(ReefDailySchedule schedule) {
    if (mode == 'CALIBRATION') {
      throw StateError('Profile während Kalibrierung gesperrt');
    }
    final issue = schedule.validate(_profiles);
    if (issue != null) throw StateError(issue);
    _schedule = schedule.copyWith(entries: List.unmodifiable(schedule.entries));
    _reconcileProfile();
  }

  void finishProfileCalibration(ReefZones calibrated) {
    final issue = calibrated.validate();
    if (issue != null) throw StateError(issue);
    final active = _activeProfile;
    var plan = ReefZonePlan(left: _zonePlan.left, right: _zonePlan.right,
      count: _zonePlan.count, boundaries: _zonePlan.boundaries, iconIds: _zonePlan.iconIds,
      minSafety: calibrated.minSafety, maxSafety: calibrated.maxSafety,
      revision: _zonePlan.revision);
    if (plan.validate() != null) {
      final current = _profiles[active - 1].copyWith(zones: calibrated,
        activeMask: (1 << calibrated.count) - 1, configured: true, reviewRequired: false);
      plan = ReefZonePlan.fromProfile(current,
        revision: _zonePlan.revision == 0xffffffff ? 1 : _zonePlan.revision + 1);
      _profiles = _profiles.map((p) {
        if (p.id == active) return current;
        final mask = p.activeMask & ((1 << calibrated.count) - 1);
        return p.copyWith(activeMask: mask == 0 ? 1 : mask,
          reviewRequired: p.configured);
      }).toList();
    }
    _zonePlan = plan;
    _profiles = _profiles.map(plan.applyTo).toList();
    // Calibration changes safety, not an independently owned live zone plan.
    final current = _profiles[active - 1];
    zones = current.effectiveZones;
    _activeAcceleration = current.acceleration;
    _activeDwellMs = current.dwellMs;
    _selectedProfile = active;
    _schedule = _schedule.copyWith(
        enabled: false,
        entries: _schedule.entries
            .where((entry) => _profiles[entry.profileId - 1].configured)
            .toList());
    _pendingProfile = 0;
    _profileReapply = false;
    _profileTransitTarget = null;
    _profileRevision++;
    mode = 'STOPPED';
    autostart = false;
    velocity = 0;
    _motion = _DemoMotion.stopped;
  }

  void _reconcileProfile() {
    final desired = _clockValid
        ? _schedule.profileAt(_localDayMs ~/ 60000) ?? _selectedProfile
        : _schedule.enabled && _everSynchronized
            ? _activeProfile
            : _selectedProfile;
    if (_profiles[desired - 1].reviewRequired) return;
    if (desired == _activeProfile && !_profileReapply) {
      _pendingProfile = 0;
      return;
    }
    _pendingProfile = desired;
    // Selecting settings never starts a stopped, manual or feeding motor.
    if (mode == 'MANUAL' || mode == 'FEED_PAUSE' || mode == 'CALIBRATION') {
      return;
    }
    final p = _profiles[desired - 1];
    zones = p.effectiveZones;
    _activeAcceleration = p.acceleration;
    _activeDwellMs = p.dwellMs;
    _activeProfile = desired;
    _pendingProfile = 0;
    _profileReapply = false;
    _profileRevision++;
    velocity = 0;
    _manualVelocity = 0;
    _holdRemainingMs = 0;
    _profileTransitTarget = mode == 'AUTO'
        ? (angle < zones.left
            ? zones.left
            : angle > zones.right
                ? zones.right
                : null)
        : null;
    _motion = mode == 'AUTO'
        ? (angle >= zones.right
            ? _DemoMotion.movingLeft
            : _DemoMotion.movingRight)
        : _DemoMotion.stopped;
  }

  bool get referenceRequired => motorKind == ReefMotorKind.stepper;
  bool get extendedTravel => referenceRequired;
  int get feedRemainingMs => _feedRemainingMs;

  /// Demo profile mirrors the configurable stepper travel. A 270-degree
  /// mechanical range is represented symmetrically as -135..+135 degrees.
  void chooseMotor(ReefMotorKind kind) {
    if (kind != ReefMotorKind.servo && kind != ReefMotorKind.stepper) {
      throw ArgumentError(
        'Demo supports servo and future stepper profile only',
      );
    }
    _stop();
    armed = false;
    angle = 0;
    _manualTarget = 0;
    motorKind = kind;
    referenced = kind == ReefMotorKind.servo;
    final bound = kind == ReefMotorKind.servo ? 90.0 : 135.0;
    zones = ReefZones(
      left: -bound,
      right: bound,
      count: 1,
      boundaries: const [],
      speeds: const [12],
      pauses: const [],
      minSafety: -bound,
      maxSafety: bound,
    );
    _resetProfiles();
  }

  void simulateReference() {
    if (!referenceRequired || armed || mode != 'STOPPED') {
      throw StateError('Referenz nur bei abgeschaltetem Stepper möglich');
    }
    angle = 0;
    referenced = true;
  }

  bool get isOff => mode == 'STOPPED' && !armed && !autostart;

  ReefStatus get status => ReefStatus(
        mode: mode,
        motionState: _statusMotion,
        angle: angle,
        velocity: mode == 'MANUAL' ? _manualVelocity : velocity,
        connected: false, // Demo is not attached to any network.
        armed: armed,
        fault: false,
        activeZone: _zoneAt(angle),
        zoneCount: zones.count,
        freeHeap: 0, // Do not claim a fictional ESP8266 memory reading.
        feedback: false,
        measuredAngle: null,
        referenced: referenced,
      );

  String get _statusMotion {
    // The firmware reports a derived manual motion state, not just the
    // stopped sweep planner. Match status_handler()'s 0.02-degree threshold.
    if (mode == 'MANUAL' || mode == 'CALIBRATION') {
      return (_manualTarget - angle).abs() > 0.02
          ? 'MOVING_TO_TARGET'
          : 'HOLDING_TARGET';
    }
    switch (_motion) {
      case _DemoMotion.stopped:
        return 'STOPPED';
      case _DemoMotion.movingRight:
        return 'MOVING_RIGHT';
      case _DemoMotion.movingLeft:
        return 'MOVING_LEFT';
      case _DemoMotion.holdRight:
        return 'HOLD_RIGHT';
      case _DemoMotion.holdLeft:
        return 'HOLD_LEFT';
      case _DemoMotion.holdZone:
        return 'HOLD_SECTOR';
    }
  }

  int _zoneAt(double position) {
    var zone = 0;
    while (zone < zones.count - 1 && position > zones.boundaries[zone]) {
      zone++;
    }
    return zone;
  }

  /// Mirrors POST /api/v1/action without calling a real ESP8266.
  void action(String command, {double? target, int? seconds}) {
    if (referenceRequired &&
        !referenced &&
        command != 'off' &&
        command != 'stop') {
      throw StateError('Stepper muss zuerst referenziert werden');
    }
    switch (command) {
      case 'start':
        if (mode == 'AUTO') {
          throw StateError('Bereits im Automatikbetrieb');
        }
        _start();
        return;
      case 'stop':
        _stop();
        return;
      case 'off':
        _stop();
        armed = false;
        return;
      case 'manual':
        if (target == null ||
            !target.isFinite ||
            target < zones.minSafety ||
            target > zones.maxSafety) {
          throw StateError('Ziel au\u00dferhalb der kalibrierten Grenzen');
        }
        armed = true;
        _stop();
        mode = 'MANUAL';
        autostart = false;
        _manualTarget = target;
        _manualVelocity = 0;
        return;
      case 'feed':
        if (mode != 'AUTO' ||
            !armed ||
            seconds == null ||
            seconds < 1 ||
            seconds > 1800) {
          throw StateError(
            'F\u00fctterungspause nur im Automatikbetrieb (1-1800 s)',
          );
        }
        _motion = _DemoMotion.stopped;
        velocity = 0;
        mode = 'FEED_PAUSE';
        _feedRemainingMs = seconds * 1000;
        return;
      default:
        throw StateError('Unbekannter Firmware-Befehl: $command');
    }
  }

  void _start() {
    armed = true;
    _feedRemainingMs = 0;
    _manualVelocity = 0;
    velocity = 0;
    _holdRemainingMs = 0;
    _motion =
        angle >= zones.right ? _DemoMotion.movingLeft : _DemoMotion.movingRight;
    mode = 'AUTO';
    _profileTransitTarget = angle < zones.left
        ? zones.left
        : angle > zones.right
            ? zones.right
            : null;
    autostart = true;
    _reconcileProfile();
  }

  void _stop() {
    _motion = _DemoMotion.stopped;
    mode = 'STOPPED';
    autostart = false;
    velocity = 0;
    _manualVelocity = 0;
    _manualTarget = angle;
    _feedRemainingMs = 0;
    _holdRemainingMs = 0;
    _profileTransitTarget = null;
    // The servo remains armed until OFF; STOP is not a PWM release.
  }

  /// Matches the firmware's atomic zone update: a geometry change must still
  /// contain the current command angle. An invalid update changes nothing.
  void applyZones(ReefZones candidate) {
    final issue = candidate.validate();
    if (issue != null) {
      throw StateError(issue);
    }
    if (angle < candidate.left || angle > candidate.right) {
      throw StateError(
        'Aktuelle Position liegt au\u00dferhalb des neuen Schwenkbereichs',
      );
    }
    if (_schedule.enabled ||
        _pendingProfile != 0 ||
        _profiles[_activeProfile - 1].activeMask !=
            (1 << _profiles[_activeProfile - 1].zones.count) - 1) {
      throw StateError('Zonen bitte im zugehörigen Profil bearbeiten');
    }
    if (!_zonePlan.matches(_profiles[_activeProfile - 1].copyWith(zones: candidate))) {
      throw StateError('Geometrie im gemeinsamen Zonenplan bearbeiten');
    }
    zones = candidate;
    _profiles[_activeProfile - 1] = _profiles[_activeProfile - 1].copyWith(
      zones: candidate,
      activeMask: (1 << candidate.count) - 1,
    );
    _profileRevision++;
    if (_motion == _DemoMotion.holdZone) {
      _motion = _resumeAfterZone;
      velocity = 0;
      _holdRemainingMs = 0;
    } else if (_motion == _DemoMotion.holdRight &&
        angle < zones.right - 0.0001) {
      _motion = _DemoMotion.movingRight;
      velocity = 0;
    } else if (_motion == _DemoMotion.holdLeft && angle > zones.left + 0.0001) {
      _motion = _DemoMotion.movingLeft;
      velocity = 0;
    }
  }

  /// Deterministic clock for widget/unit tests. UI should advance by 100 ms;
  /// internal 20 ms steps follow the real firmware's service cadence.
  void advance(Duration elapsed) {
    var remaining = elapsed.inMilliseconds;
    if (remaining <= 0) {
      return;
    }
    if (!armed) {
      _localDayMs = (_localDayMs + remaining) % 86400000;
      _reconcileProfile();
      return;
    }
    while (remaining > 0) {
      final ms = math.min(remaining, tickMs);
      remaining -= ms;
      _tick(ms);
    }
  }

  void _tick(int ms) {
    _localDayMs = (_localDayMs + ms) % 86400000;
    _reconcileProfile();
    if (!armed) {
      return;
    }
    if (mode == 'FEED_PAUSE') {
      _feedRemainingMs -= ms;
      if (_feedRemainingMs <= 0) {
        _start();
      }
      return;
    }
    if (mode == 'MANUAL') {
      _tickManual(ms / 1000);
      return;
    }
    if (mode != 'AUTO') {
      return;
    }
    if (_profileTransitTarget != null) {
      _manualTarget = _profileTransitTarget!;
      _tickManual(ms / 1000);
      velocity = _manualVelocity;
      if ((angle - _profileTransitTarget!).abs() <= .0002) {
        _profileTransitTarget = null;
        _manualVelocity = 0;
        velocity = 0;
        _motion = angle >= zones.right
            ? _DemoMotion.movingLeft
            : _DemoMotion.movingRight;
      }
      return;
    }
    if (_motion == _DemoMotion.holdZone ||
        _motion == _DemoMotion.holdRight ||
        _motion == _DemoMotion.holdLeft) {
      _holdRemainingMs -= ms;
      if (_holdRemainingMs <= 0) {
        if (_motion == _DemoMotion.holdZone) {
          _motion = _resumeAfterZone;
        } else if (_motion == _DemoMotion.holdRight) {
          _motion = _DemoMotion.movingLeft;
        } else {
          _motion = _DemoMotion.movingRight;
        }
        velocity = 0;
      }
      return;
    }
    _tickSweep(ms / 1000);
  }

  void _tickManual(double dt) {
    final remain = _manualTarget - angle;
    final distance = remain.abs();
    if (distance <= 0.0002) {
      angle = _manualTarget;
      _manualVelocity = 0;
      return;
    }
    final direction = remain >= 0 ? 1.0 : -1.0;
    final desired = math.min(
      math.sqrt(2 * _activeAcceleration * distance),
      zones.speeds.first,
    );
    final previous = math.max(0.0, direction * _manualVelocity);
    final dv = _activeAcceleration * dt;
    final next = previous < desired
        ? math.min(previous + dv, desired)
        : math.max(previous - dv, desired);
    final step = 0.5 * (previous + next) * dt;
    if (step >= distance - 0.0002) {
      angle = _manualTarget;
      _manualVelocity = 0;
    } else {
      angle += direction * step;
      _manualVelocity = direction * next;
    }
  }

  void _tickSweep(double dt) {
    final right = _motion == _DemoMotion.movingRight;
    final direction = right ? 1.0 : -1.0;
    double target = right ? zones.right : zones.left;
    double speed = zones.speeds.first;
    double arrivalSpeed = 0;
    int pause = 0;
    if (right) {
      var zone = 0;
      while (
          zone + 1 < zones.count && angle >= zones.boundaries[zone] - 0.0001) {
        zone++;
      }
      speed = zones.speeds[zone];
      if (zone + 1 < zones.count) {
        target = zones.boundaries[zone];
        pause = zones.pauses[zone];
        if (pause == 0) {
          arrivalSpeed = zones.speeds[zone + 1];
        }
      }
    } else {
      var zone = zones.count - 1;
      while (zone > 0 && angle <= zones.boundaries[zone - 1] + 0.0001) {
        zone--;
      }
      speed = zones.speeds[zone];
      if (zone > 0) {
        target = zones.boundaries[zone - 1];
        pause = zones.pauses[zone - 1];
        if (pause == 0) {
          arrivalSpeed = zones.speeds[zone - 1];
        }
      }
    }
    final remaining = direction * (target - angle);
    if (remaining <= 0.0001) {
      angle = target;
    } else {
      final desired = math.min(
        math.sqrt(
          arrivalSpeed * arrivalSpeed + 2 * _activeAcceleration * remaining,
        ),
        speed,
      );
      final previous = math.max(0.0, direction * velocity);
      final dv = _activeAcceleration * dt;
      final next = previous < desired
          ? math.min(previous + dv, desired)
          : math.max(previous - dv, desired);
      final step = 0.5 * (previous + next) * dt;
      if (step < remaining - 0.0001) {
        angle += direction * step;
        velocity = direction * next;
        return;
      }
      angle = target;
      velocity = direction * next;
    }
    if (target == zones.left || target == zones.right) {
      velocity = 0;
      if (_activeDwellMs > 0) {
        _motion = right ? _DemoMotion.holdRight : _DemoMotion.holdLeft;
        _holdRemainingMs = _activeDwellMs;
      } else {
        _motion = right ? _DemoMotion.movingLeft : _DemoMotion.movingRight;
      }
    } else if (pause > 0) {
      velocity = 0;
      _resumeAfterZone =
          right ? _DemoMotion.movingRight : _DemoMotion.movingLeft;
      _motion = _DemoMotion.holdZone;
      _holdRemainingMs = pause;
    }
  }
}

enum _DemoMotion {
  stopped,
  movingRight,
  movingLeft,
  holdRight,
  holdLeft,
  holdZone,
}
