# ReefSweep 030 – Profile / Zonen / Kreis-Editor

## Behobener 270°-Profilfehler

Der konfigurierbare Stepper-Verfahrbereich war in Service, Persistenz und UI bereits auf 90–360° erweitert. Die generische Controller-Schicht prüfte beim Anwenden von Profilen und Zonen jedoch weiterhin hart gegen -90…+90°. Ein gespeicherter 270°-Zonenplan (-135…+135°) konnte deshalb gültig im Profilbestand liegen, wurde aber vom laufenden Motion Planner abgewiesen. Die Übersicht zeigte folgerichtig weiterhin die zuvor aktive -90…+90°-/3-Zonen-Konfiguration.

Die Controller-Prüfung verwendet nun die vom Motor gemeldeten Capabilities. Servo bleibt dadurch auf ±90° begrenzt, Stepper kann den konfigurierten Bereich bis ±180° verwenden.

## Weitere Änderungen

- Konfigurierte Profile können gelöscht werden, solange mindestens ein konfiguriertes Profil verbleibt. Der Slot wird wieder als „nicht konfiguriert“ angezeigt. Ist das gelöschte Profil gewählt, wird deterministisch auf das erste verbleibende Profil gewechselt. Ein Zeitplan, der das gelöschte Profil referenziert, wird vollständig deaktiviert und geleert.
- Die Löschfunktion ist in Flutter und in der Geräte-Weboberfläche verfügbar.
- Der gemeinsame Zonenplan besitzt direkt im Kreis ziehbare Grenzpunkte. Raster: 1°. Die Endpunkte und internen Zonengrenzen halten mindestens 1° Abstand und bleiben innerhalb des mechanischen Bereichs.
- Bei 360° werden -180° und +180° radial versetzt dargestellt, damit beide Endpunkte getrennt greifbar bleiben.
- Leere Grenzfelder während der Texteingabe sind ein zulässiger Zwischenzustand. Solange ein Feld leer ist, wird Speichern deaktiviert, aber kein Validierungsfehler angezeigt.
- Die Zeitplan-Grenzpunkte besitzen größere sichtbare und unsichtbare Touch-Zonen. Die Handles werden zuletzt gezeichnet, damit Stundenmarkierungen oder der aktuelle Zeitzeiger sie nicht verdecken.

## Prüfung

Die vorhandene native/Source/Browser-Testkette läuft vollständig grün, einschließlich 18/18 nativen Tests. Ein zusätzlicher Regressionstest deckt das Anwenden eines Stepper-Profils außerhalb ±90° ab. Flutter-Widgettests für Profil-Löschen, leere Grenzfelder und die vergrößerte Zeitkreis-Touchfläche sind ergänzt und müssen auf einem System mit Flutter SDK ausgeführt werden.
