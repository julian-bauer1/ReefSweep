import 'package:flutter/material.dart';

/// Shared layout tokens used throughout the app. Keeping these values here
/// prevents profile, device and settings screens from drifting apart again.
abstract final class ReefUi {
  static const double page = 16;
  static const double section = 20;
  static const double cardPadding = 16;
  static const double fieldGap = 14;
  static const double itemGap = 12;
  static const double compactGap = 8;
  static const double cardRadius = 18;
  static const double fieldRadius = 14;
  static const double iconSize = 24;
  static const double touchTarget = 48;

  static const EdgeInsets pagePadding = EdgeInsets.fromLTRB(page, section, page, 28);
  static const EdgeInsets cardInsets = EdgeInsets.all(cardPadding);
}

/// Shared colour and component system. All screens inherit the root
/// MaterialApp Theme instead of imposing local typography or palettes.
abstract final class ReefAppTheme {
  static const _seed = Color(0xff13b8aa);

  static ThemeData light() => _build(Brightness.light);
  static ThemeData dark() => _build(Brightness.dark);

  static ThemeData _build(Brightness brightness) {
    final isDark = brightness == Brightness.dark;
    final background = isDark ? const Color(0xff09151d) : const Color(0xffeff6fa);
    final card = isDark ? const Color(0xff162c38) : Colors.white;
    final scheme = ColorScheme.fromSeed(
      seedColor: _seed,
      brightness: brightness,
      surface: isDark ? const Color(0xff0d202a) : const Color(0xfff7fafc),
    );
    final base = ThemeData(useMaterial3: true, colorScheme: scheme).textTheme;
    final textTheme = base.copyWith(
      headlineSmall: base.headlineSmall?.copyWith(fontWeight: FontWeight.w700),
      titleLarge: base.titleLarge?.copyWith(fontWeight: FontWeight.w700),
      titleMedium: base.titleMedium?.copyWith(fontWeight: FontWeight.w600),
      labelLarge: base.labelLarge?.copyWith(fontWeight: FontWeight.w600),
      bodySmall: base.bodySmall?.copyWith(color: scheme.onSurfaceVariant),
    );
    final fieldBorder = OutlineInputBorder(
      borderRadius: BorderRadius.circular(ReefUi.fieldRadius),
    );
    return ThemeData(
      useMaterial3: true,
      colorScheme: scheme,
      textTheme: textTheme,
      scaffoldBackgroundColor: background,
      appBarTheme: AppBarTheme(
        backgroundColor: background,
        foregroundColor: scheme.onSurface,
        centerTitle: false,
        titleTextStyle: textTheme.headlineSmall?.copyWith(color: scheme.onSurface),
      ),
      cardTheme: CardThemeData(
        color: card,
        elevation: 0,
        margin: EdgeInsets.zero,
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(ReefUi.cardRadius),
          side: BorderSide(color: scheme.outlineVariant.withValues(alpha: .55)),
        ),
      ),
      inputDecorationTheme: InputDecorationTheme(
        filled: true,
        fillColor: card,
        contentPadding: const EdgeInsets.symmetric(horizontal: 16, vertical: 16),
        border: fieldBorder,
        enabledBorder: fieldBorder,
        focusedBorder: fieldBorder.copyWith(
          borderSide: BorderSide(color: scheme.primary, width: 2),
        ),
      ),
      filledButtonTheme: FilledButtonThemeData(
        style: FilledButton.styleFrom(
          minimumSize: const Size(0, ReefUi.touchTarget),
          shape: RoundedRectangleBorder(
            borderRadius: BorderRadius.circular(ReefUi.fieldRadius),
          ),
        ),
      ),
      outlinedButtonTheme: OutlinedButtonThemeData(
        style: OutlinedButton.styleFrom(
          minimumSize: const Size(0, ReefUi.touchTarget),
          shape: RoundedRectangleBorder(
            borderRadius: BorderRadius.circular(ReefUi.fieldRadius),
          ),
        ),
      ),
      navigationBarTheme: NavigationBarThemeData(
        height: 72,
        labelTextStyle: WidgetStatePropertyAll(textTheme.labelMedium),
      ),
    );
  }
}
