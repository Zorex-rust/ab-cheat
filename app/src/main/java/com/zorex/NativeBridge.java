package com.zorex;
public class NativeBridge {
    static { System.loadLibrary("zorex"); }
    public static native void init();
    public static native void shutdown();
    public static native String getEntitiesJson();
    public static native void setConfig(String json);
}
