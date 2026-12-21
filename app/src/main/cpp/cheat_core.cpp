#include "ue4_api.h"
#include <pthread.h>
#include <unistd.h>
#include <atomic>
#include <cstdlib>
#include <android/log.h>
#include <sys/prctl.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  "ZOREX", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "ZOREX", __VA_ARGS__)

struct Config { bool esp = true, aim = true, silent = true, norecoil = true, skinchanger = true; int fov = 120, smooth = 8, chance = 90; };
Config g_cfg;

static std::atomic<bool> g_run{false};
static pthread_t g_th;

static void* worker(void*) {
    if (!ue4_init()) { LOGE("ue4_init failed"); return nullptr; }

    prctl(PR_SET_NAME, "Binder:1234_5", 0, 0, 0);

    while (g_run) {
        ue4_collect();
        ue4_no_recoil(g_cfg.norecoil);
        usleep(6000 + (rand() % 4000));
    }
    return nullptr;
}

extern "C" void zorex_start() {
    if (g_run.exchange(true)) return;
    pthread_create(&g_th, nullptr, worker, nullptr);
}
extern "C" void zorex_stop() { g_run = false; }
