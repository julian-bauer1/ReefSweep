import 'package:flutter/material.dart';

import 'app_theme.dart';
import 'arc.dart';
import 'profile_symbols.dart';
import 'profiles_models.dart';

/// Only shared geometry and visual zone identity. No global speed setting.
class ReefSharedZoneEditor extends StatefulWidget {
  final ReefZonePlan initial;
  final List<ReefRotationProfile> profiles;
  const ReefSharedZoneEditor({super.key, required this.initial, required this.profiles});
  @override
  State<ReefSharedZoneEditor> createState() => _ReefSharedZoneEditorState();
}

class _ReefSharedZoneEditorState extends State<ReefSharedZoneEditor> {
  late int _count;
  late List<int> _icons;
  late final TextEditingController _left;
  late final TextEditingController _right;
  late final List<TextEditingController> _boundaries;
  String? _error;

  @override
  void initState() {
    super.initState();
    final p = widget.initial;
    _count = p.count; _icons = List.of(p.iconIds);
    _left = TextEditingController(text: '${p.left}');
    _right = TextEditingController(text: '${p.right}');
    _boundaries = List.generate(5, (i) => TextEditingController(
      text: i < p.boundaries.length ? '${p.boundaries[i]}' : '0'));
  }
  @override
  void dispose() {
    for (final c in [_left, _right, ..._boundaries]) { c.dispose(); }
    super.dispose();
  }
  double _number(TextEditingController c) =>
    double.tryParse(c.text.trim().replaceAll('−', '-').replaceAll(',', '.')) ?? double.nan;
  ReefZonePlan _read() => ReefZonePlan(left: _number(_left), right: _number(_right),
    count: _count, boundaries: List.generate(_count - 1, (i) => _number(_boundaries[i])),
    iconIds: List.of(_icons), minSafety: widget.initial.minSafety,
    maxSafety: widget.initial.maxSafety, revision: widget.initial.revision);


  bool get _incomplete => _left.text.trim().isEmpty || _right.text.trim().isEmpty ||
      List.generate(_count - 1, (i) => _boundaries[i].text.trim().isEmpty).any((v) => v);

  void _moveHandle(int index, double requested) {
    final plan = _read();
    if (plan.validate() != null) return;
    final edges = <double>[plan.left, ...plan.boundaries, plan.right];
    final min = index == 0 ? plan.minSafety : edges[index - 1] + 1.0;
    final max = index == edges.length - 1 ? plan.maxSafety : edges[index + 1] - 1.0;
    if (min > max) return;
    final value = requested.roundToDouble().clamp(min, max).toDouble();
    setState(() {
      if (index == 0) {
        _left.text = value.toStringAsFixed(1);
      } else if (index == edges.length - 1) {
        _right.text = value.toStringAsFixed(1);
      } else {
        _boundaries[index - 1].text = value.toStringAsFixed(1);
      }
      _error = null;
    });
  }

  String? _issue(ReefZonePlan plan) {
    final invalid = plan.validate();
    if (invalid != null) return invalid;
    try {
      for (final p in widget.profiles) { plan.applyTo(p); }
    } on FormatException catch (e) { return e.message; }
    return null;
  }
  void _changeCount(int value) => setState(() {
    final l = _number(_left), r = _number(_right);
    _count = value;
    if (l.isFinite && r.isFinite) {
      for (var i = 0; i < value - 1; i++) {
        _boundaries[i].text = (l + (r - l) * (i + 1) / value).toStringAsFixed(1);
      }
    }
    _error = null;
  });
  Widget _field(String label, TextEditingController c, String key) => TextField(
    key: ValueKey(key), controller: c,
    keyboardType: const TextInputType.numberWithOptions(decimal: true, signed: true),
    decoration: InputDecoration(labelText: label, suffixText: '°'),
    onChanged: (_) => setState(() => _error = null));

  Future<void> _save() async {
    final plan = _read();
    final issue = _issue(plan);
    if (issue != null) { setState(() => _error = issue); return; }
    final names = widget.profiles.where((p) => p.configured).map((p) => p.name).join(', ');
    final confirmed = await showDialog<bool>(context: context, builder: (dialog) => AlertDialog(
      title: const Text('Zonenplan für alle Profile übernehmen?'),
      content: Text('Betroffen: $names.\n\n'
        'Bestehende Geschwindigkeiten, Pausen und Aktivierungen bleiben nach Zonennummer erhalten. '
        'Bei geaenderten Grenzen wirken diese Werte in den neuen Winkelbereichen. '
        'Neue Zonen sind inaktiv und haben zunächst 12 °/s; entfernte Zonen entfallen. '
        'Ein ausgeschalteter Motor wird dadurch nicht gestartet.'),
      actions: [TextButton(onPressed: () => Navigator.pop(dialog, false), child: const Text('Abbrechen')),
        FilledButton(key: const Key('shared-plan-confirm'),
          onPressed: () => Navigator.pop(dialog, true), child: const Text('Für alle übernehmen'))]));
    if (confirmed == true && mounted) Navigator.pop(context, plan);
  }

  @override
  Widget build(BuildContext context) {
    final plan = _read();
    final incomplete = _incomplete;
    final issue = incomplete ? null : _issue(plan);
    return Scaffold(appBar: AppBar(title: const Text('Gemeinsamer Zonenplan')),
      body: ListView(padding: ReefUi.pagePadding, children: [
        const Text('Diese Aufteilung gilt für alle vier Profile. '
          'Welche Zonen aktiv sind, wie schnell sie durchfahren werden und die Pausen '
          'stellst du im jeweiligen Profil ein.'),
        const SizedBox(height: 16),
        Text('Arbeitsbereich ${plan.minSafety}° bis ${plan.maxSafety}°'),
        IgnorePointer(ignoring: plan.validate()!=null, child: Card(child: Padding(padding: ReefUi.cardInsets,
            child: Column(children: [
              ReefArcEditor(
                key: const Key('shared-zone-arc-editor'),
                zones: plan.validate()==null ? plan.preview : widget.initial.preview,
                position: 0,
                handles: plan.validate()==null ? <double>[plan.left, ...plan.boundaries, plan.right]
                  : [widget.initial.left,...widget.initial.boundaries,widget.initial.right],
                onHandleChanged: _moveHandle,
              ),
              const SizedBox(height: ReefUi.compactGap),
              Text('Grenzpunkte im Kreis ziehen · Raster 1°',
                style: Theme.of(context).textTheme.bodySmall),
            ])))),
        const SizedBox(height: 16),
        DropdownButtonFormField<int>(key: const Key('shared-zone-count'), initialValue: _count,
          decoration: const InputDecoration(labelText: 'Anzahl gemeinsamer Zonen'),
          items: List.generate(6, (i) => DropdownMenuItem(value: i + 1, child: Text('${i + 1}'))),
          onChanged: (v) { if (v != null) _changeCount(v); }),
        const SizedBox(height: 12),
        Row(children: [Expanded(child: _field('Linke Grenze', _left, 'shared-zone-left')),
          IconButton(tooltip: 'Vorzeichen links', icon: const Text('±'),
            onPressed: () => setState(() {
              final t=_left.text.trim().replaceAll('−','-');
              _left.text=t.startsWith('-')?t.substring(1):'-$t';
              _left.selection=TextSelection.collapsed(offset:_left.text.length);
              _error=null;
            })),
          Expanded(child: _field('Rechte Grenze', _right, 'shared-zone-right'))]),
        for (var i = 0; i < _count; i++) ...[
          const SizedBox(height: 16),
          Card(child: Padding(padding: ReefUi.cardInsets, child: Column(
            crossAxisAlignment: CrossAxisAlignment.start, children: [
              Text('Zone ${i + 1}', style: Theme.of(context).textTheme.titleMedium),
              const SizedBox(height: 12),
              ReefSymbolPicker(key: ValueKey('shared-zone-symbol-${i + 1}'), value: _icons[i],
                label: 'Zonensymbol (alle Profile)',
                onChanged: (value) => setState(() => _icons[i] = value)),
              if (i + 1 < _count) const SizedBox(height: ReefUi.fieldGap),
              if (i + 1 < _count) _field('Grenze nach Zone ${i + 1}', _boundaries[i], 'shared-zone-boundary-${i + 1}'),
            ]))),
        ],
        const SizedBox(height: 16),
        if (_error != null || issue != null)
          Text(_error ?? issue!, style: TextStyle(color: Theme.of(context).colorScheme.error)),
        FilledButton.icon(key: const Key('shared-plan-save'), onPressed: !incomplete && issue == null ? _save : null,
          icon: const Icon(Icons.save_outlined), label: const Text('Gemeinsamen Zonenplan speichern')),
        const SizedBox(height: 16),
        const Text('Bei Änderung der Anzahl werden die Grenzen gleichmäßig vorgeschlagen. '
          'Du kannst sie vor dem Speichern anpassen. Die letzte aktive Zone eines Profils darf nicht entfernt werden.'),
      ]));
  }
}
