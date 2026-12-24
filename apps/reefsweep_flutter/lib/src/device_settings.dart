import 'dart:async';

import 'package:flutter/material.dart';
import 'app_theme.dart';

import 'app_state.dart';
import 'firmware_update_page.dart';
import 'models.dart';
import 'reef_demo.dart';
import 'calibration_page.dart';
import 'developer_options.dart';

/// Device-specific settings and diagnostics, separate from the motor controls.
/// Both demo and real devices use the same layout.
class ReefDeviceSettingsPage extends StatefulWidget {
  final ReefAppState state;
  final String deviceId;
  final ReefDemoController? demoController;
  final ReefStatus? initialStatus;

  const ReefDeviceSettingsPage({super.key, required this.state,
    required this.deviceId, this.demoController, this.initialStatus});

  @override
  State<ReefDeviceSettingsPage> createState() => _ReefDeviceSettingsPageState();
}

class _ReefDeviceSettingsPageState extends State<ReefDeviceSettingsPage> {
  ReefStatus? _status;
  bool _loading = false;
  String? _error;
  Map<String, dynamic>? _service;
  bool _developerEnabled = false;
  bool _unlockDialogShown = false;
  bool _serviceDirty = false;
  int _demoTapCount = 0;
  DateTime? _demoTapFirst;
  Future<void> _tapQueue = Future<void>.value();

  bool get _demo => widget.demoController != null;
  String get _name => _demo ? 'ReefSweep Demo' :
    widget.state.devices[widget.deviceId]?.name ?? 'ReefSweep';

  @override
  void initState() {
    super.initState();
    _status = widget.initialStatus ?? widget.demoController?.status;
    if (!_demo) unawaited(_refresh());
  }

  /// Diagnose + Service-Konfiguration werden nur beim Öffnen, nach Aktionen
  /// oder über den Refresh-Knopf gelesen – niemals auf einem Hintergrundtimer.
  Future<void> _refresh() async {
    if (!mounted || _loading) return;
    final demo = widget.demoController;
    if (demo != null) {
      setState(() => _status = demo.status);
      return;
    }
    final device = widget.state.devices[widget.deviceId];
    if (device == null) return;
    _loading = true;
    try {
      await widget.state.api.assertIdentity(device.host, widget.deviceId);
      final status = await widget.state.api.status(device.host);
      Map<String, dynamic>? service;
      if (device.serviceSupported) {
        try {
          service = await widget.state.api.service(device.host);
        } catch (_) {
          // Old API-v1 units may not have a service endpoint. Never send
          // actuator commands based on optimistic assumptions.
          service = null;
        }
      }
      if (mounted) {
        setState(() {
        _status = status;
        _service = service;
        _developerEnabled = service?['developer_enabled'] == true;
        if (!_developerEnabled) { _unlockDialogShown = false; }
        _error = null;
      });
      }
    } catch (error) {
      if (mounted) setState(() => _error = '$error');
    } finally {
      _loading = false;
    }
  }

  void _onFirmwareTap() {
    // Deliberately silent for the first nine taps; the 30-second window
    // starts with the FIRST tap and is never extended by subsequent taps.
    _tapQueue = _tapQueue.then((_) => _firmwareTap()).catchError((Object _) {});
  }

  Future<void> _firmwareTap() async {
    final device = widget.state.devices[widget.deviceId];
    final bool supported = _demo || device?.developerModeSupported == true;
    if (!mounted || !supported || _developerEnabled) return;
    if (_demo) {
      final now = DateTime.now();
      if (_demoTapFirst == null ||
          now.difference(_demoTapFirst!) > const Duration(seconds: 30)) {
        _demoTapFirst = now;
        _demoTapCount = 0;
      }
      _demoTapCount++;
      if (_demoTapCount < 10) return;
      setState(() => _developerEnabled = true);
    } else {
      try {
        await widget.state.api.assertIdentity(device!.host,widget.deviceId);
        final response = await widget.state.api.serviceCommand(device.host,'tap');
        if (!mounted) return;
        if (response['developer_enabled'] != true) return;
        setState(() { _developerEnabled = true; _service = response; });
      } catch (_) {return;}
    }
    if (!mounted || _unlockDialogShown) return;
    _unlockDialogShown = true;
    final open = await showDialog<bool>(context: context, builder: (dialogContext) =>
      AlertDialog(title: const Text('Entwicklermodus aktiviert'),
        content: const Text('Die erweiterten Einstellungen sind jetzt für dieses Gerät verfügbar.'),
        actions: [
          TextButton(onPressed: () => Navigator.pop(dialogContext,false),
            child: const Text('Schließen')),
          FilledButton(onPressed: () => Navigator.pop(dialogContext,true),
            child: const Text('Entwickleroptionen öffnen')),
        ]));
    if (open == true && mounted) await _openDeveloperOptions();
  }

  Future<void> _openDeveloperOptions() async {
    await Navigator.push<void>(context, MaterialPageRoute<void>(builder: (_) =>
      ReefDeveloperOptionsPage(state: widget.state, deviceId: widget.deviceId,
        demoController: widget.demoController)));
    if (mounted) await _refresh();
  }

  Future<void> _setAutoHome(bool value) async {
    if (_demo) {
      setState(() { _service = <String,dynamic>{...?_service, 'auto_home':value}; _serviceDirty=true; });
      return;
    }
    final device = widget.state.devices[widget.deviceId];
    if (device == null) return;
    try {
      await widget.state.api.assertIdentity(device.host, widget.deviceId);
      final response = await widget.state.api.serviceCommand(device.host,'auto_home',
        {'enabled':value?'1':'0'});
      if (mounted) setState(() { _service=response;_serviceDirty=true; });
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('Smartkalibrierung: $e')));
      }
    }
  }

  Future<void> _saveAutoHome() async {
    if (_demo) {setState(() => _serviceDirty=false);return;}
    final device = widget.state.devices[widget.deviceId];
    if (device == null) return;
    try {
      await widget.state.api.assertIdentity(device.host,widget.deviceId);
      await widget.state.api.serviceCommand(device.host,'save');
      if (mounted) setState(() => _serviceDirty=false);
    } catch(e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('Speichern fehlgeschlagen: $e')));
      }
    }
  }

  Future<void> _reference(bool cancel) async {
    if (cancel) {
      if (_demo) return;
      final d=widget.state.devices[widget.deviceId];
      if (d!=null) await widget.state.api.serviceCommand(d.host,'cancel');
      await _refresh();return;
    }
    final confirmed=await showDialog<bool>(context:context,builder:(dialogContext)=>
      AlertDialog(title: const Text('Smartkalibrierung starten?'),
        content: const Text('Der Stepper fährt gegen den mechanischen Anschlag. '
          'Nur bei geprüfter Verdrahtung, freiem Bewegungsraum und validierter '
          'StallGuard-Schwelle starten. Die Bewegung kann mechanisch schädigen.'),
        actions:[TextButton(onPressed:()=>Navigator.pop(dialogContext,false),
            child:const Text('Abbrechen')),
          FilledButton(onPressed:()=>Navigator.pop(dialogContext,true),
            child:const Text('Referenzfahrt starten'))]));
    if (confirmed!=true || !mounted) return;
    if (_demo) {
      widget.demoController!.simulateReference();
      setState(() => _status=widget.demoController!.status);
      return;
    }
    final d=widget.state.devices[widget.deviceId];
    if(d==null)return;
    try {
      await widget.state.api.assertIdentity(d.host,widget.deviceId);
      await widget.state.api.serviceCommand(d.host,'home');
      await _refresh();
    } catch(e) {
      if(mounted) ScaffoldMessenger.of(context).showSnackBar(SnackBar(content:Text('$e')));
    }
  }

  @override
  void dispose() {
    super.dispose();
  }

  Widget _detail(String title, String value, {String? note}) =>
    Padding(padding: const EdgeInsets.symmetric(vertical: 10, horizontal: 14),
      child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
        Text(title, style: Theme.of(context).textTheme.labelMedium?.copyWith(
          color: Theme.of(context).colorScheme.onSurfaceVariant)),
        const SizedBox(height: 3),
        SelectableText(value, style: Theme.of(context).textTheme.bodyLarge),
        if (note != null) Padding(padding: const EdgeInsets.only(top: 4),
          child: Text(note, style: Theme.of(context).textTheme.bodySmall)),
      ]));

  @override
  Widget build(BuildContext context) {
    final status = _status;
    final device = widget.state.devices[widget.deviceId];
    final motor = _demo ? widget.demoController!.motorKind :
      device?.motorKind ?? ReefMotorKind.unknown;
    final needsReference = _demo ? widget.demoController!.referenceRequired :
      device?.referenceRequired == true;
    final boardLabel = device?.board ?? '';
    final motorBounds = device == null || device.motorMinDeg == null ||
        device.motorMaxDeg == null ? 'Nicht gemeldet' :
        '${device.motorMinDeg!.toStringAsFixed(0)}° bis '
        '${device.motorMaxDeg!.toStringAsFixed(0)}°';
    final firmware = _demo ? ReefDemoController.firmwareBaseline :
      device?.firmware ?? 'Nicht verfügbar';
    return Scaffold(
      appBar: AppBar(title: const Text('Geräteeinstellungen'), actions: [
        IconButton(tooltip: 'Diagnose aktualisieren', onPressed: _refresh,
          icon: const Icon(Icons.refresh)),
      ]),
      body: ListView(padding: ReefUi.pagePadding, children: [
        Text(_name, style: Theme.of(context).textTheme.headlineSmall),
        const SizedBox(height: 10),
        if (_demo) const Card(child: Padding(
          padding: EdgeInsets.all(12),
          child: Text('DEMO · Alle Statuswerte sind simuliert. Es wird keine Hardware angesprochen.'),
        )),
        if (_error != null) Card(child: Padding(
          padding: const EdgeInsets.all(12),
          child: Text(_error!, style: TextStyle(color: Theme.of(context).colorScheme.error)),
        )),
        Card(child: Column(crossAxisAlignment: CrossAxisAlignment.stretch, children: [
          const ListTile(leading: Icon(Icons.info_outline),
            title: Text('Geräteinformationen')),
          _detail('Geräte-ID', _demo ? 'DEMO (kein echtes Gerät)' : widget.deviceId),
          InkWell(key: const Key('firmware-version-tap'),
            onTap: _onFirmwareTap,
            child: Padding(padding: const EdgeInsets.symmetric(
              vertical: 10, horizontal: 14),
              child: Column(crossAxisAlignment: CrossAxisAlignment.start,children:[
                Text('Firmware-Version',style:Theme.of(context).textTheme.labelMedium
                  ?.copyWith(color:Theme.of(context).colorScheme.onSurfaceVariant)),
                const SizedBox(height:3),
                Text(firmware,style:Theme.of(context).textTheme.bodyLarge),
              ]))),
          _detail('Board', _demo ? 'Demo – keine Hardware' :
            (boardLabel.isNotEmpty ? boardLabel : 'Nicht gemeldet')),
          _detail('Antriebstyp', motor.label),
          _detail('Treibergrenzen', _demo ?
              '${widget.demoController!.zones.minSafety.toStringAsFixed(0)}° bis '
              '${widget.demoController!.zones.maxSafety.toStringAsFixed(0)}° (Simulation)' :
              motorBounds),
          _detail('Positionsrückmeldung', _demo ? 'Nicht simuliert' :
            device?.feedback == true ? 'Verfügbar' : 'Nicht verfügbar'),
          if (needsReference) _detail('Referenzstatus',
            status?.referenced == true ? 'Referenziert' : 'Referenzierung erforderlich'),
          if (motor == ReefMotorKind.stepper) const Padding(
            padding: EdgeInsets.all(12),
            child: Text('TMC2209: Sensorlose Referenzierung. Ohne AS5600 nur '
              'rechnerische Schrittposition, keine gemessene Istposition. '
              'Firmware aktuell auf ±90° begrenzt.')),
          if (_demo) DropdownButtonFormField<ReefMotorKind>(
            key: ValueKey(motor),
            initialValue: motor,
            decoration: const InputDecoration(
              labelText: 'Demo-Antriebsprofil (keine echte Hardware)',
              contentPadding: EdgeInsets.all(12)),
            items: const [
              DropdownMenuItem(value: ReefMotorKind.servo, child: Text('Servo (Firmwarestand)')),
              DropdownMenuItem(value: ReefMotorKind.stepper, child: Text('Stepper (zukünftige Hardware)')),
            ],
            onChanged: (value) {
              if (value == null) {
                return;
              }
              widget.demoController!.chooseMotor(value);
              setState(() => _status = widget.demoController!.status);
            },
          ),
          if (_demo && needsReference && status?.referenced != true)
            ListTile(
              leading: const Icon(Icons.flag_outlined),
              title: const Text('Referenzfahrt simulieren'),
              subtitle: const Text('Keine reale Bewegung; nur Demo'),
              onTap: () {
                widget.demoController!.simulateReference();
                setState(() => _status = widget.demoController!.status);
              }),
          _detail('Netzwerkadresse', _demo ? 'Offline-Simulation' :
            device?.host ?? 'Unbekannt'),
        ])),
        const SizedBox(height: 12),
        Card(child: Column(crossAxisAlignment: CrossAxisAlignment.stretch, children: [
          const ListTile(leading: Icon(Icons.monitor_heart_outlined),
            title: Text('Service & Diagnose')),
          _detail('Betriebsmodus', status?.mode ?? 'Status wird geladen'),
          _detail('Bewegungszustand (Firmware-Planer)',
            status?.motionState ?? 'Nicht verfügbar',
            note: status?.mode == 'MANUAL'
              ? 'Im MANUAL-Modus bleibt der Auto-Bewegungsplaner auf STOPPED. Der manuelle Antrieb bewegt sich unabhängig davon.'
              : null),
          _detail('Motor / PWM', status == null ? 'Nicht verfügbar' :
            status.armed ? 'Aktiviert (Haltemoment möglich)' : 'Ausgeschaltet'),
          _detail('Sollposition', status == null ? 'Nicht verfügbar' :
            '${status.angle.toStringAsFixed(2)}°',
            note: status?.feedback == true ? null :
              'Keine gemessene Position – nur Sollwert.'),
          _detail('Geschwindigkeit', status == null ? 'Nicht verfügbar' :
            '${status.velocity.toStringAsFixed(2)} °/s'),
          _detail('Aktive Zone', status == null ? 'Nicht verfügbar' :
            '${status.activeZone + 1} von ${status.zoneCount}'),
          _detail('Motorfehler', status == null ? 'Nicht verfügbar' :
            status.fault ? 'Fehler gemeldet' : 'Keiner gemeldet'),
          _detail('Freier ESP-Speicher', _demo ? 'Nicht simuliert' :
            status == null ? 'Nicht verfügbar' : '${status.freeHeap} Byte'),
          if (_demo && widget.demoController!.feedRemainingMs > 0)
            _detail('Verbleibende Fütterungspause',
              '${(widget.demoController!.feedRemainingMs / 1000).ceil()} s'),
        ])),
        if (motor == ReefMotorKind.stepper &&
            (_demo || device?.smartHomingSupported == true)) ...[
          const SizedBox(height: 12),
          Card(child: Column(children: [
            const ListTile(leading: Icon(Icons.track_changes),
              title: Text('Stepper · Smartkalibrierung'),
              subtitle: Text('Referenzfahrt zum mechanischen Anschlag, ohne Encoder')),
            SwitchListTile(title: const Text('Nach Einschalten automatisch referenzieren'),
              subtitle: const Text('Unabhängig von der normalen Geschwindigkeit. '
                'Erst nach erfolgreichem Hardwaretest aktivieren.'),
              value: _service?['auto_home'] == true,
              onChanged: _setAutoHome),
            if (_serviceDirty) ListTile(
              leading: const Icon(Icons.save_outlined),
              title: const Text('Smartkalibrierung dauerhaft speichern'),
              onTap:_saveAutoHome),
            ListTile(leading:const Icon(Icons.flag_outlined),
              title:Text(_service?['referencing']==true
                ? 'Referenzfahrt abbrechen':'Smartkalibrierung jetzt starten'),
              onTap:()=>_reference(_service?['referencing']==true)),
            if (!_demo) _detail('TMC2209 UART',
              _service?['uart_ok']==true?'Verbunden':'Nicht bestätigt / getrennt'),
            if (!_demo) _detail('StallGuard SG_RESULT',
              '${_service?['sg_result'] ?? 'Nicht verfügbar'}'),
            if (!_demo) _detail('Treiberzustand',
              '${_service?['driver_state'] ?? 'Nicht verfügbar'}'),
          ])),
        ],
        const SizedBox(height: 12),
        Card(child: Column(children: [
          ListTile(
            leading: const Icon(Icons.system_update_alt_rounded),
            title: const Text('Firmware-Update'),
            subtitle: Text(_demo
              ? 'Update-Oberfläche ohne GitHub oder Motor testen'
              : 'Signiertes GitHub Release · Übertragung im lokalen WLAN'),
            trailing: const Icon(Icons.chevron_right),
            onTap: () => Navigator.push(context, MaterialPageRoute<void>(
              builder: (_) => ReefFirmwareUpdatePage(
                state: widget.state, deviceId: widget.deviceId,
                demoController: widget.demoController),
            )),
          ),
          if (_developerEnabled && (_demo ||
              device?.developerModeSupported == true)) ...[
            const Divider(height:1,indent:64),
            ListTile(key:const Key('developer-options-entry'),
              leading:const Icon(Icons.developer_mode),
              title:const Text('Entwickleroptionen'),
              subtitle:const Text('Bis zum nächsten Neustart der Dreheinheit'),
              trailing:const Icon(Icons.chevron_right),
              onTap:_openDeveloperOptions),
          ],
          const Divider(height: 1, indent: 64),
          ListTile(
            leading: const Icon(Icons.tune),
            title: const Text('Nullpunkt & Anschläge'),
            subtitle: Text(motor == ReefMotorKind.servo
              ? 'Nullpunkt (optional), Anschlag links und rechts'
              : 'Für diesen Motortyp noch nicht verfügbar'),
            enabled: motor == ReefMotorKind.servo &&
              (_demo || device?.calibrationSupported == true),
            trailing: const Icon(Icons.chevron_right),
            onTap: motor == ReefMotorKind.servo &&
              (_demo || device?.calibrationSupported == true) ? () async {
                await Navigator.push<void>(context, MaterialPageRoute<void>(
                  builder: (_) => ReefCalibrationPage(state: widget.state,
                    deviceId: widget.deviceId,
                    demoController: widget.demoController)));
                await _refresh();
              } : null,
          ),
        ])),
      ]),
    );
  }
}
