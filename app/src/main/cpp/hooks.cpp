#include "hooks.h"
#include "offsets.h"
#include "ue4_api.h"
#include <dobby.h>
#include <android/log.h>
#include <cstring>
#include <cmath>
#include <cstdlib>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  "ZOREX", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "ZOREX", __VA_ARGS__)

struct Config { bool esp = true, aim = true, silent = true, norecoil = true, skinchanger = true; int fov = 120, smooth = 8, chance = 90; };
extern Config g_cfg;

using OnStartFireFn = void(*)(void*, char);
static OnStartFireFn g_orig_onstartfire = nullptr;

static FRotator compute_angle(uintptr_t pawn, const FVector& target) {
    uintptr_t rc = rd_ptr(pawn + ue4::Off_Actor_RootComponent);
    FVector local{};
    if (rc) local = rd_vec(rc + ue4::Off_Scene_RelativeLocation);
    float dx = target.X - local.X;
    float dy = target.Y - local.Y;
    float dz = target.Z - local.Z;
    float dist2d = sqrtf(dx*dx + dy*dy);
    FRotator r{};
    r.Pitch = -atan2f(dz, dist2d) * 57.29578f;
    r.Yaw   =  atan2f(dy, dx) * 57.29578f;
    r.Roll  = 0.0f;
    return r;
}

static void hook_OnStartFire(void* self, char mode) {
    FRotator saved{};
    bool swapped = false;

    if (g_local_pc && ue4::Off_PC_TargetViewRotation) {
        memcpy(&saved, (void*)(g_local_pc + ue4::Off_PC_TargetViewRotation), sizeof(FRotator));

        if (g_cfg.silent && g_local_pawn) {
            FVector target{};
            {
                std::lock_guard<std::mutex> lk(g_entities_mtx);
                if (!g_entities.empty()) target = g_entities[0].pos;
            }
            if (target.X != 0 || target.Y != 0 || target.Z != 0) {
                FRotator aim = compute_angle(g_local_pawn, target);
                memcpy((void*)(g_local_pc + ue4::Off_PC_TargetViewRotation), &aim, sizeof(FRotator));
                swapped = true;
            }
        }
    }

    if (g_orig_onstartfire) g_orig_onstartfire(self, mode);

    if (swapped) {
        memcpy((void*)(g_local_pc + ue4::Off_PC_TargetViewRotation), &saved, sizeof(FRotator));
    }
    if (g_cfg.norecoil && g_local_pc) {
        memcpy((void*)(g_local_pc + ue4::Off_PC_TargetViewRotation), &saved, sizeof(FRotator));
    }
}

void hooks_init(uintptr_t base) {
    if (!base) return;
    void* fire = (void*)(base + ue4::OnStartFire_RVA);
    if (DobbyHook(fire, (void*)hook_OnStartFire, (void**)&g_orig_onstartfire) == 0) {
        LOGI("OnStartFire hooked");
    } else LOGE("hook failed");
}
