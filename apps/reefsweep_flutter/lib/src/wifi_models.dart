/// Wi-Fi onboarding models. Credentials are never part of a stored device.
class ReefWifiNetwork {
  final String ssid;
  final bool open;
  final int rssi;
  final int accessPoints;

  const ReefWifiNetwork({required this.ssid, required this.open,
    required this.rssi, required this.accessPoints});

  factory ReefWifiNetwork.fromJson(Map<String, dynamic> json) => ReefWifiNetwork(
    ssid: json['ssid'] as String? ?? '',
    open: json['open'] == true,
    rssi: (json['rssi'] as num?)?.toInt() ?? -100,
    accessPoints: (json['aps'] as num?)?.toInt() ?? 1,
  );
}

class ReefWifiScan {
  final bool scanning;
  final bool paused;
  final List<ReefWifiNetwork> networks;
  const ReefWifiScan({required this.scanning, required this.paused,
    required this.networks});

  factory ReefWifiScan.fromJson(Map<String, dynamic> json) {
    final raw = json['networks'];
    return ReefWifiScan(
      scanning: json['scanning'] == true,
      paused: json['paused'] == true,
      networks: raw is List
          ? raw.whereType<Map>().map((value) => ReefWifiNetwork.fromJson(
              Map<String, dynamic>.from(value))).where((n) => n.ssid.isNotEmpty).toList()
          : const [],
    );
  }
}

class ReefWifiStatus {
  final String deviceId;
  final String connectionState;
  final bool accessPointActive;
  final String accessPointIp;
  final String accessPointName;
  final bool? reachedViaAp;
  final int accessPointRemainingMs;
  final bool stationConnected;
  final String stationIp;
  final String ssid;
  final String actualSsid;
  final bool joining;
  final String? joinError;
  final String joinPhase;
  final bool apWaitingForSetup;

  const ReefWifiStatus({required this.deviceId, required this.connectionState,
    required this.accessPointActive, required this.accessPointIp,
    required this.accessPointName, required this.reachedViaAp,
    required this.accessPointRemainingMs, required this.stationConnected,
    required this.stationIp, required this.ssid,
    this.actualSsid = '', this.joining = false, this.joinError,
    this.joinPhase = 'unknown', this.apWaitingForSetup = false});

  factory ReefWifiStatus.fromJson(Map<String, dynamic> json) => ReefWifiStatus(
    deviceId: json['device_id'] as String? ?? '',
    connectionState: json['connection_state'] as String? ?? 'unknown',
    accessPointActive: json['ap_active'] == true,
    accessPointIp: json['ap_ip'] as String? ?? '',
    accessPointName: json['ap_ssid'] as String? ?? '',
    reachedViaAp: json['via_ap'] as bool?,
    accessPointRemainingMs: (json['ap_remaining_ms'] as num?)?.toInt() ?? 0,
    stationConnected: json['sta_connected'] == true,
    stationIp: json['sta_ip'] as String? ?? '',
    ssid: json['wifi_ssid'] as String? ?? '',
    actualSsid: json['sta_ssid'] as String? ?? '',
    joining: json['wifi_join_pending'] == true || json['wifi_provisioning'] == true,
    joinError: json['wifi_join_error'] as String?,
    joinPhase: json['wifi_join_phase'] as String? ?? 'unknown',
    apWaitingForSetup: json['ap_waiting_for_setup'] == true,
  );

  /// The ESP8266 may report an authentication failure, but on radio timeouts
  /// it cannot prove that the password was incorrect.
  String get failureDescription {
    switch (joinError) {
      case 'auth_failed':
        return 'WLAN-Authentifizierung fehlgeschlagen. Passwort und '
          'Verschlüsselung des 2,4-GHz-Netzes prüfen.';
      case 'ssid_not_found':
        return 'WLAN nicht gefunden. SSID, Funkreichweite und 2,4 GHz prüfen.';
      case 'timeout':
        return 'Zeitüberschreitung beim WLAN-Beitritt. Möglich sind ein '
          'falsches Passwort, schwaches Signal oder ein Routerproblem.';
      case 'save_failed':
        return 'Verbindung hergestellt, aber WLAN-Daten konnten nicht '
          'dauerhaft gespeichert werden. Bitte erneut versuchen.';
      default:
        return (joinError != null && joinError!.isNotEmpty)
          ? 'WLAN-Verbindung fehlgeschlagen ($joinError).'
          : 'Noch kein bestätigter Verbindungsfehler.';
    }
  }

  bool connectedTo(String expectedSsid) => stationConnected && !joining &&
    (joinError == null || joinError!.isEmpty) &&
    ssid == expectedSsid &&
    (actualSsid.isEmpty || actualSsid == expectedSsid) &&
    (joinPhase == 'connected' || joinPhase == 'unknown');
}
