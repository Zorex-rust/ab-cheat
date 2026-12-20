package com.zorex;
import android.content.pm.PackageManager;
import rikka.shizuku.Shizuku;
public class ShizukuBridge {
    public static boolean isReady() { return Shizuku.pingBinder(); }
    public static boolean hasPerm() { return Shizuku.checkSelfPermission() == PackageManager.PERMISSION_GRANTED; }
    public static void requestPerm() { if (isReady() && !hasPerm()) Shizuku.requestPermission(1001); }
    public static String shell(String cmd) {
        try {
            Process p = Shizuku.newProcess(new String[]{"/system/bin/sh", "-c", cmd}, null, null);
            java.io.BufferedReader br = new java.io.BufferedReader(new java.io.InputStreamReader(p.getInputStream()));
            StringBuilder sb = new StringBuilder();
            String l; while ((l = br.readLine()) != null) sb.append(l).append('\n');
            p.waitFor(); return sb.toString();
        } catch (Exception e) { return ""; }
    }
}
