#pragma once
#include "imgui.h"
#include "auth.hpp"
#include "cheat.hpp"
#include <cstdio>

inline void draw_menu(Cheat& c, const AuthResult& auth) {
    static bool open = true;
    ImGui::SetNextWindowSize(ImVec2(480, 560), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Brn Menu", &open,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize)) {
        ImGui::End(); return;
    }

    ImGui::TextDisabled("Brn Menu v1.0");
    ImGui::Separator();

    if (ImGui::BeginTabBar("brn_tabs")) {

        // ---------------- AIMBOT ----------------
        if (ImGui::BeginTabItem("Aimbot")) {
            ImGui::Checkbox("Enable Aimbot", &c.cfg.aim_enable);
            ImGui::SliderFloat("FOV", &c.cfg.aim_fov, 10.0f, 500.0f, "%.0f px");
            ImGui::SliderFloat("Smooth", &c.cfg.aim_smooth, 1.0f, 30.0f, "%.1f");
            ImGui::SliderFloat("Max Dist", &c.cfg.aim_max_dist, 50.0f, 1000.0f, "%.0f m");
            ImGui::Checkbox("Visible Check", &c.cfg.vis_check);
            ImGui::Checkbox("Team Check", &c.cfg.team_check);

            const char* bones[] = { "Head", "Chest", "Neck" };
            ImGui::Combo("Bone", &c.cfg.aim_bone, bones, 3);

            ImGui::TextDisabled("Key: RMB");
            ImGui::EndTabItem();
        }

        // ---------------- VISUALS ----------------
        if (ImGui::BeginTabItem("Visuals")) {
            ImGui::Checkbox("ESP Box",     &c.cfg.esp_box);
            ImGui::Checkbox("Skeleton",    &c.cfg.esp_skeleton);
            ImGui::Checkbox("Health Bar",  &c.cfg.esp_health);
            ImGui::Checkbox("Name",        &c.cfg.esp_name);
            ImGui::Checkbox("Distance",    &c.cfg.esp_distance);
            ImGui::Checkbox("Radar",       &c.cfg.esp_radar);
            ImGui::Checkbox("No Recoil",   &c.cfg.no_recoil);
            ImGui::Checkbox("No Spread",   &c.cfg.no_spread);

            ImGui::SliderFloat("Thickness", &c.cfg.esp_thickness, 0.5f, 4.0f, "%.1f");
            ImGui::ColorEdit4("Color", c.cfg.color);

            ImGui::EndTabItem();
        }

        // ---------------- CONFIG ----------------
        if (ImGui::BeginTabItem("Config")) {
            ImGui::Text("Process: %s", c.attached ? "attached" : "not attached");
            ImGui::Text("Players: %zu", c.players.size());
            ImGui::Text("Key: %s", auth.key.c_str());
            ImGui::Text("Plan: %s", auth.plan.empty() ? "-" : auth.plan.c_str());
            ImGui::Text("Days left: %d", auth.days_left);
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::Separator();
    ImGui::TextDisabled("authenticated - key valid - %s",
        auth.valid ? "online" : "offline");

    ImGui::End();
}
