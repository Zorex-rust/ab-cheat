package com.zorex;
import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;

public class MainActivity extends Activity {
    private static final String KEY = "zorex_keys";
    private static final String GAME = "com.tencent.mf.uamo";

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        LinearLayout ll = new LinearLayout(this);
        ll.setOrientation(LinearLayout.VERTICAL);
        ll.setPadding(48, 96, 48, 48);
        TextView tv = new TextView(this);
        tv.setText("ZOREX LOADER");
        tv.setTextSize(24);
        ll.addView(tv);
        EditText et = new EditText(this);
        et.setHint("Ключ");
        ll.addView(et);
        Button perm = new Button(this);
        perm.setText("Разрешить оверлей");
        perm.setOnClickListener(v -> {
            if (Build.VERSION.SDK_INT >= 23 && !Settings.canDrawOverlays(this))
                startActivity(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION, Uri.parse("package:" + getPackageName())));
        });
        ll.addView(perm);
        Button start = new Button(this);
        start.setText("СТАРТ");
        start.setOnClickListener(v -> {
            if (!KEY.equals(et.getText().toString().trim())) {
                Toast.makeText(this, "Неверный ключ", Toast.LENGTH_SHORT).show(); return;
            }
            if (!Settings.canDrawOverlays(this)) {
                Toast.makeText(this, "Разреши оверлей", Toast.LENGTH_SHORT).show(); return;
            }
            ShizukuBridge.requestPerm();
            startForegroundService(new Intent(this, OverlayService.class));
            launchGame();
            finish();
        });
        ll.addView(start);
        setContentView(ll);
    }
    private void launchGame() {
        Intent i = getPackageManager().getLaunchIntentForPackage(GAME);
        if (i != null) { i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK); startActivity(i); }
        else Toast.makeText(this, "Игра не найдена", Toast.LENGTH_LONG).show();
    }
}
