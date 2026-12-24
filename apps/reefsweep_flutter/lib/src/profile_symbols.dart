import 'package:flutter/material.dart';

// Stable IDs shared with firmware profiles.h and the device web interface.
const reefProfileIcons = <IconData>[
  Icons.waves,
  Icons.wb_sunny_outlined,
  Icons.nightlight_round,
  Icons.eco_outlined,
  Icons.water_drop_outlined,
  Icons.air,
  Icons.set_meal_outlined,
  Icons.star_outline,
];
const reefProfileSymbolNames = <String>[
  'Wellen', 'Sonne', 'Mond', 'Blatt', 'Tropfen', 'Strömung', 'Fisch', 'Stern',
];

class ReefSymbolPicker extends StatelessWidget {
  final int value;
  final String label;
  final ValueChanged<int> onChanged;
  final bool enabled;
  const ReefSymbolPicker({super.key, required this.value, required this.label,
    required this.onChanged, this.enabled = true});

  @override
  Widget build(BuildContext context) => DropdownButtonFormField<int>(
    key: ValueKey(value),
    initialValue: value,
    isExpanded: true,
    decoration: InputDecoration(labelText: label, isDense: true),
    items: List.generate(reefProfileIcons.length, (i) => DropdownMenuItem(
      value: i,
      child: Row(children: [
        Icon(reefProfileIcons[i], size: 22),
        const SizedBox(width: 10),
        Expanded(child: Text(reefProfileSymbolNames[i])),
      ]),
    )),
    onChanged: enabled ? (selected) { if (selected != null) onChanged(selected); } : null,
  );
}
