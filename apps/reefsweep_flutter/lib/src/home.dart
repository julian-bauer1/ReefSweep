import 'dart:async';
import 'package:flutter/material.dart';
import 'version_label.dart';
import 'app_preferences.dart';
import 'app_theme.dart';
import 'app_state.dart';
import 'add_device.dart';
import 'device.dart';
import 'models.dart';
import 'settings.dart';

/// Root navigation only. Device controls and their calibrated arc are unchanged.
/// An offline registered unit is still registered: never offer demo as a fallback.
class ReefHome extends StatefulWidget {
  final ReefAppState state;
  final ReefAppPreferences? preferences;
  const ReefHome({super.key, required this.state, this.preferences});

  @override
  State<ReefHome> createState() => _ReefHomeState();
}

class _ReefHomeState extends State<ReefHome> with WidgetsBindingObserver {
  late final ReefAppState state;
  late final ReefAppPreferences preferences;

  @override
  void initState() {
    super.initState();
    state = widget.state;
    preferences = widget.preferences ?? ReefAppPreferences();
    WidgetsBinding.instance.addObserver(this);
    state.addListener(_changed);
    state.initialize().then((_) {
      if (mounted && preferences.autoDiscovery) unawaited(state.scan());
    });
  }

  void _changed() {
    if (mounted) setState(() {});
  }

  @override
  void didChangeAppLifecycleState(AppLifecycleState lifecycle) {
    if (lifecycle == AppLifecycleState.resumed && preferences.autoDiscovery) {
      unawaited(state.rescan());
    }
  }

  @override
  void dispose() {
    WidgetsBinding.instance.removeObserver(this);
    state.removeListener(_changed);
    super.dispose();
  }

  Future<void> _addDevice() async {
    await Navigator.push<void>(context, MaterialPageRoute(
      builder: (_) => ReefAddDevicePage(state: state),
    ));
    if (mounted && preferences.autoDiscovery) unawaited(state.rescan());
  }

  void _openSettings() {
    Navigator.push(context, MaterialPageRoute<void>(
      builder: (_) => ReefSettingsPage(
        preferences: preferences,
        onAutoDiscoveryChanged: (enabled) {
          if (enabled) {
            unawaited(state.rescan());
          } else {
            unawaited(state.stopDiscovery());
          }
        },
      ),
    ));
  }

  Future<void> _refresh() async {
    await state.refresh();
    if (preferences.autoDiscovery) await state.rescan();
  }

  @override
  Widget build(BuildContext context) {
    final devices = state.devices.values.toList()
      ..sort((a, b) => a.name.compareTo(b.name));
    return Scaffold(
      appBar: AppBar(
        titleSpacing: 15,
        title: Row(mainAxisSize: MainAxisSize.min, children: [
          ClipRRect(
            borderRadius: BorderRadius.circular(8),
            child: Image.asset('assets/branding/reefsweep_white.png',
              width: 36, height: 36, fit: BoxFit.contain,
              semanticLabel: 'ReefSweep-Logo'),
          ),
          const SizedBox(width: 10),
          Text('ReefSweep'),
        ]),
        actions: [
          IconButton(
            tooltip: 'Geräte suchen',
            onPressed: state.rescan,
            icon: Icon(Icons.wifi_find_rounded),
          ),
          IconButton(
            tooltip: 'Dreheinheit hinzufügen',
            onPressed: _addDevice,
            icon: Icon(Icons.add_circle_outline_rounded),
          ),
          IconButton(
            tooltip: 'Einstellungen',
            onPressed: _openSettings,
            icon: Icon(Icons.settings_rounded),
          ),
        ],
      ),
      body: RefreshIndicator(
        onRefresh: _refresh,
        child: _devicesPage(devices),
      ),
    );
  }

  Widget _devicesPage(List<ReefDevice> devices) => ListView(
    padding: ReefUi.pagePadding,
    children: [
      Text('Meine Dreheinheiten',
        style: Theme.of(context).textTheme.headlineSmall),
      const SizedBox(height: 4),
      Text(devices.isEmpty
          ? 'Finde eine Dreheinheit im WLAN oder richte eine neue ein.'
          : '${devices.length} ${devices.length == 1 ? 'Dreheinheit' : 'Dreheinheiten'} eingerichtet',
        style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant)),
      const SizedBox(height: 4),
      const ReefVersionLabel(),
      for (final unit in state.discovered.values.where((d) => !state.devices.containsKey(d.id) && d.host != '192.168.4.1'))
        ListTile(leading: const Icon(Icons.wifi_find), title: Text('Gefunden · ${unit.name}'),
          subtitle: Text(unit.host), onTap: _addDevice),
      if (state.error != null) Padding(
        padding: const EdgeInsets.only(top: 12),
        child: Text(state.error!, style: TextStyle(color: Theme.of(context).colorScheme.tertiary)),
      ),
      const SizedBox(height: 15),
      if (devices.isEmpty) ...[
        Card(child: Padding(
          padding: const EdgeInsets.fromLTRB(22, 27, 22, 25),
          child: Column(children: [
            Icon(Icons.wifi_find_rounded, color: Theme.of(context).colorScheme.primary, size: 65),
            const SizedBox(height: 12),
            Text('Noch keine Dreheinheit eingerichtet',
              style: Theme.of(context).textTheme.titleMedium,
              textAlign: TextAlign.center),
            const SizedBox(height: 7),
            Text('Suche im Heim-WLAN oder verbinde dich zum Einrichten mit dem ReefSweep-Access-Point.',
              style: TextStyle(color: Theme.of(context).colorScheme.onSurfaceVariant), textAlign: TextAlign.center),
          ]),
        )),
        const SizedBox(height: 10),
      ] else ...[
        ...devices.map(_deviceCard),
        const SizedBox(height: 8),
      ],
      FilledButton.icon(
        onPressed: _addDevice,
        icon: Icon(Icons.add),
        label: Text(devices.isEmpty
          ? 'Dreheinheit hinzufügen' : 'Weitere Dreheinheit hinzufügen'),
      ),
      // Demo is a discovery aid, never a fallback for a temporarily offline unit.
      if (devices.isEmpty) ...[
        const SizedBox(height: 14),
        Card(child: ListTile(
          leading: Icon(Icons.science_outlined, color: Theme.of(context).colorScheme.primary),
          title: Text('Demo-Modus'),
          subtitle: Text('Die App ohne Hardware kennenlernen'),
          trailing: Icon(Icons.chevron_right),
          onTap: () => Navigator.push(context, MaterialPageRoute(
            builder: (_) => ReefDevicePage(state: state, id: 'demo', demo: true))),
        )),
      ],
    ],
  );

  Future<void> _remove(ReefDevice d, bool reset) async {
    final confirmed = await showDialog<bool>(context: context, builder: (ctx) => AlertDialog(
      title: Text(reset ? 'WLAN der Dreheinheit löschen?' : 'Aus dieser App entfernen?'),
      content: Text('${d.name} · ${d.id}\n\n${reset
        ? "Nur bei Motor AUS. Die Einheit löscht ihre WLAN-Daten und startet neu. Die Profile bleiben erhalten."
        : "Das Gerät bleibt im WLAN und läuft gegebenenfalls weiter. Du kannst es später erneut hinzufügen."}'),
      actions: [
        TextButton(onPressed: () => Navigator.pop(ctx,false), child: const Text('Abbrechen')),
        FilledButton(onPressed: () => Navigator.pop(ctx,true), child: Text(reset ? 'WLAN löschen' : 'Entfernen')),
      ]));
    if (!mounted || confirmed != true) return;
    try {
      if (reset) {
        final api = state.api;
        await api.assertIdentity(d.host, d.id);
        final s = await api.status(d.host);
        if (s.armed || s.mode != 'STOPPED') throw StateError('Bitte zuerst Motor AUS wählen.');
        if (!mounted) return;
        final result = await api.post(d.host, 'wifi/reset', {'device_id':d.id});
        if (result['restarting'] != true) throw StateError('Neustart nicht bestätigt.');
      }
      await state.forget(d.id);
      if (mounted && reset) await _addDevice();
    } catch(e) {
      if (mounted) ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text('$e')));
    }
  }

  Widget _deviceCard(ReefDevice device) {
    final status = state.statuses[device.id];
    final online = !state.offline.contains(device.id) && status != null;
    final fault = online && status.fault;
    return Card(child: ListTile(
      contentPadding: const EdgeInsets.symmetric(horizontal: 15, vertical: 8),
      leading: Container(
        width: 44, height: 44,
        decoration: BoxDecoration(
          color: Theme.of(context).colorScheme.primaryContainer, borderRadius: BorderRadius.circular(12)),
        child: Icon(online ? Icons.wifi_rounded : Icons.wifi_off_rounded,
          color: online ? Theme.of(context).colorScheme.primary : Theme.of(context).colorScheme.onSurfaceVariant),
      ),
      title: Text(device.name, style: const TextStyle(fontWeight: FontWeight.w600)),
      subtitle: Padding(
        padding: const EdgeInsets.only(top: 5),
        child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
          Text(online
            ? '${status.mode} · ${status.angle.toStringAsFixed(1)}° · Zone ${status.activeZone + 1}/${status.zoneCount}'
            : 'Offline · zuletzt ${device.host}',
            maxLines: 2, overflow: TextOverflow.ellipsis),
          const SizedBox(height: 4),
          Text(fault ? '● Online · Motorfehler' : online ? '● Online' : '● Offline',
            style: TextStyle(fontSize: 12,
              color: fault ? Theme.of(context).colorScheme.error : online ? Theme.of(context).colorScheme.primary : Theme.of(context).colorScheme.tertiary)),
        ]),
      ),
      trailing: PopupMenuButton<String>(
        tooltip: 'Dreheinheit verwalten',
        onSelected: (choice) => _remove(device,choice=='reset'),
        itemBuilder: (_) => [
          const PopupMenuItem(value:'forget',child:Text('Aus App entfernen')),
          PopupMenuItem(value:'reset',enabled:online,child:const Text('WLAN löschen und neu einrichten')),
        ]),
      onTap: () => Navigator.push(context, MaterialPageRoute(
        builder: (_) => ReefDevicePage(state: state, id: device.id))),
    ));
  }


}
