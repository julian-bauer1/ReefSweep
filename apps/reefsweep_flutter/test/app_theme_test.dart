import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:reefsweep/src/app_preferences.dart';
import 'package:reefsweep/src/app_theme.dart';
import 'package:reefsweep/src/settings.dart';


class _MemoryPreferenceStore implements ReefPreferenceStore {
  final Map<String, bool> values = {};

  @override
  Future<bool?> getBool(String key) async => values[key];

  @override
  Future<void> setBool(String key, bool value) async {
    values[key] = value;
  }
}

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();

  test('existing installations default to dark mode and choice survives reload',
      () async {
    final store = _MemoryPreferenceStore();
    final preferences = ReefAppPreferences(store);
    await preferences.load();
    expect(preferences.darkMode, isTrue);
    await preferences.setDarkMode(false);
    expect(preferences.darkMode, isFalse);
    final reload = ReefAppPreferences(store);
    await reload.load();
    expect(reload.darkMode, isFalse);
    expect(reload.autoDiscovery, isTrue);
    await reload.setDarkMode(true);
    final reloadAgain = ReefAppPreferences(store);
    await reloadAgain.load();
    expect(reloadAgain.darkMode, isTrue);
  });

  testWidgets('settings switch applies light and dark immediately',
      (tester) async {
    final store = _MemoryPreferenceStore();
    final preferences = ReefAppPreferences(store);
    await preferences.load();
    await tester.pumpWidget(AnimatedBuilder(
      animation: preferences,
      builder: (context, _) => MaterialApp(
        theme: ReefAppTheme.light(),
        darkTheme: ReefAppTheme.dark(),
        themeMode: preferences.darkMode ? ThemeMode.dark : ThemeMode.light,
        home: ReefSettingsPage(
          preferences: preferences,
          onAutoDiscoveryChanged: (_) {},
        ),
      ),
    ));
    await tester.pumpAndSettle();
    Brightness current() => Theme.of(tester.element(find.byType(ReefSettingsPage))).brightness;
    expect(current(), Brightness.dark);
    expect(find.byKey(const Key('dark-mode-toggle')), findsOneWidget);
    await tester.tap(find.byKey(const Key('dark-mode-toggle')));
    await tester.pumpAndSettle();
    expect(current(), Brightness.light);
    expect(find.text('Helle Darstellung auf allen Seiten'), findsOneWidget);
    await tester.tap(find.byKey(const Key('dark-mode-toggle')));
    await tester.pumpAndSettle();
    expect(current(), Brightness.dark);
    expect(tester.takeException(), isNull);
    await tester.pumpWidget(const SizedBox.shrink());
    preferences.dispose();
  });
}
