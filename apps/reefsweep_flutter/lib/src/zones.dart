import 'package:flutter/material.dart';
import 'models.dart';
import 'arc.dart';

class ReefZoneEditor extends StatefulWidget {
  final ReefZones initial;
  final String saveLabel;
  final String hint;
  const ReefZoneEditor({
    super.key,
    required this.initial,
    this.saveLabel = 'Live übernehmen & speichern',
    this.hint = 'Die Firmware prüft alle Zonen erneut. Ungültige Grenzen werden ohne Änderung der laufenden Bewegung abgelehnt.',
  });
  @override
  State<ReefZoneEditor> createState() => _ReefZoneEditorState();
}

class _ReefZoneEditorState extends State<ReefZoneEditor> {
  late int count;
  late final TextEditingController left;
  late final TextEditingController right;
  late final List<TextEditingController> boundaries;
  late final List<TextEditingController> speeds;
  late final List<TextEditingController> pauses;
  String? error;

  @override
  void initState() {
    super.initState();
    final z = widget.initial;
    count = z.count;
    left = TextEditingController(text: z.left.toString());
    right = TextEditingController(text: z.right.toString());
    boundaries = List.generate(
      5,
      (i) => TextEditingController(
        text: i < z.boundaries.length
            ? '${z.boundaries[i]}'
            : '${z.left + (z.right - z.left) * (i + 1) / 6}',
      ),
    );
    speeds = List.generate(
      6,
      (i) => TextEditingController(
        text: i < z.speeds.length ? '${z.speeds[i]}' : '${z.speeds.first}',
      ),
    );
    pauses = List.generate(
      5,
      (i) => TextEditingController(
        text: i < z.pauses.length ? '${z.pauses[i]}' : '0',
      ),
    );
  }

  @override
  void dispose() {
    left.dispose();
    right.dispose();
    for (final c in [...boundaries, ...speeds, ...pauses]) {
      c.dispose();
    }
    super.dispose();
  }

  void _count(int next) {
    final l = double.tryParse(left.text.replaceAll('−', '-').replaceAll(',', '.')) ?? -30;
    final r = double.tryParse(right.text.replaceAll('−', '-').replaceAll(',', '.')) ?? 30;
    setState(() {
      count = next;
      error = null;
      for (var i = 0; i < count - 1; i++) {
        boundaries[i].text = (l + (r - l) * (i + 1) / count).toStringAsFixed(1);
      }
    });
  }

  double _float(TextEditingController c) =>
      double.tryParse(c.text.trim().replaceAll('−', '-').replaceAll(',', '.')) ?? double.nan;
  int _int(TextEditingController c) => int.tryParse(c.text.trim()) ?? -1;

  ReefZones _read() => ReefZones(
    left: _float(left),
    right: _float(right),
    count: count,
    boundaries: List.generate(count - 1, (i) => _float(boundaries[i])),
    speeds: List.generate(count, (i) => _float(speeds[i])),
    pauses: List.generate(count - 1, (i) => _int(pauses[i])),
    minSafety: widget.initial.minSafety,
    maxSafety: widget.initial.maxSafety,
  );


  bool get _incomplete => left.text.trim().isEmpty || right.text.trim().isEmpty ||
      List.generate(count - 1, (i) => boundaries[i].text.trim().isEmpty).any((v) => v) ||
      List.generate(count, (i) => speeds[i].text.trim().isEmpty).any((v) => v) ||
      List.generate(count - 1, (i) => pauses[i].text.trim().isEmpty).any((v) => v);

  void _moveHandle(int index, double requested) {
    final z = _read();
    if (z.validate() != null) return;
    final edges = <double>[z.left, ...z.boundaries, z.right];
    final min = index == 0 ? z.minSafety : edges[index - 1] + 1.0;
    final max = index == edges.length - 1 ? z.maxSafety : edges[index + 1] - 1.0;
    if (min > max) return;
    final value = requested.roundToDouble().clamp(min, max).toDouble();
    setState(() {
      if (index == 0) {
        left.text = value.toStringAsFixed(1);
      } else if (index == edges.length - 1) {
        right.text = value.toStringAsFixed(1);
      } else {
        boundaries[index - 1].text = value.toStringAsFixed(1);
      }
      error = null;
    });
  }

  Widget _field(
    String label,
    TextEditingController controller, {
    String suffix = '°',
  }) => TextField(
    controller: controller,
    keyboardType: const TextInputType.numberWithOptions(
      decimal: true,
      signed: true,
    ),
    decoration: InputDecoration(
      labelText: label,
      suffixText: suffix,
      isDense: true,
      border: const OutlineInputBorder(),
    ),
    onChanged: (_) => setState(() => error = null),
  );

  @override
  Widget build(BuildContext context) {
    final z = _read();
    final incomplete = _incomplete;
    final valid = incomplete ? null : z.validate();
    return Scaffold(
      appBar: AppBar(title: const Text('Zonen bearbeiten')),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Text('Arbeitsbereich ${z.minSafety}° bis ${z.maxSafety}°'),
          IgnorePointer(ignoring: incomplete || z.validate() != null, child: Card(
              child: Padding(
                padding: const EdgeInsets.all(12),
                child: Column(children: [
                  ReefArcEditor(
                    key: const Key('zone-arc-editor'),
                    zones: z.validate()==null && !incomplete ? z : widget.initial,
                    position: 0,
                    handles: z.validate()==null && !incomplete ? <double>[z.left, ...z.boundaries, z.right]
                        : [widget.initial.left,...widget.initial.boundaries,widget.initial.right],
                    onHandleChanged: _moveHandle,
                  ),
                  const SizedBox(height: 8),
                  Text('Grenzpunkte im Kreis ziehen · Raster 1°',
                    style: Theme.of(context).textTheme.bodySmall),
                ]),
              ),
            )),
          const SizedBox(height: 12),
          DropdownButtonFormField<int>(
            initialValue: count,
            decoration: const InputDecoration(labelText: 'Anzahl Zonen'),
            items: List.generate(
              6,
              (i) => DropdownMenuItem(
                value: i + 1,
                child: Text('${i + 1} ${i == 0 ? 'Zone' : 'Zonen'}'),
              ),
            ),
            onChanged: (v) {
              if (v != null) _count(v);
            },
          ),
          const SizedBox(height: 16),
          Row(
            children: [
              Expanded(child: _field('Links', left)),
              IconButton(tooltip: 'Vorzeichen links', icon: const Text('±'),
                onPressed: () => setState(() {
                  final t=left.text.trim().replaceAll('−','-');
                  left.text=t.startsWith('-')?t.substring(1):'-$t';
                  left.selection=TextSelection.collapsed(offset:left.text.length);
                  error=null;
                })),
              const SizedBox(width: 10),
              Expanded(child: _field('Rechts', right)),
            ],
          ),
          const SizedBox(height: 10),
          ...List.generate(
            count,
            (i) => Padding(
              padding: const EdgeInsets.only(bottom: 12),
              child: Card(
                child: Padding(
                  padding: const EdgeInsets.all(12),
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Text(
                        'Zone ${i + 1}',
                        style: Theme.of(context).textTheme.titleMedium,
                      ),
                      const SizedBox(height: 10),
                      _field('Geschwindigkeit', speeds[i], suffix: '°/s'),
                      if (i < count - 1) const SizedBox(height: 10),
                      if (i < count - 1)
                        Row(
                          children: [
                            Expanded(
                              child: _field(
                                'Grenze nach Zone ${i + 1}',
                                boundaries[i],
                              ),
                            ),
                            const SizedBox(width: 10),
                            Expanded(
                              child: _field(
                                'Pause am Übergang',
                                pauses[i],
                                suffix: 'ms',
                              ),
                            ),
                          ],
                        ),
                    ],
                  ),
                ),
              ),
            ),
          ),
          if (error != null || valid != null)
            Padding(
              padding: const EdgeInsets.only(bottom: 12),
              child: Text(
                error ?? valid!,
                style: TextStyle(color: Theme.of(context).colorScheme.error),
              ),
            ),
          FilledButton.icon(
            icon: const Icon(Icons.check),
            label: Text(widget.saveLabel),
            onPressed: incomplete || valid != null ? null : () => Navigator.pop(context, z),
          ),
          const SizedBox(height: 10),
          Text(
            widget.hint,
            style: TextStyle(
              color: Theme.of(context).colorScheme.onSurfaceVariant,
            ),
          ),
        ],
      ),
    );
  }
}
