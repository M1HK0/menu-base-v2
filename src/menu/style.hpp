#pragma once

#include "imgui.h"

namespace menu::style {

inline constexpr float kWindowWidth  = 540.0f;
inline constexpr float kWindowHeight = 460.0f;

inline constexpr float kRounding     = 0.0f;
inline constexpr float kBorderSize   = 1.0f;
inline constexpr float kFramePaddingX = 4.0f;
inline constexpr float kFramePaddingY = 2.0f;
inline constexpr float kItemSpacingX  = 6.0f;
inline constexpr float kItemSpacingY  = 3.0f;
inline constexpr float kIndentSpacing = 8.0f;

inline constexpr float kTabHeight     = 19.0f;
inline constexpr float kTabGap        = 1.0f;
inline constexpr float kTabPadX       = 10.0f;
inline constexpr float kSubTabHeight  = 17.0f;
inline constexpr float kCheckboxSize  = 11.0f;
inline constexpr float kSliderHeight  = 3.0f;
inline constexpr float kThumbWidth    = 2.0f;
inline constexpr float kBindWidth     = 28.0f;
inline constexpr float kBindHeight    = 13.0f;
inline constexpr float kColorWidth    = 14.0f;
inline constexpr float kColorHeight   = 9.0f;
inline constexpr float kToggleWidth   = 26.0f;
inline constexpr float kToggleHeight  = 13.0f;
inline constexpr float kListRowHeight = 16.0f;
inline constexpr float kGroupPad      = 14.0f;

inline ImU32 Col(int r, int g, int b, int a = 255) {
    return IM_COL32(r, g, b, a);
}

inline ImVec4 Vec(int r, int g, int b, int a = 255) {
    return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
}

inline ImVec4 U32ToVec(ImU32 c) {
    return ImGui::ColorConvertU32ToFloat4(c);
}

inline void U32ToFloat4(ImU32 c, float out[4]) {
    const ImVec4 v = U32ToVec(c);
    out[0] = v.x; out[1] = v.y; out[2] = v.z; out[3] = v.w;
}

inline ImU32 Float4ToU32(const float in[4]) {
    return ImGui::ColorConvertFloat4ToU32(ImVec4(in[0], in[1], in[2], in[3]));
}

inline ImU32 Lighten(ImU32 c, float amt) {
    ImVec4 v = U32ToVec(c);
    v.x = v.x + (1.0f - v.x) * amt;
    v.y = v.y + (1.0f - v.y) * amt;
    v.z = v.z + (1.0f - v.z) * amt;
    return ImGui::ColorConvertFloat4ToU32(v);
}

inline ImU32 Darken(ImU32 c, float amt) {
    ImVec4 v = U32ToVec(c);
    v.x *= (1.0f - amt);
    v.y *= (1.0f - amt);
    v.z *= (1.0f - amt);
    return ImGui::ColorConvertFloat4ToU32(v);
}

struct Palette {
    ImU32 bg;
    ImU32 panel;
    ImU32 border;
    ImU32 border_soft;
    ImU32 bevel_hi;
    ImU32 bevel_lo;
    ImU32 accent;
    ImU32 accent_bright;
    ImU32 accent_dim;
    ImU32 text;
    ImU32 text_dim;
    ImU32 text_muted;
    ImU32 frame;
    ImU32 frame_hover;
    ImU32 tab_idle;
    ImU32 tab_active;
    ImU32 list_bg;
    ImU32 list_hover;
    ImU32 list_active;
    ImU32 slider_track;
    ImU32 thumb;
    ImU32 toggle_on;
};

inline void derive_from_accent(Palette& p) {
    p.accent_bright = Lighten(p.accent, 0.18f);
    p.accent_dim = Darken(p.accent, 0.28f);
}

inline Palette make_default() {
    Palette p{};
    p.bg            = IM_COL32(22, 22, 22, 255);
    p.panel         = IM_COL32(31, 31, 31, 255);
    p.border        = IM_COL32(73, 73, 73, 255);
    p.border_soft   = IM_COL32(55, 55, 55, 255);
    p.bevel_hi      = IM_COL32(105, 105, 105, 255);
    p.bevel_lo      = IM_COL32(8, 8, 8, 255);
    p.accent        = IM_COL32(195, 97, 41, 255);
    p.text          = IM_COL32(235, 235, 235, 255);
    p.text_dim      = IM_COL32(170, 170, 170, 255);
    p.text_muted    = IM_COL32(120, 120, 120, 255);
    p.frame         = IM_COL32(18, 18, 18, 255);
    p.frame_hover   = IM_COL32(42, 42, 42, 255);
    p.tab_idle      = IM_COL32(24, 24, 24, 255);
    p.tab_active    = IM_COL32(34, 34, 34, 255);
    p.list_bg       = IM_COL32(16, 16, 16, 255);
    p.list_hover    = IM_COL32(50, 50, 50, 230);
    p.list_active   = IM_COL32(58, 58, 58, 255);
    p.slider_track  = IM_COL32(38, 38, 38, 255);
    p.thumb         = IM_COL32(168, 168, 168, 255);
    p.toggle_on     = IM_COL32(40, 180, 60, 255);
    derive_from_accent(p);
    return p;
}

inline Palette& palette() {
    static Palette p = make_default();
    return p;
}

inline void reset_palette() {
    palette() = make_default();
}

// Live color accessors used by widgets
inline ImU32& bg() { return palette().bg; }
inline ImU32& panel() { return palette().panel; }
inline ImU32& border() { return palette().border; }
inline ImU32& border_soft() { return palette().border_soft; }
inline ImU32& bevel_hi() { return palette().bevel_hi; }
inline ImU32& bevel_lo() { return palette().bevel_lo; }
inline ImU32& accent() { return palette().accent; }
inline ImU32& accent_bright() { return palette().accent_bright; }
inline ImU32& accent_dim() { return palette().accent_dim; }
inline ImU32& text() { return palette().text; }
inline ImU32& text_dim() { return palette().text_dim; }
inline ImU32& text_muted() { return palette().text_muted; }
inline ImU32& frame() { return palette().frame; }
inline ImU32& frame_hover() { return palette().frame_hover; }
inline ImU32& tab_idle() { return palette().tab_idle; }
inline ImU32& tab_active() { return palette().tab_active; }
inline ImU32& list_bg() { return palette().list_bg; }
inline ImU32& list_hover() { return palette().list_hover; }
inline ImU32& list_active() { return palette().list_active; }
inline ImU32& slider_track() { return palette().slider_track; }
inline ImU32& thumb() { return palette().thumb; }
inline ImU32& toggle_on() { return palette().toggle_on; }

inline void apply() {
    Palette& p = palette();
    derive_from_accent(p);

    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding    = kRounding;
    s.ChildRounding     = kRounding;
    s.FrameRounding     = kRounding;
    s.PopupRounding     = kRounding;
    s.ScrollbarRounding = kRounding;
    s.GrabRounding      = kRounding;
    s.TabRounding       = kRounding;

    s.WindowBorderSize = kBorderSize;
    s.ChildBorderSize  = kBorderSize;
    s.PopupBorderSize  = kBorderSize;
    s.FrameBorderSize  = 0.0f;

    s.WindowPadding    = ImVec2(8.0f, 6.0f);
    s.FramePadding     = ImVec2(kFramePaddingX, kFramePaddingY);
    s.ItemSpacing      = ImVec2(kItemSpacingX, kItemSpacingY);
    s.ItemInnerSpacing = ImVec2(4.0f, 3.0f);
    s.IndentSpacing    = kIndentSpacing;
    s.ScrollbarSize    = 10.0f;
    s.GrabMinSize      = 6.0f;

    const ImVec4 accent_v = U32ToVec(p.accent);
    const ImVec4 bg_v = U32ToVec(p.bg);
    const ImVec4 panel_v = U32ToVec(p.panel);
    const ImVec4 border_v = U32ToVec(p.border);
    const ImVec4 text_v = U32ToVec(p.text);

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]                  = text_v;
    c[ImGuiCol_TextDisabled]          = U32ToVec(p.text_muted);
    c[ImGuiCol_WindowBg]              = bg_v;
    c[ImGuiCol_ChildBg]               = bg_v;
    c[ImGuiCol_PopupBg]               = bg_v;
    c[ImGuiCol_Border]                = border_v;
    c[ImGuiCol_BorderShadow]          = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_FrameBg]               = U32ToVec(p.frame);
    c[ImGuiCol_FrameBgHovered]        = U32ToVec(p.frame_hover);
    c[ImGuiCol_FrameBgActive]         = U32ToVec(p.list_active);
    c[ImGuiCol_TitleBg]               = bg_v;
    c[ImGuiCol_TitleBgActive]         = bg_v;
    c[ImGuiCol_TitleBgCollapsed]      = bg_v;
    c[ImGuiCol_MenuBarBg]             = bg_v;
    c[ImGuiCol_ScrollbarBg]           = U32ToVec(p.frame);
    c[ImGuiCol_ScrollbarGrab]         = U32ToVec(p.border);
    c[ImGuiCol_ScrollbarGrabHovered]  = U32ToVec(p.bevel_hi);
    c[ImGuiCol_ScrollbarGrabActive]   = accent_v;
    c[ImGuiCol_CheckMark]             = accent_v;
    c[ImGuiCol_SliderGrab]            = accent_v;
    c[ImGuiCol_SliderGrabActive]      = U32ToVec(p.accent_bright);
    c[ImGuiCol_Button]                = panel_v;
    c[ImGuiCol_ButtonHovered]         = U32ToVec(p.frame_hover);
    c[ImGuiCol_ButtonActive]          = U32ToVec(p.list_active);
    c[ImGuiCol_Header]                = U32ToVec(p.frame_hover);
    c[ImGuiCol_HeaderHovered]         = U32ToVec(p.list_hover);
    c[ImGuiCol_HeaderActive]          = U32ToVec(p.list_active);
    c[ImGuiCol_Separator]             = border_v;
    c[ImGuiCol_SeparatorHovered]      = accent_v;
    c[ImGuiCol_SeparatorActive]       = accent_v;
    c[ImGuiCol_ResizeGrip]            = border_v;
    c[ImGuiCol_ResizeGripHovered]     = accent_v;
    c[ImGuiCol_ResizeGripActive]      = accent_v;
    c[ImGuiCol_Tab]                   = panel_v;
    c[ImGuiCol_TabHovered]            = U32ToVec(p.frame_hover);
    c[ImGuiCol_TabActive]             = panel_v;
    c[ImGuiCol_TabUnfocused]          = bg_v;
    c[ImGuiCol_TabUnfocusedActive]    = panel_v;
    c[ImGuiCol_PlotLines]             = accent_v;
    c[ImGuiCol_PlotLinesHovered]      = U32ToVec(p.accent_bright);
    c[ImGuiCol_PlotHistogram]         = accent_v;
    c[ImGuiCol_PlotHistogramHovered]  = U32ToVec(p.accent_bright);
    c[ImGuiCol_TextSelectedBg]        = ImVec4(accent_v.x, accent_v.y, accent_v.z, 0.35f);
    c[ImGuiCol_DragDropTarget]        = accent_v;
    c[ImGuiCol_NavHighlight]          = accent_v;
    c[ImGuiCol_NavWindowingHighlight] = ImVec4(1, 1, 1, 0.7f);
    c[ImGuiCol_NavWindowingDimBg]     = ImVec4(0, 0, 0, 0.45f);
    c[ImGuiCol_ModalWindowDimBg]      = ImVec4(0, 0, 0, 0.45f);
}

} // namespace menu::style
