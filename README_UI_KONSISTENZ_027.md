# ReefSweep 027 – UI-Konsistenz und direkter Zeitplan-Drag

## Ziel
Die Flutter-App verwendet einen gemeinsamen visuellen Rhythmus für Abstände, Karten, Eingabefelder, Buttons und Typografie. Funktionale Firmwarelogik bleibt unverändert.

## Änderungen
- Zentrale Layout-Tokens in `app_theme.dart` (`ReefUi`).
- Einheitliche Seitenränder, Kartenradien, Feldradien und Mindesthöhen für Buttons.
- Der redundante Root-Tab **Aktivität** ist entfernt; Gerätestatus bleibt an der Dreheinheit sichtbar.
- Im **Gemeinsamen Zonenplan** liegt zwischen Symbolauswahl und Grenzfeld ein definierter Abstand.
- Im **24-Stunden-Kreis** besitzt jeder gemeinsame Übergang zwischen zwei Zeitfenstern einen sichtbaren Handle.
- Handles können direkt gezogen werden. Die Zeit rastet auf 15 Minuten.
- Beim Ziehen werden Ende des vorherigen und Beginn des nächsten Fensters gemeinsam geändert; dadurch entstehen keine Lücken oder Überlappungen.
- Zeitfenster bleiben mindestens 15 Minuten breit.
- Während des Ziehens zeigt die Kreismitte die aktuelle Grenzzeit.
- Der bisherige Zeitfenster-Editor bleibt für exakte manuelle Eingabe verfügbar.

## Prüfung
`bash scripts/test-all.sh` ist vollständig grün, einschließlich 18/18 nativer Tests und neuer Source-Invarianten für UI-Tokens, Zonenabstand, entfernten Aktivitäts-Tab und Drag-Handles.

Flutter-Analyse, Widgettests und APK-Build müssen lokal mit installiertem Flutter-SDK ausgeführt werden.
