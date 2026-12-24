import 'package:flutter/material.dart';
import 'src/api.dart';
import 'src/app_state.dart';
import 'src/device_store.dart';
import 'src/home.dart';
import 'src/app_preferences.dart';
import 'src/app_theme.dart';

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  final preferences = ReefAppPreferences();
  await preferences.load();
  runApp(ReefSweepApp(
    state: ReefAppState(ReefApi(), ReefDeviceStore()),
    preferences: preferences,
  ));
}

class ReefSweepApp extends StatelessWidget {
  final ReefAppState state;
  final ReefAppPreferences? preferences;
  const ReefSweepApp({super.key, required this.state, this.preferences});
  @override
  Widget build(BuildContext context) {
    final saved = preferences;
    if (saved == null) return _app(ThemeMode.dark);
    return AnimatedBuilder(
      animation: saved,
      builder: (context, _) => _app(
        saved.darkMode ? ThemeMode.dark : ThemeMode.light,
      ),
    );
  }

  Widget _app(ThemeMode mode) => MaterialApp(
    title: 'ReefSweep',
    debugShowCheckedModeBanner: false,
    theme: ReefAppTheme.light(),
    darkTheme: ReefAppTheme.dark(),
    themeMode: mode,
    home: ReefHome(state: state, preferences: preferences),
  );
}
