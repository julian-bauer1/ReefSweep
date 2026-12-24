import 'dart:async';
import 'dart:io';
import 'package:nsd/nsd.dart';
import 'api.dart';
import 'models.dart';

/// Home-LAN Bonjour discovery; AP onboarding probes only the fixed device AP IP.
/// Never scans the whole subnet or uses an IP address as a persistent identity.
class ReefDiscovery {
  final ReefApi api;
  ReefDiscovery(this.api);

  Discovery? _discovery;
  bool get isActive => _discovery != null;
  final Set<String> _resolved = {};
  final Set<String> _pending = {};
  int _generation = 0;
  void Function(ReefDevice)? onDevice;
  void Function(String)? onError;

  Future<void> start() async {
    if (_discovery != null) return;
    final generation = ++_generation;
    try {
      final d = await startDiscovery('_reefsweep._tcp', ipLookupType: IpLookupType.v4);
      if (generation != _generation) {
        await stopDiscovery(d);
        return;
      }
      _discovery = d;
      d.addListener(_readServices);
      _readServices();
    } catch (error) {
      onError?.call('Gerätesuche nicht verfügbar: $error');
    }
  }

  void _readServices() {
    final d = _discovery;
    if (d == null) return;
    final generation = _generation;
    // Only resolve newly announced services. An unchanged mDNS record must
    // not cause a GET /device every eight seconds. Manual rescan retries.
    for (final service in d.services) {
      final addresses = service.addresses;
      final ipv4 = addresses == null ? <InternetAddress>[] :
        addresses.where((a) => a.type == InternetAddressType.IPv4).toList();
      final name = ipv4.isNotEmpty ? ipv4.first.address : service.host;
      if (name == null || name.isEmpty) continue;
      final hostname = name.endsWith('.') ? name.substring(0, name.length - 1) : name;
      final port = service.port;
      final endpoint = port == null || port == 80 ? hostname : '$hostname:$port';
      if (_resolved.contains(endpoint) || !_pending.add(endpoint)) continue;
      api.identify(endpoint).then((device) {
        if (generation == _generation) {
          _resolved.add(endpoint);
          onDevice?.call(device);
        }
      }).catchError((Object _) {
        // Transient mDNS/HTTP failures are expected during ESP channel switches.
      }).whenComplete(() => _pending.remove(endpoint));
    }
  }

  Future<void> stop() async {
    ++_generation;
    _resolved.clear();
    final d = _discovery;
    _discovery = null;
    _pending.clear();
    if (d != null) await stopDiscovery(d);
  }
}
