#!/usr/bin/env python3
"""Source invariants for the v024 Flutter appearance switch (not Dart compile)."""
from pathlib import Path
root = Path(__file__).resolve().parents[1] / 'apps/reefsweep_flutter'
main = (root / 'lib/main.dart').read_text(encoding='utf-8')
settings = (root / 'lib/src/settings.dart').read_text(encoding='utf-8')
preferences = (root / 'lib/src/app_preferences.dart').read_text(encoding='utf-8')
profile = (root / 'lib/src/profiles_page.dart').read_text(encoding='utf-8')
editor = (root / 'lib/src/profile_editor.dart').read_text(encoding='utf-8')
theme = (root / 'lib/src/app_theme.dart').read_text(encoding='utf-8')
assert 'theme: ReefAppTheme.light()' in main
assert 'darkTheme: ReefAppTheme.dark()' in main
assert 'themeMode: mode' in main and 'AnimatedBuilder(' in main
assert 'reefsweep.dark_mode.v1' in preferences
assert 'setDarkMode(bool enabled)' in preferences and '_store.setBool(darkModeKey, enabled)' in preferences
assert "Key('dark-mode-toggle')" in settings and 'onChanged: _changeDarkMode' in settings
assert 'reefProfilesTheme' not in profile + editor
assert 'Theme.of(context).colorScheme' in profile + editor
assert '_ScheduleClockPainter(this.schedule, this.minute, this.scheme, {this.activeBoundary})' in profile
assert '_ProfileArcPainter(this.profile, this.color, this.scheme)' in editor
assert 'static ThemeData light()' in theme and 'static ThemeData dark()' in theme
for path in root.glob('lib/src/*.dart'):
    code = path.read_text(encoding='utf-8')
    assert 'Colors.white70' not in code, path
    assert 'Colors.white54' not in code, path
assert (root / 'test/app_theme_test.dart').is_file()
assert (root / 'test/profiles_theme_test.dart').is_file()
print('PASS: unified Flutter dark/light source contract; compile and widget tests require Flutter SDK')
