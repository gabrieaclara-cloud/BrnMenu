#pragma once
#include <string>
#include <fstream>
#include <unordered_map>
#include <sstream>
#include <cstdint>
#include <windows.h>

namespace offsets {

    inline std::string  game_module  = "ROBRUN-Win64-Shipping.exe";
    inline uintptr_t    local_player = 0x0;
    inline uintptr_t    entity_list  = 0x0;
    inline uintptr_t    view_matrix  = 0x0;
    inline uintptr_t    player_pos   = 0x0;
    inline uintptr_t    player_team  = 0x0;
    inline uintptr_t    player_health= 0x0;
    inline uintptr_t    player_name  = 0x0;
    inline uintptr_t    player_bone  = 0x0;
    inline int          max_entities = 512;

    inline std::string get_exe_dir() {
        char path[MAX_PATH]{};
        GetModuleFileNameA(nullptr, path, MAX_PATH);
        std::string s(path);
        auto pos = s.find_last_of("\\/");
        return (pos == std::string::npos) ? "." : s.substr(0, pos);
    }

    inline void load() {
        std::ifstream f(get_exe_dir() + "\\offsets.txt");
        if (!f.is_open()) return;

        std::string line;
        while (std::getline(f, line)) {
            auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string k = line.substr(0, eq);
            std::string v = line.substr(eq + 1);

            auto parse = [&]() -> uintptr_t {
                try { return std::stoull(v, nullptr, 16); }
                catch (...) { return 0; }
            };

            if (k == "game_module")        game_module   = v;
            else if (k == "local_player")  local_player  = parse();
            else if (k == "entity_list")   entity_list   = parse();
            else if (k == "view_matrix")   view_matrix   = parse();
            else if (k == "player_pos")    player_pos    = parse();
            else if (k == "player_team")   player_team   = parse();
            else if (k == "player_health") player_health = parse();
            else if (k == "player_name")   player_name   = parse();
            else if (k == "player_bone")   player_bone   = parse();
            else if (k == "max_entities")  max_entities  = (int)parse();
        }
    }
}
