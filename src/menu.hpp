#pragma once
#include "imgui.h"
#include "auth.hpp"
#include "cheat.hpp"
#include <cstdio>

inline void draw_menu(Cheat& c, const AuthResult& auth) {
    static bool open = true;

    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding    = 10.0f;
    style.FrameRounding     = 6.0f;
    style.GrabRounding      = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.WindowPadding     = ImVec2(16, 16);
    style.FramePadding      = ImVec2(10, 6);
    style.ItemSpacing       = ImVec2(10, 10);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg]        = ImVec4(0.07f, 0.08f, 0.10f, 0.96f);
    colors[ImGuiCol_ChildBg]         = ImVec4(0.09f, 0.10f, 0.13f, 0.90f);
    colors[ImGuiCol_Border]          = ImVec4(0.20f, 0.22f, 0.28f, 0.60f);
    colors[ImGuiCol_FrameBg]         = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]  = ImVec4(0.17f, 0.19f, 0.24f, 1.00f);
    colors[ImGuiCol_FrameBgActive]   = ImVec4(0.20f, 0.22f, 0.28f, 1.00f);
    colors[ImGuiCol_CheckMark]       = ImVec4(0.35f, 0.65f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab]      = ImVec4(0.35f, 0.65f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrabActive]= ImVec4(0.45f, 0.72f, 1.00f, 1.00f);
    colors[ImGuiCol_Button]          = ImVec4(0.15f, 0.17f, 0.22f, 1.00f);
    colors[ImGuiCol_ButtonHovered]   = ImVec4(0.20f, 0.24f, 0.30f, 1.00f);
    colors[ImGuiCol_ButtonActive]    = ImVec4(0.25f, 0.30f, 0.38f, 1.00f);
    colors[ImGuiCol_Header]          = ImVec4(0.18f, 0.21f, 0.27f, 1.00f);
    colors[ImGuiCol_HeaderHovered]   = ImVec4(0.22f, 0.26f, 0.33f, 1.00f);
    colors[ImGuiCol_HeaderActive]    = ImVec4(0.25f, 0.30f, 0.38f, 1.00f);
    colors[ImGuiCol_Tab]             = ImVec4(0.11f, 0.12f, 0.16f, 1.00f);
    colors[ImGuiCol_TabHovered]      = ImVec4(0.20f, 0.24f, 0.30f, 1.00f);
    colors[ImGuiCol_TabSelected]     = ImVec4(0.16f, 0.19f, 0.25f, 1.00f);
    colors[ImGuiCol_TitleBg]         = ImVec4(0.09f, 0.10f, 0.13f, 1.00f);
    colors[ImGuiCol_TitleBgActive]   = ImVec4(0.09f, 0.10f, 0.13f, 1.00f);
    colors[ImGuiCol_Text]            = ImVec4(0.92f, 0.94f, 0.98f, 1.00f);
    colors[ImGuiCol_TextDisabled]    = ImVec4(0.45f, 0.48f, 0.56f, 1.00f);
    colors[ImGuiCol_Separator]       = ImVec4(0.20f, 0.22f, 0.28f, 0.60f);

    ImGui::SetNextWindowSize(ImVec2(500, 640), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Brn Menu", &open,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize)) {
        ImGui::End(); return;
    }

    ImGui::TextColored(ImVec4(0.35f, 0.65f, 1.0f, 1.0f), "Brn");
    ImGui::SameLine(0, 0);
    ImGui::Text("Menu");
    ImGui::SameLine();
    ImGui::TextDisabled("  v1.0 debug");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::BeginTabBar("brn_tabs")) {

        if (ImGui::BeginTabItem("Aimbot")) {
            ImGui::Spacing();
            ImGui::Checkbox("Enable Aimbot", &c.cfg.aim_enable);
            ImGui::Spacing();
            ImGui::SliderFloat("FOV", &c.cfg.aim_fov, 10.0f, 500.0f, "%.0f px");
            ImGui::SliderFloat("Smooth", &c.cfg.aim_smooth, 1.0f, 30.0f, "%.1f");
            ImGui::SliderFloat("Max Dist", &c.cfg.aim_max_dist, 50.0f, 1000.0f, "%.0f m");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::Checkbox("Visible Check", &c.cfg.vis_check);
            ImGui::Checkbox("Team Check", &c.cfg.team_check);
            ImGui::Spacing();
            const char* bones[] = { "Head", "Chest", "Neck" };
            ImGui::Combo("Bone", &c.cfg.aim_bone, bones, 3);
            ImGui::Spacing();
            ImGui::TextDisabled("Key: RMB");
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Visuals")) {
            ImGui::Spacing();
            ImGui::Checkbox("ESP Box",     &c.cfg.esp_box);
            ImGui::Checkbox("Skeleton",    &c.cfg.esp_skeleton);
            ImGui::Checkbox("Health Bar",  &c.cfg.esp_health);
            ImGui::Checkbox("Name",        &c.cfg.esp_name);
            ImGui::Checkbox("Distance",    &c.cfg.esp_distance);
            ImGui::Checkbox("Radar",       &c.cfg.esp_radar);
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::Checkbox("No Recoil",   &c.cfg.no_recoil);
            ImGui::Checkbox("No Spread",   &c.cfg.no_spread);
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::SliderFloat("Thickness", &c.cfg.esp_thickness, 0.5f, 4.0f, "%.1f");
            ImGui::ColorEdit4("Color", c.cfg.color, ImGuiColorEditFlags_NoInputs);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Config")) {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.45f, 0.72f, 1.0f, 1.0f), "Status");
            ImGui::Separator();

            ImGui::Text("Process");
            ImGui::SameLine(150);
            ImGui::TextColored(c.attached ? ImVec4(0.35f, 0.85f, 0.45f, 1.0f) : ImVec4(0.85f, 0.35f, 0.35f, 1.0f),
                c.attached ? "attached" : "not attached");

            ImGui::Text("PID");
            ImGui::SameLine(150);
            ImGui::TextDisabled("%lu", c.last_pid);

            ImGui::Text("Module Base");
            ImGui::SameLine(150);
            ImGui::TextDisabled("0x%llX", (unsigned long long)c.last_base);

            ImGui::Text("Local Ptr");
            ImGui::SameLine(150);
            ImGui::TextDisabled("0x%llX", (unsigned long long)c.last_local_ptr);

            ImGui::Text("Entity Base");
            ImGui::SameLine(150);
            ImGui::TextDisabled("0x%llX", (unsigned long long)c.last_ent_base);

            ImGui::Text("Players");
            ImGui::SameLine(150);
            ImGui::Text("%zu", c.players.size());

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(ImVec4(0.45f, 0.72f, 1.0f, 1.0f), "Account");
            ImGui::Separator();
            ImGui::Text("Key");
            ImGui::SameLine(150);
            ImGui::TextDisabled("%s", auth.key.empty() ? "-" : auth.key.c_str());
            ImGui::Text("Plan");
            ImGui::SameLine(150);
            ImGui::TextDisabled("%s", auth.plan.empty() ? "-" : auth.plan.c_str());
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.35f, 0.85f, 0.45f, 1.0f), "●");
    ImGui::SameLine();
    ImGui::TextDisabled("authenticated - %s", auth.valid ? "key valid" : "offline");

    ImGui::End();
}
