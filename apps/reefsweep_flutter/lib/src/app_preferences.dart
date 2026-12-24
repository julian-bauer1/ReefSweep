import 'package:flutter/foundation.dart';
import 'package:shared_preferences/shared_preferences.dart';

abstract class ReefPreferenceStore {
  Future<bool?> getBool(String key);
  Future<void> setBool(String key, bool value);
}

class ReefSharedPreferencesStore implements ReefPreferenceStore {
  final SharedPreferencesAsync _delegate;

  ReefSharedPreferencesStore([SharedPreferencesAsync? delegate])
      : _delegate = delegate ?? SharedPreferencesAsync();

  @override
  Future<bool?> getBool(String key) => _delegate.getBool(key);

  @override
  Future<void> setBool(String key, bool value) =>
      _delegate.setBool(key, value);
}

/// Global, device-independent application options.
/// Kept separate from ReefDeviceStore: never alters device IDs or pairing.
class ReefAppPreferences extends ChangeNotifier {
  static const autoDiscoveryKey = 'reefsweep.auto_discovery.v1';
  static const darkModeKey = 'reefsweep.dark_mode.v1';

  final ReefPreferenceStore _store;

  ReefAppPreferences([ReefPreferenceStore? store])
      : _store = store ?? ReefSharedPreferencesStore();

  bool autoDiscovery = true;
  bool darkMode = true; // Keep the existing appearance for upgrades.
  String? storageError;

  Future<void> load() async {
    try {
      autoDiscovery = await _store.getBool(autoDiscoveryKey) ?? true;
      darkMode = await _store.getBool(darkModeKey) ?? true;
      storageError = null;
    } catch (_) {
      // Android local storage may temporarily be unavailable during startup.
      // Continue with safe default rather than preventing app launch.
      storageError = 'App-Einstellungen konnten nicht geladen werden.';
    }
    notifyListeners();
  }

  Future<void> setAutoDiscovery(bool enabled) async {
    if (autoDiscovery == enabled) return;
    autoDiscovery = enabled;
    notifyListeners();
    try {
      await _store.setBool(autoDiscoveryKey, enabled);
      storageError = null;
    } catch (_) {
      storageError = 'Gerätesuche-Einstellung konnte nicht gespeichert werden.';
    }
    notifyListeners();
  }

  Future<void> setDarkMode(bool enabled) async {
    if (darkMode == enabled) return;
    darkMode = enabled;
    notifyListeners(); // Theme switches immediately; no app or route restart.
    try {
      await _store.setBool(darkModeKey, enabled);
      storageError = null;
    } catch (_) {
      storageError = 'Darstellung konnte nicht gespeichert werden.';
    }
    notifyListeners();
  }
}
