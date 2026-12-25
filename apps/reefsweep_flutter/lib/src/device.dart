import 'dart:async';

import 'package:flutter/material.dart';
import 'version_label.dart';
import 'app_state.dart';
import 'api.dart';
import 'arc.dart';
import 'models.dart';
import 'profiles_page.dart';
import 'zones.dart';
import 'device_settings.dart';
import 'reef_demo.dart';

class ReefDevicePage extends StatefulWidget {
  final ReefAppState state;
  final String id;
  final bool demo;
  const ReefDevicePage({
    super.key,
    required this.state,
    required this.id,
    this.demo = false,
  });
  @override
  State<ReefDevicePage> createState() => _ReefDevicePageState();
}

class _ReefDevicePageState extends State<ReefDevicePage>
    with WidgetsBindingObserver {
  ReefStatus? status;
  ReefZones? zones;
  Timer? timer;
  Timer? _retry;
  void _retryOffline() {
    _retry?.cancel();
    _retry = Timer(const Duration(seconds: 15), () async {
      if (!mounted || widget.demo || _online) return;
      if (_overviewVisible && !_loadingSnapshot && !busy) {
        await widget.state.reconnect(widget.id);
        if (!mounted) return;
        if (_overviewVisible && widget.state.devices.containsKey(widget.id)) await _reload(forceZones: true);
      }
      if (mounted && !_online) _retryOffline();
    });
  }
  bool busy = false;
  bool _loadingSnapshot = false;
  bool _liveInFlight = false;
  bool _liveInitialized = false;
  bool _foreground = true;
  int _liveFailures = 0;
  int? _profileRevision;
  int? _activeProfile;
  int _snapshotRetryAtMs = 0;
  bool _positionStale = false;
  bool _online = false;
  int? _liveFlags, _due;
  String? _verifiedFirmware;
  final Stopwatch _liveClock = Stopwatch()..start();
  int _nextLiveAttemptMs = 0;
  // Only this notifier changes at 4 Hz. The rest of the screen, including
  // controls and configuration, is NOT rebuilt for each motor position.
  final ValueNotifier<double> _livePosition = ValueNotifier<double>(0);
  String? error;
  double manualTarget = 0;
  final ReefDemoController demoController = ReefDemoController();

  String get host => widget.state.devices[widget.id]!.host;
  @override
  void initState() {
    super.initState();
    WidgetsBinding.instance.addObserver(this);
    if (widget.demo) {
      zones = demoController.zones;
      status = demoController.status;
      timer = Timer.periodic(const Duration(milliseconds: 100), (_) {
        if (!mounted) return;
        demoController.advance(const Duration(milliseconds: 100));
        setState(() {
          status = demoController.status;
          zones = demoController.zones;
        });
      });
    } else {
      // Show the last verified snapshot immediately while doing one fresh
      // identity/status/zone load. No automatic /device or /status polling.
      status = widget.state.statuses[widget.id];
      _online = !widget.state.offline.contains(widget.id) && status != null;
      if (status != null) _livePosition.value = status!.angle;
      _reload();
      timer = Timer.periodic(ReefApi.liveInterval, (_) => _fetchLive());
    }
  }

  @override
  void didChangeAppLifecycleState(AppLifecycleState lifecycle) {
    _foreground = lifecycle == AppLifecycleState.resumed;
  }

  bool get _liveSupported =>
      widget.state.devices[widget.id]?.livePositionSupported == true;

  bool get _overviewVisible =>
      mounted && _foreground && (ModalRoute.of(context)?.isCurrent ?? true);

  void _setConnectivity(bool online, {ReefStatus? verifiedStatus}) {
    if (widget.demo) return;
    final globallyOnline = !widget.state.offline.contains(widget.id) &&
        widget.state.statuses[widget.id] != null;
    if (verifiedStatus != null || globallyOnline != online) {
      widget.state.reportDeviceReachability(
        widget.id,
        online: online,
        status: verifiedStatus,
      );
    }
    if (mounted && _online != online) {
      setState(() => _online = online);
    }
  }

  /// Initial load, explicit refresh, and return from settings only.
  /// Reuse the status JSON to read zone bounds: one /status, not two.
  Future<bool> _reload({bool forceZones = false, int? observedRevision}) async {
    if (_loadingSnapshot || widget.demo) return false;
    _loadingSnapshot = true;
    if (!_online && error != null && mounted) setState(() => error = null);
    try {
      final endpoint = host;
      await widget.state.api.assertIdentity(endpoint, widget.id);
      final snapshot = await widget.state.api.get(endpoint, 'status');
      final s = ReefStatus.fromJson(snapshot);
      // A failed /zones request must never suppress an otherwise healthy
      // /live position display: settings and telemetry are independent paths.
      if (mounted) {
        _livePosition.value = s.angle;
        _liveInitialized = true;
        _liveFailures = 0;
        _nextLiveAttemptMs = 0;
        setState(() {
          status = s;
          _verifiedFirmware = snapshot['firmware']?.toString();
          _positionStale = false;
          _online = true;
          error = null;
        });
        widget.state.reportDeviceReachability(
          widget.id,
          online: true,
          status: s,
        );
      }
      if (zones == null || forceZones) {
        try {
          final z = await widget.state.api.zones(
            endpoint,
            statusDocument: snapshot,
          );
          if (mounted) setState(() => zones = z);
        } catch (zoneError) {
          if (mounted) {
            setState(
              () => error = 'Zoneneinstellungen nicht erreichbar: $zoneError',
            );
          }
          return false;
        }
      }
      // A revision is consumed only after BOTH status and zones succeeded.
      // Otherwise a transient zone error would leave geometry stale forever.
      _profileRevision =
          (snapshot['profile_revision'] as num?)?.toInt() ?? observedRevision;
      _snapshotRetryAtMs = 0;
      return true;
    } catch (e) {
      _liveInitialized = false;
      if (mounted) _retryOffline();
      _setConnectivity(false);
      if (mounted) setState(() => error = '$e');
      return false;
    } finally {
      _loadingSnapshot = false;
    }
  }

  /// Single flight, only while this screen is visible. If a request is slow,
  /// skip ticks instead of accumulating HTTP work in the ESP8266 queue.
  Future<void> _fetchLive() async {
    if (widget.demo ||
        !_liveSupported ||
        !_overviewVisible ||
        !_liveInitialized ||
        _liveClock.elapsedMilliseconds < _nextLiveAttemptMs ||
        _liveInFlight ||
        _loadingSnapshot ||
        busy) {
      return;
    }
    _liveInFlight = true;
    try {
      final live = await widget.state.api.liveSnapshot(host);
      if (!_overviewVisible || !_liveInitialized || _loadingSnapshot) return;
      _livePosition.value = live.position;
      final flags = live.flags;
      final previous = _liveFlags;
      if (flags != null && (previous != flags || _due != live.due)) {
        setState(() { _liveFlags = flags; _due = live.due; });
      }
      final motorChanged = flags != null && (live.mode != status?.mode ||
          ((flags & 1) != 0) != status?.armed ||
          (widget.state.devices[widget.id]?.referenceRequired == true &&
           (((flags & 2) != 0) != status?.referenced || ((flags & 4) != 0) != status?.fault)));
      final changed = motorChanged || (live.profileRevision != null &&
          _profileRevision != live.profileRevision);
      if (_activeProfile != live.activeProfile) {
        setState(() => _activeProfile = live.activeProfile);
      }
      if (changed && _liveClock.elapsedMilliseconds >= _snapshotRetryAtMs) {
        final complete = await _reload(
            forceZones: true, observedRevision: live.profileRevision);
        if (!_liveInitialized) return;
        if (!complete) {
          _snapshotRetryAtMs = _liveClock.elapsedMilliseconds + 1200;
        }
      }
      _liveFailures = 0;
      _nextLiveAttemptMs = 0;
      final becameOnline = !_online;
      if (becameOnline || _positionStale) {
        setState(() {
          _online = true;
          _positionStale = false;
        });
      }
      if (becameOnline) {
        widget.state.reportDeviceReachability(widget.id, online: true);
      }
    } catch (_) {
      // Slow down transient failures instead of hammering a busy ESP at 4 Hz.
      _nextLiveAttemptMs = _liveClock.elapsedMilliseconds + 1200;
      if (_overviewVisible && ++_liveFailures >= 3) {
        // Do not extrapolate an unconfirmed motor position after packet loss.
        final becameOffline = _online;
        if (!_positionStale || becameOffline) {
          setState(() {
            _positionStale = true;
            _online = false;
          });
        }
        if (becameOffline) {
          _retryOffline();
          widget.state.reportDeviceReachability(widget.id, online: false);
        }
      }
    } finally {
      _liveInFlight = false;
    }
  }

  Widget _positionDisplay(
    ReefZones? currentZones,
    bool extended,
    double demoAngle,
  ) {
    Widget visual(double degrees) => extended
        ? ReefTravelScale(zones: currentZones, position: degrees)
        : ReefArc(zones: currentZones, position: degrees);
    if (widget.demo) return visual(demoAngle);
    return ValueListenableBuilder<double>(
      valueListenable: _livePosition,
      builder: (context, target, _) => TweenAnimationBuilder<double>(
        tween: Tween<double>(end: target),
        duration: ReefApi.liveInterval,
        curve: Curves.linear,
        builder: (context, shown, _) => visual(shown),
      ),
    );
  }

  Future<void> _action(String cmd, {double? angle, int? seconds}) async {
    if (busy) return;
    if (widget.demo) {
      try {
        demoController.action(cmd, target: angle, seconds: seconds);
        setState(() {
          status = demoController.status;
          error = null;
        });
      } catch (e) {
        if (mounted) setState(() => error = '$e');
      }
      return;
    }
    setState(() => busy = true);
    try {
      // Do not actuate a different motor if DHCP reassigned the former IP.
      final endpoint = host;
      await widget.state.api.assertIdentity(endpoint, widget.id);
      await widget.state.api.action(
        endpoint,
        cmd,
        angle: angle,
        seconds: seconds,
      );
      final s = await widget.state.api.status(endpoint);
      if (mounted) {
        _livePosition.value = s.angle;
        _liveFailures = 0;
        _nextLiveAttemptMs = 0;
        setState(() {
          status = s;
          _positionStale = false;
          _online = true;
          error = null;
        });
        widget.state.reportDeviceReachability(
          widget.id,
          online: true,
          status: s,
        );
      }
    } catch (e) {
      if (mounted) setState(() => error = '$e');
    } finally {
      if (mounted) setState(() => busy = false);
    }
  }

  bool get _profilesSupported =>
      widget.demo || widget.state.devices[widget.id]?.profilesSupported == true;

  Future<void> _openProfiles({bool schedule = false, bool zonePlan = false}) async {
    await Navigator.push<void>(
      context,
      MaterialPageRoute(
        builder: (_) => ReefProfilesPage(
          state: widget.state,
          deviceId: widget.id,
          demoController: widget.demo ? demoController : null,
          showSchedule: schedule,
          showZonePlan: zonePlan,
        ),
      ),
    );
    if (!mounted) return;
    if (widget.demo) {
      setState(() {
        zones = demoController.zones;
        status = demoController.status;
      });
    } else {
      await _reload(forceZones: true);
    }
  }

  Future<void> _editZones() async {
    if (_profilesSupported) {
      await _openProfiles(zonePlan: true);
      return;
    }
    if (zones == null) return;
    final z = await Navigator.push<ReefZones>(
      context,
      MaterialPageRoute(builder: (_) => ReefZoneEditor(initial: zones!)),
    );
    if (z == null) return;
    if (widget.demo) {
      try {
        demoController.applyZones(z);
        setState(() {
          zones = demoController.zones;
          status = demoController.status;
          error = null;
        });
      } catch (e) {
        if (mounted) setState(() => error = '$e');
      }
      return;
    }
    setState(() => busy = true);
    try {
      final endpoint = host;
      await widget.state.api.assertIdentity(endpoint, widget.id);
      await widget.state.api.setZones(endpoint, z);
      await widget.state.api.save(endpoint);
      if (mounted) setState(() => zones = z);
    } catch (e) {
      if (mounted) setState(() => error = '$e');
    } finally {
      if (mounted) setState(() => busy = false);
    }
  }

  Future<void> _rename() async {
    if (widget.demo) return;
    final alias = await showDialog<String>(
      context: context,
      builder: (_) =>
          _RenameDeviceDialog(initial: widget.state.devices[widget.id]!.name),
    );
    if (!mounted || alias == null) return;
    await widget.state.rename(widget.id, alias);
  }

  @override
  void dispose() {
    WidgetsBinding.instance.removeObserver(this);
    _retry?.cancel();
    timer?.cancel();
    _livePosition.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final s = status;
    final device = widget.state.devices[widget.id];
    final firmware = _verifiedFirmware ?? device?.firmware ?? '';
    final firmwareTitle = _online && _verifiedFirmware != null
        ? 'Firmware' : 'Firmware zuletzt bekannt';
    final address = device?.host ?? 'unbekannt';
    final name = widget.demo
        ? 'ReefSweep Demo'
        : widget.state.devices[widget.id]?.name ?? 'ReefSweep';
    final profile = widget.demo
        ? demoController.motorKind
        : widget.state.devices[widget.id]?.motorKind ?? ReefMotorKind.unknown;
    final referenceRequired = widget.demo
        ? demoController.referenceRequired
        : widget.state.devices[widget.id]?.referenceRequired == true;
    final inReference = ((_liveFlags ?? 0) & 8) != 0;
    final requiresReference = referenceRequired && s?.referenced != true;
    final extended = widget.demo
        ? demoController.extendedTravel
        : (widget.state.devices[widget.id]?.extendedTravel ?? false);
    return Scaffold(
      appBar: AppBar(
        title: widget.demo
            ? Text(name)
            : Column(
                mainAxisSize: MainAxisSize.min,
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(name),
                  Row(
                    mainAxisSize: MainAxisSize.min,
                    children: [
                      Icon(
                        Icons.circle,
                        size: 8,
                        color: _online
                            ? Theme.of(context).colorScheme.primary
                            : Theme.of(context).colorScheme.error,
                      ),
                      const SizedBox(width: 5),
                      Text(
                        _online ? 'Online' : 'Offline',
                        style: Theme.of(context).textTheme.labelSmall?.copyWith(
                              color: _online
                                  ? Theme.of(context).colorScheme.primary
                                  : Theme.of(context).colorScheme.error,
                              fontWeight: FontWeight.w600,
                            ),
                      ),
                    ],
                  ),
                ],
              ),
        actions: [
          if (_profilesSupported)
            IconButton(
              tooltip: 'Profile & Zeitplan',
              onPressed: busy ? null : _openProfiles,
              icon: const Icon(Icons.schedule),
            ),
          if (!widget.demo)
            IconButton(
              onPressed: _rename,
              icon: const Icon(Icons.edit_outlined),
              tooltip: 'Name ändern',
            ),
          IconButton(
            tooltip: 'Geräteeinstellungen',
            icon: const Icon(Icons.settings_rounded),
            onPressed: () async {
              await Navigator.push<void>(
                context,
                MaterialPageRoute<void>(
                  builder: (_) => ReefDeviceSettingsPage(
                    state: widget.state,
                    deviceId: widget.id,
                    demoController: widget.demo ? demoController : null,
                    initialStatus: status,
                  ),
                ),
              );
              if (!mounted) return;
              if (widget.demo) {
                setState(() {
                  status = demoController.status;
                  zones = demoController.zones;
                  manualTarget = 0;
                });
              } else {
                // Settings may have changed calibration/zone limits.
                await _reload(forceZones: true);
              }
            },
          ),
          IconButton(
            onPressed: widget.demo ? null : _reload,
            icon: const Icon(Icons.refresh),
            tooltip: 'Status aktualisieren',
          ),
        ],
      ),
      body: !widget.demo && !_online
          ? ListView(
              padding: const EdgeInsets.all(16),
              children: [
                const ReefVersionLabel(),
                Text(firmware.isEmpty ? 'Firmware unbekannt' : '$firmwareTitle: $firmware'),
                const SizedBox(height: 16),
                Text('Motorstatus unbekannt', style: Theme.of(context).textTheme.titleLarge),
                const SizedBox(height: 8),
                Text(_loadingSnapshot
                    ? 'Verbindung zu $address wird geprüft …'
                    : deviceConnectionMessage(error ?? 'Verbindung zu $address unterbrochen.', address)),
                const SizedBox(height: 12),
                FilledButton.icon(
                  onPressed: _loadingSnapshot ? null : () async {
                    await widget.state.reconnect(widget.id);
                    if (mounted) await _reload(forceZones: true);
                  },
                  icon: const Icon(Icons.refresh),
                  label: const Text('Erneut verbinden'),
                ),
                if (!_loadingSnapshot && error != null)
                  ExpansionTile(
                    title: const Text('Technische Details'),
                    children: [SelectableText(error!)],
                  ),
              ],
            )
          : ListView(
        padding: const EdgeInsets.all(16),
        children: [
          const ReefVersionLabel(),
          if (!widget.demo)
            Text(firmware.isEmpty ? 'Firmware unbekannt' : '$firmwareTitle: $firmware'),
          if (!widget.demo && referenceRequired && s?.fault == true)
            const Text('Motorfehler · Letzten Fehler unter Geräteinstellungen → Debug prüfen.'),
          if (inReference)
            const Text('Referenzfahrt aktiv · Die Achse verlässt den Profilbereich.')
          else if ((_due ?? -1) >= 0 && s?.referenced == true)
            Text('Nachreferenzierung ${((_liveFlags ?? 0) & 16) != 0 ? "rechts" : "links"} · '
              '${_due == 0 ? "am nächsten passenden Umkehrpunkt in Automatik" : "in $_due s fällig"} · über die Profilgrenze hinaus'),
          if (widget.demo)
            Card(
              color: Theme.of(context).colorScheme.tertiaryContainer,
              child: Padding(
                padding: const EdgeInsets.all(12),
                child: Text(
                  'DEMO – Firmwaremodell ${ReefDemoController.firmwareBaseline}: '
                  '1-6 Zonen, sanfte Beschleunigung, Fütterungspause und MANUAL. '
                  'Keine Verbindung zu echter Hardware.',
                ),
              ),
            ),
          if (error != null)
            Card(
              color: Theme.of(context).colorScheme.errorContainer,
              child: Padding(
                padding: const EdgeInsets.all(12),
                child: Text(error!),
              ),
            ),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                children: [
                  _positionDisplay(zones, extended, s?.angle ?? 0),
                  if (!widget.demo && !_liveSupported)
                    Padding(
                      padding: EdgeInsets.only(bottom: 8),
                      child: Text(
                        'Liveanzeige benötigt die aktuelle Firmware. '
                        'Angezeigt wird der letzte Status-Sollwinkel.',
                        style: TextStyle(
                          color: Theme.of(context).colorScheme.tertiary,
                          fontSize: 12,
                        ),
                      ),
                    ),
                  if (_positionStale)
                    Padding(
                      padding: EdgeInsets.only(bottom: 8),
                      child: Text(
                        'Position veraltet – Live-Verbindung unterbrochen',
                        style: TextStyle(
                          color: Theme.of(context).colorScheme.tertiary,
                          fontSize: 12,
                        ),
                      ),
                    ),
                  Text(
                    'Antrieb: ${profile.label}',
                    style: Theme.of(context).textTheme.bodySmall,
                  ),
                  if (requiresReference && !inReference)
                    Padding(
                      padding: EdgeInsets.only(top: 8),
                      child: Text(
                        'Referenzierung erforderlich – Motorbewegung gesperrt',
                        style: TextStyle(color: Theme.of(context).colorScheme.tertiary),
                      ),
                    ),
                  Text(
                    s == null
                        ? 'Verbinde…'
                        : '${s.mode} · Zone ${s.activeZone + 1} von ${s.zoneCount}',
                    style: Theme.of(context).textTheme.titleMedium,
                  ),
                  if (s != null && !s.feedback)
                    Text(
                      'Sollwinkel, keine Positionsmessung',
                      style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant, fontSize: 12),
                    ),
                ],
              ),
            ),
          ),
          const SizedBox(height: 10),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.stretch,
                children: [
                  Text(
                    'Bewegung',
                    style: Theme.of(context).textTheme.titleLarge,
                  ),
                  const SizedBox(height: 12),
                  Row(
                    children: [
                      Expanded(
                        child: FilledButton.icon(
                          onPressed:
                              busy || inReference || (requiresReference && s?.mode != 'AUTO')
                                  ? null
                                  : () => _action(
                                        s?.mode == 'AUTO' ? 'stop' : 'start',
                                      ),
                          icon: Icon(
                            s?.mode == 'AUTO' ? Icons.pause : Icons.play_arrow,
                          ),
                          label: Text(s?.mode == 'AUTO' ? 'Pause' : 'Start'),
                        ),
                      ),
                      const SizedBox(width: 10),
                      Expanded(
                        child: OutlinedButton.icon(
                          onPressed: busy ? null : () => _action('off'),
                          icon: const Icon(Icons.power_settings_new),
                          label: const Text('Motor AUS'),
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 8),
                  OutlinedButton.icon(
                    onPressed: busy || s?.mode != 'AUTO'
                        ? null
                        : () => _action('feed', seconds: 120),
                    icon: const Icon(Icons.set_meal),
                    label: const Text('Fütterungspause · 2 min'),
                  ),
                ],
              ),
            ),
          ),
          const SizedBox(height: 10),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.stretch,
                children: [
                  Text(
                    'Zonensteuerung',
                    style: Theme.of(context).textTheme.titleLarge,
                  ),
                  const SizedBox(height: 8),
                  Text(
                    zones == null
                        ? 'Lädt…'
                        : '${zones!.count} ${zones!.count == 1 ? 'Zone' : 'Zonen'} · ${zones!.left.toStringAsFixed(1)}° bis ${zones!.right.toStringAsFixed(1)}°',
                  ),
                  const SizedBox(height: 8),
                  FilledButton.tonalIcon(
                    onPressed: zones == null || busy ? null : _editZones,
                    icon: const Icon(Icons.tune),
                    label: const Text('Zonen bearbeiten'),
                  ),
                ],
              ),
            ),
          ),
          if (_profilesSupported) ...[
            const SizedBox(height: 10),
            Card(
              child: ListTile(
                leading: const Icon(Icons.schedule),
                title: const Text('Profile & Zeitplan'),
                subtitle: Text(
                  'Bis zu vier Profile · täglicher 24h-Plan'
                  '${widget.demo ? ' · ${demoController.profileSnapshot.profile(demoController.profileSnapshot.activeProfile)?.name}' : _activeProfile == null ? '' : ' · Profil $_activeProfile'}',
                ),
                trailing: const Icon(Icons.chevron_right),
                onTap: busy ? null : _openProfiles,
              ),
            ),
          ],
          const SizedBox(height: 10),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.stretch,
                children: [
                  Text(
                    'Manuell positionieren',
                    style: Theme.of(context).textTheme.titleLarge,
                  ),
                  Slider(
                    value: manualTarget
                        .clamp(zones?.minSafety ?? -90, zones?.maxSafety ?? 90)
                        .toDouble(),
                    min: zones?.minSafety ?? -90,
                    max: zones?.maxSafety ?? 90,
                    divisions:
                        (2 * ((zones?.maxSafety ?? 90) - (zones?.minSafety ?? -90)))
                            .round()
                            .clamp(1, 720)
                            .toInt(),
                    label: '${manualTarget.toStringAsFixed(1)}°',
                    onChanged: (v) => setState(() => manualTarget = v),
                  ),
                  Text(
                    '${manualTarget.toStringAsFixed(1)}°',
                    textAlign: TextAlign.center,
                  ),
                  OutlinedButton(
                    onPressed: busy || inReference || requiresReference
                        ? null
                        : () => _action('manual', angle: manualTarget),
                    child: const Text('Position anfahren'),
                  ),
                ],
              ),
            ),
          ),
          const SizedBox(height: 10),
        ],
      ),
    );
  }
}

/// Dialog owns its controller through the route's entire disposal lifecycle.
class _RenameDeviceDialog extends StatefulWidget {
  final String initial;
  const _RenameDeviceDialog({required this.initial});
  @override
  State<_RenameDeviceDialog> createState() => _RenameDeviceDialogState();
}

class _RenameDeviceDialogState extends State<_RenameDeviceDialog> {
  late final TextEditingController controller;
  @override
  void initState() {
    super.initState();
    controller = TextEditingController(text: widget.initial);
  }

  @override
  void dispose() {
    controller.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) => AlertDialog(
        title: const Text('Dreheinheit umbenennen'),
        content: TextField(controller: controller),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(context),
            child: const Text('Abbrechen'),
          ),
          FilledButton(
            onPressed: () => Navigator.pop(context, controller.text),
            child: const Text('Speichern'),
          ),
        ],
      );
}
