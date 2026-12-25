import 'dart:async';
import 'package:flutter/material.dart';
import 'version_label.dart';
import 'app_theme.dart';
import 'app_preferences.dart';

/// App-wide settings. Motor parameters remain on the device detail screen.
class ReefSettingsPage extends StatefulWidget {
  final ReefAppPreferences preferences;
  final ValueChanged<bool> onAutoDiscoveryChanged;
  const ReefSettingsPage({super.key, required this.preferences,
    required this.onAutoDiscoveryChanged});

  @override
  State<ReefSettingsPage> createState() => _ReefSettingsPageState();
}

class _ReefSettingsPageState extends State<ReefSettingsPage> {
  @override
  void initState() {
    super.initState();
    widget.preferences.addListener(_onChanged);
  }

  void _onChanged() {
    if (mounted) setState(() {});
  }

  @override
  void dispose() {
    widget.preferences.removeListener(_onChanged);
    super.dispose();
  }

  void _changeDarkMode(bool enabled) {
    unawaited(widget.preferences.setDarkMode(enabled));
  }

  void _changeDiscovery(bool enabled) {
    widget.onAutoDiscoveryChanged(enabled);
    unawaited(widget.preferences.setAutoDiscovery(enabled));
  }

  @override
  Widget build(BuildContext context) => Scaffold(
    appBar: AppBar(title: const Text('Einstellungen')),
    body: ListView(padding: ReefUi.pagePadding, children: [
      const _GroupLabel('Allgemein'),
      Card(child: Column(children: [
        SwitchListTile(
          key: const Key('dark-mode-toggle'),
          secondary: Icon(widget.preferences.darkMode
              ? Icons.dark_mode_outlined : Icons.light_mode_outlined),
          title: const Text('Dunkles Design'),
          subtitle: Text(widget.preferences.darkMode
              ? 'Dunkle Darstellung auf allen Seiten'
              : 'Helle Darstellung auf allen Seiten'),
          value: widget.preferences.darkMode,
          onChanged: _changeDarkMode,
        ),
        const Divider(height: 1, indent: 64),
        const ListTile(
          leading: Icon(Icons.language_rounded),
          title: Text('Sprache'),
          subtitle: Text('Deutsch'),
        ),
        const Divider(height: 1, indent: 64),
        SwitchListTile(
          secondary: const Icon(Icons.wifi_find_rounded),
          title: const Text('Automatische Gerätesuche'),
          subtitle: const Text('Beim App-Start und nach dem WLAN-Wechsel suchen'),
          value: widget.preferences.autoDiscovery,
          onChanged: _changeDiscovery,
        ),
      ])),
      if (widget.preferences.storageError != null) Padding(
        padding: const EdgeInsets.all(10),
        child: Text(widget.preferences.storageError!,
          style: TextStyle(color: Theme.of(context).colorScheme.error)),
      ),
      const _GroupLabel('Verbindung & Meldungen'),
      Card(child: Column(children: [
        const ListTile(
          leading: Icon(Icons.lan_outlined),
          title: Text('Verbindung'),
          subtitle: Text('Lokal über WLAN · kein Cloud-Konto erforderlich'),
        ),
        const Divider(height: 1, indent: 64),
        ListTile(
          leading: const Icon(Icons.notifications_outlined),
          title: const Text('Benachrichtigungen'),
          subtitle: const Text('Status und geplante Warnmeldungen'),
          trailing: const Icon(Icons.chevron_right),
          onTap: () => Navigator.push(context, MaterialPageRoute<void>(
            builder: (_) => const _NotificationsPage(),
          )),
        ),
      ])),
      const _GroupLabel('Hilfe & Rechtliches'),
      Card(child: Column(children: [
        _InfoItem(icon: Icons.business_outlined, title: 'Impressum',
          body: 'Die Anbieterkennzeichnung muss vor einer öffentlichen Veröffentlichung mit den tatsächlichen Angaben des Herausgebers ergänzt werden.'),
        const Divider(height: 1, indent: 64),
        _InfoItem(icon: Icons.privacy_tip_outlined, title: 'Datenschutz',
          body: 'ReefSweep steuert Geräte derzeit lokal im WLAN. Eine vollständige Datenschutzerklärung mit Verantwortlichem, Datenverarbeitung und Kontakt muss vor der Veröffentlichung ergänzt und öffentlich verlinkt werden.'),
        const Divider(height: 1, indent: 64),
        _InfoItem(icon: Icons.support_agent_outlined, title: 'Kontakt & Support',
          body: 'Supportadresse und Website werden vor der Veröffentlichung eingetragen. Bitte keine Zugangsdaten oder WLAN-Passwörter in Fehlerberichten versenden.'),
      ])),
      const SizedBox(height: 16),
      const Center(child: ReefVersionLabel()),
      Center(child: Text('ReefSweep · lokale Entwicklungsfassung',
        style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant, fontSize: 12))),
    ]),
  );
}

class _GroupLabel extends StatelessWidget {
  final String text;
  const _GroupLabel(this.text);
  @override
  Widget build(BuildContext context) => Padding(
    padding: const EdgeInsets.fromLTRB(4, 19, 0, 9),
    child: Text(text.toUpperCase(),
      style: Theme.of(context).textTheme.labelSmall?.copyWith(
        color: Theme.of(context).colorScheme.primary, letterSpacing: 1.25)),
  );
}

class _InfoItem extends StatelessWidget {
  final IconData icon;
  final String title;
  final String body;
  const _InfoItem({required this.icon, required this.title, required this.body});
  @override
  Widget build(BuildContext context) => ListTile(
    leading: Icon(icon),
    title: Text(title),
    trailing: const Icon(Icons.chevron_right),
    onTap: () => Navigator.push(context, MaterialPageRoute<void>(
      builder: (_) => Scaffold(
        appBar: AppBar(title: Text(title)),
        body: Padding(padding: const EdgeInsets.all(20),
          child: SelectableText(body, style: const TextStyle(height: 1.6))),
      ),
    )),
  );
}

class _NotificationsPage extends StatelessWidget {
  const _NotificationsPage();
  @override
  Widget build(BuildContext context) => Scaffold(
    appBar: AppBar(title: const Text('Benachrichtigungen')),
    body: ListView(padding: ReefUi.pagePadding, children: [
      Card(child: Padding(padding: ReefUi.cardInsets, child: Column(
        crossAxisAlignment: CrossAxisAlignment.start, children: [
          Icon(Icons.notifications_paused_outlined, size: 32),
          SizedBox(height: 12),
          Text('Push-Benachrichtigungen noch nicht verfügbar',
            style: TextStyle(fontWeight: FontWeight.bold, fontSize: 16)),
          SizedBox(height: 8),
          Text('Geplant sind Meldungen zu Motorstörungen, längerem Offline-Status und Firmware-Updates. '
            'Für zuverlässige Warnungen bei geschlossener App ist später ein dauerhaft erreichbarer Dienst erforderlich.'),
        ],
      ))),
      SizedBox(height: 8),
      Text('Der aktuelle Online-/Offline-Status ist direkt bei der jeweiligen Dreheinheit sichtbar.',
        style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant)),
    ]),
  );
}
