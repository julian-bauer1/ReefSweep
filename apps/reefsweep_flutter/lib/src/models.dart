/// Hardware type reported by the active motor driver, not guessed from an IP or board.
enum ReefMotorKind {
  unknown(0, 'Unbekannt'),
  servo(1, 'Positionsservo'),
  stepper(2, 'Schrittmotor'),
  simulated(3, 'Simulation');

  const ReefMotorKind(this.code, this.label);
  final int code;
  final String label;
  static ReefMotorKind fromCode(Object? code) {
    for (final kind in values) {
      if (code == kind.code) {
        return kind;
      }
    }
    return unknown;
  }
}

/// Stable API model, independent of motor technology and Android/iOS.
class ReefDevice {
  final String id;
  final String name;
  final String host;
  final int apiVersion;
  final int apiMinor;
  final bool serviceSupported;
  final bool developerModeSupported;
  final bool smartHomingSupported;
  final bool livePositionSupported;
  final bool profilesSupported;
  final String firmware;
  final bool feedback;
  final int zonesMax;
  final String board;
  final ReefMotorKind motorKind;
  final double? motorMinDeg;
  final double? motorMaxDeg;
  final bool referenceRequired;
  final bool calibrationSupported;
  final bool canHold;

  const ReefDevice({
    required this.id,
    required this.name,
    required this.host,
    this.apiVersion = 1,
    this.apiMinor = 0,
    this.serviceSupported = false,
    this.developerModeSupported = false,
    this.smartHomingSupported = false,
    this.livePositionSupported = false,
    this.profilesSupported = false,
    this.firmware = '',
    this.feedback = false,
    this.zonesMax = 6,
    this.board = '',
    this.motorKind = ReefMotorKind.unknown,
    this.motorMinDeg,
    this.motorMaxDeg,
    this.referenceRequired = false,
    this.calibrationSupported = false,
    this.canHold = false,
  });

  ReefDevice copyWith({
    String? name,
    String? host,
    String? firmware,
    bool? feedback,
    int? zonesMax,
    int? apiVersion,
    int? apiMinor,
    bool? serviceSupported,
    bool? developerModeSupported,
    bool? smartHomingSupported,
    bool? livePositionSupported,
    bool? profilesSupported,
    String? board,
    ReefMotorKind? motorKind,
    double? motorMinDeg,
    double? motorMaxDeg,
    bool? referenceRequired,
    bool? calibrationSupported,
    bool? canHold,
  }) => ReefDevice(
    id: id,
    name: name ?? this.name,
    host: host ?? this.host,
    firmware: firmware ?? this.firmware,
    feedback: feedback ?? this.feedback,
    zonesMax: zonesMax ?? this.zonesMax,
    apiVersion: apiVersion ?? this.apiVersion,
    apiMinor: apiMinor ?? this.apiMinor,
    serviceSupported: serviceSupported ?? this.serviceSupported,
    developerModeSupported:
        developerModeSupported ?? this.developerModeSupported,
    smartHomingSupported: smartHomingSupported ?? this.smartHomingSupported,
    livePositionSupported: livePositionSupported ?? this.livePositionSupported,
    profilesSupported: profilesSupported ?? this.profilesSupported,
    board: board ?? this.board,
    motorKind: motorKind ?? this.motorKind,
    motorMinDeg: motorMinDeg ?? this.motorMinDeg,
    motorMaxDeg: motorMaxDeg ?? this.motorMaxDeg,
    referenceRequired: referenceRequired ?? this.referenceRequired,
    calibrationSupported: calibrationSupported ?? this.calibrationSupported,
    canHold: canHold ?? this.canHold,
  );

  factory ReefDevice.fromJson(Map<String, dynamic> json, String host) {
    if (json['ok'] != true ||
        json['device_id'] is! String ||
        (json['device_id'] as String).isEmpty) {
      throw const FormatException('Keine gültige ReefSweep-Geräteidentität');
    }
    final caps = json['capabilities'];
    final c = caps is Map<String, dynamic> ? caps : <String, dynamic>{};
    return ReefDevice(
      id: json['device_id'] as String,
      name: (json['device_name'] as String?) ?? 'ReefSweep',
      host: host,
      apiVersion: (json['api_version'] as num?)?.toInt() ?? -1,
      apiMinor: (json['api_minor'] as num?)?.toInt() ?? 0,
      serviceSupported: c['service_parameters'] == true,
      developerModeSupported: c['developer_mode'] == true,
      smartHomingSupported: c['smart_homing'] == true,
      livePositionSupported: c['live_position'] == true,
      profilesSupported: c['profiles'] == true && c['schedule'] == true,
      firmware: (json['firmware'] as String?) ?? '',
      feedback: c['position_feedback'] == true,
      zonesMax: (c['zones_max'] as num?)?.toInt() ?? 6,
      board: (json['board'] as String?) ?? '',
      motorKind: ReefMotorKind.fromCode(json['motor_kind']),
      motorMinDeg: (json['motor_min_deg'] as num?)?.toDouble(),
      motorMaxDeg: (json['motor_max_deg'] as num?)?.toDouble(),
      referenceRequired: c['reference_required'] == true,
      calibrationSupported: c['calibration'] == true,
      canHold: c['can_hold'] == true,
    );
  }

  /// Persist the last VERIFIED motor profile so offline units retain their UI.
  /// Old v1 records missing these fields stay UNKNOWN until re-identified.
  Map<String, dynamic> toStorage() => {
    'id': id,
    'name': name,
    'host': host,
    'board': board,
    'firmware': firmware,
    'api_version': apiVersion,
    'api_minor': apiMinor,
    'service_parameters': serviceSupported,
    'developer_mode': developerModeSupported,
    'smart_homing': smartHomingSupported,
    'live_position': livePositionSupported,
    'profiles': profilesSupported,
    'motor_kind': motorKind.code,
    'motor_min_deg': motorMinDeg,
    'motor_max_deg': motorMaxDeg,
    'reference_required': referenceRequired,
    'position_feedback': feedback,
    'calibration': calibrationSupported,
    'can_hold': canHold,
    'zones_max': zonesMax,
  };
  factory ReefDevice.fromStorage(Map<String, dynamic> v) => ReefDevice(
    id: v['id'] as String,
    name: v['name'] as String,
    host: v['host'] as String,
    firmware: v['firmware'] as String? ?? '',
    apiVersion: (v['api_version'] as num?)?.toInt() ?? 1,
    apiMinor: (v['api_minor'] as num?)?.toInt() ?? 0,
    serviceSupported: v['service_parameters'] == true,
    developerModeSupported: v['developer_mode'] == true,
    smartHomingSupported: v['smart_homing'] == true,
    livePositionSupported: v['live_position'] == true,
    profilesSupported: v['profiles'] == true,
    board: v['board'] as String? ?? '',
    motorKind: ReefMotorKind.fromCode(v['motor_kind']),
    motorMinDeg: (v['motor_min_deg'] as num?)?.toDouble(),
    motorMaxDeg: (v['motor_max_deg'] as num?)?.toDouble(),
    referenceRequired: v['reference_required'] == true,
    feedback: v['position_feedback'] == true,
    calibrationSupported: v['calibration'] == true,
    canHold: v['can_hold'] == true,
    zonesMax: (v['zones_max'] as num?)?.toInt() ?? 6,
  );

  bool get extendedTravel =>
      motorMinDeg != null &&
      motorMaxDeg != null &&
      (motorMinDeg! < -90 || motorMaxDeg! > 90);
}

class ReefStatus {
  final String mode;
  final String motionState;
  final double angle;
  final double velocity;
  final bool connected;
  final bool armed;
  final bool fault;
  final int activeZone;
  final int zoneCount;
  final int freeHeap;
  final bool feedback;
  final double? measuredAngle;
  final bool referenced;
  const ReefStatus({
    required this.mode,
    required this.motionState,
    required this.angle,
    required this.velocity,
    required this.connected,
    required this.armed,
    required this.fault,
    required this.activeZone,
    required this.zoneCount,
    required this.freeHeap,
    required this.feedback,
    required this.measuredAngle,
    this.referenced = false,
  });
  bool get running => mode == 'AUTO' || mode == 'FEED_PAUSE';
  factory ReefStatus.fromJson(Map<String, dynamic> j) {
    if (j['ok'] != true || j['position_deg'] is! num) {
      throw const FormatException('Ungültiger ReefSweep-Status');
    }
    return ReefStatus(
      mode: j['mode'] as String? ?? 'UNKNOWN',
      motionState: j['motion_state'] as String? ?? '',
      angle: (j['position_deg'] as num).toDouble(),
      velocity: (j['velocity_deg_s'] as num?)?.toDouble() ?? 0,
      connected: j['sta_connected'] == true,
      armed: j['armed'] == true,
      fault: j['motor_fault'] == true,
      activeZone: (j['zone_index'] as num?)?.toInt() ?? -1,
      zoneCount: (j['zone_count'] as num?)?.toInt() ?? 1,
      freeHeap: (j['free_heap'] as num?)?.toInt() ?? 0,
      feedback: j['motor_feedback_available'] == true,
      measuredAngle: (j['measured_position_deg'] as num?)?.toDouble(),
      referenced: j['motor_referenced'] == true,
    );
  }
}

class ReefZones {
  final double left;
  final double right;
  final int count;
  final List<double> boundaries;
  final List<double> speeds;
  final List<int> pauses;
  final double minSafety;
  final double maxSafety;
  const ReefZones({
    required this.left,
    required this.right,
    required this.count,
    required this.boundaries,
    required this.speeds,
    required this.pauses,
    required this.minSafety,
    required this.maxSafety,
  });

  factory ReefZones.fromJson(Map<String, dynamic> j) {
    final z = j['zones'];
    if (j['ok'] != true || z is! Map<String, dynamic>) {
      throw const FormatException('Ungültige Zonenantwort');
    }
    final count = (z['count'] as num?)?.toInt() ?? 0;
    final bounds = (z['boundaries'] as List<dynamic>? ?? [])
        .map((v) => (v as num).toDouble())
        .toList();
    final speeds = (z['speeds'] as List<dynamic>? ?? [])
        .map((v) => (v as num).toDouble())
        .toList();
    final pauses = (z['pauses'] as List<dynamic>? ?? [])
        .map((v) => (v as num).toInt())
        .toList();
    final limits = j['config'];
    // Current firmware zones endpoint exposes calibrated safety but left/right
    // are the outer motion limits in /status/config. The caller supplies them.
    if (count < 1 ||
        count > 6 ||
        bounds.length < count - 1 ||
        speeds.length < count ||
        pauses.length < count - 1) {
      throw const FormatException('Unvollständige Zonendaten');
    }
    return ReefZones(
      left: limits is Map<String, dynamic> && limits['left_deg'] is num
          ? (limits['left_deg'] as num).toDouble()
          : 0,
      right: limits is Map<String, dynamic> && limits['right_deg'] is num
          ? (limits['right_deg'] as num).toDouble()
          : 0,
      count: count,
      boundaries: bounds.take(count - 1).toList(),
      speeds: speeds.take(count).toList(),
      pauses: pauses.take(count - 1).toList(),
      minSafety: (j['safety_min_deg'] as num?)?.toDouble() ?? -90,
      maxSafety: (j['safety_max_deg'] as num?)?.toDouble() ?? 90,
    );
  }

  ReefZones withLimits(double l, double r) => ReefZones(
    left: l,
    right: r,
    count: count,
    boundaries: List.from(boundaries),
    speeds: List.from(speeds),
    pauses: List.from(pauses),
    minSafety: minSafety,
    maxSafety: maxSafety,
  );

  /// Positive-width contiguous zones. Validated again by firmware.
  String? validate() {
    if (count < 1 ||
        count > 6 ||
        speeds.length != count ||
        boundaries.length != count - 1 ||
        pauses.length != count - 1) {
      return 'Ungültige Zonenanzahl';
    }
    if (!left.isFinite ||
        !right.isFinite ||
        left < minSafety ||
        right > maxSafety ||
        right - left < 1) {
      if (!left.isFinite || !right.isFinite) return 'Bitte beide Winkel vollständig eingeben.';
      if (right-left<1) return 'Links muss mindestens 1° kleiner als rechts sein.';
      return 'Zulässiger Arbeitsbereich: $minSafety° bis $maxSafety°. Bereich in Debug prüfen.';
    }
    var prev = left;
    for (final b in [...boundaries, right]) {
      if (!b.isFinite || b - prev < 1) {
        return 'Zonen müssen geordnet und mindestens 1° breit sein';
      }
      prev = b;
    }
    for (final s in speeds) {
      if (!s.isFinite || s < .2 || s > 90) {
        return 'Geschwindigkeit: 0,2–90 °/s';
      }
    }
    for (final p in pauses) {
      if (p < 0 || p > 120000) {
        return 'Pause: 0–120000 ms';
      }
    }
    return null;
  }

  Map<String, String> toForm() {
    final fields = <String, String>{
      'left': left.toString(),
      'right': right.toString(),
      'count': '$count',
    };
    for (var i = 0; i < count; i++) {
      fields['speed${i + 1}'] = speeds[i].toString();
      if (i < count - 1) {
        fields['boundary${i + 1}'] = boundaries[i].toString();
        fields['pause${i + 1}'] = '${pauses[i]}';
      }
    }
    return fields;
  }
}
