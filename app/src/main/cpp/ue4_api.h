#pragma once
#include <cstdint>
#include <vector>
#include <mutex>
#include <cstring>

struct FVector { float X, Y, Z; };
struct FRotator { float Pitch, Yaw, Roll; };
struct Entity { uintptr_t pawn; FVector pos; int team; };

extern std::vector<Entity> g_entities;
extern std::mutex g_entities_mtx;
extern uintptr_t g_local_pc;
extern uintptr_t g_local_pawn;

bool ue4_init();
void ue4_shutdown();
void ue4_collect();
void ue4_no_recoil(bool on);
uintptr_t libue4_base();

inline bool rd(uintptr_t a, void* out, size_t n) { return a && memcpy(out, (void*)a, n) != nullptr; }
inline uintptr_t rd_ptr(uintptr_t a) { uintptr_t p = 0; return rd(a, &p, sizeof(p)) ? p : 0; }
inline int32_t rd_i32(uintptr_t a) { int32_t v = 0; rd(a, &v, sizeof(v)); return v; }
inline FVector rd_vec(uintptr_t a) { FVector v{}; rd(a, &v, sizeof(v)); return v; }
