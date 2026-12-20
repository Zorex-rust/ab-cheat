#include <jni.h>
#include <string>
#include <cstdlib>
#include <mutex>
#include "ue4_api.h"

extern "C" void zorex_start();
extern "C" void zorex_stop();
struct Config { bool esp = true, aim = true, silent = true, norecoil = true, skinchanger = true; int fov = 120, smooth = 8, chance = 90; };
extern Config g_cfg;

extern "C" JNIEXPORT void JNICALL Java_com_zorex_NativeBridge_init(JNIEnv*, jclass) { zorex_start(); }
extern "C" JNIEXPORT void JNICALL Java_com_zorex_NativeBridge_shutdown(JNIEnv*, jclass) { zorex_stop(); }

extern "C" JNIEXPORT jstring JNICALL Java_com_zorex_NativeBridge_getEntitiesJson(JNIEnv* env, jclass) {
    std::lock_guard<std::mutex> lk(g_entities_mtx);
    std::string s = "{\"entities\":[";
    for (size_t i = 0; i < g_entities.size(); i++) {
        auto& e = g_entities[i];
        if (i) s += ",";
        s += "{\"id\":" + std::to_string(i)
          + ",\"x\":" + std::to_string(e.pos.X)
          + ",\"y\":" + std::to_string(e.pos.Y)
          + ",\"z\":" + std::to_string(e.pos.Z)
          + ",\"team\":" + std::to_string(e.team)
          + ",\"health\":100,\"visible\":true}";
    }
    s += "],\"local\":{\"x\":0,\"y\":0,\"z\":0,\"team\":0},\"fovY\":90,\"fovX\":90}";
    return env->NewStringUTF(s.c_str());
}

extern "C" JNIEXPORT void JNICALL Java_com_zorex_NativeBridge_setConfig(JNIEnv* env, jclass, jstring json) {
    const char* cs = env->GetStringUTFChars(json, nullptr);
    std::string js(cs); env->ReleaseStringUTFChars(json, cs);
    g_cfg.esp = js.find("\"esp\":true") != std::string::npos;
    g_cfg.aim = js.find("\"aim\":true") != std::string::npos;
    g_cfg.silent = js.find("\"silent\":true") != std::string::npos;
    g_cfg.norecoil = js.find("\"norecoil\":true") != std::string::npos;
    g_cfg.skinchanger = js.find("\"skinchanger\":true") != std::string::npos;
    auto num = [&](const char* k)->int { std::string p = std::string("\"") + k + "\":"; size_t pos = js.find(p); return pos == std::string::npos ? 0 : atoi(js.c_str() + pos + p.size()); };
    g_cfg.fov = num("fov"); g_cfg.smooth = num("smooth"); g_cfg.chance = num("chance");
}
