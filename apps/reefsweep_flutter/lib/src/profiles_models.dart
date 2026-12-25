import 'dart:convert';

import 'models.dart';

/// Rotation settings belong to a profile; motor calibration stays device-wide.
class ReefRotationProfile {
  static const maxProfiles = 4;
  static const symbolCount = 8;
  final int id;
  final bool configured;
  final String name;
  final ReefZones zones;
  final int iconId;
  final List<int> zoneIconIds;
  final double acceleration;
  final int dwellMs;
  final int activeMask;
  final int? planRevision;
  final bool reviewRequired;

  const ReefRotationProfile({
    required this.id,
    required this.configured,
    required this.name,
    required this.zones,
    this.iconId = 0,
    this.zoneIconIds = const [0, 0, 0, 0, 0, 0],
    required this.acceleration,
    required this.dwellMs,
    required this.activeMask,
    this.planRevision,
    this.reviewRequired = false,
  });

  factory ReefRotationProfile.initial(int id, ReefZones zones) =>
      ReefRotationProfile(
        id: id,
        configured: true,
        name: 'Profil $id',
        zones: zones,
        acceleration: 40,
        dwellMs: 500,
        activeMask: (1 << zones.count) - 1,
      );

  ReefRotationProfile copyWith({
    int? id,
    bool? configured,
    String? name,
    ReefZones? zones,
    int? iconId,
    List<int>? zoneIconIds,
    double? acceleration,
    int? dwellMs,
    int? activeMask,
    int? planRevision,
    bool? reviewRequired,
  }) =>
      ReefRotationProfile(
        id: id ?? this.id,
        configured: configured ?? this.configured,
        name: name ?? this.name,
        zones: zones ?? this.zones,
        iconId: iconId ?? this.iconId,
        zoneIconIds: zoneIconIds == null ? this.zoneIconIds : List<int>.unmodifiable(zoneIconIds),
        acceleration: acceleration ?? this.acceleration,
        dwellMs: dwellMs ?? this.dwellMs,
        activeMask: activeMask ?? this.activeMask,
        planRevision: planRevision ?? this.planRevision,
        reviewRequired: reviewRequired ?? this.reviewRequired,
      );

  /// Tuning speeds or pauses must not re-enable excluded zones. If the number
  /// of zones shrinks, retain the remaining selection; if none remains, use
  /// the last existing zone, never silently enable the whole travel span.
  ReefRotationProfile withEditedZones(ReefZones value) {
    final retainedMask = activeMask & ((1 << value.count) - 1);
    return copyWith(
        zones: value,
        activeMask: retainedMask == 0 ? 1 << (value.count - 1) : retainedMask);
  }

  bool zoneEnabled(int index) => (activeMask & (1 << index)) != 0;
  List<int> get enabledZones =>
      List.generate(zones.count, (i) => i).where(zoneEnabled).toList();
  String get zonesLabel {
    final active = enabledZones;
    if (active.isEmpty) return 'Keine Zone';
    return active.length == 1
        ? 'Zone ${active.first + 1}'
        : 'Zonen ${active.first + 1}–${active.last + 1}';
  }

  String get speedLabel {
    final values = enabledZones.map((i) => zones.speeds[i]).toList()..sort();
    if (values.isEmpty) return '–';
    if ((values.first - values.last).abs() < .001) {
      return '${values.first.toStringAsFixed(1)} °/s';
    }
    return '${values.first.toStringAsFixed(1)}–${values.last.toStringAsFixed(1)} °/s';
  }

  /// Excluded zones are outside this contiguous travel span. The motor must
  /// physically pass intervening angles once when changing to another span.
  ReefZones get effectiveZones {
    final selected = enabledZones;
    if (selected.isEmpty) throw StateError('Mindestens eine aktive Zone nötig');
    final first = selected.first;
    final last = selected.last;
    final edges = [zones.left, ...zones.boundaries, zones.right];
    return ReefZones(
      left: edges[first],
      right: edges[last + 1],
      count: last - first + 1,
      boundaries: zones.boundaries.sublist(first, last),
      speeds: zones.speeds.sublist(first, last + 1),
      pauses: zones.pauses.sublist(first, last),
      minSafety: zones.minSafety,
      maxSafety: zones.maxSafety,
    );
  }

  String? validate() {
    if (id < 1 || id > maxProfiles) {
      return 'Es sind maximal vier Profile möglich';
    }
    if (iconId < 0 || iconId >= symbolCount ||
        zoneIconIds.length != 6 ||
        zoneIconIds.any((id) => id < 0 || id >= symbolCount)) {
      return 'Ungültiges Profil- oder Zonensymbol';
    }
    if (!configured) return null;
    if (name.trim().isEmpty ||
        utf8.encode(name).length > 32 ||
        name.runes.any((r) => r < 32 || r == 127)) {
      return 'Profilname: 1–32 UTF-8-Bytes, keine Steuerzeichen';
    }
    final issue = zones.validate();
    if (issue != null) return issue;
    if (!acceleration.isFinite || acceleration < 1 || acceleration > 1000) {
      return 'Beschleunigung: 1–1000 °/s²';
    }
    if (dwellMs < 0 || dwellMs > 120000) return 'Endlagenpause: 0–120000 ms';
    if (activeMask <= 0 || activeMask >= 1 << zones.count) {
      return 'Mindestens eine vorhandene Zone aktivieren';
    }
    final active = enabledZones;
    if (active.last - active.first + 1 != active.length) {
      return 'Aktive Zonen müssen einen zusammenhängenden Bereich bilden';
    }
    return null;
  }

  /// Names and symbols must not restart the simulation's motion ramp.
  bool hasSameMotionAs(ReefRotationProfile other) {
    if (!configured || !other.configured || acceleration != other.acceleration ||
        dwellMs != other.dwellMs) return false;
    final a = effectiveZones.toForm();
    final b = other.effectiveZones.toForm();
    return a.length == b.length && a.entries.every((entry) => b[entry.key] == entry.value);
  }

  static int _readSymbol(dynamic value) {
    if (value == null) {
      return 0; // Older firmware has no appearance metadata.
    }
    if (value is! int || value < 0 || value >= symbolCount) {
      throw const FormatException('Unbekanntes Profil- oder Zonensymbol');
    }
    return value;
  }

  ReefRotationProfile withZoneSpeed(int index, double speed) {
    RangeError.checkValidIndex(index, zones.speeds);
    final speeds = List<double>.of(zones.speeds);
    speeds[index] = speed;
    return withEditedZones(ReefZones(
      left: zones.left, right: zones.right, count: zones.count,
      boundaries: zones.boundaries, speeds: speeds, pauses: zones.pauses,
      minSafety: zones.minSafety, maxSafety: zones.maxSafety,
    ));
  }

  ReefRotationProfile withZoneIcon(int index, int icon) {
    RangeError.checkValidIndex(index, zoneIconIds);
    final icons = List<int>.of(zoneIconIds);
    icons[index] = icon;
    return copyWith(zoneIconIds: icons);
  }

  factory ReefRotationProfile.fromJson(
    Map<String, dynamic> value, {
    required double minSafety,
    required double maxSafety,
  }) {
    final id = (value['id'] as num?)?.toInt() ?? 0;
    final configured = value['configured'] == true;
    final iconId = _readSymbol(value['icon_id']);
    final rawIcons = value['zone_icon_ids'];
    if (rawIcons != null && (rawIcons is! List || rawIcons.length != 6)) {
      throw const FormatException('Sechs Zonensymbole erwartet');
    }
    final zoneIconIds = rawIcons == null
        ? List<int>.filled(6, 0)
        : (rawIcons as List).map(_readSymbol).toList(growable: false);
    final motion = value['motion'];
    final rawZones = value['zones'];
    final fallback = ReefZones(
      left: minSafety,
      right: maxSafety,
      count: 1,
      boundaries: const [],
      speeds: const [12],
      pauses: const [],
      minSafety: minSafety,
      maxSafety: maxSafety,
    );
    if (!configured) {
      return ReefRotationProfile.initial(id, fallback).copyWith(
        configured: false,
        name: value['name'] as String? ?? 'Profil $id',
        iconId: iconId,
        zoneIconIds: zoneIconIds,
      );
    }
    if (motion is! Map<String, dynamic> || rawZones is! Map<String, dynamic>) {
      throw const FormatException(
        'Profil enthält keine vollständigen Dreheinstellungen',
      );
    }
    final zones = ReefZones.fromJson({
      'ok': true,
      'zones': rawZones,
      'config': motion,
      'safety_min_deg': minSafety,
      'safety_max_deg': maxSafety,
    });
    final result = ReefRotationProfile(
      id: id,
      configured: configured,
      name: value['name'] as String? ?? '',
      zones: zones,
      iconId: iconId,
      zoneIconIds: List<int>.unmodifiable(zoneIconIds),
      acceleration: (motion['accel_deg_s2'] as num?)?.toDouble() ?? double.nan,
      dwellMs: (motion['dwell_ms'] as num?)?.toInt() ?? -1,
      activeMask: (value['active_mask'] as num?)?.toInt() ?? 0,
      reviewRequired: value['review_required'] == true,
    );
    final error = result.validate();
    if (error != null) throw FormatException(error);
    return result;
  }

  Map<String, String> toForm() => {
        'id': '$id',
        'configured': configured ? '1' : '0',
        'name': name.trim(),
        ...zones.toForm(),
        // Compatibility only: the firmware uses each individual zone speed.
        'speed': '${zones.speeds.first}',
        'icon_id': '$iconId',
        for (var i = 0; i < zoneIconIds.length; i++)
          'zone_icon${i + 1}': '${zoneIconIds[i]}',
        'accel': '$acceleration',
        'dwell': '$dwellMs',
        'active_mask': '$activeMask',
        if (planRevision != null) 'plan_revision': '$planRevision',
        if (reviewRequired) 'review_confirmed': '1',
      };
}

/// One spatial layout for the entire device. Speeds, pauses and activation
/// are deliberately absent: they belong to each rotation profile.
class ReefZonePlan {
  final double left;
  final double right;
  final int count;
  final List<double> boundaries;
  final List<int> iconIds;
  final double minSafety;
  final double maxSafety;
  final int revision;
  const ReefZonePlan({required this.left, required this.right,
    required this.count, required this.boundaries, required this.iconIds,
    required this.minSafety, required this.maxSafety, required this.revision});

  factory ReefZonePlan.fromProfile(ReefRotationProfile p, {int revision = 1}) =>
    ReefZonePlan(left: p.zones.left, right: p.zones.right, count: p.zones.count,
      boundaries: List.unmodifiable(p.zones.boundaries),
      iconIds: List.unmodifiable(p.zoneIconIds), minSafety: p.zones.minSafety,
      maxSafety: p.zones.maxSafety, revision: revision);

  ReefZones get preview => ReefZones(left: left, right: right, count: count,
    boundaries: boundaries, speeds: List.filled(count, 12.0),
    pauses: List.filled(count > 0 ? count - 1 : 0, 0),
    minSafety: minSafety, maxSafety: maxSafety);

  String? validate() {
    if (count < 1 || count > 6 || revision < 1 || revision > 0xffffffff ||
        iconIds.length != 6 || iconIds.any((v) => v < 0 || v >= 8)) {
      return 'Ungueltiger gemeinsamer Zonenplan';
    }
    return preview.validate();
  }

  bool matches(ReefRotationProfile p) => p.zones.left == left &&
    p.zones.right == right && p.zones.count == count &&
    p.zones.boundaries.length == boundaries.length &&
    List.generate(boundaries.length, (i) => p.zones.boundaries[i] == boundaries[i]).every((v) => v) &&
    p.zoneIconIds.length == iconIds.length &&
    List.generate(iconIds.length, (i) => p.zoneIconIds[i] == iconIds[i]).every((v) => v);

  /// Existing numbered zones retain their parameters; newly appended zones are
  /// inactive and start with 12 deg/s. Never remove a profile's last active zone.
  ReefRotationProfile applyTo(ReefRotationProfile p) {
    final issue = validate();
    if (issue != null) throw FormatException(issue);
    final mask = p.activeMask & ((1 << count) - 1);
    if (p.configured && mask == 0) {
      throw FormatException('Profil ${p.id}: Mindestens eine seiner aktiven Zonen muss erhalten bleiben.');
    }
    final old = p.zones;
    return p.copyWith(zones: ReefZones(left: left, right: right, count: count,
      boundaries: List.unmodifiable(boundaries),
      speeds: List.generate(count, (i) => i < old.count ? old.speeds[i] : 12.0),
      pauses: List.generate(count - 1, (i) => i < old.pauses.length ? old.pauses[i] : 0),
      minSafety: minSafety, maxSafety: maxSafety),
      zoneIconIds: iconIds, activeMask: mask == 0 ? 1 : mask,
      planRevision: revision);
  }

  factory ReefZonePlan.fromJson(Map<String, dynamic> j, {
    required double minSafety, required double maxSafety, required int revision}) {
    if (j['left_deg'] is! num || j['right_deg'] is! num || j['count'] is! int ||
        j['boundaries'] is! List || j['zone_icon_ids'] is! List ||
        (j['boundaries'] as List).any((v) => v is! num) ||
        (j['zone_icon_ids'] as List).any((v) => v is! int)) {
      throw const FormatException('Unvollständiger gemeinsamer Zonenplan');
    }
    final result = ReefZonePlan(
      left: (j['left_deg'] as num).toDouble(), right: (j['right_deg'] as num).toDouble(),
      count: j['count'] as int,
      boundaries: List<double>.unmodifiable((j['boundaries'] as List).map((v) => (v as num).toDouble())),
      iconIds: List<int>.unmodifiable((j['zone_icon_ids'] as List).map((v) => v as int)),
      minSafety: minSafety, maxSafety: maxSafety, revision: revision);
    final issue = result.validate();
    if (issue != null) throw FormatException(issue);
    return result;
  }

  Map<String, String> toForm() => {
    'left': '$left', 'right': '$right', 'count': '$count',
    'plan_revision': '$revision', 'confirmed': '1',
    for (var i = 0; i < boundaries.length; i++) 'boundary${i + 1}': '${boundaries[i]}',
    for (var i = 0; i < iconIds.length; i++) 'zone_icon${i + 1}': '${iconIds[i]}',
  };
}

class ReefScheduleEntry {
  final int startMinute;
  final int endMinute;
  final int profileId;
  const ReefScheduleEntry({
    required this.startMinute,
    required this.endMinute,
    required this.profileId,
  });

  int get durationMinutes =>
      startMinute == endMinute ? 1440 : (endMinute - startMinute + 1440) % 1440;
  bool containsMinute(int minute) =>
      startMinute == endMinute ||
      (startMinute < endMinute
          ? minute >= startMinute && minute < endMinute
          : minute >= startMinute || minute < endMinute);
  bool get crossesMidnight => endMinute < startMinute;
  String get label => startMinute == endMinute
      ? 'Ganzer Tag'
      : '${formatMinute(startMinute)} – ${formatMinute(endMinute)}';
  ReefScheduleEntry copyWith({
    int? startMinute,
    int? endMinute,
    int? profileId,
  }) =>
      ReefScheduleEntry(
        startMinute: startMinute ?? this.startMinute,
        endMinute: endMinute ?? this.endMinute,
        profileId: profileId ?? this.profileId,
      );
  factory ReefScheduleEntry.fromJson(Map<String, dynamic> value) =>
      ReefScheduleEntry(
        startMinute: (value['start_minute'] as num?)?.toInt() ?? -1,
        endMinute: (value['end_minute'] as num?)?.toInt() ?? -1,
        profileId: (value['profile_id'] as num?)?.toInt() ?? 0,
      );
}

String formatMinute(int minute) =>
    '${(minute ~/ 60).toString().padLeft(2, '0')}:${(minute % 60).toString().padLeft(2, '0')}';

class ReefDailySchedule {
  static const maxEntries = 8;
  final bool enabled;
  final List<ReefScheduleEntry> entries;
  const ReefDailySchedule({required this.enabled, required this.entries});
  ReefDailySchedule copyWith({
    bool? enabled,
    List<ReefScheduleEntry>? entries,
  }) =>
      ReefDailySchedule(
        enabled: enabled ?? this.enabled,
        entries: entries ?? this.entries,
      );

  String? validate(Iterable<ReefRotationProfile> profiles) {
    if (entries.length > maxEntries) {
      return 'Maximal acht Zeitfenster sind möglich';
    }
    final ids = profiles.where((p) => p.configured).map((p) => p.id).toSet();
    final reviewIds = profiles.where((p) => p.reviewRequired).map((p) => p.id).toSet();
    final occupied = List<bool>.filled(1440, false);
    for (final e in entries) {
      if (e.startMinute < 0 ||
          e.startMinute >= 1440 ||
          e.endMinute < 0 ||
          e.endMinute >= 1440) {
        return 'Uhrzeiten müssen zwischen 00:00 und 23:59 liegen';
      }
      if (enabled && reviewIds.contains(e.profileId)) {
        return 'Profil ${e.profileId} muss nach der Zonenübernahme geprüft und gespeichert werden';
      }
      if (!ids.contains(e.profileId)) {
        return 'Zeitfenster verweist auf ein inaktives Profil';
      }
      if (e.startMinute == e.endMinute && entries.length != 1) {
        return 'Ein ganztägiges Zeitfenster muss allein stehen';
      }
      for (var minute = 0; minute < 1440; minute++) {
        if (!e.containsMinute(minute)) continue;
        if (occupied[minute]) {
          return 'Zeitfenster überschneiden sich bei ${formatMinute(minute)}';
        }
        occupied[minute] = true;
      }
    }
    if (enabled && occupied.any((covered) => !covered)) {
      return 'Der aktive Zeitplan muss alle 24 Stunden lückenlos abdecken';
    }
    return null;
  }

  int? profileAt(int minute) {
    if (!enabled || minute < 0 || minute >= 1440) return null;
    for (final entry in entries) {
      if (entry.containsMinute(minute)) return entry.profileId;
    }
    return null;
  }

  factory ReefDailySchedule.fromJson(Map<String, dynamic> j) =>
      ReefDailySchedule(
        enabled: j['enabled'] == true,
        entries: (j['entries'] as List<dynamic>? ?? [])
            .map((v) => ReefScheduleEntry.fromJson(v as Map<String, dynamic>))
            .toList(),
      );

  Map<String, String> toForm() => {
        'enabled': enabled ? '1' : '0',
        'count': '${entries.length}',
        for (var i = 0; i < entries.length; i++) ...{
          'start$i': '${entries[i].startMinute}',
          'end$i': '${entries[i].endMinute}',
          'profile$i': '${entries[i].profileId}',
        },
      };
}

class ReefProfileSnapshot {
  final List<ReefRotationProfile> profiles;
  final ReefDailySchedule schedule;
  final int activeProfile;
  final int selectedProfile;
  final int pendingProfile;
  final int revision;
  final bool timeValid;
  final int localMinute;
  final String timezone;
  final bool savePending;
  final bool saveFailed;
  final bool supportsSymbols;
  final ReefZonePlan? zonePlan;
  const ReefProfileSnapshot({
    required this.profiles,
    required this.schedule,
    required this.activeProfile,
    required this.selectedProfile,
    required this.pendingProfile,
    required this.revision,
    required this.timeValid,
    required this.localMinute,
    required this.timezone,
    this.savePending = false,
    this.saveFailed = false,
    this.supportsSymbols = true,
    this.zonePlan,
  });

  ReefRotationProfile? profile(int id) {
    for (final p in profiles) {
      if (p.id == id) return p;
    }
    return null;
  }

  factory ReefProfileSnapshot.fromJson(Map<String, dynamic> j) {
    if (j['ok'] != true ||
        j['profiles'] is! List ||
        j['schedule'] is! Map<String, dynamic>) {
      throw const FormatException('Ungültige Profilantwort');
    }
    final low = (j['safety_min_deg'] as num?)?.toDouble() ?? -90;
    final high = (j['safety_max_deg'] as num?)?.toDouble() ?? 90;
    var profiles = (j['profiles'] as List<dynamic>)
        .map(
          (p) => ReefRotationProfile.fromJson(
            p as Map<String, dynamic>,
            minSafety: low,
            maxSafety: high,
          ),
        )
        .toList();
    if (profiles.length != 4 ||
        profiles.map((p) => p.id).toSet().length != 4 ||
        profiles.any((p) => p.id < 1 || p.id > 4)) {
      throw const FormatException(
        'Firmware muss vier eindeutige Profilplätze melden',
      );
    }
    profiles.sort((a, b) => a.id.compareTo(b.id));
    ReefZonePlan? plan;
    if (j['shared_zone_plan'] == true) {
      if (j['plan_revision'] is! int || j['zone_plan'] is! Map<String, dynamic>) {
        throw const FormatException('Zonenplan oder Revision fehlt');
      }
      plan = ReefZonePlan.fromJson(j['zone_plan'] as Map<String, dynamic>,
        minSafety: low, maxSafety: high, revision: j['plan_revision'] as int);
      for (final p in profiles) {
        if (p.configured && !plan.matches(p)) {
          throw const FormatException('Profil weicht vom gemeinsamen Zonenplan ab');
        }
      }
      profiles = profiles.map(plan.applyTo).toList();
    }
    final schedule = ReefDailySchedule.fromJson(
      j['schedule'] as Map<String, dynamic>,
    );
    final issue = schedule.validate(profiles);
    if (issue != null) throw FormatException(issue);
    return ReefProfileSnapshot(
      zonePlan: plan,
      supportsSymbols: (j['profiles'] as List<dynamic>).every((p) =>
        (p as Map<String, dynamic>).containsKey('icon_id') &&
        p.containsKey('zone_icon_ids')),
      profiles: profiles,
      schedule: schedule,
      activeProfile: (j['active_profile'] as num?)?.toInt() ?? 1,
      selectedProfile: (j['selected_profile'] as num?)?.toInt() ?? 1,
      pendingProfile: (j['pending_profile'] as num?)?.toInt() ?? 0,
      revision: (j['revision'] as num?)?.toInt() ?? 0,
      timeValid: j['time_valid'] == true,
      localMinute: (j['local_minute'] as num?)?.toInt() ?? -1,
      timezone: j['timezone'] as String? ?? 'Europe/Berlin',
      savePending: j['save_pending'] == true,
      saveFailed: j['save_failed'] == true,
    );
  }
}

class ReefLiveSnapshot {
  final String? mode;
  final int? flags;
  final int? due;
  final double position;
  final int? profileRevision;
  final int? activeProfile;
  const ReefLiveSnapshot({
    this.mode, this.flags, this.due,
    required this.position,
    this.profileRevision,
    this.activeProfile,
  });
  factory ReefLiveSnapshot.fromJson(Map<String, dynamic> j) {
    final value = j['position_deg'];
    if (value is! num || !value.toDouble().isFinite) {
      throw const FormatException('Ungültige Live-Sollposition');
    }
    return ReefLiveSnapshot(
      mode: j['m'] as String?, flags: j['f'] as int?, due: j['d'] as int?,
      position: value.toDouble(),
      profileRevision: (j['profile_revision'] as num?)?.toInt(),
      activeProfile: (j['active_profile'] as num?)?.toInt(),
    );
  }
}
