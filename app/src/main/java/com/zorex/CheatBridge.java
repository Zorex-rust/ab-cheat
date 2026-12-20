package com.zorex;
import android.webkit.JavascriptInterface;
public class CheatBridge {
    @JavascriptInterface public String getEntities() { return NativeBridge.getEntitiesJson(); }
    @JavascriptInterface public void setConfig(String json) { NativeBridge.setConfig(json); }
    @JavascriptInterface public void closeOverlay() { NativeBridge.shutdown(); }
}
