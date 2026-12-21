package com.zorex;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Toast;

public class MainActivity extends Activity {
    private static final String KEY = "zorex_keys";
    private static final String GAME = "com.proximabeta.mf.uamo";
    private WebView wv;

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        wv = new WebView(this);
        wv.getSettings().setJavaScriptEnabled(true);
        wv.getSettings().setDomStorageEnabled(true);
        wv.setBackgroundColor(0xFF050304);
        wv.setWebViewClient(new WebViewClient());
        wv.addJavascriptInterface(new Native(), "ZorexNative");
        wv.loadUrl("file:///android_asset/loader.html");
        setContentView(wv);
    }

    private void showToast(final String msg) {
        runOnUiThread(() -> Toast.makeText(this, msg, Toast.LENGTH_SHORT).show());
    }

    private void launchGame() {
        Intent i = getPackageManager().getLaunchIntentForPackage(GAME);
        if (i != null) {
            i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            startActivity(i);
        } else {
            showToast("Игра не найдена");
        }
    }

    public class Native {
        @JavascriptInterface
        public void requestOverlay() {
            if (Build.VERSION.SDK_INT >= 23 && !Settings.canDrawOverlays(MainActivity.this)) {
                Intent i = new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                        Uri.parse("package:" + getPackageName()));
                startActivity(i);
            } else {
                showToast("Оверлей уже разрешён");
            }
        }

        @JavascriptInterface
        public void start(String key) {
            if (!KEY.equals(key)) {
                showToast("Неверный ключ");
                return;
            }
            if (!Settings.canDrawOverlays(MainActivity.this)) {
                showToast("Разреши оверлей");
                return;
            }
            ShizukuBridge.requestPerm();
            Intent svc = new Intent(MainActivity.this, OverlayService.class);
            if (Build.VERSION.SDK_INT >= 26) startForegroundService(svc);
            else startService(svc);
            launchGame();
            finish();
        }
    }
}
