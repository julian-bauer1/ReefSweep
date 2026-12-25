package io.reefsweep.setup;

import android.app.Activity;
import android.content.pm.PackageManager;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.NetworkRequest;
import android.net.wifi.WifiNetworkSpecifier;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.PatternMatcher;
import io.flutter.embedding.engine.plugins.FlutterPlugin;
import io.flutter.embedding.engine.plugins.activity.ActivityAware;
import io.flutter.embedding.engine.plugins.activity.ActivityPluginBinding;
import io.flutter.plugin.common.MethodChannel;
import io.flutter.plugin.common.PluginRegistry;

public final class ReefSetupPlugin implements FlutterPlugin, ActivityAware,
        PluginRegistry.RequestPermissionsResultListener {
    private static final int REQUEST = 4271;
    private MethodChannel channel;
    private ActivityPluginBinding binding;
    private ConnectivityManager manager;
    private ConnectivityManager.NetworkCallback callback;
    private MethodChannel.Result pending;
    private boolean bound;
    private final Handler ui = new Handler(Looper.getMainLooper());

    @Override public void onAttachedToEngine(FlutterPluginBinding engine) {
        manager = (ConnectivityManager) engine.getApplicationContext().getSystemService(Activity.CONNECTIVITY_SERVICE);
        channel = new MethodChannel(engine.getBinaryMessenger(), "io.reefsweep/setup");
        channel.setMethodCallHandler((call, result) -> {
            if (call.method.equals("release")) { release(); result.success(null); return; }
            if (!call.method.equals("connect")) { result.notImplemented(); return; }
            if (binding == null || Build.VERSION.SDK_INT < 29 || pending != null) {
                result.success(false); return;
            }
            release();
            pending = result;
            Activity activity = binding.getActivity();
            String[] permissions = Build.VERSION.SDK_INT >= 33
                ? new String[]{"android.permission.NEARBY_WIFI_DEVICES"}
                : new String[]{"android.permission.ACCESS_COARSE_LOCATION","android.permission.ACCESS_FINE_LOCATION"};
            try {
                for (String p : permissions) {
                    if (activity.checkSelfPermission(p) != PackageManager.PERMISSION_GRANTED) {
                        activity.requestPermissions(permissions, REQUEST); return;
                    }
                }
                request();
            } catch (RuntimeException e) { release(); }
        });
    }

    @Override public boolean onRequestPermissionsResult(int code, String[] permissions, int[] grants) {
        if (code != REQUEST || pending == null) return false;
        if (grants.length == 0) { release(); return true; }
        for (int grant : grants) if (grant != PackageManager.PERMISSION_GRANTED) {
            release(); return true;
        }
        request(); return true;
    }

    private void request() {
        if (Build.VERSION.SDK_INT < 29) { release(); return; }
        try {
            WifiNetworkSpecifier spec = new WifiNetworkSpecifier.Builder()
                .setSsidPattern(new PatternMatcher("ReefSweep-", PatternMatcher.PATTERN_PREFIX)).build();
            NetworkRequest req = new NetworkRequest.Builder()
                .addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
                .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
                .setNetworkSpecifier(spec).build();
            callback = new ConnectivityManager.NetworkCallback() {
                @Override public void onAvailable(Network n) {
                    ui.post(() -> {
                        if (callback != this || pending == null) return;
                        try {
                            bound = manager.bindProcessToNetwork(n);
                            if (!bound) { release(); return; }
                            finish(true);
                        } catch (RuntimeException e) { release(); }
                    });
                }
                @Override public void onLost(Network n) { onUnavailable(); }
                @Override public void onUnavailable() {
                    ui.post(() -> { if (callback == this) release(); });
                }
            };
            manager.requestNetwork(req, callback, 60000);
        } catch (RuntimeException e) { release(); }
    }

    private void finish(boolean ok) {
        MethodChannel.Result result = pending;
        pending = null;
        if (result != null) result.success(ok);
    }
    private void release() {
        if (bound) { manager.bindProcessToNetwork(null); bound = false; }
        if (callback != null) {
            try { manager.unregisterNetworkCallback(callback); } catch (RuntimeException ignored) {}
            callback = null;
        }
        finish(false);
    }
    @Override public void onAttachedToActivity(ActivityPluginBinding b) {
        binding = b; b.addRequestPermissionsResultListener(this);
    }
    @Override public void onDetachedFromActivity() {
        release();
        if (binding != null) binding.removeRequestPermissionsResultListener(this);
        binding = null;
    }
    @Override public void onDetachedFromActivityForConfigChanges() { onDetachedFromActivity(); }
    @Override public void onReattachedToActivityForConfigChanges(ActivityPluginBinding b) { onAttachedToActivity(b); }
    @Override public void onDetachedFromEngine(FlutterPluginBinding engine) {
        release(); channel.setMethodCallHandler(null);
    }
}
