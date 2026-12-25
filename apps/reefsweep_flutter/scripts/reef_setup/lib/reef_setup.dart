import 'package:flutter/services.dart';

class ReefSetup {
  static const _channel = MethodChannel('io.reefsweep/setup');
  static Future<bool> connect() async =>
      await _channel.invokeMethod<bool>('connect') ?? false;
  static Future<void> release() async {
    try { await _channel.invokeMethod<void>('release'); }
    on MissingPluginException { /* manual setup on other platforms */ }
  }
}
