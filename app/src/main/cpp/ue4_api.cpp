#include "ue4_api.h"
#include "offsets.h"
#include "hooks.h"
#include <android/log.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  "ZOREX", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "ZOREX", __VA_ARGS__)

std::vector<Entity> g_entities;
std::mutex g_entities_mtx;
uintptr_t g_local_pc = 0;
uintptr_t g_local_pawn = 0;

struct TUObjectArray { uintptr_t Objects; int32_t NumElements; int32_t MaxElements; };
static TUObjectArray g_objects{};

static bool is_debugger_present() {
    FILE* f = fopen("/proc/self/status", "r");
    if (!f) return false;
    char line[256];
    bool found = false;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "TracerPid:", 10) == 0) {
            int pid = atoi(line + 10);
            found = (pid != 0);
            break;
        }
    }
    fclose(f);
    return found;
}

static bool is_frida_present() {
    FILE* f = fopen("/proc/self/maps", "r");
    if (!f) return false;
    char line[512];
    bool found = false;
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "frida") || strstr(line, "gadget") ||
            strstr(line, "xposed") || strstr(line, "lsposed")) {
            found = true; break;
        }
    }
    fclose(f);
    return found;
}

uintptr_t libue4_base() {
    FILE* f = fopen("/proc/self/maps", "r");
    if (!f) return 0;
    char line[512]; uintptr_t base = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "libUE4.so") && strstr(line, "r-xp")) {
            sscanf(line, "%lx-", &base);
            break;
        }
    }
    fclose(f);
    return base;
}

static bool read_gobjects() {
    uintptr_t base = libue4_base();
    if (!base) { LOGE("libUE4.so not found"); return false; }
    uintptr_t gaddr = base + ue4::GObjects_RVA;
    uintptr_t arr = rd_ptr(gaddr);
    if (!arr) { LOGE("GObjects null at %p", (void*)gaddr); return false; }
    g_objects.Objects = rd_ptr(arr);
    g_objects.NumElements = rd_i32(arr + 0x8);
    g_objects.MaxElements = rd_i32(arr + 0xC);
    LOGI("GObjects objs=%p num=%d", (void*)g_objects.Objects, g_objects.NumElements);
    return g_objects.Objects && g_objects.NumElements > 0;
}

static uintptr_t object_at(int32_t i) {
    if (i < 0 || i >= g_objects.NumElements) return 0;
    return rd_ptr(g_objects.Objects + (uintptr_t)i * 8);
}

static void scan_entities() {
    std::lock_guard<std::mutex> lk(g_entities_mtx);
    g_entities.clear();
    if (!g_objects.Objects) return;
    int limit = g_objects.NumElements < 300000 ? g_objects.NumElements : 300000;
    int found = 0;
    for (int i = 0; i < limit; i++) {
        uintptr_t o = object_at(i);
        if (!o || o < 0x1000) continue;
        uintptr_t rc = rd_ptr(o + ue4::Off_Actor_RootComponent);
        if (!rc || rc < 0x1000) continue;
        uintptr_t ps = rd_ptr(o + ue4::Off_Pawn_PlayerState);
        if (!ps || ps < 0x1000) continue;
        FVector pos = rd_vec(rc + ue4::Off_Scene_RelativeLocation);
        if (pos.X == 0 && pos.Y == 0 && pos.Z == 0) continue;
        if (pos.X < -100000 || pos.X > 100000) continue;
        if (pos.Y < -100000 || pos.Y > 100000) continue;
        if (pos.Z < -100000 || pos.Z > 100000) continue;
        int team = rd_i32(ps + ue4::Off_PS_TeamIndex);
        g_entities.push_back({o, pos, team});
        if (++found > 200) break;
    }
    LOGI("scan_entities: %zu", g_entities.size());
}

static uintptr_t find_local_pc() {
    if (!g_objects.Objects) return 0;
    int limit = g_objects.NumElements < 300000 ? g_objects.NumElements : 300000;
    for (int i = 0; i < limit; i++) {
        uintptr_t o = object_at(i);
        if (!o || o < 0x1000) continue;
        uintptr_t pawn = rd_ptr(o + ue4::Off_PC_AcknowledgedPawn);
        if (!pawn || pawn < 0x1000) continue;
        uintptr_t cam = rd_ptr(o + ue4::Off_PC_PlayerCameraManager);
        if (cam && cam > 0x1000) return o;
    }
    return 0;
}

bool ue4_init() {
    if (is_debugger_present()) { LOGE("debugger detected"); return false; }
    if (is_frida_present())     { LOGE("frida/xposed detected"); return false; }

    uintptr_t base = libue4_base();
    if (!base) return false;
    if (!read_gobjects()) return false;
    hooks_init(base);
    return true;
}

void ue4_shutdown() {}

void ue4_collect() {
    if (!g_objects.Objects) { read_gobjects(); return; }
    if (!g_local_pc) {
        g_local_pc = find_local_pc();
        if (g_local_pc) {
            g_local_pawn = rd_ptr(g_local_pc + ue4::Off_PC_AcknowledgedPawn);
            LOGI("local_pc=%p pawn=%p", (void*)g_local_pc, (void*)g_local_pawn);
        }
    }
    scan_entities();
}

void ue4_no_recoil(bool on) {}
