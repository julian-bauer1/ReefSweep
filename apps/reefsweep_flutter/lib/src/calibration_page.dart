import 'package:flutter/material.dart';
import 'app_theme.dart';

import 'app_state.dart';
import 'reef_demo.dart';
import 'models.dart';

/// Servo calibration uses the existing firmware /api/v1/calibration protocol.
/// Only 3 captures: optional zero, left and right mechanical stops.
/// No stepper homing here: it requires an actual driver and sensor definition.
class ReefCalibrationPage extends StatefulWidget {
  final ReefAppState state;
  final String deviceId;
  final ReefDemoController? demoController;
  const ReefCalibrationPage(
      {super.key,
      required this.state,
      required this.deviceId,
      this.demoController});

  @override
  State<ReefCalibrationPage> createState() => _ReefCalibrationPageState();
}

class _ReefCalibrationPageState extends State<ReefCalibrationPage> {
  bool active = false;
  bool busy = false;
  bool settled = false;
  bool center = false;
  bool left = false;
  bool right = false;
  double position = 0;
  double? leftCaptured;
  double? rightCaptured;
  String? issue;
  bool needsSaveRetry = false;

  // Demo values are deliberately separate from firmware's physical trim state.
  double? demoOriginalAngle;
  ReefZones? demoOriginalZones;
  String get host => widget.state.devices[widget.deviceId]!.host;
  bool get isDemo => widget.demoController != null;

  Future<void> refresh() async {
    if (busy && !isDemo) {
      return;
    }
    try {
      if (isDemo) {
        setState(() {
          position = widget.demoController!.angle;
          settled = true;
        });
      } else {
        await widget.state.api.assertIdentity(host, widget.deviceId);
        final response = await widget.state.api.get(host, 'status');
        if (!mounted) {
          return;
        }
        setState(() {
          position = (response['position_deg'] as num).toDouble();
          settled = response['calibration_settled'] == true;
        });
      }
    } catch (e) {
      if (mounted) {
        setState(() => issue = '$e');
      }
    }
  }

  Future<void> execute(String command, {double? delta}) async {
    if (busy) {
      return;
    }
    setState(() {
      busy = true;
      issue = null;
    });
    try {
      if (isDemo) {
        _demoCommand(command, delta);
      } else {
        await widget.state.api.assertIdentity(host, widget.deviceId);
        if (command != 'persist') {
          await widget.state.api.calibration(host, command, delta: delta);
        }
        if (command == 'finish') {
          // Finish changes the controller out of CALIBRATION immediately.
          // Even when EEPROM save later fails, abort is no longer valid.
          if (mounted) {
            setState(() {
              active = false;
              needsSaveRetry = true;
            });
          }
        }
        if (command == 'finish' || command == 'persist') {
          await widget.state.api.save(host);
          var saved = false;
          for (var poll = 0; poll < 20; poll++) {
            await Future<void>.delayed(const Duration(milliseconds: 250));
            await widget.state.api.assertIdentity(host, widget.deviceId);
            final state = await widget.state.api.get(host, 'status');
            if (state['save_failed'] == true) {
              throw StateError('Speichern im Gerät fehlgeschlagen');
            }
            if (state['save_pending'] == false) {
              saved = true;
              break;
            }
          }
          if (!saved) {
            throw StateError('Speichern nicht bestätigt; erneut prüfen');
          }
        }
      }
      if (!mounted) {
        return;
      }
      setState(() {
        if (command == 'begin') {
          active = true;
          center = false;
          left = false;
          right = false;
          leftCaptured = null;
          rightCaptured = null;
        } else if (command == 'abort' || command == 'finish') {
          active = false;
          needsSaveRetry = false;
        } else if (command == 'persist') {
          needsSaveRetry = false;
        } else if (command == 'center') {
          center = true;
        } else if (command == 'left') {
          left = true;
          leftCaptured = position;
        } else if (command == 'right') {
          right = true;
          rightCaptured = position;
        }
      });
    } catch (e) {
      if (mounted) {
        setState(() => issue = '$e');
      }
    } finally {
      if (mounted) {
        setState(() => busy = false);
        await refresh();
      }
    }
  }

  void _demoCommand(String command, double? delta) {
    final demo = widget.demoController!;
    switch (command) {
      case 'begin':
        if (demo.motorKind != ReefMotorKind.servo) {
          throw StateError('Nur Servo-Kalibrierung wird simuliert');
        }
        demoOriginalAngle = demo.angle;
        demoOriginalZones = demo.zones;
        demo.action('stop');
        demo.armed = true;
        demo.mode = 'CALIBRATION';
        return;
      case 'jog':
        if (!active ||
            delta == null ||
            delta.abs() < .01 ||
            delta.abs() > 2 ||
            demo.angle + delta < demo.zones.minSafety ||
            demo.angle + delta > demo.zones.maxSafety) {
          throw StateError('Ungültiger Kalibrierschritt');
        }
        demo.angle += delta;
        return;
      case 'center':
        if (!active || demo.angle.abs() > 8 || left || right) {
          throw StateError(
              'Nullpunkt nur vor den Anschlägen und innerhalb ±8°');
        }
        demo.angle = 0;
        return;
      case 'left':
        if (!active || demo.angle >= -1) {
          throw StateError('Linken Anschlag links von 0° erfassen');
        }
        return;
      case 'right':
        if (!active || demo.angle <= 1) {
          throw StateError('Rechten Anschlag rechts von 0° erfassen');
        }
        return;
      case 'finish':
        if (!active ||
            !left ||
            !right ||
            leftCaptured == null ||
            rightCaptured == null ||
            leftCaptured! + 1 >= rightCaptured! ||
            demo.angle < leftCaptured! ||
            demo.angle > rightCaptured!) {
          throw StateError(
              'Links und rechts erfassen; Position muss innerhalb liegen');
        }
        demo.finishProfileCalibration(ReefZones(
            left: leftCaptured!,
            right: rightCaptured!,
            count: 1,
            boundaries: const [],
            speeds: const [12],
            pauses: const [],
            minSafety: leftCaptured!,
            maxSafety: rightCaptured!));
        demo.mode = 'STOPPED';
        demo.autostart = false;
        return;
      case 'abort':
        if (demoOriginalZones != null) {
          demo.zones = demoOriginalZones!;
        }
        if (demoOriginalAngle != null) {
          demo.angle = demoOriginalAngle!;
        }
        demo.action('off');
        return;
      default:
        throw StateError('Unbekannter Schritt');
    }
  }

  Future<void> begin() async {
    final ok = await showDialog<bool>(
        context: context,
        builder: (context) => AlertDialog(
                title: const Text('Servo-Kalibrierung starten?'),
                content: const Text(
                    'Der Servo wird aktiviert und kann Haltemoment erzeugen. '
                    'Mechanik freihalten. Nur in kleinen Schritten bewegen. '
                    'Der Nullpunkt ist optional, die Anschläge links und rechts sind erforderlich.'),
                actions: [
                  TextButton(
                      onPressed: () => Navigator.pop(context, false),
                      child: const Text('Abbrechen')),
                  FilledButton(
                      onPressed: () => Navigator.pop(context, true),
                      child: const Text('Starten')),
                ]));
    if (ok == true && mounted) {
      await execute('begin');
    }
  }

  @override
  Widget build(BuildContext context) => PopScope(
      canPop: !active && !busy,
      onPopInvokedWithResult: (didPop, result) {
        if (!didPop && mounted && active) {
          ScaffoldMessenger.of(context).showSnackBar(const SnackBar(
              content:
                  Text('Kalibrierung zuerst abschließen oder abbrechen.')));
        }
      },
      child: Scaffold(
        appBar: AppBar(title: const Text('Nullpunkt & Anschläge')),
        body: ListView(padding: ReefUi.pagePadding, children: [
          if (isDemo)
            const Card(
                child: Padding(
                    padding: EdgeInsets.all(12),
                    child: Text(
                        'DEMO · Nur Winkel und Ablauf simuliert; keine echte Motoransteuerung.'))),
          Card(
              child: Padding(
                  padding: const EdgeInsets.all(16),
                  child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text(
                            'Aktuelle Sollposition: ${position.toStringAsFixed(1)}°',
                            style: Theme.of(context).textTheme.titleMedium),
                        Text(settled
                            ? 'Position bereit'
                            : 'Bewegung läuft / Status prüfen'),
                        const SizedBox(height: 8),
                        const Text(
                            '1. Optional Nullpunkt bei 0° erfassen (max. ±8°).'),
                        const Text(
                            '2. Linken Anschlag bei negativem Winkel erfassen.'),
                        const Text(
                            '3. Rechten Anschlag bei positivem Winkel erfassen.'),
                        const Text(
                            '4. Speichern. Es wird nur ein zusammenhängender Bereich verwendet.'),
                      ]))),
          const SizedBox(height: 10),
          if (!active && !needsSaveRetry)
            FilledButton(
                onPressed: busy ? null : begin,
                child: const Text('Kalibrierung beginnen')),
          if (needsSaveRetry)
            FilledButton.icon(
                onPressed: busy ? null : () => execute('persist'),
                icon: const Icon(Icons.save_outlined),
                label: const Text('Speichern erneut prüfen')),
          if (active) ...[
            Card(
                child: Padding(
                    padding: const EdgeInsets.all(12),
                    child: Column(children: [
                      const Text('Feinpositionierung (max. 2° pro Schritt)'),
                      Wrap(
                          alignment: WrapAlignment.center,
                          spacing: 8,
                          children: [
                            for (final step in [-2.0, -1.0, 1.0, 2.0])
                              OutlinedButton(
                                  onPressed: busy
                                      ? null
                                      : () => execute('jog', delta: step),
                                  child: Text(
                                      '${step > 0 ? '+' : ''}${step.toStringAsFixed(0)}°')),
                          ]),
                      OutlinedButton.icon(
                          onPressed: busy ? null : refresh,
                          icon: const Icon(Icons.refresh),
                          label: const Text('Position prüfen')),
                    ]))),
            ListTile(
                title: const Text('Nullpunkt erfassen (optional)'),
                subtitle: Text(
                    center ? 'Erfasst' : 'Vor links/rechts; nur innerhalb ±8°'),
                trailing: Icon(
                    center ? Icons.check_circle : Icons.radio_button_unchecked),
                onTap: busy || !settled || center || left || right
                    ? null
                    : () => execute('center')),
            ListTile(
                title: const Text('Linken Anschlag erfassen'),
                subtitle: Text(left
                    ? '${leftCaptured?.toStringAsFixed(1)}°'
                    : 'Winkel kleiner als −1°'),
                trailing: Icon(
                    left ? Icons.check_circle : Icons.radio_button_unchecked),
                onTap: busy || !settled ? null : () => execute('left')),
            ListTile(
                title: const Text('Rechten Anschlag erfassen'),
                subtitle: Text(right
                    ? '${rightCaptured?.toStringAsFixed(1)}°'
                    : 'Winkel größer als +1°'),
                trailing: Icon(
                    right ? Icons.check_circle : Icons.radio_button_unchecked),
                onTap: busy || !settled ? null : () => execute('right')),
            const SizedBox(height: 12),
            FilledButton.icon(
                onPressed: busy ||
                        !settled ||
                        !left ||
                        !right ||
                        position < (leftCaptured ?? double.infinity) ||
                        position > (rightCaptured ?? double.negativeInfinity)
                    ? null
                    : () => execute('finish'),
                icon: const Icon(Icons.save),
                label: const Text('Grenzen übernehmen und speichern')),
            const SizedBox(height: 8),
            OutlinedButton.icon(
                onPressed: busy ? null : () => execute('abort'),
                icon: const Icon(Icons.cancel_outlined),
                label: const Text('Kalibrierung abbrechen (Motor AUS)')),
          ],
          if (issue != null)
            Padding(
                padding: const EdgeInsets.all(12),
                child: Text(issue!,
                    style: TextStyle(color: Theme.of(context).colorScheme.tertiary))),
        ]),
      ));
}
