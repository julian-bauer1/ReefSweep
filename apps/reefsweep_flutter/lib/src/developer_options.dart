import 'package:flutter/material.dart';
import 'app_theme.dart';

import 'app_state.dart';
import 'models.dart';
import 'reef_demo.dart';
import 'profiles_page.dart';

/// Diagnostic-only entrance. This is not an authorization boundary: the
/// prototype's local HTTP transport currently has no authentication.
/// The firmware independently validates all motor parameters and limits.
class ReefDeveloperOptionsPage extends StatefulWidget {
  final ReefAppState state;
  final String deviceId;
  final ReefDemoController? demoController;

  const ReefDeveloperOptionsPage(
      {super.key,
      required this.state,
      required this.deviceId,
      this.demoController});

  @override
  State<ReefDeveloperOptionsPage> createState() =>
      _ReefDeveloperOptionsPageState();
}

class _ReefDeveloperOptionsPageState extends State<ReefDeveloperOptionsPage> {
  final Map<String, TextEditingController> _fields = {};
  bool _busy = false;
  String? _message;
  int _direction = -1;
  bool _allowed = false;
  Map<String, dynamic> _service = {};

  static const stepperFields = <String, String>{
    'home_pps': 'Homing-Schrittfrequenz (250–6400 STEP/s)',
    'motor_current_ma': 'Motorstrom RMS (100–650 mA)',
    'steps_per_rev': 'Schritte je Abtriebsumdrehung (200–30000)',
    'home_max_steps': 'Maximaler Referenzweg (100–8000 Schritte)',
    'sg_threshold': 'StallGuard4-Schwelle (1–255)',
    'travel_deg': 'Mechanischer Verfahrwinkel (90–360°)',
  };

  @override
  void initState() {
    super.initState();
    for (final key in [...stepperFields.keys, 'accel', 'dwell']) {
      _fields[key] = TextEditingController();
    }
    _load();
  }

  @override
  void dispose() {
    for (final controller in _fields.values) {
      controller.dispose();
    }
    super.dispose();
  }

  ReefDevice? get _device => widget.state.devices[widget.deviceId];
  bool get _demo => widget.demoController != null;
  bool get _profileMotion =>
      !_stepper && (_demo || _device?.profilesSupported == true);
  bool get _stepper => _demo
      ? widget.demoController!.motorKind == ReefMotorKind.stepper
      : _device?.motorKind == ReefMotorKind.stepper;

  String get _travelRangeLabel {
    final travel = int.tryParse(_fields['travel_deg']?.text ?? '') ??
        (_service['travel_deg'] as num?)?.toInt() ??
        180;
    if (_service['home_free']==true && travel==325) return 'Mechanik 325° · Arbeitsbereich ±157,5°';
    return 'Verfahrbereich: ±${(travel / 2).toStringAsFixed(1)}°';
  }

  Future<void> _load() async {
    if (_demo) {
      _service = {
        'home_pps': 3200,
        'motor_current_ma': 300,
        'steps_per_rev': 3200,
        'home_max_steps': 2400,
        'sg_threshold': 5,
        'travel_deg': 270,
        'home_direction': -1,
        'developer_enabled': true,
      };
      _fields['accel']!.text = '40';
      _fields['dwell']!.text = '500';
      for (final key in stepperFields.keys) {
        _fields[key]!.text = '${_service[key]}';
      }
      if (mounted) setState(() => _allowed = true);
      return;
    }
    final d = _device;
    if (d == null || d.developerModeSupported != true) return;
    try {
      await widget.state.api.assertIdentity(d.host, widget.deviceId);
      final service = await widget.state.api.service(d.host);
      if (service['developer_enabled'] != true) {
        if (mounted) setState(() => _message = 'Entwicklermodus nicht aktiv.');
        return;
      }
      final status = await widget.state.api.get(d.host, 'status');
      final cfg = status['config'];
      if (cfg is Map<String, dynamic>) {
        _fields['accel']!.text = '${cfg['accel_deg_s2'] ?? 40}';
        _fields['dwell']!.text = '${cfg['dwell_ms'] ?? 500}';
      }
      for (final key in stepperFields.keys) {
        _fields[key]!.text = '${service[key] ?? ''}';
      }
      _direction = (service['home_direction'] as num?)?.toInt() ?? -1;
      if (mounted) {
        setState(() {
          _service = service;
          _allowed = true;
        });
      }
    } catch (error) {
      if (mounted) {
        setState(() => _message = 'Service-API nicht verfügbar: $error');
      }
    }
  }

  Future<void> _apply() async {
    if (!_allowed || _busy) return;
    setState(() => _busy = true);
    try {
      if (_stepper) {
        final values = <String, String>{
          for (final key in stepperFields.keys) key: _fields[key]!.text.trim(),
          'home_direction': '$_direction',
        };
        for (final key in stepperFields.keys) {
          if (int.tryParse(values[key]!) == null) {
            throw const FormatException('Nur ganze Zahlen zulässig');
          }
        }
        if (!_demo) {
          final d = _device!;
          await widget.state.api.assertIdentity(d.host, widget.deviceId);
          _service =
              await widget.state.api.serviceCommand(d.host, 'apply', values);
        }
      } else {
        final accel = double.tryParse(_fields['accel']!.text.trim());
        final dwell = int.tryParse(_fields['dwell']!.text.trim());
        if (accel == null || !accel.isFinite || dwell == null) {
          throw const FormatException('Beschleunigung und Haltezeit ungültig');
        }
        if (!_demo) {
          final d = _device!;
          await widget.state.api.assertIdentity(d.host, widget.deviceId);
          await widget.state.api.post(d.host, 'config', {
            'accel': '$accel',
            'dwell': '$dwell',
          });
        }
      }
      if (mounted) {
        setState(() =>
            _message = 'Im RAM übernommen. Noch nicht dauerhaft gespeichert.');
      }
    } catch (error) {
      if (mounted) {
        setState(() => _message = 'Übernehmen fehlgeschlagen: $error');
      }
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  Future<void> _save() async {
    if (!_allowed || _busy) return;
    setState(() => _busy = true);
    try {
      if (!_demo) {
        final d = _device!;
        await widget.state.api.assertIdentity(d.host, widget.deviceId);
        if (_stepper) {
          await widget.state.api.serviceCommand(d.host, 'save');
        } else {
          await widget.state.api.save(d.host);
        }
      }
      if (mounted) {
        setState(() => _message = _demo
            ? 'Demo: keine Hardware und kein Flashzugriff.'
            : 'Speicherung angefordert. Werte bleiben nach Neustart erhalten.');
      }
    } catch (error) {
      if (mounted) {
        setState(() => _message = 'Speichern fehlgeschlagen: $error');
      }
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
        appBar: AppBar(title: const Text('Entwickleroptionen')),
        body: ListView(padding: ReefUi.pagePadding, children: [
          const Text(
              'Nur für Inbetriebnahme und Diagnose. Änderungen an Strom, '
              'StallGuard oder Referenzparametern können die Mechanik beschädigen. '
              'Der Entwicklermodus ist keine Sicherheitsauthentifizierung.'),
          const SizedBox(height: 16),
          if (_stepper) ...[
            const Text('TMC2209 · Treiberparameter',
                style: TextStyle(fontWeight: FontWeight.bold)),
            const SizedBox(height: 12),
            for (final field in stepperFields.entries)
              Padding(
                  padding: const EdgeInsets.only(bottom: 12),
                  child: TextField(
                      controller: _fields[field.key],
                      readOnly: _service['home_free']==true && field.key!='travel_deg',
                      keyboardType: TextInputType.number,
                      onChanged: field.key == 'travel_deg'
                          ? (_) => setState(() {})
                          : null,
                      decoration: InputDecoration(
                          labelText: _service['home_free']==true && field.key=='travel_deg'
                              ? 'Bereich 90–315° oder V5.2 mit 325°' : field.value,
                          border: const OutlineInputBorder()))),
            DropdownButtonFormField<int>(
                initialValue: _direction,
                decoration:
                    const InputDecoration(labelText: 'Referenzrichtung'),
                items: const [
                  DropdownMenuItem(value: -1, child: Text('Links (-1)')),
                  DropdownMenuItem(value: 1, child: Text('Rechts (+1)')),
                ],
                onChanged: _service['home_free']==true ? null : (v) {
                  if (v != null) setState(() => _direction = v);
                }),
            const SizedBox(height: 10),
            Text(
                'Treiber: ${_service['driver_state'] ?? 'Noch nicht verbunden'}'),
            Text('StallGuard-Rohwert: ${_service['sg_result'] ?? '-'}'),
            Text(_travelRangeLabel),
          ] else if (_profileMotion) ...[
            const Text(
                'Beschleunigung und Endlagenpause werden je Drehprofil eingestellt.'),
            const SizedBox(height: 12),
            FilledButton.icon(
                onPressed: () => Navigator.push<void>(
                    context,
                    MaterialPageRoute(
                        builder: (_) => ReefProfilesPage(
                            state: widget.state,
                            deviceId: widget.deviceId,
                            demoController: widget.demoController))),
                icon: const Icon(Icons.tune),
                label: const Text('Drehprofile bearbeiten')),
          ] else ...[
            const Text('Servo · Bewegungsparameter',
                style: TextStyle(fontWeight: FontWeight.bold)),
            const SizedBox(height: 12),
            TextField(
                controller: _fields['accel'],
                keyboardType:
                    const TextInputType.numberWithOptions(decimal: true),
                decoration: const InputDecoration(
                    labelText: 'Beschleunigung (°/s²)',
                    border: OutlineInputBorder())),
            const SizedBox(height: 12),
            TextField(
                controller: _fields['dwell'],
                keyboardType: TextInputType.number,
                decoration: const InputDecoration(
                    labelText: 'Haltezeit am Anschlag (ms)',
                    border: OutlineInputBorder())),
            const SizedBox(height: 12),
            const Text('Servo-PWM 1000–2000 µs und ±90° bleiben feste '
                'Hardware-Sicherheitsgrenzen.'),
          ],
          const SizedBox(height: 16),
          if (!_profileMotion)
            FilledButton.icon(
                onPressed: !_allowed || _busy ? null : _apply,
                icon: const Icon(Icons.tune),
                label: const Text('Übernehmen (nur RAM)')),
          const SizedBox(height: 8),
          if (!_profileMotion)
            OutlinedButton.icon(
                onPressed: !_allowed || _busy ? null : _save,
                icon: const Icon(Icons.save_outlined),
                label: const Text('Dauerhaft speichern')),
          if (_message != null)
            Padding(padding: const EdgeInsets.all(12), child: Text(_message!)),
        ]));
  }
}
