#pragma once
#include <windows.h>
#include <cmath>
#include <vector>
#include <string>
#include <mutex>
#include <cstdio>
#include "memory.hpp"
#include "offsets.hpp"

struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };

struct Player {
    uintptr_t addr = 0;
    Vec3 pos{};
    Vec3 head{};
    int  team = 0;
    int  health = 100;
    std::string name;
};

struct Config {
    bool   aim_enable   = false;
    int    aim_key      = VK_RBUTTON;
    float  aim_fov      = 120.0f;
    float  aim_smooth   = 8.0f;
    float  aim_max_dist = 400.0f;
    int    aim_bone     = 0;
    bool   vis_check    = true;
    bool   team_check   = true;

    bool  esp_box       = true;
    bool  esp_skeleton  = false;
    bool  esp_health    = true;
    bool  esp_name      = true;
    bool  esp_distance  = true;
    bool  esp_radar     = false;
    bool  no_recoil     = false;
    bool  no_spread     = false;
    float esp_thickness = 1.5f;
    float color[4]      = {0.7f, 0.9f, 1.0f, 1.0f};
};

class Cheat {
public:
    Memory mem;
    Config cfg;
    std::vector<Player> players;
    std::mutex mtx;

    bool attached = false;
    Vec3 local_pos{};
    int  local_team = 0;
    float view_matrix[16]{};

    // diagnosticos para a aba Config
    DWORD last_pid = 0;
    uintptr_t last_base = 0;
    uintptr_t last_local_ptr = 0;
    uintptr_t last_ent_base = 0;

    bool attach(const std::string& process_name) {
        attached = mem.attach(process_name);
        last_pid = mem.pid;
        return attached;
    }

    void update() {
        if (!attached) return;

        uintptr_t base = mem.module_base(offsets::game_module);
        last_base = base;
        if (!base) return;

        uintptr_t local_ptr = mem.read<uintptr_t>(base + offsets::local_player);
        last_local_ptr = local_ptr;
        if (!local_ptr) return;

        local_pos  = mem.read<Vec3>(local_ptr + offsets::player_pos);
        local_team = mem.read<int>(local_ptr + offsets::player_team);

        uintptr_t vm_addr = base + offsets::view_matrix;
        if (vm_addr) {
            SIZE_T read = 0;
            ReadProcessMemory(mem.handle, (LPCVOID)vm_addr, view_matrix, sizeof(view_matrix), &read);
        }

        std::vector<Player> next;
        uintptr_t ent_base = base + offsets::entity_list;
        last_ent_base = ent_base;

        for (int i = 0; i < offsets::max_entities; ++i) {
            uintptr_t ent = mem.read<uintptr_t>(ent_base + i * 8);
            if (!ent) continue;

            Player p;
            p.addr   = ent;
            p.pos    = mem.read<Vec3>(ent + offsets::player_pos);
            p.head   = mem.read<Vec3>(ent + offsets::player_bone);
            p.team   = mem.read<int>(ent + offsets::player_team);
            p.health = mem.read<int>(ent + offsets::player_health);
            p.name   = mem.read_string(ent + offsets::player_name, 32);

            if (p.health <= 0) continue;
            if (p.pos.x == 0 && p.pos.y == 0 && p.pos.z == 0) continue;

            next.push_back(p);
        }

        std::lock_guard<std::mutex> lk(mtx);
        players.swap(next);
    }

    bool world_to_screen(const Vec3& world, Vec2& out, int sw, int sh) const {
        const float* vm = view_matrix;
        float clip_x = world.x * vm[0] + world.y * vm[4] + world.z * vm[8]  + vm[12];
        float clip_y = world.x * vm[1] + world.y * vm[5] + world.z * vm[9]  + vm[13];
        float clip_w = world.x * vm[3] + world.y * vm[7] + world.z * vm[11] + vm[15];
        if (clip_w < 0.1f) return false;

        float ndc_x = clip_x / clip_w;
        float ndc_y = clip_y / clip_w;
        out.x = (sw * 0.5f) * (ndc_x + 1.0f);
        out.y = (sh * 0.5f) * (1.0f - ndc_y);
        return true;
    }

    static float dist(const Vec3& a, const Vec3& b) {
        float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
        return sqrtf(dx*dx + dy*dy + dz*dz);
    }
};
