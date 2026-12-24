import 'dart:async';
import 'dart:math' as math;

import 'package:flutter/material.dart';

import 'app_state.dart';
import 'app_theme.dart';
import 'profile_editor.dart';
import 'profile_symbols.dart';
import 'profiles_models.dart';
import 'shared_zone_editor.dart';
import 'reef_demo.dart';

/// Profiles are stored and executed by the device. This route loads on demand;
/// only a bounded save-confirmation retry runs after a write, never 4-Hz polling.
class ReefProfilesPage extends StatefulWidget {
  final ReefAppState state;
  final String deviceId;
  final ReefDemoController? demoController;
  final bool showSchedule;
  final bool showZonePlan;
  const ReefProfilesPage({
    super.key,
    required this.state,
    required this.deviceId,
    this.demoController,
    this.showSchedule = false,
    this.showZonePlan = false,
  });
  @override
  State<ReefProfilesPage> createState() => _ReefProfilesPageState();
}

class _ReefProfilesPageState extends State<ReefProfilesPage> {
  ReefProfileSnapshot? _snapshot;
  ReefDailySchedule? _draft;
  bool _busy = false;
  bool _dirty = false;
  bool _awaitingSaveConfirmation = false;
  late int _tab;
  bool _timeline = false;
  int? _dragBoundaryMinute;
  String? _error;
  String? _notice;
  Timer? _saveCheck;
  int _saveAttempts = 0;
  String get _host => widget.state.devices[widget.deviceId]!.host;

  @override
  void initState() {
    super.initState();
    _tab = widget.showSchedule ? 1 : 0;
    unawaited(_load().then((_) {
      if (mounted && widget.showZonePlan && _snapshot?.zonePlan != null) {
        unawaited(_editSharedPlan());
      }
    }));
  }

  @override
  void dispose() {
    _saveCheck?.cancel();
    super.dispose();
  }

  Future<void> _load({bool resetDraft = true}) async {
    if (_busy) return;
    setState(() => _busy = true);
    try {
      final demo = widget.demoController;
      ReefProfileSnapshot snapshot;
      if (demo != null) {
        snapshot = demo.profileSnapshot;
      } else {
        final host = _host;
        await widget.state.api.assertIdentity(host, widget.deviceId);
        snapshot = await widget.state.api.profiles(host);
      }
      if (!mounted) return;
      setState(() {
        _snapshot = snapshot;
        _awaitingSaveConfirmation = false;
        if (resetDraft || _draft == null) {
          _draft = snapshot.schedule;
          _dirty = false;
        }
        _error = null;
      });
      if (snapshot.savePending) _scheduleSaveCheck();
    } catch (error) {
      if (mounted) setState(() => _error = '$error');
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  void _scheduleSaveCheck() {
    _saveCheck?.cancel();
    if (_saveAttempts >= 8 || widget.demoController != null) return;
    _saveCheck = Timer(const Duration(seconds: 1), () async {
      if (!mounted || !(ModalRoute.of(context)?.isCurrent ?? true)) return;
      if (_busy) {
        _scheduleSaveCheck();
        return;
      }
      _saveAttempts++;
      try {
        final snapshot = await widget.state.api.profiles(_host);
        if (!mounted) return;
        setState(() {
          _snapshot = snapshot;
          _awaitingSaveConfirmation = false;
        });
        if (snapshot.savePending) _scheduleSaveCheck();
      } catch (_) {
        // Keep the accepted snapshot and its pending state; never claim saved.
      }
    });
  }

  Future<void> _write(
    Future<void> Function() command,
    String notice, {
    bool resetDraft = false,
  }) async {
    if (_busy) return;
    _saveCheck?.cancel();
    setState(() {
      _busy = true;
      _error = null;
      _notice = null;
    });
    try {
      if (widget.demoController == null) {
        await widget.state.api.assertIdentity(_host, widget.deviceId);
      }
      await command();
      if (!mounted) return;
      setState(() {
        _busy = false;
        _notice = notice;
        _awaitingSaveConfirmation = widget.demoController == null;
        _saveAttempts = 0;
      });
      await _load(resetDraft: resetDraft);
    } catch (error) {
      if (mounted) {
        setState(() {
          _busy = false;
          _error = '$error';
        });
      }
    }
  }

  Future<void> _editSharedPlan() async {
    final snapshot = _snapshot;
    if (snapshot == null || snapshot.zonePlan == null || _busy) return;
    final result = await Navigator.push<ReefZonePlan>(context,
      MaterialPageRoute(builder: (_) => ReefSharedZoneEditor(
        initial: snapshot.zonePlan!, profiles: snapshot.profiles)));
    if (!mounted || result == null) return;
    await _write(() async {
      if (widget.demoController != null) {
        widget.demoController!.saveZonePlan(result);
      } else {
        await widget.state.api.setZonePlan(_host, result);
      }
    }, 'Gemeinsamer Zonenplan für alle Profile übernommen.');
  }

  Future<void> _edit(ReefRotationProfile slot) async {
    final snapshot = _snapshot!;
    if (snapshot.zonePlan == null) {
      setState(() => _error = 'Gemeinsame Zonen benötigen Firmware 0.9.0 oder neuer. Bitte zuerst aktualisieren.');
      return;
    }
    var initial = slot;
    if (!slot.configured) {
      final source = snapshot.profile(snapshot.selectedProfile) ??
          snapshot.profiles.firstWhere((p) => p.configured);
      initial = source.copyWith(
        id: slot.id,
        name: 'Profil ${slot.id}',
        iconId: slot.iconId,
        configured: true,
        reviewRequired: false,
      );
    }
    final result = await Navigator.push<ReefRotationProfile>(
      context,
      MaterialPageRoute(
          builder: (_) => ReefProfileEditor(
              initial: initial,
              allowSymbols: snapshot.supportsSymbols,
              allowRemoval: slot.configured &&
                  snapshot.profiles.where((p) => p.configured).length > 1)),
    );
    if (!mounted || result == null) return;
    await _write(() async {
      if (widget.demoController != null) {
        widget.demoController!.saveProfile(result);
      } else {
        await widget.state.api.setProfile(_host, result);
      }
    },
        result.configured
            ? 'Profil ${result.id} übernommen.'
            : 'Profilplatz ${result.id} ist wieder frei.');
  }

  Future<void> _select(ReefRotationProfile profile) async => _write(
        () async {
          if (widget.demoController != null) {
            widget.demoController!.selectProfile(profile.id);
          } else {
            await widget.state.api.selectProfile(_host, profile.id);
          }
        },
        '${profile.name} manuell gewählt. Der Zeitplan ist ausgeschaltet.',
        resetDraft: true,
      );

  Future<void> _saveSchedule() async {
    final draft = _draft!;
    final issue = draft.validate(_snapshot!.profiles);
    if (issue != null) {
      setState(() => _error = issue);
      return;
    }
    await _write(
      () async {
        if (widget.demoController != null) {
          widget.demoController!.saveSchedule(draft);
        } else {
          await widget.state.api.setSchedule(_host, draft, _snapshot!.profiles);
        }
      },
      draft.enabled
          ? 'Zeitplan übernommen. Er läuft auf der Dreheinheit.'
          : 'Zeitplanentwurf übernommen. Das manuell gewählte Profil gilt.',
      resetDraft: true,
    );
  }

  void _changeSchedule(ReefDailySchedule draft) => setState(() {
        _draft = draft;
        _dirty = true;
        _error = null;
        _notice = null;
      });

  Future<void> _editWindow(int index, {ReefScheduleEntry? initial}) async {
    final result = await showModalBottomSheet<ReefScheduleEntry>(
      context: context,
      isScrollControlled: true,
      backgroundColor: Theme.of(context).colorScheme.surface,
      builder: (_) => _WindowEditor(
          initial: initial ?? _draft!.entries[index],
          profiles: _snapshot!.profiles.where((p) => p.configured).toList(),
        ),
    );
    if (!mounted || result == null) return;
    final entries = [..._draft!.entries];
    if (index < 0) {
      entries.add(result);
    } else {
      entries[index] = result;
    }
    _changeSchedule(_draft!.copyWith(entries: entries));
  }

  Future<void> _addWindow() async {
    final entries = [..._draft!.entries];
    final configured = _snapshot!.profiles.where((p) => p.configured).toList();
    if (entries.isEmpty) {
      await _editWindow(
        -1,
        initial: ReefScheduleEntry(
          startMinute: 0,
          endMinute: 0,
          profileId: configured.first.id,
        ),
      );
      return;
    }
    // Prefer a real gap. Adjacent boundaries are exact and half-open.
    var firstGap = -1;
    for (var minute = 0; minute < 1440; minute++) {
      if (!entries.any((e) => e.containsMinute(minute))) {
        firstGap = minute;
        break;
      }
    }
    if (firstGap >= 0) {
      var end = firstGap + 1;
      while (end < 1440 && !entries.any((e) => e.containsMinute(end))) {
        end++;
      }
      await _editWindow(
        -1,
        initial: ReefScheduleEntry(
          startMinute: firstGap,
          endMinute: end % 1440,
          profileId: configured.last.id,
        ),
      );
      return;
    }
    // Splitting a complete window preserves a complete schedule immediately.
    var longest = 0;
    for (var i = 1; i < entries.length; i++) {
      if (entries[i].durationMinutes > entries[longest].durationMinutes) {
        longest = i;
      }
    }
    final old = entries[longest];
    if (old.durationMinutes < 2) return;
    final middle = (old.startMinute + old.durationMinutes ~/ 2) % 1440;
    entries[longest] = old.copyWith(endMinute: middle);
    final other = configured.firstWhere(
      (p) => p.id != old.profileId,
      orElse: () => configured.first,
    );
    entries.add(
      ReefScheduleEntry(
        startMinute: middle,
        endMinute: old.endMinute,
        profileId: other.id,
      ),
    );
    _changeSchedule(_draft!.copyWith(entries: entries));
  }

  Widget _message(String text, {bool error = false, Key? key}) => Padding(
        key: key,
        padding: const EdgeInsets.only(bottom: 12),
        child: Container(
          padding: const EdgeInsets.all(14),
          decoration: BoxDecoration(
            color: error ? Theme.of(context).colorScheme.errorContainer : Theme.of(context).colorScheme.primaryContainer,
            borderRadius: BorderRadius.circular(14),
          ),
          child: Text(
            text,
            style: TextStyle(
              color: error ? Theme.of(context).colorScheme.onErrorContainer : Theme.of(context).colorScheme.onPrimaryContainer,
            ),
          ),
        ),
      );

  Widget _profileCard(ReefRotationProfile profile) {
    final color = reefProfileColors[profile.id - 1];
    final active = profile.configured && _snapshot!.activeProfile == profile.id;
    final selected =
        profile.configured && _snapshot!.selectedProfile == profile.id;
    final pending = _snapshot!.pendingProfile == profile.id;
    return Padding(
      padding: const EdgeInsets.only(bottom: 14),
      child: Card(
        child: InkWell(
          key: Key('profile-card-${profile.id}'),
          borderRadius: BorderRadius.circular(20),
          onTap: _busy ? null : () => _edit(profile),
          child: Container(
            padding: ReefUi.cardInsets,
            decoration: BoxDecoration(
              border: Border(
                left: BorderSide(
                  color: profile.configured ? color : Theme.of(context).colorScheme.outlineVariant,
                  width: 4,
                ),
              ),
              borderRadius: BorderRadius.circular(20),
            ),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Row(
                  children: [
                    CircleAvatar(
                      backgroundColor: color.withValues(alpha: .12),
                      foregroundColor: color,
                      child: Icon(reefProfileIcons[profile.iconId]),
                    ),
                    const SizedBox(width: 12),
                    Expanded(
                      child: Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: [
                          Text(
                            profile.name,
                            style: TextStyle(
                              fontSize: 18,
                              fontWeight: FontWeight.w700,
                              color: Theme.of(context).colorScheme.onSurface,
                            ),
                          ),
                          const SizedBox(height: 4),
                          Text(
                            profile.reviewRequired
                                ? 'Zonen prüfen und speichern'
                                : pending
                                ? 'Wechsel vorgemerkt'
                                : active
                                    ? 'Aktives Profil'
                                    : profile.configured
                                        ? 'Konfiguriert'
                                        : 'Noch nicht eingerichtet',
                            style: TextStyle(
                              fontSize: 12,
                              color: active ? color : Theme.of(context).colorScheme.onSurfaceVariant,
                            ),
                          ),
                        ],
                      ),
                    ),
                    Icon(
                      profile.configured
                          ? Icons.chevron_right
                          : Icons.add_circle_outline,
                      color: color,
                    ),
                  ],
                ),
                if (profile.configured) ...[
                  const SizedBox(height: 16),
                  Row(
                    children: [
                      Expanded(
                        child: _metric(
                          Icons.speed,
                          'Geschwindigkeit',
                          profile.speedLabel,
                        ),
                      ),
                      Expanded(
                        child: _metric(
                          Icons.layers_outlined,
                          'Aktive Zonen',
                          profile.zonesLabel,
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 10),
                  Row(
                    children: [
                      Expanded(
                        child: Text(
                          selected
                              ? 'Manuelles Ersatzprofil'
                              : 'Profil ${profile.id} von 4',
                          style: TextStyle(
                            fontSize: 11,
                            color: Theme.of(context).colorScheme.onSurfaceVariant,
                          ),
                        ),
                      ),
                      TextButton(
                        onPressed: _busy || profile.reviewRequired ? null : () => _select(profile),
                        child: const Text('Manuell wählen'),
                      ),
                    ],
                  ),
                ] else ...[
                  const SizedBox(height: 12),
                  Text(
                    'Tippen zum Konfigurieren',
                    style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant),
                  ),
                ],
              ],
            ),
          ),
        ),
      ),
    );
  }

  Widget _metric(IconData icon, String title, String value) => Row(
        children: [
          Icon(icon, size: 24, color: Theme.of(context).colorScheme.onSurfaceVariant),
          const SizedBox(width: 9),
          Flexible(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  title,
                  style:
                      TextStyle(fontSize: 11, color: Theme.of(context).colorScheme.onSurfaceVariant),
                ),
                Text(value,
                    style: TextStyle(fontWeight: FontWeight.w700)),
              ],
            ),
          ),
        ],
      );

  List<Widget> _profilesBody() => [
        if (_snapshot!.zonePlan != null)
          Card(child: ListTile(
            key: const Key('shared-zone-plan'),
            leading: const Icon(Icons.layers_outlined),
            title: const Text('Gemeinsamer Zonenplan'),
            subtitle: Text('${_snapshot!.zonePlan!.count} Zonen für alle Profile. '
              'Grenzen und Symbole gemeinsam; aktive Zonen und Geschwindigkeiten individuell.'),
            trailing: const Icon(Icons.chevron_right),
            onTap: _busy ? null : _editSharedPlan)),
        if (_snapshot!.zonePlan == null)
          _message('Firmware-Update auf 0.9.0 erforderlich: Diese Dreheinheit hat noch getrennte Zonenpläne.', error: true),
        if (_snapshot!.profiles.any((p) => p.reviewRequired))
          _message('Nach der Umstellung müssen markierte Profile geprüft und gespeichert werden. '
            'Der Zeitplan bleibt bis zur erneuten Aktivierung ausgeschaltet.', error: true),
        const SizedBox(height: 12),
        Text(
          'Deine Strömungsprofile im Überblick',
          style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant),
        ),
        const SizedBox(height: 20),
        ..._snapshot!.profiles.map(_profileCard),
        const SizedBox(height: 4),
        FilledButton.icon(
          onPressed: () => setState(() => _tab = 1),
          icon: Icon(Icons.schedule),
          label: const Padding(
            padding: EdgeInsets.all(12),
            child: Text('Profile im Tagesplan verteilen'),
          ),
        ),
        const SizedBox(height: 12),
        Text(
          'Manuell wählen schaltet den Zeitplan aus. Ein Profilwechsel startet '
          'keinen ausgeschalteten Motor und unterbricht weder manuelle Bewegung noch Fütterungspause.',
          style: TextStyle(fontSize: 12, color: Theme.of(context).colorScheme.onSurfaceVariant),
        ),
      ];


  int _clockMinute(Offset position, Size size, {bool snap = false}) {
    final center = size.center(Offset.zero);
    final d = position - center;
    var angle = math.atan2(d.dy, d.dx) + math.pi / 2;
    if (angle < 0) angle += math.pi * 2;
    var minute = (angle / (2 * math.pi) * 1440).round() % 1440;
    if (snap) minute = ((minute / 15).round() * 15) % 1440;
    return minute;
  }

  Offset _clockPoint(int minute, Size size) {
    final center = size.center(Offset.zero);
    final radius = size.shortestSide * .38;
    final angle = minute / 1440 * 2 * math.pi - math.pi / 2;
    return center + Offset(math.cos(angle), math.sin(angle)) * radius;
  }

  int? _nearestScheduleBoundary(ReefDailySchedule schedule, Offset position, Size size) {
    if (schedule.entries.length < 2) return null;
    int? best;
    var distance = math.max(52.0, size.shortestSide * .13);
    for (final entry in schedule.entries) {
      final minute = entry.startMinute;
      if (!schedule.entries.any((candidate) => candidate.endMinute == minute)) continue;
      final current = (position - _clockPoint(minute, size)).distance;
      if (current < distance) {
        best = minute;
        distance = current;
      }
    }
    return best;
  }

  void _moveScheduleBoundary(int oldMinute, int newMinute) {
    final snapshot = _snapshot;
    final schedule = _draft;
    if (snapshot == null || schedule == null || oldMinute == newMinute) return;
    final entries = [...schedule.entries];
    final nextIndex = entries.indexWhere((entry) => entry.startMinute == oldMinute);
    final previousIndex = entries.indexWhere((entry) => entry.endMinute == oldMinute);
    if (nextIndex < 0 || previousIndex < 0 || nextIndex == previousIndex) return;
    final previous = entries[previousIndex].copyWith(endMinute: newMinute);
    final next = entries[nextIndex].copyWith(startMinute: newMinute);
    // A 15-minute minimum keeps handles apart and matches drag snapping.
    if (previous.durationMinutes < 15 || next.durationMinutes < 15) return;
    entries[previousIndex] = previous;
    entries[nextIndex] = next;
    final candidate = schedule.copyWith(entries: entries);
    if (candidate.validate(snapshot.profiles) != null) return;
    setState(() {
      _draft = candidate;
      _dragBoundaryMinute = newMinute;
      _dirty = true;
      _error = null;
      _notice = null;
    });
  }

  Widget _scheduleClock(ReefProfileSnapshot snapshot, ReefDailySchedule schedule) =>
      AspectRatio(
        aspectRatio: 1,
        child: LayoutBuilder(
          builder: (context, constraints) {
            final size = Size(constraints.maxWidth, constraints.maxHeight);
            return GestureDetector(
              key: const Key('schedule-clock-editor'),
              behavior: HitTestBehavior.opaque,
              onPanDown: _busy
                  ? null
                  : (details) {
                      final boundary = _nearestScheduleBoundary(
                        schedule,
                        details.localPosition,
                        size,
                      );
                      if (boundary != null) setState(() => _dragBoundaryMinute = boundary);
                    },
              onPanStart: _busy
                  ? null
                  : (details) {
                      final boundary = _dragBoundaryMinute ?? _nearestScheduleBoundary(
                        schedule,
                        details.localPosition,
                        size,
                      );
                      if (boundary != null && boundary != _dragBoundaryMinute) {
                        setState(() => _dragBoundaryMinute = boundary);
                      }
                    },
              onPanUpdate: _busy
                  ? null
                  : (details) {
                      final current = _dragBoundaryMinute;
                      if (current == null) return;
                      _moveScheduleBoundary(
                        current,
                        _clockMinute(details.localPosition, size, snap: true),
                      );
                    },
              onPanEnd: (_) => setState(() => _dragBoundaryMinute = null),
              onPanCancel: () => setState(() => _dragBoundaryMinute = null),
              onTapUp: _busy
                  ? null
                  : (details) {
                      if (_nearestScheduleBoundary(schedule, details.localPosition, size) != null) return;
                      final minute = _clockMinute(details.localPosition, size);
                      final i = schedule.entries.indexWhere((e) => e.containsMinute(minute));
                      if (i >= 0) unawaited(_editWindow(i));
                    },
              child: CustomPaint(
                painter: _ScheduleClockPainter(
                  schedule,
                  snapshot.timeValid ? snapshot.localMinute : null,
                  Theme.of(context).colorScheme,
                  activeBoundary: _dragBoundaryMinute,
                ),
                child: Center(
                  child: Column(
                    mainAxisSize: MainAxisSize.min,
                    children: [
                      Icon(
                        _dragBoundaryMinute != null
                            ? Icons.open_with_rounded
                            : snapshot.timeValid
                                ? Icons.schedule
                                : Icons.cloud_off,
                        color: Theme.of(context).colorScheme.primary,
                        size: 27,
                      ),
                      const SizedBox(height: ReefUi.compactGap),
                      Text(
                        _dragBoundaryMinute != null
                            ? formatMinute(_dragBoundaryMinute!)
                            : snapshot.timeValid
                                ? formatMinute(snapshot.localMinute)
                                : 'Uhr wartet',
                        style: Theme.of(context).textTheme.headlineSmall,
                      ),
                      Text(
                        _dragBoundaryMinute != null
                            ? 'Übergang verschieben'
                            : snapshot.profile(snapshot.activeProfile)?.name ?? 'Profil',
                        style: Theme.of(context).textTheme.titleMedium,
                      ),
                      const SizedBox(height: 5),
                      Text(
                        _dragBoundaryMinute != null
                            ? 'Raster: 15 Minuten'
                            : _dirty
                                ? 'Entwurf'
                                : snapshot.schedule.enabled
                                    ? 'Zeitplan aktiv'
                                    : 'Manuelle Auswahl',
                        style: Theme.of(context).textTheme.bodySmall,
                      ),
                    ],
                  ),
                ),
              ),
            );
          },
        ),
      );

  List<Widget> _scheduleBody() {
    final snapshot = _snapshot!;
    final schedule = _draft!;
    final issue = schedule.validate(snapshot.profiles);
    final configured = snapshot.profiles.where((p) => p.configured).toList();
    return [
      Text(
        'Lege fest, welches Profil zu welcher Tageszeit aktiv ist.',
        style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant),
      ),
      const SizedBox(height: 16),
      Card(
        child: SwitchListTile(
          key: const Key('schedule-enabled'),
          title: Text(
            'Täglichen Zeitplan aktivieren',
            style: TextStyle(fontWeight: FontWeight.w600),
          ),
          subtitle: const Text('Wird mit „Zeitplan speichern“ übernommen.'),
          value: schedule.enabled,
          onChanged: _busy
              ? null
              : (v) => _changeSchedule(schedule.copyWith(enabled: v)),
        ),
      ),
      const SizedBox(height: 14),
      SegmentedButton<bool>(
        segments: const [
          ButtonSegment(
            value: false,
            label: Text('24-Stunden-Kreis'),
            icon: Icon(Icons.schedule),
          ),
          ButtonSegment(
            value: true,
            label: Text('Zeitstrahl'),
            icon: Icon(Icons.view_timeline_outlined),
          ),
        ],
        selected: {_timeline},
        onSelectionChanged: (selection) =>
            setState(() => _timeline = selection.first),
      ),
      const SizedBox(height: 12),
      if (_timeline)
        _ScheduleTimeline(schedule: schedule, profiles: snapshot.profiles)
      else
        _scheduleClock(snapshot, schedule),
      if (!_timeline && schedule.entries.length > 1)
        Padding(
          padding: const EdgeInsets.only(bottom: ReefUi.compactGap),
          child: Text(
            'Übergangspunkte im Kreis ziehen · Raster 15 Minuten',
            textAlign: TextAlign.center,
            style: Theme.of(context).textTheme.bodySmall,
          ),
        ),
      Text(
        '${snapshot.timezone} · ${snapshot.timeValid ? 'Gerätezeit beim letzten Abruf' : 'Wartet auf Zeitsynchronisation im Heim-WLAN'}',
        textAlign: TextAlign.center,
        style: TextStyle(fontSize: 12, color: Theme.of(context).colorScheme.onSurfaceVariant),
      ),
      const SizedBox(height: 18),
      Row(
        children: [
          Expanded(
            child: Text('Zeitfenster', style: Theme.of(context).textTheme.titleMedium),
          ),
          TextButton.icon(
            onPressed:
                _busy || schedule.entries.length >= 8 ? null : _addWindow,
            icon: Icon(Icons.add, size: 18),
            label: const Text('Hinzufügen'),
          ),
        ],
      ),
      if (schedule.entries.isEmpty)
        _message(
          'Noch kein Zeitfenster. Beginne mit einem '
          'ganztägigen Profil oder der Tag/Nacht-Vorlage.',
        ),
      ...List.generate(schedule.entries.length, (i) {
        final e = schedule.entries[i];
        final p = snapshot.profile(e.profileId)!;
        final color = reefProfileColors[e.profileId - 1];
        return Padding(
          padding: const EdgeInsets.only(bottom: 10),
          child: Card(
            child: ListTile(
              onTap: _busy ? null : () => _editWindow(i),
              leading: CircleAvatar(
                backgroundColor: color.withValues(alpha: .12),
                foregroundColor: color,
                child: Icon(reefProfileIcons[p.iconId]),
              ),
              title: Text(
                e.label,
                style: TextStyle(fontWeight: FontWeight.w700),
              ),
              subtitle: Text(
                '${p.name} · ${p.zonesLabel}${e.crossesMidnight ? '\nÜber Mitternacht' : ''}',
              ),
              trailing: IconButton(
                tooltip: 'Zeitfenster löschen',
                icon: Icon(Icons.close),
                onPressed: _busy
                    ? null
                    : () {
                        final entries = [...schedule.entries]..removeAt(i);
                        _changeSchedule(schedule.copyWith(entries: entries));
                      },
              ),
            ),
          ),
        );
      }),
      if (configured.length >= 2)
        TextButton.icon(
          onPressed: _busy
              ? null
              : () => _changeSchedule(
                    schedule.copyWith(
                      entries: [
                        ReefScheduleEntry(
                          startMinute: 480,
                          endMinute: 1200,
                          profileId: configured[0].id,
                        ),
                        ReefScheduleEntry(
                          startMinute: 1200,
                          endMinute: 480,
                          profileId: configured[1].id,
                        ),
                      ],
                    ),
                  ),
          icon: Icon(Icons.auto_awesome_outlined),
          label: const Text('Vorlage: Tag 08–20 Uhr / Nacht 20–08 Uhr'),
        ),
      const SizedBox(height: 16),
      Text(
        'Profil-Legende',
        style: TextStyle(fontWeight: FontWeight.w700),
      ),
      const SizedBox(height: 8),
      Wrap(
        spacing: 8,
        runSpacing: 8,
        children: snapshot.profiles
            .map(
              (p) => Chip(
                avatar: CircleAvatar(
                  backgroundColor: reefProfileColors[p.id - 1],
                  radius: 6,
                ),
                label: Text(p.name),
                visualDensity: VisualDensity.compact,
              ),
            )
            .toList(),
      ),
      const SizedBox(height: 14),
      if (issue != null) _message(issue, error: true),
      FilledButton.icon(
        key: const Key('schedule-save'),
        onPressed:
            _busy || issue != null || (!_dirty && snapshot.saveFailed != true)
                ? null
                : _saveSchedule,
        icon: Icon(Icons.save_outlined),
        label: Padding(
          padding: const EdgeInsets.all(12),
          child: Text(snapshot.saveFailed
              ? 'Speichern erneut versuchen'
              : _dirty
                  ? 'Zeitplan speichern'
                  : 'Zeitplan übernommen'),
        ),
      ),
      const SizedBox(height: 12),
      Text(
        'Der Zeitplan wiederholt sich täglich auf dem ESP, auch ohne geöffnete App. '
        'Sommer- und Winterzeit werden automatisch berücksichtigt. Ohne gültige Uhrzeit '
        'gilt das manuell gewählte Ersatzprofil.',
        style: TextStyle(fontSize: 12, color: Theme.of(context).colorScheme.onSurfaceVariant),
      ),
    ];
  }

  @override
  Widget build(BuildContext context) => Scaffold(
            appBar: AppBar(
              title: Text(_tab == 0 ? 'Profile' : 'Zeitplan'),
              actions: [
                IconButton(
                  tooltip: 'Profile aktualisieren',
                  onPressed: _busy ? null : () => _load(resetDraft: !_dirty),
                  icon: Icon(Icons.refresh),
                ),
              ],
            ),
            body: Center(
              child: ConstrainedBox(
                constraints: const BoxConstraints(maxWidth: 720),
                child: ListView(
                  padding: ReefUi.pagePadding,
                  children: [
                    if (_busy)
                      const Padding(
                        padding: EdgeInsets.only(bottom: 12),
                        child: LinearProgressIndicator(),
                      ),
                    if (widget.demoController != null)
                      _message(
                        'DEMO · Profile und Tagesplan '
                        'werden lokal simuliert. Keine Hardwareverbindung.',
                      ),
                    if (_error != null) _message(_error!, error: true),
                    if (_notice != null) _message(_notice!),
                    if (_awaitingSaveConfirmation)
                      _message(
                          'Übernommen – Speicherbestätigung noch nicht erreichbar. '
                          'Status aktualisieren, bevor die Dreheinheit ausgeschaltet wird.',
                          key: const Key('save-confirmation-awaiting'))
                    else if (_snapshot?.saveFailed == true)
                      _message(
                        'Speichern im Gerät fehlgeschlagen. '
                        'Die Änderung gilt momentan nur im Arbeitsspeicher. Bitte erneut speichern.',
                        error: true,
                      )
                    else if (_snapshot?.savePending == true)
                      _message(
                        'Übernommen – dauerhafte '
                        'Speicherung im Gerät steht noch aus. Nicht ausschalten; Status aktualisieren.',
                      )
                    else if (_notice != null && widget.demoController == null)
                      _message('Dauerhaft im Gerät gespeichert.'),
                    if (_snapshot != null &&
                        !_snapshot!.timeValid &&
                        _snapshot!.schedule.enabled)
                      _message(
                        'Die Geräteuhr ist noch nicht synchronisiert. Das manuell '
                        'gewählte Profil bleibt bis dahin gültig.',
                      ),
                    if ((_snapshot?.pendingProfile ?? 0) > 0)
                      _message(
                        'Profilwechsel vorgemerkt. '
                        'Er wird bei Rückkehr in den Automatikbetrieb umgesetzt.',
                      ),
                    if (_snapshot != null)
                      ...(_tab == 0 ? _profilesBody() : _scheduleBody()),
                    const SizedBox(height: 24),
                  ],
                ),
              ),
            ),
            bottomNavigationBar: NavigationBar(
              selectedIndex: _tab,
              onDestinationSelected: (value) => setState(() => _tab = value),
              destinations: const [
                NavigationDestination(
                  icon: Icon(Icons.waves_outlined),
                  label: 'Profile',
                ),
                NavigationDestination(
                  icon: Icon(Icons.schedule),
                  label: 'Zeitplan',
                ),
              ],
            ),
          );
}

class _WindowEditor extends StatefulWidget {
  final ReefScheduleEntry initial;
  final List<ReefRotationProfile> profiles;
  const _WindowEditor({required this.initial, required this.profiles});
  @override
  State<_WindowEditor> createState() => _WindowEditorState();
}

class _WindowEditorState extends State<_WindowEditor> {
  late ReefScheduleEntry _entry;
  @override
  void initState() {
    super.initState();
    _entry = widget.profiles.any((p) => p.id == widget.initial.profileId)
        ? widget.initial
        : widget.initial.copyWith(profileId: widget.profiles.first.id);
  }

  Future<void> _time(bool start) async {
    final minute = start ? _entry.startMinute : _entry.endMinute;
    final result = await showTimePicker(
      context: context,
      initialTime: TimeOfDay(hour: minute ~/ 60, minute: minute % 60),
      helpText: start ? 'Beginn des Zeitfensters' : 'Ende des Zeitfensters',
      builder: (context, child) => MediaQuery(
        data: MediaQuery.of(context).copyWith(alwaysUse24HourFormat: true),
        child: child!,
      ),
    );
    if (result == null || !mounted) return;
    final value = result.hour * 60 + result.minute;
    setState(
      () => _entry = start
          ? _entry.copyWith(startMinute: value)
          : _entry.copyWith(endMinute: value),
    );
  }

  @override
  Widget build(BuildContext context) => SafeArea(
        child: Padding(
          padding: EdgeInsets.fromLTRB(
            20,
            24,
            20,
            24 + MediaQuery.viewInsetsOf(context).bottom,
          ),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            crossAxisAlignment: CrossAxisAlignment.stretch,
            children: [
              Text(
                'Zeitfenster bearbeiten',
                style: TextStyle(fontSize: 22, fontWeight: FontWeight.w700),
              ),
              const SizedBox(height: 20),
              Row(
                children: [
                  Expanded(
                    child: OutlinedButton(
                      onPressed: () => _time(true),
                      child: Padding(
                        padding: const EdgeInsets.all(12),
                        child: Text('Von ${formatMinute(_entry.startMinute)}'),
                      ),
                    ),
                  ),
                  const SizedBox(width: 12),
                  Expanded(
                    child: OutlinedButton(
                      onPressed: () => _time(false),
                      child: Padding(
                        padding: const EdgeInsets.all(12),
                        child: Text('Bis ${formatMinute(_entry.endMinute)}'),
                      ),
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 16),
              DropdownButtonFormField<int>(
                initialValue: _entry.profileId,
                decoration: const InputDecoration(labelText: 'Profil'),
                items: widget.profiles
                    .map((p) =>
                        DropdownMenuItem(value: p.id, child: Text(p.name)))
                    .toList(),
                onChanged: (value) {
                  if (value != null) {
                    setState(() => _entry = _entry.copyWith(profileId: value));
                  }
                },
              ),
              const SizedBox(height: 12),
              Text(
                _entry.startMinute == _entry.endMinute
                    ? 'Gleiche Uhrzeiten bedeuten einen ganzen Tag. Dafür darf nur ein Zeitfenster bestehen.'
                    : _entry.crossesMidnight
                        ? 'Dieses Zeitfenster geht über Mitternacht.'
                        : 'Beginn ist eingeschlossen, Ende ist der Beginn des nächsten Profils.',
                style: TextStyle(fontSize: 12, color: Theme.of(context).colorScheme.onSurfaceVariant),
              ),
              const SizedBox(height: 20),
              FilledButton(
                onPressed: () => Navigator.pop(context, _entry),
                child: const Padding(
                  padding: EdgeInsets.all(12),
                  child: Text('Zeitfenster übernehmen'),
                ),
              ),
            ],
          ),
        ),
      );
}

class _ScheduleClockPainter extends CustomPainter {
  final ReefDailySchedule schedule;
  final int? minute;
  final ColorScheme scheme;
  final int? activeBoundary;
  _ScheduleClockPainter(this.schedule, this.minute, this.scheme, {this.activeBoundary});
  @override
  void paint(Canvas canvas, Size size) {
    final center = size.center(Offset.zero);
    final radius = size.shortestSide * .38;
    final rect = Rect.fromCircle(center: center, radius: radius);
    final paint = Paint()
      ..style = PaintingStyle.stroke
      ..strokeWidth = 25;
    paint.color = scheme.surfaceContainerHighest;
    canvas.drawCircle(center, radius, paint);
    for (final entry in schedule.entries) {
      paint.color = reefProfileColors[entry.profileId - 1];
      canvas.drawArc(
        rect,
        entry.startMinute / 1440 * 2 * math.pi - math.pi / 2,
        entry.durationMinutes / 1440 * 2 * math.pi,
        false,
        paint,
      );
    }
    // Draw the current-time marker first so a draggable schedule handle always
    // remains visible and touch-identifiable when both occupy the same angle.
    if (minute != null && minute! >= 0 && minute! < 1440) {
      final a = minute! / 1440 * math.pi * 2 - math.pi / 2;
      final point = center + Offset(math.cos(a), math.sin(a)) * radius;
      canvas.drawCircle(point, 9, Paint()..color = scheme.surface);
      canvas.drawCircle(point, 4, Paint()..color = scheme.onSurface);
    }
    for (var hour = 0; hour < 24; hour++) {
      final a = hour / 24 * 2 * math.pi - math.pi / 2;
      final direction = Offset(math.cos(a), math.sin(a));
      canvas.drawLine(
        center + direction * (radius - 7),
        center + direction * (radius + 7),
        Paint()
          ..color = scheme.onSurface.withValues(alpha: .75)
          ..strokeWidth = hour % 6 == 0 ? 2 : 1,
      );
      if (hour % 6 == 0) {
        final text = TextPainter(
          text: TextSpan(
            text: '${hour.toString().padLeft(2, '0')}:00',
            style: TextStyle(
                fontSize: 12, color: scheme.onSurfaceVariant),
          ),
          textDirection: TextDirection.ltr,
        )..layout();
        final point = center + direction * (radius + 29);
        text.paint(canvas, point - Offset(text.width / 2, text.height / 2));
      }
    }
    if (schedule.entries.length > 1) {
      for (final entry in schedule.entries) {
        final boundary = entry.startMinute;
        if (!schedule.entries.any((candidate) => candidate.endMinute == boundary)) continue;
        final a = boundary / 1440 * 2 * math.pi - math.pi / 2;
        final point = center + Offset(math.cos(a), math.sin(a)) * radius;
        final active = activeBoundary == boundary;
        canvas.drawCircle(
          point,
          active ? 15 : 13,
          Paint()
            ..color = scheme.surface
            ..style = PaintingStyle.fill,
        );
        canvas.drawCircle(
          point,
          active ? 8 : 6,
          Paint()
            ..color = reefProfileColors[entry.profileId - 1]
            ..style = PaintingStyle.fill,
        );
        canvas.drawCircle(
          point,
          active ? 15 : 13,
          Paint()
            ..color = scheme.outline.withValues(alpha: .5)
            ..style = PaintingStyle.stroke
            ..strokeWidth = 1.5,
        );
      }
    }
  }

  @override
  bool shouldRepaint(covariant _ScheduleClockPainter old) =>
      old.schedule != schedule ||
      old.minute != minute ||
      old.scheme != scheme ||
      old.activeBoundary != activeBoundary;
}

class _ScheduleTimeline extends StatelessWidget {
  final ReefDailySchedule schedule;
  final List<ReefRotationProfile> profiles;
  const _ScheduleTimeline({required this.schedule, required this.profiles});
  List<Widget> _segments(ColorScheme scheme) {
    final edges = <int>{0, 1440};
    for (final e in schedule.entries) {
      edges.add(e.startMinute);
      edges.add(e.endMinute);
    }
    final sorted = edges.toList()..sort();
    return List.generate(sorted.length - 1, (i) {
      final entry = schedule.entries
          .where((e) => e.containsMinute(sorted[i]))
          .firstOrNull;
      return Expanded(
        flex: sorted[i + 1] - sorted[i],
        child: ColoredBox(
          color: entry == null
              ? scheme.surfaceContainerHighest
              : reefProfileColors[entry.profileId - 1],
          child: const SizedBox.expand(),
        ),
      );
    });
  }

  @override
  Widget build(BuildContext context) => Card(
        child: Padding(
          padding: ReefUi.cardInsets,
          child: Column(
            children: [
              const Row(
                mainAxisAlignment: MainAxisAlignment.spaceBetween,
                children: [Text('00:00'), Text('12:00'), Text('24:00')],
              ),
              const SizedBox(height: 12),
              SizedBox(height: 48, child: Row(children: _segments(Theme.of(context).colorScheme))),
              const SizedBox(height: 12),
              Text(
                'Farben zeigen die Verteilung über den gesamten Tag.',
                style: TextStyle(fontSize: 12, color: Theme.of(context).colorScheme.onSurfaceVariant),
              ),
            ],
          ),
        ),
      );
}
