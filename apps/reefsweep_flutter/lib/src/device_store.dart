import 'dart:convert';
import 'package:shared_preferences/shared_preferences.dart';
import 'models.dart';

class ReefDeviceStore {
  static const _key = 'reefsweep.devices.v1';
  // Initialize the plugin lazily: in-memory test stores override load/save.
  // Production behavior is unchanged when preferences are actually accessed.
  final SharedPreferencesAsync? _injectedPreferences;
  ReefDeviceStore([SharedPreferencesAsync? preferences])
      : _injectedPreferences = preferences;
  late final SharedPreferencesAsync _preferences =
      _injectedPreferences ?? SharedPreferencesAsync();

  Future<List<ReefDevice>> load() async {
    final raw = await _preferences.getString(_key);
    if (raw == null) return [];
    try {
      final decoded = jsonDecode(raw);
      if (decoded is! List) return [];
      return decoded.map((v) => ReefDevice.fromStorage(Map<String, dynamic>.from(v as Map))).toList();
    } catch (_) { return []; }
  }
  Future<void> save(List<ReefDevice> devices) async =>
    _preferences.setString(_key, jsonEncode(devices.map((v) => v.toStorage()).toList()));
}
