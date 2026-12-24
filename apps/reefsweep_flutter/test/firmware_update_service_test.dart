import 'dart:typed_data';
import 'dart:convert';

import 'package:crypto/crypto.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:reefsweep/src/api.dart';
import 'package:reefsweep/src/firmware_update_service.dart';

void main() {
  test('release version must increase; stable replaces matching dev version', () {
    expect(reefIsNewerVersion('0.6.4-dev', '0.6.4'), isTrue);
    expect(reefIsNewerVersion('0.6.3', '0.6.4'), isTrue);
    expect(reefIsNewerVersion('0.6.4', '0.6.3'), isFalse);
    expect(reefIsNewerVersion('0.6.4', '0.6.4'), isFalse);
    expect(reefIsNewerVersion('unknown', '0.6.4'), isFalse);
  });

  test('firmware info must require signed OTA support', () {
    final info = ReefFirmwareInfo.fromJson(const {
      'ota_protocol': 1, 'signature_required': true,
      'firmware': '0.6.4-dev', 'board': 'esp8266-d1-mini',
      'ota_ready': false, 'blocked_reason': 'serial_unlock_required',
      'signing_key_installed': true, 'max_upload_bytes': 819200,
    });
    expect(info.ready, isFalse);
    expect(info.signingKeyInstalled, isTrue);
    expect(info.blockedReason, 'serial_unlock_required');
    expect(() => ReefFirmwareInfo.fromJson(const {'ota_protocol': 1}),
      throwsA(isA<ReefApiException>()));
  });

  test('downloads public GitHub asset only when board and SHA256 match', () async {
    const repo = 'reef-test/releases';
    final image = <int>[0xe9, ...List<int>.filled(512, 42)];
    final checksum = sha256.convert(image).toString();
    final binaryUrl = Uri.parse('https://github.com/$repo/releases/download/v1.2.3/reefsweep-d1-mini-v1.2.3-signed.bin');
    final manifestUrl = Uri.parse('https://github.com/$repo/releases/download/v1.2.3/release-manifest.json');
    final client = MockClient((request) async {
      if (request.url.host == 'api.github.com') {
        return http.Response(jsonEncode({
          'tag_name': 'v1.2.3', 'prerelease': false, 'draft': false,
          'assets': [
            {'name': 'release-manifest.json', 'browser_download_url': '$manifestUrl'},
            {'name': 'reefsweep-d1-mini-v1.2.3-signed.bin', 'browser_download_url': '$binaryUrl'},
          ],
        }), 200);
      }
      if (request.url == manifestUrl) {
        return http.Response(jsonEncode({
          'schema': 1, 'version': '1.2.3', 'board': 'esp8266-d1-mini',
          'api_version': 1, 'signature': 'rsa2048-sha256-esp8266-updater',
          'size': image.length, 'asset': 'reefsweep-d1-mini-v1.2.3-signed.bin',
          'sha256': checksum,
        }), 200);
      }
      if (request.url == binaryUrl) return http.Response.bytes(image, 200);
      return http.Response('not found', 404);
    });
    final service = ReefFirmwareRepository(client, repository: repo);
    final release = await service.latest('esp8266-d1-mini');
    expect((await service.downloadVerified(release)).length, image.length);
    await expectLater(service.latest('esp32-c3'),
      throwsA(isA<ReefApiException>()));
    client.close();
  });

  test('app refuses OTA without serial unlock before sending firmware', () async {
    var uploads = 0;
    final client = MockClient((request) async {
      if (request.url.path.endsWith('/device')) {
        return http.Response('{"ok":true,"device_id":"reefsweep-123456","api_version":1}', 200);
      }
      if (request.url.path.endsWith('/firmware/info')) {
        return http.Response('{"ok":true,"firmware":"0.6.4-dev",'
          '"board":"esp8266-d1-mini","ota_protocol":1,"signature_required":true,'
          '"signing_key_installed":true,"ota_ready":false,'
          '"blocked_reason":"serial_unlock_required","max_upload_bytes":100000}', 200);
      }
      if (request.method == 'POST') uploads++;
      return http.Response('{"ok":false,"error":"blocked"}', 403);
    });
    final api = ReefApi(client);
    final uploader = ReefFirmwareUploader(client, api);
    final image = <int>[0xe9, ...List<int>.filled(512, 42)];
    final release = ReefFirmwareRelease(
      board: 'esp8266-d1-mini', version: '1.2.3',
      asset: 'reefsweep-d1-mini-v1.2.3-signed.bin',
      size: image.length, checksum: sha256.convert(image).toString(),
      downloadUrl: Uri.parse('https://github.com/example/releases/download/v1.2.3/reefsweep-d1-mini-v1.2.3-signed.bin'),
    );
    await expectLater(
      uploader.upload('192.168.178.40', 'reefsweep-123456', release,
        Uint8List.fromList(image)),
      throwsA(isA<ReefApiException>()));
    expect(uploads, 0);
    api.close();
  });

  test('STOPPED and still armed is not equivalent to Motor AUS', () {
    final holding = ReefFirmwareMotorState.fromJson({
      'mode': 'STOPPED', 'armed': true, 'autostart': false,
      'save_pending': false, 'save_failed': false,
    });
    expect(holding.isOff, isFalse);
    expect(holding.isSettled, isFalse);
    final poweredOff = ReefFirmwareMotorState.fromJson({
      'mode': 'STOPPED', 'armed': false, 'autostart': false,
      'save_pending': true, 'save_failed': false,
    });
    expect(poweredOff.isOff, isTrue);
    expect(poweredOff.isSettled, isFalse);
    expect(() => ReefFirmwareMotorState.fromJson({
      'mode': 'STOPPED', 'armed': false,
    }), throwsA(isA<ReefApiException>()));
  });

  test('motor shutdown waits until flash save is confirmed', () async {
    var shutdowns = 0;
    var postOffPolls = 0;
    final client = MockClient((request) async {
      if (request.url.path.endsWith('/device')) {
        return http.Response('{"ok":true,"device_id":"reefsweep-123456","api_version":1}', 200);
      }
      if (request.url.path.endsWith('/action')) {
        shutdowns++;
        return http.Response('{"ok":true}', 200);
      }
      if (request.url.path.endsWith('/status')) {
        if (shutdowns > 0) postOffPolls++;
        return http.Response(jsonEncode({
          'ok': true,
          'mode': shutdowns == 0 ? 'AUTO' : 'STOPPED',
          'armed': shutdowns == 0,
          'autostart': shutdowns == 0,
          'save_pending': shutdowns > 0 && postOffPolls < 3,
          'save_failed': false,
        }), 200);
      }
      return http.Response('{"ok":false,"error":"unknown"}', 404);
    });
    final api = ReefApi(client);
    final updater = ReefFirmwareUploader(client, api);
    await updater.ensureMotorOff('192.168.1.42', 'reefsweep-123456',
      allowShutdown: true, attempts: 5, retryDelay: Duration.zero);
    expect(shutdowns, 1);
    expect(postOffPolls, greaterThanOrEqualTo(3));
    api.close();
  });

  test('shutdown without consent does not send motor command', () async {
    var commands = 0;
    final client = MockClient((request) async {
      if (request.url.path.endsWith('/device')) {
        return http.Response('{"ok":true,"device_id":"reefsweep-123456","api_version":1}', 200);
      }
      if (request.url.path.endsWith('/status')) {
        return http.Response('{"ok":true,"mode":"AUTO","armed":true,'
          '"autostart":true,"save_pending":false,"save_failed":false}', 200);
      }
      if (request.method == 'POST') commands++;
      return http.Response('{"ok":false,"error":"not allowed"}', 403);
    });
    final api = ReefApi(client);
    final updater = ReefFirmwareUploader(client, api);
    await expectLater(updater.ensureMotorOff('192.168.1.42', 'reefsweep-123456',
      allowShutdown: false), throwsA(isA<ReefApiException>()));
    expect(commands, 0);
    api.close();
  });

}
