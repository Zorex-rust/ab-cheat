package com.zorex;

import android.content.pm.PackageManager;
import rikka.shizuku.Shizuku;

public class ShizukuBridge {
    public static boolean isReady() { return Shizuku.pingBinder(); }
    public static boolean hasPerm() { return Shizuku.checkSelfPermission() == PackageManager.PERMISSION_GRANTED; }
    public static void requestPerm() { if (isReady() && !hasPerm()) Shizuku.requestPermission(1001); }
    public static String shell(String cmd) { return ""; }
}
