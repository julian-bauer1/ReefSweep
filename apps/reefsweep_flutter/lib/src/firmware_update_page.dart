import 'dart:async';
import 'package:flutter/material.dart';
import 'app_theme.dart';
import 'package:http/http.dart' as http;
import 'app_state.dart';
import 'firmware_update_service.dart';
import 'reef_demo.dart';
import 'models.dart';

class ReefFirmwareUpdatePage extends StatefulWidget {
  final ReefAppState state;
  final String deviceId;
  /// Optional dependencies allow widget tests to run without GitHub or hardware.
  final http.Client? httpClient;
  final ReefFirmwareRepository? releaseRepository;
  /// Offline simulation: no GitHub queries, firmware upload, or motor hardware.
  final ReefDemoController? demoController;
  const ReefFirmwareUpdatePage({super.key, required this.state,
    required this.deviceId, this.httpClient, this.releaseRepository,
    this.demoController});

  @override State<ReefFirmwareUpdatePage> createState() => _ReefFirmwareUpdatePageState();
}

class _ReefFirmwareUpdatePageState extends State<ReefFirmwareUpdatePage> {
  late final http.Client client = widget.httpClient ?? http.Client();
  late final ReefFirmwareRepository repository =
    widget.releaseRepository ?? ReefFirmwareRepository(client);
  late final ReefFirmwareUploader updater = ReefFirmwareUploader(client, widget.state.api);
  ReefFirmwareInfo? installed;
  ReefFirmwareRelease? available;
  bool busy = false;
  String? problem;
  String message = '';
  String _demoVersion = ReefDemoController.firmwareBaseline;

  String? get host => widget.state.devices[widget.deviceId]?.host;

  @override void initState() {
    super.initState();
    if (widget.demoController != null) {
      _setDemoRelease();
    } else {
      unawaited(_check());
    }
  }

  @override void dispose() {
    if (widget.httpClient == null) client.close();
    super.dispose();
  }

  void _setDemoRelease() {
    // A future stepper profile is only a UI prototype; never pretend the
    // currently available ESP8266 servo firmware is compatible with it.
    if (widget.demoController?.motorKind == ReefMotorKind.stepper) {
      installed = ReefFirmwareInfo(
        board: 'stepper-demo-only', version: _demoVersion,
        signingKeyInstalled: false, ready: false,
        blockedReason: 'Stepper-Firmware noch nicht implementiert',
        maxUploadBytes: 0, unlockRemainingMs: 0,
      );
      available = null;
      message = 'DEMO: Für das Stepper-Profil existiert noch kein Firmware-Release.';
      return;
    }
    installed = ReefFirmwareInfo(
      board: 'esp8266-d1-mini', version: _demoVersion,
      signingKeyInstalled: true, ready: true, blockedReason: '',
      maxUploadBytes: 1048576, unlockRemainingMs: 300000,
    );
    available = ReefFirmwareRelease(
      board: 'esp8266-d1-mini', version: '0.6.5',
      asset: 'reefsweep-d1-mini-v0.6.5-signed.bin', size: 409600,
      checksum: '0' * 64,
      downloadUrl: Uri.https('example.invalid', '/demo/firmware'),
    );
    message = reefIsNewerVersion(_demoVersion, '0.6.5')
        ? 'DEMO: Beispiel-Update verfügbar (kein echtes GitHub-Release).'
        : 'DEMO: Beispiel-Firmware ist bereits aktuell.';
  }

  Future<void> _check() async {
    if (widget.demoController != null) {
      if (mounted) setState(_setDemoRelease);
      return;
    }
    final endpoint = host;
    if (endpoint == null || busy) return;
    setState(() { busy = true; problem = null; message = 'Prüfe Firmware und GitHub-Releases ...'; });
    try {
      await widget.state.api.assertIdentity(endpoint, widget.deviceId);
      final info = await updater.info(endpoint);
      if (mounted) setState(() => installed = info);
      if (!info.signingKeyInstalled) {
        throw const ReefFirmwareUiError('Auf diesem Gerät ist noch kein OTA-Prüfschlüssel eingerichtet. '
          'Zuerst einmalig per USB die signaturprüfende Firmware flashen.');
      }
      final release = await repository.latest(info.board);
      if (!mounted) return;
      setState(() {
        installed = info;
        available = release;
        message = reefIsNewerVersion(info.version, release.version)
          ? 'Ein signiertes Firmware-Update ist verfügbar.' : 'Firmware ist auf dem aktuellen Stand.';
      });
    } catch (e) {
      if (mounted) setState(() => problem = '$e');
    } finally {
      if (mounted) setState(() => busy = false);
    }
  }

  String _otaBlockMessage(String reason) {
    switch (reason) {
      case 'serial_unlock_required':
        return 'Motor AUS best\u00e4tigt. Bitte am USB-Seriell-Anschluss "ota" '
          'eingeben (5 Minuten Freigabe) und dann das Update erneut starten.';
      case 'setup_ap_active':
        return 'Einrichtungs-Access-Point ist noch aktiv. Zuerst die '
          'Heim-WLAN-Einrichtung abschlie\u00dfen und AP schlie\u00dfen.';
      case 'home_wifi_required':
        return 'Dreheinheit muss mit dem Heim-WLAN verbunden sein.';
      case 'motor_must_be_off':
        return 'Motor ist nicht sicher ausgeschaltet. Update nicht gestartet.';
      case 'settings_save_pending':
        return 'Warte auf das dauerhafte Speichern der Einstellungen; '
          'Update bitte danach erneut starten.';
      case 'settings_save_failed':
        return 'Einstellungen konnten nicht gespeichert werden. '
          'Update nicht starten.';
      case 'signature_verifier_not_provisioned':
        return 'Der OTA-Pr\u00fcfschl\u00fcssel fehlt auf dieser Dreheinheit.';
      case 'insufficient_flash_space':
        return 'Nicht gen\u00fcgend freier Flash-Speicher f\u00fcr OTA vorhanden.';
      default:
        return 'Die Firmware verweigert das Update: $reason';
    }
  }

  Future<bool> _confirmUpdate({required bool motorNeedsOff,
    required String name, required String fromVersion,
    required String toVersion}) async {
    final demo = widget.demoController != null;
    final choice = await showDialog<bool>(
      context: context, barrierDismissible: false,
      builder: (dialogContext) => AlertDialog(
        scrollable: true,
        title: Text(motorNeedsOff
          ? 'Motor für das Update ausschalten?'
          : 'Signiertes Firmware-Update starten?'),
        content: Text(motorNeedsOff
          ? 'Der Motor der Dreheinheit "$name" ist noch aktiviert.\n\n'
            'Mit OK wird der Motor ausgeschaltet und der automatische '
            'Wiederanlauf deaktiviert. ReefSweep prüft anschließend '
            'den sicheren Zustand.\n\n'
            'Achtung: Motor AUS entfernt das Haltemoment.\n\n'
            '${demo ? "DEMO: nur simulierte Motorbefehle.\n\n" : ""}'
            'Abbrechen: Kein Motorbefehl und kein Update.'
          : 'Gerät: $name\n$fromVersion → $toVersion\n\n'
            '${demo ? "DEMO: Es erfolgt kein Download und kein Flash-Vorgang." : "Motor ist bereits AUS. USB-Seriell muss mit ota freigegeben sein. Strom und WLAN nicht unterbrechen."}'),
        actions: [
          TextButton(onPressed: () => Navigator.pop(dialogContext, false),
            child: const Text('Abbrechen')),
          FilledButton(onPressed: () => Navigator.pop(dialogContext, true),
            child: Text(motorNeedsOff ? 'OK' : 'Update starten')),
        ],
      ),
    );
    return choice == true;
  }

  Future<void> _simulateUpdate() async {
    final demo = widget.demoController;
    final release = available;
    if (demo == null || release == null || busy ||
        !reefIsNewerVersion(_demoVersion, release.version)) {
      return;
    }
    setState(() { busy = true; problem = null;
      message = 'DEMO: Prüfe Motorzustand ...'; });
    try {
      final motorNeedsOff = !demo.isOff;
      final confirmed = await _confirmUpdate(
        motorNeedsOff: motorNeedsOff, name: 'ReefSweep Demo',
        fromVersion: _demoVersion, toVersion: release.version);
      if (!mounted) return;
      if (!confirmed) {
        setState(() => message = 'DEMO: Update abgebrochen. Motor unverändert.');
        return;
      }
      if (motorNeedsOff) demo.action('off');
      if (!demo.isOff) {
        throw const ReefFirmwareUiError('DEMO: Motor ist nicht sicher AUS.');
      }
      setState(() => message = 'DEMO: Motor AUS bestätigt; simuliere Dateiübertragung und Neustart ...');
      await Future<void>.delayed(const Duration(milliseconds: 350));
      if (!mounted) return;
      setState(() {
        _demoVersion = release.version;
        _setDemoRelease();
        message = 'DEMO: Update-Ablauf erfolgreich durchgespielt. '
          'Keine Firmware wurde heruntergeladen oder installiert.';
      });
    } catch (error) {
      if (mounted) setState(() => problem = '$error');
    } finally {
      if (mounted) setState(() => busy = false);
    }
  }

  Future<void> _update() async {
    if (widget.demoController != null) {
      await _simulateUpdate();
      return;
    }
    final endpoint = host;
    final release = available;
    final current = installed;
    if (endpoint == null || release == null || current == null || busy ||
        !reefIsNewerVersion(current.version, release.version)) {
      return;
    }

    setState(() { busy = true; problem = null;
      message = 'Pr\u00fcfe Motorzustand und Ger\u00e4teidentit\u00e4t ...'; });
    try {
      await widget.state.api.assertIdentity(endpoint, widget.deviceId);
      final motor = await updater.motorState(endpoint);
      if (motor.saveFailed) {
        throw const ReefFirmwareUiError('Einstellungen konnten nicht gespeichert '
          'werden. Firmware-Update gesperrt.');
      }
      if (!mounted) return;
      final motorNeedsOff = !motor.isOff;
      final confirmed = await _confirmUpdate(
        motorNeedsOff: motorNeedsOff,
        name: widget.state.devices[widget.deviceId]?.name ?? widget.deviceId,
        fromVersion: current.version, toVersion: release.version,
      );
      if (confirmed != true || !mounted) {
        if (mounted) {
          setState(() => message =
            'Firmware-Update abgebrochen. Motorzustand unver\u00e4ndert.');
        }
        return;
      }

      if (motorNeedsOff && mounted) {
        setState(() => message =
          'Schalte Motor AUS und warte auf gespeicherte Einstellungen ...');
      }
      await updater.ensureMotorOff(endpoint, widget.deviceId,
        allowShutdown: motorNeedsOff);
      if (!mounted) return;
      setState(() => message = 'Motor AUS best\u00e4tigt. Pr\u00fcfe OTA-Freigabe ...');

      // Re-read firmware-side gate. Do not download or upload when USB unlock,
      // AP handover, flash save or other safety conditions are incomplete.
      final readiness = await updater.info(endpoint);
      if (readiness.board != release.board || !readiness.signingKeyInstalled) {
        throw const ReefFirmwareUiError('Board oder OTA-Pr\u00fcfschl\u00fcssel nicht kompatibel.');
      }
      if (!readiness.ready) {
        throw ReefFirmwareUiError(_otaBlockMessage(readiness.blockedReason));
      }
      if (!mounted) return;
      setState(() => message = 'Lade signierte Firmware von GitHub ...');
      final bytes = await repository.downloadVerified(release);
      if (bytes.length > readiness.maxUploadBytes) {
        throw const ReefFirmwareUiError('Firmware \u00fcberschreitet den freien OTA-Flashbereich');
      }
      if (mounted) {
        setState(() => message =
          'Firmware gepr\u00fcft. \u00dcbertrage per WLAN an die Dreheinheit ...');
      }
      await updater.upload(endpoint, widget.deviceId, release, bytes);
      if (mounted) {
        setState(() => message =
          'Firmware \u00fcbertragen. Warte auf Neustart und Versionspr\u00fcfung ...');
      }
      final success = await updater.confirmRestart(endpoint, widget.deviceId, release.version);
      if (!mounted) return;
      if (success) {
        setState(() {
          message = 'Update erfolgreich: ${release.version}. Die Ger\u00e4te-ID stimmt \u00fcberein.';
          installed = null; available = null;
        });
        unawaited(widget.state.refresh());
      } else {
        setState(() => problem = 'Update konnte nach dem Neustart nicht best\u00e4tigt werden. '
          'Ger\u00e4t und WLAN-Verbindung pr\u00fcfen; nicht einfach erneut flashen.');
      }
    } catch (e) {
      if (mounted) setState(() => problem = '$e');
    } finally {
      if (mounted) setState(() => busy = false);
    }
  }

  @override Widget build(BuildContext context) {
    final i = installed;
    final r = available;
    final demoMode = widget.demoController != null;
    final updateFound = i != null && r != null && reefIsNewerVersion(i.version, r.version);
    return Scaffold(
      appBar: AppBar(title: const Text('Firmware aktualisieren')),
      body: ListView(padding: ReefUi.pagePadding, children: [
        Card(child: Padding(padding: ReefUi.cardInsets, child: Column(
          crossAxisAlignment: CrossAxisAlignment.start, children: [
            Text(demoMode ? 'DEMO · signierter Update-Ablauf' : 'GitHub Releases · signierte Firmware',
              style: TextStyle(fontSize: 17, fontWeight: FontWeight.bold)),
            const SizedBox(height: 9),
            Text('Installiert: ${i?.version ?? '–'}'),
            Text('Verfügbar: ${r?.version ?? '–'}'),
            Text('Board: ${i?.board ?? '–'}'),
            const SizedBox(height: 12),
            Text(message),
            if (busy) const Padding(padding: EdgeInsets.only(top: 12),
              child: LinearProgressIndicator()),
            if (problem != null) Padding(padding: const EdgeInsets.only(top: 12),
              child: Text(problem!, style: TextStyle(color: Theme.of(context).colorScheme.error))),
          ],
        ))),
        const SizedBox(height: 12),
        if (demoMode) const Card(child: Padding(
          padding: EdgeInsets.all(16),
          child: Text('DEMO-MODUS: Versionsnummern sind Beispiele. Es wird weder GitHub kontaktiert noch Firmware heruntergeladen oder ein echter Motor gesteuert.'),
        )),
        if (!demoMode) const Card(child: Padding(padding: ReefUi.cardInsets, child: Text(
          'Sicherheitsablauf:\n'
          '1. App und Dreheinheit im selben Heim-WLAN.\n'
          '2. Wenn der Motor aktiv ist: Motor-AUS-Dialog mit OK best\u00e4tigen.\n'
          '3. Gerät mit USB verbinden und seriell „ota“ eingeben (5 Minuten Freigabe).\n'
          '4. Firmware übertragen; RSA-Signaturprüfung erfolgt auf dem ESP8266.\n'
          '5. Neustart und Versionsprüfung abwarten.'))),
        const SizedBox(height: 12),
        FilledButton.icon(onPressed: busy || !updateFound ? null : _update,
          icon: const Icon(Icons.system_update_alt),
          label: Text(demoMode ? 'Demo-Update durchspielen' : 'Firmware-Update starten')),
        const SizedBox(height: 8),
        TextButton.icon(onPressed: busy ? null : _check,
          icon: const Icon(Icons.refresh), label: const Text('Erneut prüfen')),
        const SizedBox(height: 12),
        if (!demoMode) Text('Der ESP8266 lädt nichts direkt aus dem Internet. '
          'ReefSweep lädt die Datei über HTTPS und sendet sie lokal. '
          'Ein Update über Mobilfunk/Cloud ist nicht vorgesehen.',
          style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant, fontSize: 12)),
      ]),
    );
  }
}

class ReefFirmwareUiError implements Exception {
  final String message;
  const ReefFirmwareUiError(this.message);
  @override String toString() => message;
}
