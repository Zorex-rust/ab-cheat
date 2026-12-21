package com.zorex;

public class NativeBridge {
    static { System.loadLibrary("zQ9x"); }

    public static native void init();
    public static native void shutdown();
    public static native String getEntitiesJson();
    public static native void setConfig(String json);
}
