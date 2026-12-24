import 'dart:math' as math;

import 'package:flutter/material.dart';

import 'models.dart';

const zoneColors = <Color>[
  Color(0xff1fbbaa),
  Color(0xff55abf6),
  Color(0xfff3b85f),
  Color(0xffa98ff7),
  Color(0xfff77f9c),
  Color(0xff80d07d),
];

/// Physical ReefSweep angle view. The visible sector follows the calibrated
/// mechanical travel instead of assuming a fixed -90..+90 semicircle.
class ReefArc extends StatelessWidget {
  final ReefZones? zones;
  final double position;
  const ReefArc({super.key, required this.zones, required this.position});

  @override
  Widget build(BuildContext context) {
    final low = zones?.minSafety ?? -90.0;
    final high = zones?.maxSafety ?? 90.0;
    final span = (high - low).clamp(1.0, 360.0).toDouble();
    final extended = span > 200.0;
    return AspectRatio(
      aspectRatio: extended ? 1.0 : 2.05,
      child: CustomPaint(
        painter: _ArcPainter(
          zones,
          position,
          Theme.of(context).colorScheme.onSurfaceVariant,
          Theme.of(context).colorScheme.surfaceContainerHighest,
          Theme.of(context).colorScheme.surface,
        ),
        child: Align(
          alignment: extended ? Alignment.center : const Alignment(0, 0.42),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              Text(
                '${position.toStringAsFixed(1)}°',
                style: Theme.of(context).textTheme.headlineMedium,
              ),
              Text(
                'Sollposition',
                style: TextStyle(
                  fontSize: 12,
                  color: Theme.of(context).colorScheme.onSurfaceVariant,
                ),
              ),
            ],
          ),
        ),
      ),
    );
  }
}

class _ArcPainter extends CustomPainter {
  final ReefZones? zones;
  final double angle;
  final Color labelColor;
  final Color ringColor;
  final Color markerFill;
  _ArcPainter(
    this.zones,
    this.angle,
    this.labelColor,
    this.ringColor,
    this.markerFill,
  );

  @override
  void paint(Canvas canvas, Size size) {
    final low = zones?.minSafety ?? -90.0;
    final high = zones?.maxSafety ?? 90.0;
    final span = (high - low).clamp(1.0, 360.0).toDouble();
    final extended = span > 200.0;
    final center = extended
        ? Offset(size.width / 2, size.height / 2)
        : Offset(size.width / 2, size.height * .78);
    final r = extended
        ? math.min(size.width, size.height) * .34
        : math.min(size.width * .37, size.height * .60);

    double rad(double degrees) => (270 + degrees) * math.pi / 180;
    Offset point(double degrees, [double? radius]) {
      final rr = radius ?? r;
      return Offset(
        center.dx + math.cos(rad(degrees)) * rr,
        center.dy + math.sin(rad(degrees)) * rr,
      );
    }

    final ring = Paint()
      ..style = PaintingStyle.stroke
      ..strokeWidth = 13
      ..strokeCap = StrokeCap.butt;
    final rect = Rect.fromCircle(center: center, radius: r);
    ring.color = ringColor;
    canvas.drawArc(rect, rad(low), span * math.pi / 180, false, ring);

    if (zones != null && zones!.validate() == null) {
      final edges = <double>[zones!.left, ...zones!.boundaries, zones!.right];
      for (var i = 0; i < zones!.count; i++) {
        ring.color = zoneColors[i % zoneColors.length];
        canvas.drawArc(
          rect,
          rad(edges[i]),
          (edges[i + 1] - edges[i]) * math.pi / 180,
          false,
          ring,
        );
      }
    }

    final tickStep = span <= 190 ? 30.0 : (span <= 280 ? 45.0 : 90.0);
    final ticks = <double>{low, high};
    var tick = (low / tickStep).ceil() * tickStep;
    while (tick < high) {
      ticks.add(tick);
      tick += tickStep;
    }
    if (low <= 0 && high >= 0) ticks.add(0);
    final sortedTicks = ticks.toList()..sort();
    for (final a in sortedTicks) {
      final start = point(a, r + 13);
      final end = point(a, r + 20);
      canvas.drawLine(
        start,
        end,
        Paint()
          ..color = labelColor
          ..strokeWidth = 1.2,
      );
      final shown = a.abs() < .001 ? '0°' : '${a.round()}°';
      final label = TextPainter(
        text: TextSpan(
          text: shown,
          style: TextStyle(color: labelColor, fontSize: 11),
        ),
        textDirection: TextDirection.ltr,
      )..layout();
      final anchor = point(a, r + 33);
      label.paint(canvas, anchor - Offset(label.width / 2, label.height / 2));
    }

    final marker = point(angle.clamp(low, high).toDouble());
    canvas.drawCircle(marker, 7, Paint()..color = markerFill);
    canvas.drawCircle(
      marker,
      7,
      Paint()
        ..color = labelColor
        ..style = PaintingStyle.stroke
        ..strokeWidth = 2,
    );
  }

  @override
  bool shouldRepaint(covariant _ArcPainter old) =>
      old.angle != angle ||
      old.zones != zones ||
      old.labelColor != labelColor ||
      old.ringColor != ringColor ||
      old.markerFill != markerFill;
}

/// Compatibility wrapper for older callers. Extended travel is now rendered
/// as a real circular sector, not as a linear progress bar.
class ReefTravelScale extends StatelessWidget {
  final ReefZones? zones;
  final double position;
  const ReefTravelScale({super.key, required this.zones, required this.position});

  @override
  Widget build(BuildContext context) => ReefArc(zones: zones, position: position);
}

/// Interactive variant used by zone editors. It keeps the same geometry as
/// [ReefArc], but exposes draggable handles for left/right and internal zone
/// boundaries. Touch targets are intentionally larger than the visible dots.
class ReefArcEditor extends StatefulWidget {
  final ReefZones zones;
  final double position;
  final List<double> handles;
  final void Function(int index, double angle) onHandleChanged;
  const ReefArcEditor({
    super.key,
    required this.zones,
    required this.position,
    required this.handles,
    required this.onHandleChanged,
  });

  @override
  State<ReefArcEditor> createState() => _ReefArcEditorState();
}

class _ReefArcEditorState extends State<ReefArcEditor> {
  int? _activeHandle;

  bool get _extended =>
      (widget.zones.maxSafety - widget.zones.minSafety).clamp(1.0, 360.0) > 200;

  Offset _center(Size size) => _extended
      ? Offset(size.width / 2, size.height / 2)
      : Offset(size.width / 2, size.height * .78);

  double _radius(Size size) => _extended
      ? math.min(size.width, size.height) * .34
      : math.min(size.width * .37, size.height * .60);

  bool get _fullCircle =>
      (widget.zones.maxSafety - widget.zones.minSafety) >= 359.5;

  double _handleRadius(int index, Size size) {
    final base = _radius(size);
    if (!_fullCircle || widget.handles.length < 2) return base;
    // At -180/+180 the first and last handles occupy the same angle. Offset
    // them radially so both endpoints remain independently touchable.
    if (index == 0) return base - 10;
    if (index == widget.handles.length - 1) return base + 10;
    return base;
  }

  Offset _point(double degrees, Size size, {int? handleIndex}) {
    final a = (270 + degrees) * math.pi / 180;
    final center = _center(size);
    final r = handleIndex == null ? _radius(size) : _handleRadius(handleIndex, size);
    return center + Offset(math.cos(a), math.sin(a)) * r;
  }

  int? _nearestHandle(Offset position, Size size) {
    int? best;
    final hitRadius = math.max(48.0, size.shortestSide * .12);
    var bestDistance = hitRadius;
    for (var i = 0; i < widget.handles.length; i++) {
      final distance =
          (position - _point(widget.handles[i], size, handleIndex: i)).distance;
      if (distance <= bestDistance) {
        best = i;
        bestDistance = distance;
      }
    }
    return best;
  }

  double _angleAt(Offset position, Size size) {
    final d = position - _center(size);
    var degrees = math.atan2(d.dy, d.dx) * 180 / math.pi - 270;
    while (degrees < -180) degrees += 360;
    while (degrees > 180) degrees -= 360;
    final index = _activeHandle;
    if (index != null && index >= 0 && index < widget.handles.length) {
      final current = widget.handles[index];
      // Unwrap around the handle being dragged. This keeps the two endpoints
      // of a full 360-degree travel distinct instead of making -180 jump to
      // +180 (or vice versa) while crossing the seam.
      while (degrees - current > 180) degrees -= 360;
      while (current - degrees > 180) degrees += 360;
    }
    return degrees;
  }

  void _select(Offset position, Size size) {
    final next = _nearestHandle(position, size);
    if (_activeHandle != next) setState(() => _activeHandle = next);
  }

  void _end() {
    if (_activeHandle != null) setState(() => _activeHandle = null);
  }

  @override
  Widget build(BuildContext context) {
    return AspectRatio(
      aspectRatio: _extended ? 1.0 : 2.05,
      child: LayoutBuilder(
        builder: (context, constraints) {
          final size = Size(constraints.maxWidth, constraints.maxHeight);
          return GestureDetector(
            behavior: HitTestBehavior.opaque,
            onPanDown: (details) => _select(details.localPosition, size),
            onPanStart: (details) => _select(details.localPosition, size),
            onPanUpdate: (details) {
              final index = _activeHandle;
              if (index == null) return;
              widget.onHandleChanged(index, _angleAt(details.localPosition, size));
            },
            onPanEnd: (_) => _end(),
            onPanCancel: _end,
            child: Stack(
              fit: StackFit.expand,
              children: [
                ReefArc(zones: widget.zones, position: widget.position),
                IgnorePointer(
                  child: CustomPaint(
                    painter: _ArcHandlePainter(
                      handles: widget.handles,
                      zones: widget.zones,
                      activeHandle: _activeHandle,
                      scheme: Theme.of(context).colorScheme,
                    ),
                  ),
                ),
              ],
            ),
          );
        },
      ),
    );
  }
}

class _ArcHandlePainter extends CustomPainter {
  final List<double> handles;
  final ReefZones zones;
  final int? activeHandle;
  final ColorScheme scheme;
  const _ArcHandlePainter({
    required this.handles,
    required this.zones,
    required this.activeHandle,
    required this.scheme,
  });

  @override
  void paint(Canvas canvas, Size size) {
    final span = (zones.maxSafety - zones.minSafety).clamp(1.0, 360.0).toDouble();
    final extended = span > 200;
    final center = extended
        ? Offset(size.width / 2, size.height / 2)
        : Offset(size.width / 2, size.height * .78);
    final r = extended
        ? math.min(size.width, size.height) * .34
        : math.min(size.width * .37, size.height * .60);
    final fullCircle = span >= 359.5 && handles.length >= 2;
    Offset point(double degrees, int index) {
      final a = (270 + degrees) * math.pi / 180;
      var handleRadius = r;
      if (fullCircle) {
        if (index == 0) handleRadius -= 10;
        if (index == handles.length - 1) handleRadius += 10;
      }
      return center + Offset(math.cos(a), math.sin(a)) * handleRadius;
    }

    for (var i = 0; i < handles.length; i++) {
      final active = i == activeHandle;
      final p = point(handles[i], i);
      canvas.drawCircle(p, active ? 14 : 11, Paint()..color = scheme.surface);
      canvas.drawCircle(
        p,
        active ? 8 : 6,
        Paint()..color = scheme.primary,
      );
      canvas.drawCircle(
        p,
        active ? 14 : 11,
        Paint()
          ..color = scheme.outline.withValues(alpha: .75)
          ..style = PaintingStyle.stroke
          ..strokeWidth = 1.5,
      );
    }
  }

  @override
  bool shouldRepaint(covariant _ArcHandlePainter old) =>
      old.handles != handles ||
      old.activeHandle != activeHandle ||
      old.zones != zones ||
      old.scheme != scheme;
}
