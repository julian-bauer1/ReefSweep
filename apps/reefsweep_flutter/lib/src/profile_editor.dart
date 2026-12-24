import 'dart:math' as math;

import 'package:flutter/material.dart';
import 'app_theme.dart';

import 'models.dart';
import 'profiles_models.dart';
import 'profile_symbols.dart';

const reefProfileColors = <Color>[
  Color(0xff00a69c),
  Color(0xff3878ed),
  Color(0xffef9634),
  Color(0xff8396a8),
];


class ReefProfileEditor extends StatefulWidget {
  final ReefRotationProfile initial;
  final bool allowRemoval;
  final bool allowSymbols;
  const ReefProfileEditor(
      {super.key, required this.initial, this.allowRemoval = false, this.allowSymbols = true});
  @override
  State<ReefProfileEditor> createState() => _ReefProfileEditorState();
}

class _ReefProfileEditorState extends State<ReefProfileEditor> {
  late ReefRotationProfile _profile;
  late final TextEditingController _name;
  late final TextEditingController _acceleration;
  late final TextEditingController _dwell;
  late final List<TextEditingController> _zoneSpeeds;
  late final List<TextEditingController> _zonePauses;
  String? _error;
  bool _dirty = false;

  @override
  void initState() {
    super.initState();
    _profile = widget.initial.copyWith(configured: true);
    _name = TextEditingController(text: _profile.name);
    _acceleration = TextEditingController(text: '${_profile.acceleration}');
    _dwell = TextEditingController(text: '${_profile.dwellMs / 1000}');
    _zoneSpeeds = List.generate(6, (i) => TextEditingController(
      text: '${i < _profile.zones.count ? _profile.zones.speeds[i] : 12.0}',
    ));
    _zonePauses = List.generate(5, (i) => TextEditingController(
      text: '${i < _profile.zones.pauses.length ? _profile.zones.pauses[i] : 0}',
    ));
  }

  @override
  void dispose() {
    _name.dispose();
    _acceleration.dispose();
    _dwell.dispose();
    for (final controller in [..._zoneSpeeds, ..._zonePauses]) { controller.dispose(); }
    super.dispose();
  }

  ReefRotationProfile _read() {
    var result = _profile.copyWith(
      name: _name.text.trim(),
      acceleration: double.tryParse(_acceleration.text.replaceAll(',', '.')) ?? double.nan,
      dwellMs: _secondsToMs(_dwell.text),
    );
    for (var i = 0; i < result.zones.count; i++) {
      result = result.withZoneSpeed(i,
        double.tryParse(_zoneSpeeds[i].text.trim().replaceAll(',', '.')) ?? double.nan);
    }
    final z = result.zones;
    return result.copyWith(zones: ReefZones(left: z.left, right: z.right,
      count: z.count, boundaries: z.boundaries, speeds: z.speeds,
      pauses: List.generate(z.count - 1, (i) => int.tryParse(_zonePauses[i].text.trim()) ?? -1),
      minSafety: z.minSafety, maxSafety: z.maxSafety));
  }
  int _secondsToMs(String value) {
    final n = double.tryParse(value.replaceAll(',', '.'));
    return n == null || !n.isFinite || n < 0 ? -1 : (n * 1000).round();
  }

  void _changed() => setState(() {
        _dirty = true;
        _error = null;
      });

  void _zoneTap(int index) {
    final active = _profile.enabledZones;
    var first = active.first;
    var last = active.last;
    if (index < first) {
      first = index;
    } else if (index > last) {
      last = index;
    } else if (first == last) {
      setState(() => _error = 'Mindestens eine Zone muss aktiv bleiben');
      return;
    } else if (index == first) {
      first++;
    } else if (index == last) {
      last--;
    } else {
      setState(
        () => _error = 'Nur Randzonen lassen sich ausschalten. '
            'Der aktive Bereich muss zusammenhängend bleiben.',
      );
      return;
    }
    _setRange(first, last);
  }

  void _setRange(int first, int last) {
    final mask = ((1 << (last - first + 1)) - 1) << first;
    setState(() {
      _profile = _profile.copyWith(activeMask: mask);
      _dirty = true;
      _error = null;
    });
  }

  void _save() {
    final candidate = _read();
    final issue = candidate.validate();
    if (issue != null) {
      setState(() => _error = issue);
      return;
    }
    Navigator.pop(context, candidate);
  }

  @override
  Widget build(BuildContext context) {
    final color = reefProfileColors[_profile.id - 1];
    final active = _profile.enabledZones;
    return Scaffold(
          appBar:
              AppBar(title: Text('Profil ${_profile.id} bearbeiten'), actions: [
            if (widget.allowRemoval)
              IconButton(
                  tooltip: 'Profil löschen',
                  icon: const Icon(Icons.delete_outline),
                  onPressed: () async {
                    final remove = await showDialog<bool>(
                        context: context,
                        builder: (dialog) => AlertDialog(
                                title: const Text('Profil löschen?'),
                                content: const Text(
                                    'Dieser Profilplatz wird wieder frei und erscheint anschließend wieder als nicht konfiguriert. '
                                    'Falls das Profil im Zeitplan verwendet wird, wird der Zeitplan gelöscht. '
                                    'Ist es manuell gewählt, wählt das Gerät automatisch ein anderes konfiguriertes Profil.'),
                                actions: [
                                  TextButton(
                                      onPressed: () =>
                                          Navigator.pop(dialog, false),
                                      child: const Text('Abbrechen')),
                                  FilledButton(
                                      onPressed: () =>
                                          Navigator.pop(dialog, true),
                                      child: const Text('Profil löschen'))
                                ]));
                    if (remove == true && context.mounted) {
                      Navigator.pop(
                          context, _profile.copyWith(configured: false));
                    }
                  }),
          ]),
          body: ListView(
            padding: ReefUi.pagePadding,
            children: [
              if (_profile.reviewRequired)
                const Card(child: Padding(padding: ReefUi.cardInsets,
                  child: Text('Die bisherige Zonenaufteilung wurde vereinheitlicht. '
                    'Bitte aktive Zonen, Geschwindigkeiten und Pausen prüfen. '
                    'Erst Profil speichern gibt dieses Profil wieder frei.'))),
              TextField(
                key: const Key('profile-name'),
                controller: _name,
                decoration: InputDecoration(
                  labelText: 'Name',
                  prefixIcon: Icon(
                    reefProfileIcons[_profile.iconId],
                    color: color,
                  ),
                ),
                onChanged: (_) => _changed(),
              ),
              const SizedBox(height: 16),
              ReefSymbolPicker(
                key: const Key('profile-symbol'),
                value: _profile.iconId,
                label: 'Profilsymbol',
                enabled: widget.allowSymbols,
                onChanged: (id) => setState(() {
                  _profile = _profile.copyWith(iconId: id);
                  _dirty = true;
                  _error = null;
                }),
              ),
              const SizedBox(height: 8),
              Text(widget.allowSymbols
                ? 'Das Symbol ist frei wählbar und ändert weder Bewegung noch Zeitplan.'
                : 'Symbolauswahl benötigt Firmware 0.8.1 oder neuer. Bitte zuerst die Dreheinheit aktualisieren.',
                style: TextStyle(fontSize: 12, color: Theme.of(context).colorScheme.onSurfaceVariant)),
              const SizedBox(height: 16),
              Card(
                child: Padding(
                  padding: ReefUi.cardInsets,
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Text('Geschwindigkeit je Zone', style: Theme.of(context).textTheme.titleMedium),
                      const SizedBox(height: 8),
                      const Text('Jede Zone verwendet ausschließlich ihren eigenen Wert.'),
                      for (var i = 0; i < _profile.zones.count; i++) ...[
                        if (i != 0) const Divider(height: 28),
                        const SizedBox(height: 12),
                        Text('Zone ${i + 1}${_profile.zoneEnabled(i) ? '' : ' (inaktiv)'}',
                          style: const TextStyle(fontWeight: FontWeight.w600)),
                        const SizedBox(height: 12),
                        TextField(
                          key: ValueKey('profile-zone-speed-${i + 1}'),
                          controller: _zoneSpeeds[i],
                          keyboardType: const TextInputType.numberWithOptions(decimal: true),
                          decoration: const InputDecoration(
                            labelText: 'Geschwindigkeit', suffixText: '°/s',
                            helperText: '0,2 bis 90 °/s', isDense: true),
                          onChanged: (_) => _changed(),
                        ),
                        const SizedBox(height: 16),
                        Row(children: [
                          Icon(reefProfileIcons[_profile.zoneIconIds[i]]),
                          const SizedBox(width: 8),
                          const Expanded(child: Text('Symbol und Grenzen aus dem gemeinsamen Zonenplan')),
                        ]),
                        if (i + 1 < _profile.zones.count) ...[
                          const SizedBox(height: 12),
                          TextField(key: ValueKey('profile-zone-pause-${i + 1}'),
                            controller: _zonePauses[i],
                            keyboardType: TextInputType.number,
                            decoration: const InputDecoration(labelText: 'Pause am Übergang', suffixText: 'ms'),
                            onChanged: (_) => _changed()),
                        ],
                      ],
                    ],
                  ),
                ),
              ),
              const SizedBox(height: 16),
              Card(
                child: Padding(
                  padding: ReefUi.cardInsets,
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Row(
                        children: [
                          const Icon(Icons.layers_outlined),
                          const SizedBox(width: ReefUi.compactGap),
                          Text('Aktive Zonen', style: Theme.of(context).textTheme.titleMedium),
                        ],
                      ),
                      const SizedBox(height: 8),
                      const Text(
                        'Wähle den Bereich, den dieses Profil durchfährt.',
                      ),
                      const SizedBox(height: 12),
                      Wrap(
                        spacing: 8,
                        runSpacing: 8,
                        children: List.generate(
                          _profile.zones.count,
                          (i) => FilterChip(
                            key: ValueKey('profile-zone-${i + 1}'),
                            selected: _profile.zoneEnabled(i),
                            selectedColor: color.withValues(alpha: .18),
                            avatar: Icon(reefProfileIcons[_profile.zoneIconIds[i]], size: 18),
                            label: Text('${i + 1}'),
                            onSelected: (_) => _zoneTap(i),
                          ),
                        ),
                      ),
                      const SizedBox(height: 12),
                      Row(
                        children: [
                          Expanded(
                            child: DropdownButtonFormField<int>(
                              key: ValueKey('first-zone-${active.first}'),
                              initialValue: active.first,
                              decoration: const InputDecoration(
                                labelText: 'Erste Zone',
                                isDense: true,
                              ),
                              items: List.generate(
                                _profile.zones.count,
                                (i) => DropdownMenuItem(
                                  value: i,
                                  child: Text('${i + 1}'),
                                ),
                              ),
                              onChanged: (value) {
                                if (value != null) {
                                  _setRange(
                                    value,
                                    math.max(value, active.last),
                                  );
                                }
                              },
                            ),
                          ),
                          const SizedBox(width: 12),
                          Expanded(
                            child: DropdownButtonFormField<int>(
                              key: ValueKey('last-zone-${active.last}'),
                              initialValue: active.last,
                              decoration: const InputDecoration(
                                labelText: 'Letzte Zone',
                                isDense: true,
                              ),
                              items: List.generate(
                                _profile.zones.count,
                                (i) => DropdownMenuItem(
                                  value: i,
                                  child: Text('${i + 1}'),
                                ),
                              ),
                              onChanged: (value) {
                                if (value != null) {
                                  _setRange(
                                    math.min(value, active.first),
                                    value,
                                  );
                                }
                              },
                            ),
                          ),
                        ],
                      ),
                      const SizedBox(height: 8),
                      SizedBox(
                        height: (_profile.zones.maxSafety - _profile.zones.minSafety) > 200 ? 280.0 : 148.0,
                        width: double.infinity,
                        child: CustomPaint(
                          painter: _ProfileArcPainter(_profile, color, Theme.of(context).colorScheme),
                        ),
                      ),
                      Text(
                        '${_profile.zonesLabel} · '
                        '${_profile.effectiveZones.left.toStringAsFixed(1)}° bis '
                        '${_profile.effectiveZones.right.toStringAsFixed(1)}°',
                        style: const TextStyle(fontWeight: FontWeight.w600),
                      ),
                      const SizedBox(height: 8),
                      Text(
                        'Aktive Zonen müssen nebeneinander liegen. Beim Wechsel '
                        'in einen anderen Bereich durchfährt der Antrieb den Weg dorthin einmal.',
                        style: TextStyle(
                          fontSize: 12,
                          color: Theme.of(context).colorScheme.onSurfaceVariant,
                        ),
                      ),
                      const SizedBox(height: 12),
                      const Text('Zonenanzahl, Winkelgrenzen und Zonensymbole gelten für alle Profile. '
                        'Ändern kannst du sie unter Gemeinsamer Zonenplan in der Profilübersicht.'),
                    ],
                  ),
                ),
              ),
              const SizedBox(height: 16),
              Card(
                child: Padding(
                  padding: ReefUi.cardInsets,
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Text('Weitere Dreheinstellungen', style: Theme.of(context).textTheme.titleMedium),
                      const SizedBox(height: 16),
                      TextField(
                        key: const Key('profile-acceleration'),
                        controller: _acceleration,
                        keyboardType: const TextInputType.numberWithOptions(
                          decimal: true,
                        ),
                        decoration: const InputDecoration(
                          labelText: 'Beschleunigung',
                          suffixText: '°/s²',
                          helperText:
                              'Kleine Werte ergeben einen sanfteren Anlauf.',
                        ),
                        onChanged: (_) => _changed(),
                      ),
                      const SizedBox(height: 16),
                      TextField(
                        key: const Key('profile-dwell'),
                        controller: _dwell,
                        keyboardType: const TextInputType.numberWithOptions(
                          decimal: true,
                        ),
                        decoration: const InputDecoration(
                          labelText: 'Pause an den Endlagen',
                          suffixText: 's',
                          helperText:
                              '0 bis 120 Sekunden vor der Richtungsumkehr.',
                        ),
                        onChanged: (_) => _changed(),
                      ),
                    ],
                  ),
                ),
              ),
              if (_error != null)
                Padding(
                  padding: const EdgeInsets.symmetric(vertical: 12),
                  child: Text(
                    _error!,
                    key: const Key('profile-error'),
                    style: TextStyle(
                      color: Theme.of(context).colorScheme.error,
                    ),
                  ),
                ),
              const SizedBox(height: 18),
              FilledButton.icon(
                key: const Key('profile-save'),
                onPressed: _save,
                icon: const Icon(Icons.save_outlined),
                label: const Padding(
                  padding: EdgeInsets.all(14),
                  child: Text('Profil speichern'),
                ),
              ),
              const SizedBox(height: 10),
              Text(
                _dirty
                    ? 'Änderungen sind noch nicht gespeichert.'
                    : 'Speichern aktiviert einen anderen Profilplatz nicht automatisch.',
                textAlign: TextAlign.center,
                style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant, fontSize: 12),
              ),
              const SizedBox(height: 24),
            ],
          ),
        );
  }
}

class _ProfileArcPainter extends CustomPainter {
  final ReefRotationProfile profile;
  final Color color;
  final ColorScheme scheme;
  _ProfileArcPainter(this.profile, this.color, this.scheme);
  @override
  void paint(Canvas canvas, Size size) {
    final span = profile.zones.maxSafety - profile.zones.minSafety;
    final extended = span > 200;
    final center = extended
        ? Offset(size.width / 2, size.height / 2)
        : Offset(size.width / 2, size.height - 12);
    final radius = extended
        ? math.min(size.width, size.height) * .38
        : math.min(size.width / 2 - 12, size.height - 20);
    final edges = [
      profile.zones.left,
      ...profile.zones.boundaries,
      profile.zones.right,
    ];
    final rect = Rect.fromCircle(center: center, radius: radius);
    double rad(double degrees) => (270 + degrees) * math.pi / 180;
    for (var i = 0; i < profile.zones.count; i++) {
      final start = rad(edges[i]);
      final sweep = (edges[i + 1] - edges[i]) * math.pi / 180;
      final drawSweep = sweep > .012 ? sweep - .012 : 0.0;
      canvas.drawArc(
        rect,
        start + .006,
        drawSweep,
        true,
        Paint()
          ..color = profile.zoneEnabled(i)
              ? color.withValues(alpha: .22)
              : scheme.surfaceContainerHighest,
      );
      canvas.drawArc(
        Rect.fromCircle(center: center, radius: radius - 6),
        start + .006,
        drawSweep,
        false,
        Paint()
          ..color = profile.zoneEnabled(i) ? color : scheme.outlineVariant
          ..style = PaintingStyle.stroke
          ..strokeWidth = 12,
      );
      final angle = start + sweep / 2;
      final anchor =
          center + Offset(math.cos(angle), math.sin(angle)) * radius * .7;
      final text = TextPainter(
        textDirection: TextDirection.ltr,
        text: TextSpan(
          text: '${i + 1}',
          style: TextStyle(
            color: scheme.onSurface,
            fontWeight: FontWeight.bold,
            fontSize: 14,
          ),
        ),
      )..layout();
      text.paint(canvas, anchor - Offset(text.width / 2, text.height / 2));
    }
    canvas.drawCircle(center, 12, Paint()..color = scheme.onSurface);
    canvas.drawCircle(center, 5, Paint()..color = scheme.surface);
  }

  @override
  bool shouldRepaint(covariant _ProfileArcPainter oldDelegate) =>
      oldDelegate.profile != profile ||
      oldDelegate.color != color ||
      oldDelegate.scheme != scheme;
}
