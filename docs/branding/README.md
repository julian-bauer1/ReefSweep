# ReefSweep V2 Acropora – Corporate-Design-Ressourcen

- `ReefSweep_V2_Acropora_Transparent_1024.png` — transparenter PNG-Master für den Android-Launcher.
- `ReefSweep_V2_Acropora_White_1024.png` — weißer PNG-Master für die UI.
- `ReefSweep_V2_Acropora_Transparent.svg` und `..._White.svg` — editierbare SVG-Container mit eingebetteter PNG-Bildebene (keine echten Vektorpfade für die naturgetreuen Korallen).
- Die Flutter-UI nutzt eine 512-px-Kopie unter `apps/reefsweep_flutter/assets/branding/`.
- Die Android-Launcher-Icons werden aus den versionierten 48–192-px-Dateien unter `apps/reefsweep_flutter/branding/android/` installiert.
- `python apps/reefsweep_flutter/scripts/configure_platforms.py` übernimmt sie nach jeder Android-Regeneration erneut.

Die Logos enthalten keine Fonts, kein Fisch-Motiv und keinen Schriftzug im Launcher-Icon.
