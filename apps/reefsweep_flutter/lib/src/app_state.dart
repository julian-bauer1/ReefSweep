import 'dart:async';
import 'package:flutter/foundation.dart';
import 'api.dart';
import 'device_store.dart';
import 'discovery.dart';
import 'models.dart';

/// Registry of user-added units, indexed by stable ESP chip ID (never by IP).
/// Devices seen via mDNS are candidates until the user explicitly adds them.
class ReefAppState extends ChangeNotifier {
  final ReefApi api;
  final ReefDeviceStore storage;
  late final ReefDiscovery discovery;
  final Map<String, ReefDevice> devices = {};
  final Map<String, ReefDevice> discovered = {};
  final Map<String, ReefStatus> statuses = {};
  final Set<String> offline = {};
  bool searching = false;
  String? error;
  bool _polling = false;
  bool _initialized = false;
  Future<void>? _rescanInFlight;
  bool _disposed = false;

  ReefAppState(this.api, this.storage) {
    discovery = ReefDiscovery(api);
    discovery.onDevice = _deviceFound;
    discovery.onError = (message) {
      if (_disposed) return;
      error = message;
      notifyListeners();
    };
  }

  Future<void> initialize() async {
    if (_initialized) return;
    _initialized = true;
    var migrated = false;
    for (final device in await storage.load()) {
      // Older app versions allowed persisting 192.168.4.1. With multiple units
      // that address can point at the WRONG motor after switching APs.
      final safe = device.host == '192.168.4.1'
          ? device.copyWith(host: '${device.id}.local') : device;
      devices[safe.id] = safe;
      migrated |= safe.host != device.host;
    }
    if (migrated) await storage.save(devices.values.toList());
    if (_disposed) return;
    notifyListeners();
    await refresh();
    if (_disposed) return;
  }

  Future<void> _deviceFound(ReefDevice found) async {
    if (_disposed) return;
    discovered[found.id] = found;
    final old = devices[found.id];
    if (old != null) {
      // Refresh capabilities even if DHCP did NOT change. Preserve local alias.
      final updated = found.copyWith(name: old.name);
      if (!mapEquals(updated.toStorage(), old.toStorage())) {
        devices[found.id] = updated;
        await storage.save(devices.values.toList());
        if (_disposed) return;
      }
      if (old.host != found.host) unawaited(_refreshDevice(found.id));
    }
    notifyListeners();
  }

  Future<void> addDevice(ReefDevice device) async {
    if (device.host == '192.168.4.1') {
      throw const ReefApiException('Einrichtungs-AP kann nicht dauerhaft als Geräte-IP gespeichert werden. '
        'Bitte erst mit dem Heim-WLAN verbinden.');
    }
    final old = devices[device.id];
    devices[device.id] = device.copyWith(name: old?.name);
    offline.remove(device.id);
    notifyListeners();
    await storage.save(devices.values.toList());
    if (!_disposed) await _refreshDevice(device.id);
  }

  Future<void> addIp(String ip) async => addDevice(await api.identify(ip));

  Future<void> rename(String id, String alias) async {
    final d = devices[id];
    if (d == null || alias.trim().isEmpty) return;
    devices[id] = d.copyWith(name: alias.trim());
    notifyListeners();
    await storage.save(devices.values.toList());
  }

  Future<void> forget(String id) async {
    devices.remove(id); discovered.remove(id); statuses.remove(id); offline.remove(id);
    notifyListeners(); await storage.save(devices.values.toList());
  }

  Future<void> scan() async {
    if (_disposed || searching) return;
    searching = true;
    error = null;
    notifyListeners();
    await discovery.start();
    if (!_disposed && !discovery.isActive) {
      searching = false;
      notifyListeners();
    }
  }

  /// Stop automatic discovery. Saved devices refresh only on demand.
  /// A later manual scan can always be started from the device overview.
  Future<void> stopDiscovery() async {
    if (_disposed) return;
    await discovery.stop();
    if (_disposed) return;
    searching = false;
    notifyListeners();
  }

  /// Restart NSD after changing Wi-Fi interfaces, not concurrently from two
  /// screens' lifecycle observers.
  Future<void> rescan() {
    if (_disposed) return Future<void>.value();
    if (_rescanInFlight != null) return _rescanInFlight!;
    final running = _restartDiscovery();
    _rescanInFlight = running;
    return running.whenComplete(() => _rescanInFlight = null);
  }

  Future<void> _restartDiscovery() async {
    try {
      await discovery.stop();
      if (_disposed) return;
      searching = false;
      discovered.clear();
      await scan();
    } catch (e) {
      if (!_disposed) {
        searching = false;
        error = 'WLAN-Gerätesuche konnte nicht neu gestartet werden: $e';
        notifyListeners();
      }
    }
  }

  Future<void> reconnect(String id) async {
    if (_disposed || !devices.containsKey(id)) return;
    await _refreshDevice(id);
    if (!_disposed && offline.contains(id)) await rescan();
  }

  Future<void> _refreshDevice(String id) async {
    final d = devices[id];
    if (d == null || _disposed) return;
    try {
      // A router may reuse a former DHCP IP for another motor. Never show its
      // measurements under the old name or treat it as the stored unit.
      final identified = await api.identify(d.host);
      if (identified.id != id) {
        throw ReefApiException('Geräte-ID stimmt nicht: Steuerung gesperrt');
      }
      final value = await api.status(d.host);
      if (_disposed || devices[id]?.host != d.host) return;
      final updated = identified.copyWith(name: d.name);
      if (!mapEquals(updated.toStorage(), d.toStorage())) {
        devices[id] = updated;
        await storage.save(devices.values.toList());
        if (_disposed) return;
      }
      statuses[id] = value;
      offline.remove(id);
    } catch (_) {
      if (_disposed || devices[id]?.host != d.host) return;
      offline.add(id);
      // DHCP fallback for saved ReefSweep IDs. Never send a motor command.
      if (RegExp(r'^reefsweep-[0-9a-fA-F]+$').hasMatch(id) && d.host != '$id.local') {
        try {
          final candidate = await api.identify('$id.local');
          if (!_disposed && devices[id]?.host == d.host && candidate.id == id) {
            await _deviceFound(candidate);
          }
        } catch (_) { /* manual scan remains available */ }
      }
    }
    notifyListeners();
  }

  /// Reuse verified requests from an already open device page for the global
  /// Online/Offline indicator. This never performs network I/O by itself.
  void reportDeviceReachability(
    String id, {
    required bool online,
    ReefStatus? status,
  }) {
    if (_disposed || !devices.containsKey(id)) return;
    if (status != null) statuses[id] = status;
    if (online) {
      offline.remove(id);
    } else {
      offline.add(id);
    }
    notifyListeners();
  }

  /// Snapshot for the device list: at startup, after user actions or on refresh.
  /// Never continuously poll every device behind an open motor overview.
  Future<void> refresh() async {
    if (_polling || _disposed) return;
    _polling = true;
    try { await Future.wait(devices.keys.toList().map(_refreshDevice)); }
    finally { _polling = false; }
  }

  @override void dispose() {
    _disposed = true;
    unawaited(discovery.stop());
    api.close();
    super.dispose();
  }
}
