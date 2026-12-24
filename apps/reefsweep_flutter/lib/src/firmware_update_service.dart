import 'dart:convert';
import 'dart:typed_data';

import 'package:crypto/crypto.dart';
import 'package:http/http.dart' as http;
import 'api.dart';

/// Public releases only. Set with --dart-define=REEFSWEEP_RELEASE_REPO=owner/repo.
/// Never embed GitHub access credentials or private release URLs in a client.
const reefReleaseRepository = String.fromEnvironment('REEFSWEEP_RELEASE_REPO');

class ReefFirmwareInfo {
  final String board;
  final String version;
  final bool signingKeyInstalled;
  final bool ready;
  final String blockedReason;
  final int maxUploadBytes;
  final int unlockRemainingMs;

  const ReefFirmwareInfo({required this.board, required this.version,
    required this.signingKeyInstalled, required this.ready,
    required this.blockedReason, required this.maxUploadBytes,
    required this.unlockRemainingMs});

  factory ReefFirmwareInfo.fromJson(Map<String, dynamic> json) {
    if (json['signature_required'] != true || json['ota_protocol'] != 1) {
      throw const ReefApiException('Firmware unterstützt das signierte ReefSweep-OTA-Protokoll nicht');
    }
    return ReefFirmwareInfo(
      board: json['board'] as String? ?? '',
      version: json['firmware'] as String? ?? '',
      signingKeyInstalled: json['signing_key_installed'] == true,
      ready: json['ota_ready'] == true,
      blockedReason: json['blocked_reason'] as String? ?? '',
      maxUploadBytes: (json['max_upload_bytes'] as num?)?.toInt() ?? 0,
      unlockRemainingMs: (json['serial_unlock_remaining_ms'] as num?)?.toInt() ?? 0,
    );
  }
}

/// Motor status from /api/v1/status. Use the authoritative firmware fields,
/// not the UI's running flag: STOPPED with an armed servo is NOT "Motor AUS".
class ReefFirmwareMotorState {
  final String mode;
  final bool armed;
  final bool autostart;
  final bool savePending;
  final bool saveFailed;

  const ReefFirmwareMotorState({required this.mode, required this.armed,
    required this.autostart, required this.savePending, required this.saveFailed});

  factory ReefFirmwareMotorState.fromJson(Map<String, dynamic> data) {
    if (data['mode'] is! String || data['armed'] is! bool ||
        data['autostart'] is! bool || data['save_pending'] is! bool ||
        data['save_failed'] is! bool) {
      throw const ReefApiException('Motorstatus kann nicht sicher gelesen werden. '
        'Update wird nicht gestartet.');
    }
    return ReefFirmwareMotorState(
      mode: data['mode'] as String,
      armed: data['armed'] as bool,
      autostart: data['autostart'] as bool,
      savePending: data['save_pending'] as bool,
      saveFailed: data['save_failed'] as bool,
    );
  }

  /// The OTA firmware itself enforces the same safety invariant.
  bool get isOff => mode == 'STOPPED' && !armed && !autostart;
  bool get isSettled => isOff && !savePending && !saveFailed;
}

class ReefFirmwareRelease {
  final String board;
  final String version;
  final String asset;
  final int size;
  final String checksum;
  final Uri downloadUrl;
  const ReefFirmwareRelease({required this.board, required this.version,
    required this.asset, required this.size, required this.checksum,
    required this.downloadUrl});
}

/// Compare numeric semver core, with stable X.Y.Z newer than same X.Y.Z-dev.
/// Never accept a downgrade or an unknown release version.
bool reefIsNewerVersion(String current, String candidate) {
  final pattern = RegExp(r'^(\d+)\.(\d+)\.(\d+)(?:-([0-9A-Za-z.-]+))?$');
  final a = pattern.firstMatch(current);
  final b = pattern.firstMatch(candidate);
  if (a == null || b == null) return false;
  for (var i = 1; i < 4; i++) {
    final lhs = int.parse(a.group(i)!);
    final rhs = int.parse(b.group(i)!);
    if (rhs != lhs) return rhs > lhs;
  }
  return a.group(4) != null && b.group(4) == null;
}

/// Discovers public GitHub Release assets. The binary is additionally verified
/// by SHA-256 here and by the ESP8266's pinned RSA verification key on-device.
class ReefFirmwareRepository {
  final http.Client client;
  final String repository;
  ReefFirmwareRepository(this.client, {this.repository = reefReleaseRepository});

  String _validateRepo() {
    if (!RegExp(r'^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$').hasMatch(repository)) {
      throw const ReefApiException('Öffentlicher GitHub-Release-Kanal noch nicht konfiguriert');
    }
    return repository;
  }

  Future<ReefFirmwareRelease> latest(String board) async {
    final repo = _validateRepo();
    final endpoint = Uri.https('api.github.com', '/repos/$repo/releases/latest');
    final response = await client.get(endpoint, headers: const {
      'Accept': 'application/vnd.github+json',
      'User-Agent': 'ReefSweep-App',
    }).timeout(const Duration(seconds: 15));
    if (response.statusCode != 200) {
      throw ReefApiException('GitHub-Release nicht verfügbar (HTTP ${response.statusCode})');
    }
    final info = jsonDecode(response.body);
    if (info is! Map<String, dynamic> || info['prerelease'] == true || info['draft'] == true) {
      throw const ReefApiException('Ungültige oder unveröffentlichte GitHub-Freigabe');
    }
    final tag = info['tag_name'];
    final assets = info['assets'];
    if (tag is! String || assets is! List) {
      throw const ReefApiException('Release-Informationen unvollständig');
    }
    // Use only the exact, publicly uploaded manifest; no private token and no
    // mutable branch/raw URL to unreviewed development binaries.
    final manifestAsset = assets.whereType<Map<String, dynamic>>()
      .where((a) => a['name'] == 'release-manifest.json').toList();
    if (manifestAsset.length != 1) {
      throw const ReefApiException('release-manifest.json fehlt oder ist mehrfach vorhanden');
    }
    final manifestUrl = _releaseAssetUrl(manifestAsset.single['browser_download_url'], repo, tag);
    final manifestResponse = await client.get(manifestUrl).timeout(const Duration(seconds: 20));
    if (manifestResponse.statusCode != 200 || manifestResponse.bodyBytes.length > 8192) {
      throw const ReefApiException('Firmware-Manifest konnte nicht geladen werden');
    }
    final manifest = jsonDecode(utf8.decode(manifestResponse.bodyBytes));
    if (manifest is! Map<String, dynamic> || manifest['schema'] != 1 ||
        manifest['board'] != board || manifest['api_version'] != 1 ||
        manifest['signature'] != 'rsa2048-sha256-esp8266-updater') {
      throw const ReefApiException('Release nicht für diese ReefSweep-Hardware freigegeben');
    }
    final version = manifest['version'];
    final asset = manifest['asset'];
    final size = manifest['size'];
    final checksum = manifest['sha256'];
    if (version is! String || !RegExp(r'^\d+\.\d+\.\d+$').hasMatch(version) ||
        tag != 'v$version' || asset != 'reefsweep-d1-mini-v$version-signed.bin' ||
        size is! int || size < 260 || size > 2097152 ||
        checksum is! String || !RegExp(r'^[0-9a-f]{64}$').hasMatch(checksum)) {
      throw const ReefApiException('Release-Manifest enthält ungültige Angaben');
    }
    final binaryAssets = assets.whereType<Map<String, dynamic>>()
      .where((a) => a['name'] == asset).toList();
    if (binaryAssets.length != 1) {
      throw const ReefApiException('Signierte Firmwaredatei fehlt oder ist mehrfach vorhanden');
    }
    final url = _releaseAssetUrl(binaryAssets.single['browser_download_url'], repo, tag);
    return ReefFirmwareRelease(board: board, version: version,
      asset: asset as String, size: size, checksum: checksum, downloadUrl: url);
  }

  Uri _releaseAssetUrl(Object? value, String repo, String tag) {
    if (value is! String) {
      throw const ReefApiException('Ungültiger GitHub-Downloadlink');
    }
    final uri = Uri.tryParse(value);
    if (uri == null || uri.scheme != 'https' || uri.host != 'github.com' ||
        !uri.path.startsWith('/$repo/releases/download/${Uri.encodeComponent(tag)}/') ||
        uri.userInfo.isNotEmpty || uri.hasQuery) {
      throw const ReefApiException('Firmwaredatei stammt nicht aus dem konfigurierten Release');
    }
    return uri;
  }

  Future<Uint8List> downloadVerified(ReefFirmwareRelease release) async {
    // Bound memory consumption by the signed release manifest's declared size.
    // A corrupt download must not allocate unlimited memory on a phone.
    final response = await client.send(http.Request('GET', release.downloadUrl))
      .timeout(const Duration(seconds: 20));
    if (response.statusCode != 200 ||
        (response.contentLength != null && response.contentLength != release.size)) {
      throw const ReefApiException('Firmware-Download unvollständig oder falsche Dateigröße');
    }
    final payload = BytesBuilder(copy: false);
    await for (final chunk in response.stream.timeout(const Duration(minutes: 2))) {
      if (payload.length + chunk.length > release.size) {
        throw const ReefApiException('Firmware-Download überschreitet freigegebene Größe');
      }
      payload.add(chunk);
    }
    final bytes = payload.takeBytes();
    if (bytes.length != release.size || sha256.convert(bytes).toString() != release.checksum) {
      throw const ReefApiException('SHA-256-Prüfung fehlgeschlagen: Download verworfen');
    }
    if (bytes.first != 0xE9 || bytes.length <= 260) {
      throw const ReefApiException('Kein gültiges ESP8266-Firmwarepaket');
    }
    // The device performs final RSA signature verification, not the app.
    return bytes;
  }
}

class ReefFirmwareUploader {
  final http.Client client;
  final ReefApi api;
  ReefFirmwareUploader(this.client, this.api);

  Future<ReefFirmwareInfo> info(String host) async =>
    ReefFirmwareInfo.fromJson(await api.get(host, 'firmware/info'));

  Future<ReefFirmwareMotorState> motorState(String host) async =>
    ReefFirmwareMotorState.fromJson(await api.get(host, 'status'));

  /// Only turn the motor off following explicit user consent. A successful
  /// /action response alone is insufficient: also check disarm, autostart and
  /// persisted settings. If the motor starts unexpectedly, stop the update.
  Future<void> ensureMotorOff(String host, String expectedId, {
    required bool allowShutdown,
    int attempts = 25,
    Duration retryDelay = const Duration(seconds: 1),
  }) async {
    await api.assertIdentity(host, expectedId);
    var state = await motorState(host);
    if (state.saveFailed) {
      throw const ReefApiException('Speichern der Einstellungen fehlgeschlagen. '
        'Firmware-Update abgebrochen.');
    }
    if (!state.isOff) {
      if (!allowShutdown) {
        throw const ReefApiException('Motor ist nicht ausgeschaltet. '
          'Firmware-Update nicht gestartet.');
      }
      await api.action(host, 'off');
    }
    for (var i = 0; i < attempts; i++) {
      state = await motorState(host);
      if (state.saveFailed) {
        throw const ReefApiException('Motor AUS, aber Einstellungen konnten nicht '
          'gespeichert werden. Firmware-Update abgebrochen.');
      }
      if (!state.isOff) {
        throw const ReefApiException('Motor ist weiterhin aktiv oder wieder angelaufen. '
          'Firmware-Update abgebrochen.');
      }
      if (state.isSettled) {
        await api.assertIdentity(host, expectedId);
        return;
      }
      if (i + 1 < attempts) await Future<void>.delayed(retryDelay);
    }
    throw const ReefApiException('Motor AUS, aber Speichern wurde nicht '
      'rechtzeitig bestaetigt. Firmware-Update abgebrochen.');
  }

  Future<void> upload(String host, String expectedId,
      ReefFirmwareRelease release, Uint8List image) async {
    await api.assertIdentity(host, expectedId);
    final state = await info(host);
    if (state.board != release.board || !state.signingKeyInstalled) {
      throw const ReefApiException('Firmware/Board oder Signaturschlüssel nicht kompatibel');
    }
    if (!state.ready) {
      throw ReefApiException('OTA noch gesperrt: ${state.blockedReason}');
    }
    if (image.length != release.size || image.length > state.maxUploadBytes ||
        sha256.convert(image).toString() != release.checksum) {
      throw const ReefApiException('Firmwarepaket größer als Flash-Speicher oder Prüfsumme falsch');
    }
    final request = http.MultipartRequest('POST', api.url(host, 'firmware'));
    request.files.add(http.MultipartFile.fromBytes('firmware', image,
      filename: release.asset));
    final streamed = await client.send(request).timeout(const Duration(minutes: 3));
    final response = await http.Response.fromStream(streamed);
    final content = jsonDecode(response.body);
    if (response.statusCode != 200 || content is! Map<String, dynamic> ||
        content['ok'] != true || content['restarting'] != true) {
      final reason = content is Map ? content['error'] : response.statusCode;
      throw ReefApiException('Firmware wurde vom Gerät abgelehnt: $reason');
    }
  }

  Future<bool> confirmRestart(String host, String expectedId, String version) async {
    // Firmware updater reboots asynchronously. Verify the SAME ID and
    // installed version, rather than equating an HTTP 200 with success.
    for (var i = 0; i < 20; i++) {
      await Future<void>.delayed(const Duration(seconds: 3));
      try {
        await api.assertIdentity(host, expectedId);
        final installed = await info(host);
        if (installed.version == version) return true;
      } catch (_) { /* reboot / temporary network loss */ }
    }
    return false;
  }
}
