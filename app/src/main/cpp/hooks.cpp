#include "hooks.h"
#include "offsets.h"
#include "ue4_api.h"
#include <android/log.h>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  "ZOREX", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "ZOREX", __VA_ARGS__)

struct Config { bool esp = true, aim = true, silent = true, norecoil = true, skinchanger = true; int fov = 120, smooth = 8, chance = 90; };
extern Config g_cfg;

// true — хук OnStartFire ставится (silent/no-recoil работают, но ACE может увидеть изменённый код).
// false — только ESP, код libUE4.so не меняется (безопаснее).
static bool g_hook_enabled = true;

static uint8_t* g_trampoline = nullptr;
static void*    g_target = nullptr;
static bool     g_hooked = false;

static void write_jump(uint32_t* p, uint64_t addr) {
    p[0] = 0x58000050; // ldr x16, #8
    p[1] = 0xD61F0200; // br x16
    *(uint64_t*)(p + 2) = addr;
}

static void* make_trampoline(void* target) {
    void* mem = mmap(nullptr, 0x1000, PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) return nullptr;

    uint32_t* t = (uint32_t*)mem;
    uint32_t* src = (uint32_t*)target;

    memcpy(t, src, 16);
    write_jump(t + 4, (uint64_t)target + 16);

    __builtin___clear_cache((char*)mem, (char*)mem + 32);
    return mem;
}

static bool arm64_hook(void* target, void* hook, void** orig_out) {
    if (!target || !hook || g_hooked) return false;

    uintptr_t page = (uintptr_t)target & ~(uintptr_t)0xFFF;
    if (mprotect((void*)page, 0x2000, PROT_READ | PROT_WRITE | PROT_EXEC) != 0) return false;

    g_trampoline = (uint8_t*)make_trampoline(target);
    if (!g_trampoline) return false;

    write_jump((uint32_t*)target, (uint64_t)hook);
    __builtin___clear_cache((char*)target, (char*)target + 16);

    mprotect((void*)page, 0x2000, PROT_READ | PROT_EXEC);

    g_target = target;
    g_hooked = true;
    *orig_out = g_trampoline;
    return true;
}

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

    if ((swapped || g_cfg.norecoil) && g_local_pc && ue4::Off_PC_TargetViewRotation) {
        memcpy((void*)(g_local_pc + ue4::Off_PC_TargetViewRotation), &saved, sizeof(FRotator));
    }
}

void hooks_init(uintptr_t base) {
    if (!base) return;
    if (!g_hook_enabled) {
        LOGI("hooks disabled (integrity mode)");
        return;
    }
    void* fire = (void*)(base + ue4::OnStartFire_RVA);
    if (arm64_hook(fire, (void*)hook_OnStartFire, (void**)&g_orig_onstartfire)) {
        LOGI("OnStartFire hooked at %p", fire);
    } else {
        LOGE("inline hook failed");
    }
}
