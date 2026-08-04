#include "menu/menu.hpp"
#include "menu/style.hpp"
#include "menu/widgets.hpp"

#include "imgui.h"

#include <Windows.h>
#include <cstdio>
#include <string>
#include <vector>

namespace menu {
namespace {

bool g_open = true;
int g_tab = 0;
int g_visuals_sub = 0;
int g_world_sel = 2;

struct DemoState {
    bool aim_enabled = true;
    int aim_key = VK_XBUTTON2;
    widgets::BindMode aim_mode = widgets::BindMode::Hold;
    int alt_key = 0;
    widgets::BindMode alt_mode = widgets::BindMode::Hold;
    float fov = 159.0f;
    bool draw_fov = true;
    float fov_color[4] = {1.f, 1.f, 1.f, 1.f};
    widgets::ColorAnimState fov_anim{};
    bool target_head = true;
    bool target_neck = true;
    bool target_chest = true;
    bool target_stomach = true;
    bool target_arms = true;
    bool target_legs = true;
    bool prioritize_distance = true;
    bool indicators = true;
    float indicators_color[4] = {1.f, 1.f, 1.f, 1.f};

    float horiz_smooth = 79.0f;
    float vert_smooth = 86.0f;
    float max_target_dist = 500.0f;

    bool players_enabled = true;
    bool bounding_box = false;
    float box_color[4] = {1.f, 1.f, 1.f, 1.f};
    widgets::ColorAnimState box_anim{};
    bool name = true;
    float name_color[4] = {1.f, 1.f, 1.f, 1.f};
    widgets::ColorAnimState name_anim{};
    bool health_bar = true;
    float hp_a[4] = {1.f, 0.2f, 0.2f, 1.f};
    float hp_b[4] = {0.2f, 1.f, 0.2f, 1.f};
    widgets::ColorAnimState hp_a_anim{};
    widgets::ColorAnimState hp_b_anim{};
    bool distance = false;
    float distance_color[4] = {1.f, 1.f, 1.f, 1.f};
    bool operator_name = true;
    float operator_color[4] = {1.f, 1.f, 1.f, 1.f};
    bool operator_icon = false;
    float icon_scale = 0.0f;
    bool skeleton = true;
    float skeleton_color[4] = {1.f, 1.f, 1.f, 1.f};
    float skeleton_thickness = 1.0f;
    bool head_cube = true;
    bool los = false;
    float los_color[4] = {0.2f, 1.f, 1.f, 1.f};
    float los_length = 2.0f;
    bool downed_flag = true;
    float downed_color[4] = {1.f, 0.2f, 0.2f, 1.f};
    bool offscreen = true;
    float offscreen_color[4] = {1.f, 1.f, 1.f, 1.f};
    float arrow_size = 4.0f;
    float arrow_distance = 14.9f;
    float max_distance = 500.0f;

    bool radar = true;
    float radar_a[4] = {1.f, 0.2f, 0.2f, 1.f};
    float radar_b[4] = {1.f, 1.f, 1.f, 1.f};
    float radar_zoom = 50.0f;
    float radar_size = 276.0f;

    bool crosshair = true;
    float crosshair_color[4] = {1.f, 1.f, 1.f, 1.f};
    float gap = 1.0f;
    float length = 6.0f;
    float width = 1.0f;
    bool outline = true;
    float outline_weight = 1.0f;

    bool world_enabled = true;
    bool world_name = true;
    float world_name_color[4] = {1.f, 1.f, 1.f, 1.f};
    bool world_icon = false;
    float world_icon_scale = 0.0f;
    bool world_distance = true;
    float world_max_distance = 500.0f;
    bool fullbright = false;
    bool sky_light = false;
    float sky_color[4] = {1.f, 1.f, 1.f, 1.f};
    bool world_bg = false;
    float world_bg_color[4] = {1.f, 1.f, 1.f, 1.f};
};

DemoState& State() {
    static DemoState s;
    return s;
}

struct ThemeColors {
    float accent[4]{};
    float bg[4]{};
    float panel[4]{};
    float border[4]{};
    float text[4]{};
    widgets::ColorAnimState accent_anim{};
    widgets::ColorAnimState bg_anim{};
    widgets::ColorAnimState panel_anim{};
    widgets::ColorAnimState border_anim{};
    widgets::ColorAnimState text_anim{};
    bool init = false;

    void EnsureInit() {
        if (init)
            return;
        auto& p = style::palette();
        style::U32ToFloat4(p.accent, accent);
        style::U32ToFloat4(p.bg, bg);
        style::U32ToFloat4(p.panel, panel);
        style::U32ToFloat4(p.border, border);
        style::U32ToFloat4(p.text, text);
        init = true;
    }

    void SyncFromPalette() {
        auto& p = style::palette();
        style::U32ToFloat4(p.accent, accent);
        style::U32ToFloat4(p.bg, bg);
        style::U32ToFloat4(p.panel, panel);
        style::U32ToFloat4(p.border, border);
        style::U32ToFloat4(p.text, text);
        accent_anim = {};
        bg_anim = {};
        panel_anim = {};
        border_anim = {};
        text_anim = {};
    }

    void ApplyLive() {
        EnsureInit();
        auto& p = style::palette();
        float live[4];
        widgets::ResolveAnimatedColor(accent, &accent_anim, live);
        p.accent = style::Float4ToU32(live);
        widgets::ResolveAnimatedColor(bg, &bg_anim, live);
        p.bg = style::Float4ToU32(live);
        widgets::ResolveAnimatedColor(panel, &panel_anim, live);
        p.panel = style::Float4ToU32(live);
        p.tab_active = p.panel;
        widgets::ResolveAnimatedColor(border, &border_anim, live);
        p.border = style::Float4ToU32(live);
        widgets::ResolveAnimatedColor(text, &text_anim, live);
        p.text = style::Float4ToU32(live);
        style::apply();
    }
};

ThemeColors& Theme() {
    static ThemeColors t;
    return t;
}

std::string UnlimitedFmt(float v, float max_v, const char* unit_fmt) {
    if (v >= max_v - 0.01f)
        return "Unlimited";
    char buf[64];
    std::snprintf(buf, sizeof(buf), unit_fmt, v);
    return buf;
}

void DrawTitle() {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    // Reference: "chud" white, "vision.net" muted orange
    const char* a = "chud";
    const char* b = "vision.net";
    dl->AddText(p, style::text(), a);
    dl->AddText(ImVec2(p.x + ImGui::CalcTextSize(a).x, p.y), style::accent(), b);
    ImGui::Dummy(ImVec2(0.0f, ImGui::GetFontSize() + 3.0f));
}

void RenderAimbotPage() {
    auto& s = State();
    const float gap = 6.0f;
    const float total_w = ImGui::GetContentRegionAvail().x;
    const float col_w = (total_w - gap) * 0.5f;
    const float col_h = ImGui::GetContentRegionAvail().y - 2.0f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    ImGui::SetCursorScreenPos(origin);
    widgets::BeginGroupBox("General", ImVec2(col_w, col_h));
    ImGui::PushItemWidth(col_w - style::kGroupPad * 2.0f);
    widgets::KeybindRow("Enabled", &s.aim_enabled, &s.aim_key, &s.aim_mode);
    widgets::Keybind("Alternate Key", &s.alt_key, &s.alt_mode);
    widgets::SliderFloatEx("FOV", &s.fov, 1.0f, 300.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0fpx", v);
        return std::string(b);
    });
    widgets::CheckboxColor("Draw FOV", &s.draw_fov, s.fov_color, &s.fov_anim);
    widgets::Checkbox("Target Head", &s.target_head);
    widgets::Checkbox("Target Neck", &s.target_neck);
    widgets::Checkbox("Target Chest", &s.target_chest);
    widgets::Checkbox("Target Stomach", &s.target_stomach);
    widgets::Checkbox("Target Arms", &s.target_arms);
    widgets::Checkbox("Target Legs", &s.target_legs);
    widgets::Checkbox("Prioritize Distance", &s.prioritize_distance);
    widgets::CheckboxColor("Indicators", &s.indicators, s.indicators_color);
    ImGui::PopItemWidth();
    widgets::EndGroupBox();

    ImGui::SetCursorScreenPos(ImVec2(origin.x + col_w + gap, origin.y));
    widgets::BeginGroupBox("Humanization", ImVec2(col_w, col_h));
    ImGui::PushItemWidth(col_w - style::kGroupPad * 2.0f);
    widgets::SliderFloatEx("Horizontal Smooth", &s.horiz_smooth, 0.0f, 100.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0f%%", v);
        return std::string(b);
    });
    widgets::SliderFloatEx("Vertical Smooth", &s.vert_smooth, 0.0f, 100.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0f%%", v);
        return std::string(b);
    });
    widgets::SliderFloatEx("Max Target Distance", &s.max_target_dist, 0.0f, 500.0f, [](float v) {
        return UnlimitedFmt(v, 500.0f, "%.0fm");
    });
    ImGui::PopItemWidth();
    widgets::EndGroupBox();
}

void RenderVisualsGeneral() {
    auto& s = State();
    const float gap = 6.0f;
    const float total_w = ImGui::GetContentRegionAvail().x;
    const float total_h = ImGui::GetContentRegionAvail().y - 2.0f;
    const float left_w = total_w * 0.52f;
    const float right_w = total_w - left_w - gap;
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    ImGui::SetCursorScreenPos(origin);
    widgets::BeginGroupBox("Players", ImVec2(left_w, total_h));
    ImGui::PushItemWidth(left_w - style::kGroupPad * 2.0f);
    widgets::ToggleOn("Enabled", &s.players_enabled);
    widgets::CheckboxColor("Bounding Box", &s.bounding_box, s.box_color, &s.box_anim);
    widgets::CheckboxColor("Name", &s.name, s.name_color, &s.name_anim);
    widgets::CheckboxColors("Health Bar", &s.health_bar, s.hp_a, s.hp_b, &s.hp_a_anim, &s.hp_b_anim);
    widgets::CheckboxColor("Distance", &s.distance, s.distance_color);
    widgets::CheckboxColor("Operator Name", &s.operator_name, s.operator_color);
    widgets::Checkbox("Operator Icon", &s.operator_icon);
    widgets::SliderFloatEx("Icon Scale", &s.icon_scale, 0.0f, 100.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0f%%", v);
        return std::string(b);
    });
    widgets::CheckboxColor("Skeleton", &s.skeleton, s.skeleton_color);
    widgets::SliderFloat("Skeleton Thickness", &s.skeleton_thickness, 0.1f, 5.0f, "%.1f");
    widgets::Checkbox("Head Cube", &s.head_cube);
    widgets::CheckboxColor("Line of Sight", &s.los, s.los_color);
    widgets::SliderFloatEx("LoS Length", &s.los_length, 0.0f, 20.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.1fm", v);
        return std::string(b);
    });
    widgets::CheckboxColor("Downed Flag", &s.downed_flag, s.downed_color);
    widgets::CheckboxColor("Offscreen Arrows", &s.offscreen, s.offscreen_color);
    widgets::SliderFloat("Arrow Size", &s.arrow_size, 1.0f, 20.0f, "%.0f");
    widgets::SliderFloatEx("Arrow Distance", &s.arrow_distance, 0.0f, 45.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.1f°", v);
        return std::string(b);
    });
    widgets::SliderFloatEx("Max Distance", &s.max_distance, 0.0f, 500.0f, [](float v) {
        return UnlimitedFmt(v, 500.0f, "%.0fm");
    });
    ImGui::PopItemWidth();
    widgets::EndGroupBox();

    const float local_h = total_h * 0.38f;
    const float cross_h = total_h - local_h - gap;

    ImGui::SetCursorScreenPos(ImVec2(origin.x + left_w + gap, origin.y));
    widgets::BeginGroupBox("Local", ImVec2(right_w, local_h));
    ImGui::PushItemWidth(right_w - style::kGroupPad * 2.0f);
    widgets::CheckboxColors("Radar", &s.radar, s.radar_a, s.radar_b);
    widgets::SliderFloatEx("Radar Zoom", &s.radar_zoom, 0.0f, 100.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0f%%", v);
        return std::string(b);
    });
    widgets::SliderFloatEx("Radar Size", &s.radar_size, 50.0f, 500.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0fpx", v);
        return std::string(b);
    });
    ImGui::PopItemWidth();
    widgets::EndGroupBox();

    ImGui::SetCursorScreenPos(ImVec2(origin.x + left_w + gap, origin.y + local_h + gap));
    widgets::BeginGroupBox("Crosshair", ImVec2(right_w, cross_h));
    ImGui::PushItemWidth(right_w - style::kGroupPad * 2.0f);
    widgets::CheckboxColor("Enable", &s.crosshair, s.crosshair_color);
    widgets::SliderFloatEx("Gap", &s.gap, 0.0f, 20.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0fpx", v);
        return std::string(b);
    });
    widgets::SliderFloatEx("Length", &s.length, 1.0f, 40.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0fpx", v);
        return std::string(b);
    });
    widgets::SliderFloatEx("Width", &s.width, 1.0f, 10.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0fpx", v);
        return std::string(b);
    });
    widgets::Checkbox("Outline", &s.outline);
    widgets::SliderFloatEx("Outline Weight", &s.outline_weight, 1.0f, 5.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0fpx", v);
        return std::string(b);
    });
    ImGui::PopItemWidth();
    widgets::EndGroupBox();
}

void RenderVisualsWorld() {
    auto& s = State();
    const float gap = 6.0f;
    const float total_w = ImGui::GetContentRegionAvail().x;
    const float total_h = ImGui::GetContentRegionAvail().y - 2.0f;
    const float left_w = total_w * 0.45f;
    const float right_w = total_w - left_w - gap;
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    static const std::vector<const char*> items = {"Drones", "Cameras", "Gadgets", "Modifiers"};

    ImGui::SetCursorScreenPos(origin);
    widgets::BeginGroupBox("Selection", ImVec2(left_w, total_h));
    const float list_h = total_h - ImGui::GetFontSize() - style::kGroupPad * 2.0f - 8.0f;
    widgets::SelectableList("world_sel", items, &g_world_sel,
                            ImVec2(left_w - style::kGroupPad * 2.0f, list_h));
    widgets::EndGroupBox();

    ImGui::SetCursorScreenPos(ImVec2(origin.x + left_w + gap, origin.y));
    widgets::BeginGroupBox("Settings", ImVec2(right_w, total_h));
    ImGui::PushItemWidth(right_w - style::kGroupPad * 2.0f);
    widgets::ToggleOn("Enabled", &s.world_enabled);
    widgets::CheckboxColor("Name", &s.world_name, s.world_name_color);
    widgets::Checkbox("Icon", &s.world_icon);
    widgets::SliderFloatEx("Icon Scale", &s.world_icon_scale, 0.0f, 100.0f, [](float v) {
        char b[32];
        std::snprintf(b, sizeof(b), "%.0f%%", v);
        return std::string(b);
    });
    widgets::Checkbox("Distance", &s.world_distance);
    widgets::SliderFloatEx("Max Distance", &s.world_max_distance, 0.0f, 500.0f, [](float v) {
        return UnlimitedFmt(v, 500.0f, "%.0fm");
    });
    ImGui::Dummy(ImVec2(0, 8));
    widgets::Checkbox("Fullbright", &s.fullbright);
    widgets::CheckboxColor("Sky Light", &s.sky_light, s.sky_color);
    widgets::CheckboxColor("World Background", &s.world_bg, s.world_bg_color);
    ImGui::PopItemWidth();
    widgets::EndGroupBox();
}

void RenderMiscTheme() {
    auto& t = Theme();
    t.EnsureInit();

    const float total_w = ImGui::GetContentRegionAvail().x;
    const float total_h = ImGui::GetContentRegionAvail().y;
    const float gap = 6.0f;
    const float left_w = total_w * 0.55f;
    const float right_w = total_w - left_w - gap;
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    ImGui::SetCursorScreenPos(origin);
    widgets::BeginGroupBox("Theme", ImVec2(left_w, total_h));
    ImGui::PushItemWidth(left_w - style::kGroupPad * 2.0f);

    widgets::ColorEdit("Accent", t.accent, &t.accent_anim);
    widgets::ColorEdit("Background", t.bg, &t.bg_anim);
    widgets::ColorEdit("Panel", t.panel, &t.panel_anim);
    widgets::ColorEdit("Border", t.border, &t.border_anim);
    widgets::ColorEdit("Text", t.text, &t.text_anim);

    ImGui::Dummy(ImVec2(0, 8));
    if (ImGui::Button("Reset Theme", ImVec2(-1, 0))) {
        style::reset_palette();
        t.SyncFromPalette();
        style::apply();
    }

    ImGui::PopItemWidth();
    widgets::EndGroupBox();

    ImGui::SetCursorScreenPos(ImVec2(origin.x + left_w + gap, origin.y));
    widgets::BeginGroupBox("Presets", ImVec2(right_w, total_h));
    ImGui::PushItemWidth(right_w - style::kGroupPad * 2.0f);

    auto apply_preset = [&](ImU32 accent) {
        style::reset_palette();
        style::palette().accent = accent;
        style::apply();
        t.SyncFromPalette();
        style::U32ToFloat4(accent, t.accent);
    };

    if (ImGui::Button("Orange", ImVec2(-1, 0)))
        apply_preset(IM_COL32(195, 97, 41, 255));
    if (ImGui::Button("Red", ImVec2(-1, 0)))
        apply_preset(IM_COL32(190, 55, 55, 255));
    if (ImGui::Button("Blue", ImVec2(-1, 0)))
        apply_preset(IM_COL32(55, 120, 200, 255));
    if (ImGui::Button("Green", ImVec2(-1, 0)))
        apply_preset(IM_COL32(55, 170, 90, 255));
    if (ImGui::Button("Purple", ImVec2(-1, 0)))
        apply_preset(IM_COL32(150, 90, 200, 255));
    if (ImGui::Button("Cyan", ImVec2(-1, 0)))
        apply_preset(IM_COL32(40, 170, 180, 255));

    ImGui::Dummy(ImVec2(0, 8));
    ImGui::TextDisabled("Accent drives tabs, checks,");
    ImGui::TextDisabled("sliders, and bind highlight.");

    ImGui::PopItemWidth();
    widgets::EndGroupBox();
}

} // namespace

void apply_style() {
    style::apply();
}

bool& open() {
    return g_open;
}

void render() {
    if (!g_open)
        return;

    // Keep theme color animations running even when not on Misc tab
    Theme().ApplyLive();

    ImGui::SetNextWindowSize(ImVec2(style::kWindowWidth, style::kWindowHeight), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(1.0f);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoTitleBar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));
    ImGui::Begin("##menu_base", &g_open, flags);

    DrawTitle();

    static const char* kTabs[] = {"Aimbot", "Visuals", "Misc", "Config"};
    const ImVec2 frame_size = ImGui::GetContentRegionAvail();
    widgets::BeginTabFrame("main_tabs", kTabs, 4, &g_tab, frame_size);

    if (g_tab == 0) {
        RenderAimbotPage();
    } else if (g_tab == 1) {
        static const char* kSub[] = {"General", "World"};
        const ImVec2 sub_size = ImGui::GetContentRegionAvail();
        widgets::BeginSubTabFrame("visuals_sub", kSub, 2, &g_visuals_sub, sub_size);
        if (g_visuals_sub == 0)
            RenderVisualsGeneral();
        else
            RenderVisualsWorld();
        widgets::EndSubTabFrame();
    } else if (g_tab == 2) {
        RenderMiscTheme();
    } else {
        widgets::ConfigWidget("configs");
    }

    widgets::EndTabFrame();
    ImGui::End();
    ImGui::PopStyleVar();
}

} // namespace menu
