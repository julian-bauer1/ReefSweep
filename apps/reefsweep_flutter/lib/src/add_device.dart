import 'dart:async';
import 'dart:io';
import 'package:reef_setup/reef_setup.dart';
import 'package:app_settings/app_settings.dart';
import 'package:flutter/material.dart';
import 'app_theme.dart';
import 'api.dart';
import 'app_state.dart';
import 'models.dart';
import 'wifi_models.dart';

/// A guided, multi-device commissioning flow. Never persists a setup AP IP as
/// a home-LAN address and never stores the user's Wi-Fi password in the app.
class ReefAddDevicePage extends StatefulWidget {
  final ReefAppState state;
  const ReefAddDevicePage({super.key, required this.state});

  @override State<ReefAddDevicePage> createState() => _ReefAddDevicePageState();
}

enum _SetupStage { choose, connectAp, configure, verify }

class _ReefAddDevicePageState extends State<ReefAddDevicePage>
    with WidgetsBindingObserver {
  static const String setupHost = '192.168.4.1';
  _SetupStage stage = _SetupStage.choose;
  ReefDevice? setupDevice;
  List<ReefWifiNetwork> networks = [];
  ReefWifiNetwork? selectedNetwork;
  final manualSsid = TextEditingController();
  final wifiPassword = TextEditingController();
  bool hiddenNetwork = false;
  bool busy = false;
  bool scanningNetworks = false;
  bool? stationConnected;
  String stationIp = '';
  String requestedSsid = '';
  String joinMessage = '';
  bool joinPolling = false;
  bool joinFailed = false;
  String? error;
  String? notice;
  bool _active = true;
  bool requesting = false;

  Future<void> _connectNew() async {
    if (busy || requesting) return;
    setState(() {
      stage = _SetupStage.connectAp;
      requesting = true;
      error = null;
      notice = 'Wähle die passende ReefSweep-Einheit im Android-Dialog.';
    });
    bool connected = false;
    try {
      if (Platform.isAndroid) connected = await ReefSetup.connect();
    } catch (_) {
      connected = false;
    }
    if (!mounted) return;
    setState(() {
      requesting = false;
      notice = connected ? null : 'Alternativ das Geräte-WLAN manuell auswählen.';
    });
    if (connected) await _probeAp();
  }

  ReefAppState get app => widget.state;

  @override void initState() {
    super.initState();
    WidgetsBinding.instance.addObserver(this);
    app.addListener(_onDiscoveryChanged);
    unawaited(app.scan());
  }

  @override void didChangeAppLifecycleState(AppLifecycleState lifecycle) {
    if (lifecycle == AppLifecycleState.resumed && _active) {
      if (requesting) return;
      if (stage == _SetupStage.connectAp) {
        unawaited(_probeAp());
      } else if (stage == _SetupStage.verify) {
        if (stationConnected == true) {
          unawaited(_findOnHomeNetwork());
        } else {
          unawaited(_pollJoin());
        }
      } else {
        unawaited(app.rescan());
      }
    }
  }

  void _onDiscoveryChanged() { if (mounted) setState(() {}); }

  @override void dispose() {
    _active = false;
    if (Platform.isAndroid) unawaited(ReefSetup.release());
    app.removeListener(_onDiscoveryChanged);
    WidgetsBinding.instance.removeObserver(this);
    manualSsid.dispose();
    wifiPassword.dispose();
    super.dispose();
  }

  Future<void> _openWifiSettings() async {
    if (Platform.isAndroid) {
      try {
        await AppSettings.openAppSettings(type: AppSettingsType.wifi);
      } catch (e) {
        if (mounted) setState(() => error = 'WLAN-Einstellungen konnten nicht geöffnet werden: $e');
      }
    }
    // On iOS, Apple does not provide a public general-purpose Wi-Fi settings
    // deep link. The wizard explicitly asks the user to use iOS Settings.
  }

  Future<void> _probeAp() async {
    if (busy || !mounted) return;
    setState(() {
      busy = true;
      error = null;
      notice = 'Prüfe Verbindung zum ReefSweep-Geräte-WLAN ...';
    });
    try {
      // Android may take a few seconds to route HTTP over the AP after
      // returning from system settings; do not fail on the first packet.
      for (var attempt = 0; attempt < 6; attempt++) {
        if (!mounted || stage != _SetupStage.connectAp) return;
        try {
          final device = await app.api.identify(setupHost);
          final wifi = await app.api.wifiStatus(setupHost);
          if (!wifi.accessPointActive || wifi.accessPointIp != setupHost ||
              wifi.reachedViaAp != true ||
              (wifi.deviceId.isNotEmpty && wifi.deviceId != device.id)) {
            throw const ReefApiException('Kein ReefSweep-Geräte-AP erkannt');
          }
          if (!mounted) return;
          setState(() {
            setupDevice = device;
            stage = _SetupStage.configure;
            stationConnected = wifi.stationConnected;
            stationIp = wifi.stationIp;
            notice = 'Gerät ${device.id} erfolgreich über seinen AP erkannt.';
          });
          unawaited(_scanNetworks());
          return;
        } catch (_) {
          if (attempt == 5) rethrow;
          await Future<void>.delayed(const Duration(milliseconds: 1300));
        }
      }
    } catch (_) {
      if (mounted) {
        setState(() {
          notice = null;
          error = 'Geräte-AP unter $setupHost nicht erreichbar. In den '
            'WLAN-Einstellungen „ReefSweep-…“ auswählen und ausdrücklich '
            '„Ohne Internet verbunden bleiben“ bestätigen. WLAN-Verbindung '
            'prüfen, ggf. mobile Daten vorübergehend deaktivieren und erneut versuchen.';
        });
      }
    } finally {
      if (mounted) setState(() => busy = false);
    }
  }

  Future<void> _scanNetworks() async {
    if (scanningNetworks || setupDevice == null) return;
    setState(() { scanningNetworks = true; error = null; });
    try {
      // The ESP8266 scans asynchronously to avoid blocking the motor loop.
      // Client may briefly disconnect because AP+STA share one 2.4 GHz radio.
      var scan = await app.api.wifiScan(setupHost, refresh: true);
      for (var i = 0; i < 14 && (scan.scanning || scan.paused); i++) {
        await Future<void>.delayed(const Duration(milliseconds: 1500));
        if (!mounted || stage != _SetupStage.configure) return;
        scan = await app.api.wifiScan(setupHost);
      }
      if (scan.scanning || scan.paused) {
        throw const ReefApiException('Suche noch aktiv. Bitte erneut versuchen.');
      }
      if (mounted) {
        setState(() {
          networks = scan.networks..sort((a, b) => b.rssi.compareTo(a.rssi));
          selectedNetwork = networks.any((n) => n.ssid == selectedNetwork?.ssid)
              ? networks.firstWhere((n) => n.ssid == selectedNetwork!.ssid) : null;
        });
      }
    } catch (e) {
      if (mounted) setState(() => error = 'WLAN-Suche fehlgeschlagen: $e');
    } finally {
      if (mounted) setState(() => scanningNetworks = false);
    }
  }

  Future<void> _sendCredentials() async {
    if (busy || setupDevice == null) return;
    final ssid = hiddenNetwork ? manualSsid.text.trim() : selectedNetwork?.ssid ?? '';
    final password = (hiddenNetwork || selectedNetwork?.open != true) ? wifiPassword.text : '';
    if (ssid.isEmpty) {
      setState(() => error = 'Bitte Heim-WLAN auswählen oder SSID eingeben.');
      return;
    }
    setState(() { busy = true; error = null; notice = null; });
    try {
      // 192.168.4.1 may refer to a different unit after switching APs.
      final currentlyConnected = await app.api.identify(setupHost);
      if (currentlyConnected.id != setupDevice!.id) {
        throw const ReefApiException('Gerät gewechselt! Bitte richtigen ReefSweep-AP wählen.');
      }
      final endpoint = await app.api.wifiStatus(setupHost);
      if (!mounted) return;
      if (endpoint.reachedViaAp != true || endpoint.deviceId != currentlyConnected.id) {
        throw const ReefApiException('Geräte-WLAN gewechselt. Bitte neu verbinden.');
      }
      await app.api.configureWifi(setupHost, ssid, password, expectedId: currentlyConnected.id);
      if (!mounted) return;
      // Never save home Wi-Fi credentials on the phone.
      wifiPassword.clear();
      if (!mounted) return;
      setState(() {
        stage = _SetupStage.verify;
        requestedSsid = ssid;
        stationConnected = false;
        stationIp = '';
        joinFailed = false;
        joinMessage = 'Zugangsdaten angenommen. Verbindungsaufbau zu „$ssid“ gestartet ...';
        notice = 'Die Firmware prüft jetzt das Passwort und die WLAN-Verbindung. '
          'Erst nach erfolgreicher Verbindung werden die Daten gespeichert.';
      });
      unawaited(_pollJoin());
    } catch (e) {
      if (mounted) setState(() => error = 'WLAN-Konfiguration fehlgeschlagen: $e');
    } finally {
      if (mounted) setState(() => busy = false);
    }
  }

  Future<void> _pollJoin() async {
    if (joinPolling || !mounted || stage != _SetupStage.verify) return;
    final expectedId = setupDevice?.id;
    if (expectedId == null) return;
    setState(() { joinPolling = true; joinFailed = false; error = null; });
    var responses = 0;
    try {
      for (var i = 0; i < 16; i++) {
        if (!mounted || stage != _SetupStage.verify ||
            setupDevice?.id != expectedId) {
          return;
        }
        try {
          final wifi = await app.api.wifiStatus(setupHost);
          if (wifi.deviceId.isNotEmpty && wifi.deviceId != expectedId) {
            throw const ReefApiException('Anderes Gerät am AP erkannt!');
          }
          responses++;
          if (wifi.joinError != null && wifi.joinError!.isNotEmpty) {
            if (mounted) {
              setState(() {
                joinFailed = true;
                notice = null;
                joinMessage = wifi.failureDescription;
                error = '${wifi.failureDescription} '
                  'Bitte WLAN-Passwort korrigieren und erneut senden.';
              });
            }
            return;
          }
          if (wifi.connectedTo(requestedSsid)) {
            if (mounted) {
              setState(() {
                stationConnected = true;
                stationIp = wifi.stationIp;
                joinMessage = 'Mit „$requestedSsid“ verbunden. '
                  'WLAN-Daten wurden dauerhaft gespeichert.';
                notice = 'Heimnetz wird geprüft. Falls nötig das Handy wieder ins Heim-WLAN wechseln.';
              });
              if (Platform.isAndroid) await ReefSetup.release();
              await Future<void>.delayed(const Duration(seconds: 2));
              if (mounted) unawaited(_findOnHomeNetwork());
            }
            return;
          }
          if (mounted) {
            setState(() => joinMessage = wifi.joining ||
              wifi.joinPhase == 'queued' || wifi.joinPhase == 'connecting'
                ? 'Verbindungsversuch zu „$requestedSsid“ läuft ...'
                : 'Warte auf Bestätigung der WLAN-Verbindung ...');
          }
        } catch (e) {
          // AP+STA shares one radio; channel migration can temporarily sever
          // the AP. Loss of transport is NOT proof of a bad password.
          if (mounted && i >= 2 && !checkingHome && !joinFailed) {
            // The AP can vanish on the channel change. Only identity and SSID
            // verification on the station interface may finish provisioning.
            if (Platform.isAndroid) await ReefSetup.release();
            if (mounted) unawaited(_findOnHomeNetwork());
          }
          if (mounted && i == 4) {
            setState(() => joinMessage =
              'Geräte-AP vorübergehend nicht erreichbar. '
              'Möglicherweise wechselt die Dreheinheit gerade den Funkkanal.');
          }
        }
        await Future<void>.delayed(const Duration(seconds: 2));
      }
      if (mounted) {
        setState(() {
          joinMessage = responses == 0
            ? 'Geräte-AP nicht mehr erreichbar; der Erfolg ist noch unbekannt.'
            : 'Noch keine eindeutige Bestätigung des WLAN-Beitritts.';
          notice = 'Wechsle bei Bedarf zum ReefSweep-AP zurück, um den '
            'Status erneut abzurufen. Oder suche im Heimnetz nach der '
            'Dreheinheit. Ein Verbindungsabbruch beweist kein falsches Passwort.';
        });
      }
    } finally {
      if (mounted) setState(() => joinPolling = false);
    }
  }

  bool checkingHome = false;
  Future<void> _findOnHomeNetwork() async {
    final wanted = setupDevice;
    if (wanted == null || checkingHome || !mounted) return;
    setState(() { checkingHome = true; error = null; });
    try {
      if (stationIp.isNotEmpty && stationIp != setupHost) {
        try {
          final candidate = await app.api.identify(stationIp);
          if (!mounted) return;
          if (candidate.id == wanted.id) { await _completeWith(candidate); return; }
        } catch (_) { /* fall back to mDNS */ }
      }
      if (!mounted) return;
      await app.rescan();
      for (var i = 0; i < 9; i++) {
        if (!mounted || stage != _SetupStage.verify) return;
        final found = app.discovered[wanted.id];
        if (found != null && found.host != setupHost) {
          await _completeWith(found);
          return;
        }
        await Future<void>.delayed(const Duration(seconds: 2));
      }
      // mDNS may be filtered by the router: try the STA address we have
      // obtained from the exact AP device and verify the stable ID again.
      final candidates = <String>[
        if (stationIp.isNotEmpty && stationIp != setupHost) stationIp,
        '${wanted.id}.local',
      ];
      for (final host in candidates) {
        if (!mounted || stage != _SetupStage.verify) return;
        try {
          final found = await app.api.identify(host);
          if (found.id == wanted.id) { await _completeWith(found); return; }
        } catch (_) { /* try another authenticated identity candidate */ }
      }
      if (mounted) {
        setState(() => error =
          'Diese Dreheinheit ist im Heim-WLAN noch nicht auffindbar. '
          'Bitte Smartphone ins gleiche WLAN verbinden, ggf. erneut suchen. '
          'Der alte Geräte-AP bleibt nach Neustart für 10 Minuten verfügbar.');
      }
    } catch (e) {
      if (mounted) setState(() => error = 'Heimnetzsuche fehlgeschlagen: $e');
    } finally {
      if (mounted) setState(() => checkingHome = false);
    }
  }

  Future<void> _completeWith(ReefDevice device) async {
    if (!mounted || setupDevice?.id != device.id || device.host == setupHost) return;
    // The LAN address may have changed; an ID match is mandatory even after
    // mDNS discovery. Also validate the expected home SSID before finishing.
    await app.api.assertIdentity(device.host, device.id);
    final wifi = await app.api.wifiStatus(device.host);
    if (wifi.deviceId.isNotEmpty && wifi.deviceId != device.id) {
      throw const ReefApiException('Falsches Gerät bei WLAN-Statusabfrage');
    }
    if (wifi.reachedViaAp == true || !wifi.connectedTo(requestedSsid)) {
      throw ReefApiException('Gerät noch nicht im erwarteten Heim-WLAN '
        '„$requestedSsid“ verbunden. Einrichtung nicht bestätigt.');
    }
    if (!mounted || stage != _SetupStage.verify) return;
    await app.addDevice(device);
    String? warning;
    try {
      await app.api.confirmWifi(device.host, device.id);
    } catch (_) {
      warning = 'Die Dreheinheit wurde hinzugefügt, aber die Abschaltung '
        'des Setup-AP konnte nicht bestätigt werden. Der AP wird nach '
        'dem Zeitfenster automatisch geschlossen, sofern WLAN verbunden bleibt.';
    }
    if (!mounted) return;
    final messenger = ScaffoldMessenger.of(context);
    Navigator.of(context).pop();
    if (warning != null) messenger.showSnackBar(SnackBar(content: Text(warning)));
  }

  Future<void> _addDiscovered(ReefDevice device) async {
    setState(() { busy = true; error = null; });
    try {
      final fresh = await app.api.identify(device.host);
      if (fresh.id != device.id) throw const ReefApiException('Geräte-ID stimmt nicht überein');
      await app.addDevice(fresh);
      if (mounted) Navigator.of(context).pop();
    } catch (e) {
      if (mounted) setState(() => error = 'Verbindung fehlgeschlagen: $e');
    } finally {
      if (mounted) setState(() => busy = false);
    }
  }

  Future<void> _addManualIp() async {
    final host = await showDialog<String>(context: context,
      builder: (_) => const _ManualDeviceDialog());
    if (!mounted || host == null || host.isEmpty) return;
    setState(() { busy = true; error = null; });
    try {
      await app.addIp(host);
      if (mounted) Navigator.of(context).pop();
    } catch (e) {
      if (mounted) setState(() => error = 'Gerät nicht erreichbar: $e');
    } finally {
      if (mounted) setState(() => busy = false);
    }
  }

  @override Widget build(BuildContext context) {
    final candidates = app.discovered.values.toList()
      ..sort((a, b) => a.name.compareTo(b.name));
    final theme = Theme.of(context);
    return Scaffold(
      appBar: AppBar(title: Row(mainAxisSize: MainAxisSize.min, children: [
        ClipRRect(borderRadius: BorderRadius.circular(7), child: Image.asset(
          'assets/branding/reefsweep_white.png', width: 30, height: 30,
          fit: BoxFit.contain, semanticLabel: 'ReefSweep-Logo')),
        const SizedBox(width: 9),
        const Flexible(child: Text('Dreheinheit hinzufügen')),
      ])),
      body: ListView(padding: ReefUi.pagePadding, children: [
        if (error != null) Card(color: theme.colorScheme.errorContainer, child: Padding(
          padding: const EdgeInsets.all(12), child: Text(error!, style: TextStyle(color: theme.colorScheme.onErrorContainer)))),
        if (notice != null) Card(child: Padding(
          padding: const EdgeInsets.all(12), child: Text(notice!))),
        if (busy) const LinearProgressIndicator(),
        if (stage == _SetupStage.choose) ...[
          Text('Im Heim-WLAN gefunden', style: theme.textTheme.titleLarge),
          const SizedBox(height: 6),
          const Text('Jede Dreheinheit besitzt eine eigene Geräte-ID. '
            'Du kannst mehrere Einheiten gleichzeitig verwalten.'),
          const SizedBox(height: 12),
          if (candidates.isEmpty) const Card(child: ListTile(
            leading: Icon(Icons.wifi_find),
            title: Text('Noch keine Dreheinheit gefunden'),
            subtitle: Text('Die Suche läuft im aktuell verbundenen WLAN.'))),
          ...candidates.map((d) => Card(child: ListTile(
            leading: Icon(Icons.sensors),
            title: Text(app.devices[d.id]?.name ?? d.name),
            subtitle: Text('${d.id} · ${d.host}'),
            trailing: app.devices.containsKey(d.id)
              ? Icon(Icons.check_circle, color: theme.colorScheme.primary)
              : Icon(Icons.add_circle_outline),
            onTap: busy ? null : () => _addDiscovered(d),
          ))),
          OutlinedButton.icon(onPressed: busy ? null : () => app.rescan(),
            icon: Icon(Icons.refresh), label: const Text('Erneut suchen')),
          const Divider(height: 32),
          Text('Neue Dreheinheit einrichten', style: theme.textTheme.titleLarge),
          const SizedBox(height: 8),
          const Text('Die neue Einheit stellt ihr eigenes WLAN „ReefSweep-…“ '
            'bereit. Bei nicht abgeschlossener Einrichtung bleibt der AP '
            'erreichbar. Das Smartphone muss einmal damit verbunden werden; '
            'die IP-Adresse wird automatisch verwendet.'),
          const SizedBox(height: 12),
          FilledButton.icon(onPressed: busy ? null : _connectNew, icon: Icon(Icons.add_link),
            label: const Text('Neue Einheit ins Heim-WLAN einlernen')),
          const SizedBox(height: 16),
          TextButton.icon(onPressed: busy ? null : _addManualIp,
            icon: Icon(Icons.edit_outlined),
            label: const Text('IP/Hostname manuell (Fallback)')),
        ],
        if (stage == _SetupStage.connectAp) ...[
          Text('1 · Mit Geräte-WLAN verbinden', style: theme.textTheme.titleLarge),
          const SizedBox(height: 12),
          const Text('Schalte die NEUE ReefSweep-Dreheinheit ein. '
            'Wähle in den WLAN-Einstellungen den Zugang „ReefSweep-…“ '
            'dieser Einheit. Ein bereits vorhandenes Gerät bleibt im Heimnetz.'),
          const SizedBox(height: 12),
          const Text('Falls Android „Ohne Internet“ meldet, „Verbunden bleiben“ '
            'auswählen. Bei Problemen mobile Daten vorübergehend ausschalten.'),
          const SizedBox(height: 12),
          if (Platform.isAndroid) FilledButton.icon(
            onPressed: busy || requesting ? null : _connectNew,
            icon: const Icon(Icons.wifi_find), label: const Text('ReefSweep-WLAN suchen')),
          if (Platform.isAndroid) OutlinedButton.icon(onPressed: requesting ? null : _openWifiSettings,
            icon: Icon(Icons.settings),
            label: const Text('Android-WLAN-Einstellungen öffnen')),
          if (Platform.isIOS) const Text('Öffne iPhone-Einstellungen → WLAN '
            'und kehre anschließend zu ReefSweep zurück.'),
          const SizedBox(height: 12),
          FilledButton.icon(onPressed: busy || requesting ? null : _probeAp,
            icon: Icon(Icons.wifi_find),
            label: const Text('Mit neuer Dreheinheit verbinden')),
          TextButton(onPressed: () => setState(() => stage = _SetupStage.choose),
            child: const Text('Zurück zur Geräteliste')),
        ],
        if (stage == _SetupStage.configure) ...[
          const Text('Offenes Geräte-WLAN. Nur in vertrauenswürdiger Umgebung einrichten.'),
          Text('2 · Heim-WLAN auswählen', style: theme.textTheme.titleLarge),
          const SizedBox(height: 8),
          Text('Erkannt: ${setupDevice?.id ?? ''}'),
          const SizedBox(height: 12),
          OutlinedButton.icon(onPressed: scanningNetworks ? null : _scanNetworks,
            icon: scanningNetworks ? const SizedBox(width: 16, height: 16,
              child: CircularProgressIndicator(strokeWidth: 2)) : Icon(Icons.refresh),
            label: Text(scanningNetworks ? 'WLANs werden gesucht' : 'WLANs suchen')),
          if (networks.isNotEmpty) DropdownButtonFormField<int>(
            key: ValueKey('${setupDevice?.id}-${networks.length}-$hiddenNetwork'),
            initialValue: hiddenNetwork || selectedNetwork == null ? null
              : !networks.contains(selectedNetwork) ? null : networks.indexOf(selectedNetwork!),
            isExpanded: true,
            decoration: const InputDecoration(labelText: '2,4-GHz-Heim-WLAN'),
            items: List<DropdownMenuItem<int>>.generate(networks.length, (i) => DropdownMenuItem<int>(
              value: i, child: Text('${networks[i].ssid}'
                '${networks[i].open ? ' · offen' : ''} (${networks[i].accessPoints} AP)'))),
            onChanged: (index) => setState(() {
              selectedNetwork = index == null ? null : networks[index];
              hiddenNetwork = false;
              wifiPassword.clear();
            }),
          ),
          SwitchListTile(contentPadding: EdgeInsets.zero,
            title: const Text('SSID manuell angeben (verstecktes WLAN)'),
            value: hiddenNetwork,
            onChanged: (v) => setState(() { hiddenNetwork = v; wifiPassword.clear(); })),
          if (hiddenNetwork) TextField(controller: manualSsid,
            decoration: const InputDecoration(labelText: 'SSID des Heim-WLANs')),
          if (hiddenNetwork || selectedNetwork?.open != true) TextField(
            key: const Key('wifi-password'), controller: wifiPassword,
            obscureText: true, enableSuggestions: false, autocorrect: false,
            decoration: const InputDecoration(labelText: 'WLAN-Passwort (mind. 8 Zeichen)')),
          const SizedBox(height: 12),
          const Text('Nur 2,4-GHz-WLANs werden unterstützt. Das Passwort wird '
            'direkt an die Dreheinheit gesendet und nicht in der App gespeichert.'),
          const SizedBox(height: 14),
          FilledButton.icon(onPressed: busy ? null : _sendCredentials,
            icon: Icon(Icons.router),
            label: const Text('Dreheinheit mit Heim-WLAN verbinden')),
          TextButton(onPressed: () => setState(() => stage = _SetupStage.connectAp),
            child: const Text('Zurück')),
        ],
        if (stage == _SetupStage.verify) ...[
          Text('3 · Verbindung prüfen und Gerät übernehmen',
            style: theme.textTheme.titleLarge),
          const SizedBox(height: 8),
          Text('Geräte-ID: ${setupDevice?.id ?? ''}'),
          const SizedBox(height: 8),
          Card(child: ListTile(
            leading: Icon(joinFailed ? Icons.error_outline :
              stationConnected == true ? Icons.check_circle_outline : Icons.wifi_find,
              color: joinFailed ? theme.colorScheme.tertiary :
                stationConnected == true ? theme.colorScheme.primary : null),
            title: Text(joinFailed ? 'Verbindung fehlgeschlagen' :
              stationConnected == true ? 'Heim-WLAN verbunden' :
                'WLAN-Verbindung wird geprüft'),
            subtitle: Text(joinMessage),
          )),
          if (joinPolling) const LinearProgressIndicator(),
          OutlinedButton.icon(
            onPressed: joinPolling ? null : _pollJoin,
            icon: Icon(Icons.refresh),
            label: const Text('Verbindungsstatus erneut prüfen')),
          const SizedBox(height: 12),
          const Text('Verbinde dein Smartphone jetzt wieder mit deinem '
            'Heim-WLAN. ReefSweep sucht nach genau dieser Dreheinheit. '
            'Andere vorhandene Einheiten bleiben unverändert.'),
          if (stationConnected == true) ListTile(
            leading: Icon(Icons.check_circle, color: theme.colorScheme.primary),
            title: const Text('ESP8266 hat Heim-WLAN verbunden'),
            subtitle: Text('Gemeldete Adresse: $stationIp')),
          if (Platform.isAndroid) OutlinedButton.icon(onPressed: _openWifiSettings,
            icon: Icon(Icons.settings),
            label: const Text('Zum Heim-WLAN wechseln')),
          if (Platform.isIOS) const Text('iPhone-Einstellungen → WLAN → Heim-WLAN'),
          const SizedBox(height: 12),
          FilledButton.icon(onPressed: checkingHome ? null : _findOnHomeNetwork,
            icon: checkingHome ? const SizedBox(width: 16, height: 16,
              child: CircularProgressIndicator(strokeWidth: 2)) : Icon(Icons.search),
            label: const Text('Dreheinheit im Heim-WLAN suchen')),
          const SizedBox(height: 10),
          TextButton(onPressed: () => setState(() {
            stage = _SetupStage.configure;
            error = null;
            joinFailed = false;
            joinMessage = '';
          }), child: const Text('Passwort korrigieren / erneut versuchen')),
          TextButton(onPressed: () => setState(() {
            stage = _SetupStage.connectAp;
            error = null;
            joinFailed = false;
          }), child: const Text('Verbindung zum Geräte-AP wiederherstellen')),
        ],
      ]),
    );
  }
}

class _ManualDeviceDialog extends StatefulWidget {
  const _ManualDeviceDialog();
  @override State<_ManualDeviceDialog> createState() => _ManualDeviceDialogState();
}

class _ManualDeviceDialogState extends State<_ManualDeviceDialog> {
  final controller = TextEditingController();
  @override void dispose() { controller.dispose(); super.dispose(); }
  @override Widget build(BuildContext context) => AlertDialog(
    title: const Text('Gerät manuell hinzufügen'),
    content: TextField(controller: controller, autofocus: true,
      keyboardType: TextInputType.url,
      decoration: const InputDecoration(labelText: 'IP oder Hostname',
        hintText: 'reefsweep-a1b2c3.local')),
    actions: [
      TextButton(onPressed: () => Navigator.pop(context), child: const Text('Abbrechen')),
      FilledButton(onPressed: () => Navigator.pop(context, controller.text.trim()),
        child: const Text('Verbinden')),
    ],
  );
}
