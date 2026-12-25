import 'dart:async';
import 'dart:convert';

import 'package:http/http.dart' as http;

import 'models.dart';
import 'profiles_models.dart';
import 'wifi_models.dart';

class ReefApiException implements Exception {
  final String message;
  const ReefApiException(this.message);
  @override
  String toString() => message;
}

class ReefApi {
  /// The ESP8266 HTTP server handles one client in the Arduino loop at a time.
  /// Serialize requests to the SAME unit, including requests from other pages.
  /// A failed request releases the queue; requests to other units are independent.
  final Map<String, Future<void>> _hostTails = {};
  final http.Client _client;
  ReefApi([http.Client? client]) : _client = client ?? http.Client();
  void close() => _client.close();

  Future<T> _onHost<T>(String host, Future<T> Function() operation) async {
    final previous = _hostTails[host];
    final done = Completer<void>();
    final tail = done.future;
    _hostTails[host] = tail;
    try {
      if (previous != null) await previous;
      return await operation();
    } finally {
      if (identical(_hostTails[host], tail)) _hostTails.remove(host);
      done.complete();
    }
  }

  Uri url(String host, String path) {
    final trimmed = host
        .trim()
        .replaceFirst(RegExp(r'^https?://'), '')
        .replaceAll(RegExp(r'/$'), '');
    if (trimmed.isEmpty ||
        trimmed.contains('/') ||
        trimmed.contains('@') ||
        trimmed.contains(' ')) {
      throw const ReefApiException('Ungültiger Hostname/IP');
    }
    return Uri.parse('http://$trimmed/api/v1/$path');
  }

  Future<Map<String, dynamic>> _parse(
    Future<http.Response> response, {
    Duration timeout = const Duration(seconds: 5),
  }) async {
    final r = await response.timeout(timeout);
    final obj = jsonDecode(r.body);
    if (obj is! Map<String, dynamic>) {
      throw const ReefApiException('Ungültige Antwort');
    }
    if (r.statusCode >= 400 || obj['ok'] != true) {
      throw ReefApiException(
        (obj['error'] as String?) ??
            'ReefSweep antwortet mit Fehler ${r.statusCode}',
      );
    }
    return obj;
  }

  Future<Map<String, dynamic>> get(
    String host,
    String endpoint, {
    Duration timeout = const Duration(seconds: 5),
  }) =>
      _onHost(
        host,
        () => _parse(_client.get(url(host, endpoint)), timeout: timeout),
      );
  Future<Map<String, dynamic>> post(
    String host,
    String endpoint,
    Map<String, String> body,
  ) =>
      _onHost(
        host,
        () => _parse(_client.post(url(host, endpoint), body: body)),
      );

  /// Only the currently visible motor overview calls this lightweight route.
  /// This is the firmware *commanded* position, not sensor feedback.
  static const liveInterval = Duration(milliseconds: 250);
  Future<ReefLiveSnapshot> liveSnapshot(String host) async =>
      ReefLiveSnapshot.fromJson(
        await get(host, 'live', timeout: const Duration(milliseconds: 1800)),
      );

  Future<double> livePosition(String host) async =>
      (await liveSnapshot(host)).position;

  Future<ReefProfileSnapshot> profiles(String host) async =>
      ReefProfileSnapshot.fromJson(await get(host, 'profiles'));

  Future<void> setZonePlan(String host, ReefZonePlan plan) async {
    final issue = plan.validate();
    if (issue != null) throw ReefApiException(issue);
    await post(host, 'zone-plan', plan.toForm());
  }

  Future<void> setProfile(String host, ReefRotationProfile profile) async {
    final issue = profile.validate();
    if (issue != null) throw ReefApiException(issue);
    await post(host, 'profiles', profile.toForm());
  }

  Future<void> selectProfile(String host, int id) async {
    if (id < 1 || id > 4) throw const ReefApiException('Ungültiges Profil');
    await post(host, 'profiles/select', {'id': '$id'});
  }

  Future<void> setSchedule(
    String host,
    ReefDailySchedule schedule,
    Iterable<ReefRotationProfile> profiles,
  ) async {
    final issue = schedule.validate(profiles);
    if (issue != null) throw ReefApiException(issue);
    await post(host, 'schedule', schedule.toForm());
  }

  Future<ReefDevice> identify(String host) async {
    final doc = await get(host, 'device');
    final device = ReefDevice.fromJson(doc, host);
    if (device.apiVersion != 1) {
      throw ReefApiException(
        'API-Version ${device.apiVersion} nicht unterstützt',
      );
    }
    return device;
  }

  /// Reject commands/status from a reused DHCP address or a different setup AP.
  /// IP and mDNS are locations; the stable firmware ID is the device identity.
  Future<void> assertIdentity(String host, String expectedId) async {
    final actual = await identify(host);
    if (actual.id != expectedId) {
      throw ReefApiException(
        'Geräte-ID stimmt nicht: erwartet $expectedId, '
        'erreicht ${actual.id}. Steuerung dieser IP gesperrt.',
      );
    }
  }

  Future<ReefStatus> status(String host) async =>
      ReefStatus.fromJson(await get(host, 'status'));

  /// Existing firmware offers /status; newer firmware has a compact endpoint.
  Future<ReefWifiStatus> wifiStatus(String host) async {
    try {
      return ReefWifiStatus.fromJson(await get(host, 'wifi/status'));
    } on ReefApiException catch (error) {
      if (!error.message.contains('404') &&
          !error.message.contains('not found')) {
        rethrow;
      }
      return ReefWifiStatus.fromJson(await get(host, 'status'));
    }
  }

  Future<ReefWifiScan> wifiScan(String host, {bool refresh = false}) async =>
      ReefWifiScan.fromJson(
        await get(host, 'wifi/scan${refresh ? '?refresh=1' : ''}'),
      );

  Future<void> configureWifi(String host, String ssid, String password, {String? expectedId}) async {
    final bytes = utf8.encode(ssid).length;
    if (bytes == 0 ||
        bytes > 32 ||
        (password.isNotEmpty &&
            (utf8.encode(password).length < 8 ||
                utf8.encode(password).length > 64))) {
      throw const ReefApiException(
        'SSID oder WLAN-Passwort hat eine ungültige Länge',
      );
    }
    await post(host, 'wifi', {'ssid': ssid, 'password': password, if (expectedId != null) 'device_id':expectedId});
  }

  /// Only the same device reached through the home-network interface may
  /// confirm setup and request asynchronous setup-AP shutdown.
  Future<void> confirmWifi(String host, String deviceId) async {
    final device = await identify(host);
    if (device.id != deviceId) {
      throw const ReefApiException('Geräte-ID bei WLAN-Bestätigung abweichend');
    }
    await post(host, 'wifi/confirm', {'device_id': deviceId});
  }

  /// Reuse an already fetched status document on initial page load. Otherwise
  /// a caller without a snapshot can still request its calibration limits.
  Future<ReefZones> zones(
    String host, {
    Map<String, dynamic>? statusDocument,
  }) async {
    final zoneJson = await get(host, 'zones');
    // New firmware returns bounds and zones in one controller snapshot. Using
    // an earlier /status range with later /zones is racy at a scheduled switch.
    final z = ReefZones.fromJson(zoneJson);
    final c = zoneJson['config'] ??
        (statusDocument ?? await get(host, 'status'))['config'];
    if (c is! Map<String, dynamic> ||
        c['left_deg'] is! num ||
        c['right_deg'] is! num) {
      throw const ReefApiException('Schwenkgrenzen fehlen im Status');
    }
    return z.withLimits(
      (c['left_deg'] as num).toDouble(),
      (c['right_deg'] as num).toDouble(),
    );
  }

  Future<void> setZones(String host, ReefZones zones) async {
    final validation = zones.validate();
    if (validation != null) throw ReefApiException(validation);
    await post(host, 'zones', zones.toForm());
  }

  Future<void> action(
    String host,
    String cmd, {
    double? angle,
    int? seconds,
  }) async {
    await post(host, 'action', <String, String>{
      'cmd': cmd,
      if (angle != null) 'angle': angle.toStringAsFixed(2),
      if (seconds != null) 'seconds': '$seconds',
    });
  }

  Future<void> save(String host) async {
    await post(host, 'save', {});
  }

  Future<void> boot(String host, bool enabled) async {
    await post(host, 'boot', {'auto': enabled ? '1' : '0'});
  }

  Future<void> calibration(String host, String cmd, {double? delta}) async {
    await post(host, 'calibration', {
      'cmd': cmd,
      if (delta != null) 'delta': delta.toString(),
    });
  }

  /// API v1.1; call only when /device capabilities.service_parameters is true.
  /// Legacy API v1 servo units continue to use /action and /calibration only.
  Future<Map<String, dynamic>> service(String host) => get(host, 'service');
  Future<Map<String, dynamic>> serviceCommand(
    String host,
    String command, [
    Map<String, String> values = const {},
  ]) =>
      post(host, 'service', {'cmd': command, ...values});
}
