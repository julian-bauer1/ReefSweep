import 'package:flutter/material.dart';
import 'package:package_info_plus/package_info_plus.dart';

/// Read the installed package locally, independent of discovery and Wi-Fi.
class ReefVersionLabel extends StatelessWidget {
  const ReefVersionLabel({super.key});

  static final _package = PackageInfo.fromPlatform();

  @override
  Widget build(BuildContext context) => FutureBuilder<PackageInfo>(
    future: _package,
    builder: (context, snapshot) {
      final info = snapshot.data;
      final label = info == null
          ? (snapshot.hasError ? 'App-Version nicht verfügbar' : 'App-Version …')
          : 'App ${info.version} · Build ${info.buildNumber}';
      return Text(label, style: Theme.of(context).textTheme.bodySmall);
    },
  );
}

String deviceConnectionMessage(String details, String host) {
  final networkFailure = RegExp(
    r'No route to host|SocketException|TimeoutException|Network is unreachable|Failed host lookup|Connection refused',
    caseSensitive: false,
  );
  if (!networkFailure.hasMatch(details)) return details;
  return 'Dreheinheit unter $host nicht erreichbar. '
      'Prüfe, ob Handy und Gerät im selben Heimnetz sind. '
      'Bei geänderter IP in der Übersicht „Geräte suchen“ antippen.';
}
