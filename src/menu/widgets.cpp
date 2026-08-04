#include "menu/widgets.hpp"
#include "menu/style.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace menu::widgets {

const char* BindModeName(BindMode mode);
const char* KeyName(int vk);

namespace {


style::Palette& C() { return style::palette(); }

ImVec2 operator+(const ImVec2& a, const ImVec2& b) { return ImVec2(a.x + b.x, a.y + b.y); }
ImVec2 operator-(const ImVec2& a, const ImVec2& b) { return ImVec2(a.x - b.x, a.y - b.y); }

float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
float Clamp(float v, float mn, float mx) { return v < mn ? mn : (v > mx ? mx : v); }

// Classic Win32 raised bevel (tabs / buttons)
void DrawRaisedBevel(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 fill) {
    dl->AddRectFilled(min, max, fill);
    // highlight top + left
    dl->AddLine(ImVec2(min.x, max.y - 1), ImVec2(min.x, min.y), C().bevel_hi);
    dl->AddLine(ImVec2(min.x, min.y), ImVec2(max.x - 1, min.y), C().bevel_hi);
    // shadow bottom + right
    dl->AddLine(ImVec2(max.x - 1, min.y), ImVec2(max.x - 1, max.y - 1), C().bevel_lo);
    dl->AddLine(ImVec2(min.x, max.y - 1), ImVec2(max.x, max.y - 1), C().bevel_lo);
}

// Classic Win32 sunken bevel (inputs / keybinds / checkboxes)
void DrawSunkenBevel(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 fill) {
    dl->AddRectFilled(min, max, fill);
    dl->AddLine(ImVec2(min.x, max.y - 1), ImVec2(min.x, min.y), C().bevel_lo);
    dl->AddLine(ImVec2(min.x, min.y), ImVec2(max.x - 1, min.y), C().bevel_lo);
    dl->AddLine(ImVec2(max.x - 1, min.y), ImVec2(max.x - 1, max.y - 1), C().bevel_hi);
    dl->AddLine(ImVec2(min.x, max.y - 1), ImVec2(max.x, max.y - 1), C().bevel_hi);
}

void DrawCheckMark(ImDrawList* dl, ImVec2 p, ImU32 col, float sz) {
    const float thickness = 2.6f;
    p.x += 1.0f;
    p.y += 1.0f;
    const float third = sz / 3.0f;
    ImVec2 a(p.x + third * 0.35f, p.y + third * 1.25f);
    ImVec2 b(p.x + third * 1.15f, p.y + sz - third * 0.4f);
    ImVec2 c(p.x + sz - third * 0.2f, p.y + third * 0.3f);
    dl->PathLineTo(a);
    dl->PathLineTo(b);
    dl->PathLineTo(c);
    dl->PathStroke(col, 0, thickness);
}

void DrawBoldText(ImDrawList* dl, ImVec2 pos, ImU32 col, const char* str) {
    dl->AddText(pos, col, str);
    dl->AddText(ImVec2(pos.x + 1.0f, pos.y), col, str);
}

void DrawCheckerboard(ImDrawList* dl, ImVec2 min, ImVec2 max, float cell = 4.0f) {
    dl->AddRectFilled(min, max, IM_COL32(40, 40, 40, 255));
    for (float y = min.y; y < max.y; y += cell) {
        for (float x = min.x; x < max.x; x += cell) {
            const int cx = (int)((x - min.x) / cell);
            const int cy = (int)((y - min.y) / cell);
            if (((cx + cy) & 1) == 0) {
                dl->AddRectFilled(
                    ImVec2(x, y),
                    ImVec2((std::min)(x + cell, max.x), (std::min)(y + cell, max.y)),
                    IM_COL32(70, 70, 70, 255));
            }
        }
    }
}

void RGBtoHSV(float r, float g, float b, float& h, float& s, float& v) {
    const float mx = (std::max)({r, g, b});
    const float mn = (std::min)({r, g, b});
    const float d = mx - mn;
    v = mx;
    s = (mx > 0.0f) ? (d / mx) : 0.0f;
    if (d < 1e-6f) {
        h = 0.0f;
        return;
    }
    if (mx == r) h = (g - b) / d + (g < b ? 6.0f : 0.0f);
    else if (mx == g) h = (b - r) / d + 2.0f;
    else h = (r - g) / d + 4.0f;
    h /= 6.0f;
}

void HSVtoRGB(float h, float s, float v, float& r, float& g, float& b) {
    if (s <= 0.0f) {
        r = g = b = v;
        return;
    }
    h = std::fmod(h, 1.0f);
    if (h < 0.0f) h += 1.0f;
    const float i = std::floor(h * 6.0f);
    const float f = h * 6.0f - i;
    const float p = v * (1.0f - s);
    const float q = v * (1.0f - s * f);
    const float t = v * (1.0f - s * (1.0f - f));
    switch ((int)i % 6) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
}

struct ColorPickerState {
    float h = 0.0f, s = 1.0f, v = 1.0f;
    bool open = false;
    int tab = 0; // 0 color, 1 animation
    ColorAnim anim = ColorAnim::None;
    float anim_speed = 1.0f;
    float fade_to[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    bool anim_drop_open = false;
    char rgba_buf[48] = {};
    char hex_buf[16] = {};
    bool sync_text = true;
};

std::map<ImGuiID, ColorPickerState>& ColorStates() {
    static std::map<ImGuiID, ColorPickerState> s;
    return s;
}

void SyncColorText(ColorPickerState& st, const float col[4]) {
    std::snprintf(st.rgba_buf, sizeof(st.rgba_buf), "%d, %d, %d, %d",
                  (int)std::lround(col[0] * 255.0f),
                  (int)std::lround(col[1] * 255.0f),
                  (int)std::lround(col[2] * 255.0f),
                  (int)std::lround(col[3] * 255.0f));
    std::snprintf(st.hex_buf, sizeof(st.hex_buf), "#%02X%02X%02X%02X",
                  (int)std::lround(col[0] * 255.0f),
                  (int)std::lround(col[1] * 255.0f),
                  (int)std::lround(col[2] * 255.0f),
                  (int)std::lround(col[3] * 255.0f));
}

bool ParseRgba(const char* text, float col[4]) {
    int r = 0, g = 0, b = 0, a = 255;
    if (std::sscanf(text, "%d , %d , %d , %d", &r, &g, &b, &a) < 3 &&
        std::sscanf(text, "%d,%d,%d,%d", &r, &g, &b, &a) < 3)
        return false;
    col[0] = Clamp01(r / 255.0f);
    col[1] = Clamp01(g / 255.0f);
    col[2] = Clamp01(b / 255.0f);
    col[3] = Clamp01(a / 255.0f);
    return true;
}

bool ParseHex(const char* text, float col[4]) {
    const char* p = text;
    if (*p == '#') ++p;
    unsigned int v = 0;
    if (std::strlen(p) == 8) {
        if (std::sscanf(p, "%08x", &v) != 1) return false;
        col[0] = ((v >> 24) & 0xFF) / 255.0f;
        col[1] = ((v >> 16) & 0xFF) / 255.0f;
        col[2] = ((v >> 8) & 0xFF) / 255.0f;
        col[3] = (v & 0xFF) / 255.0f;
        return true;
    }
    if (std::strlen(p) == 6) {
        if (std::sscanf(p, "%06x", &v) != 1) return false;
        col[0] = ((v >> 16) & 0xFF) / 255.0f;
        col[1] = ((v >> 8) & 0xFF) / 255.0f;
        col[2] = (v & 0xFF) / 255.0f;
        return true;
    }
    return false;
}

void DrawPickerTabBar(ImDrawList* dl, ImVec2 origin, float width, int* tab) {
    const float tab_h = 18.0f;
    // accent top line
    dl->AddRectFilled(origin, origin + ImVec2(width, 2.0f), C().accent);

    static const char* labels[] = {"Color", "Animation"};
    float x = origin.x + 6.0f;
    for (int i = 0; i < 2; ++i) {
        const ImVec2 ts = ImGui::CalcTextSize(labels[i]);
        const float tw = ts.x + 14.0f;
        ImVec2 tmin(x, origin.y + 4.0f);
        ImVec2 tmax(x + tw, origin.y + 4.0f + tab_h);
        ImGui::SetCursorScreenPos(tmin);
        char id[32];
        std::snprintf(id, sizeof(id), "##cp_tab%d", i);
        if (ImGui::InvisibleButton(id, ImVec2(tw, tab_h)))
            *tab = i;
        const bool active = (*tab == i);
        if (active)
            dl->AddRectFilled(tmin, tmax, C().frame_hover);
        dl->AddText(ImVec2(tmin.x + 7.0f, tmin.y + (tab_h - ts.y) * 0.5f),
                    active ? C().text : C().text_dim, labels[i]);
        x += tw + 4.0f;
    }
    ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + 4.0f + tab_h + 4.0f));
}

bool DrawColorPickerPopup(const char* popup_id, float col[4], ColorAnimState* anim) {
    ImGui::SetNextWindowSize(ImVec2(220.0f, 0.0f), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, style::U32ToVec(C().bg));
    ImGui::PushStyleColor(ImGuiCol_Border, style::U32ToVec(C().border));

    if (!ImGui::BeginPopup(popup_id)) {
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar();
        return false;
    }

    ImGuiID id = ImGui::GetID(popup_id);
    auto& st = ColorStates()[id];
    if (!st.open) {
        RGBtoHSV(col[0], col[1], col[2], st.h, st.s, st.v);
        if (anim) {
            st.anim = anim->mode;
            st.anim_speed = anim->speed;
            st.fade_to[0] = anim->fade_to[0];
            st.fade_to[1] = anim->fade_to[1];
            st.fade_to[2] = anim->fade_to[2];
            st.fade_to[3] = anim->fade_to[3];
        }
        st.sync_text = true;
        st.open = true;
    }
    if (st.sync_text) {
        SyncColorText(st, col);
        st.sync_text = false;
    }

    bool changed = false;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float width = ImGui::GetContentRegionAvail().x;
    ImVec2 origin = ImGui::GetCursorScreenPos();
    DrawPickerTabBar(dl, origin, width, &st.tab);
    origin = ImGui::GetCursorScreenPos();

    if (st.tab == 0) {
        const float sq = 140.0f;
        const float bar_w = 12.0f;
        const float gap = 6.0f;

        // SV square
        ImVec2 sv_min = origin;
        ImVec2 sv_max = origin + ImVec2(sq, sq);
        float hr, hg, hb;
        HSVtoRGB(st.h, 1.0f, 1.0f, hr, hg, hb);
        const ImU32 col_h = ImGui::ColorConvertFloat4ToU32(ImVec4(hr, hg, hb, 1.0f));
        // Horizontal: white → hue; vertical overlay: transparent → black (value)
        dl->AddRectFilledMultiColor(sv_min, sv_max,
                                    IM_COL32(255, 255, 255, 255), col_h, col_h,
                                    IM_COL32(255, 255, 255, 255));
        dl->AddRectFilledMultiColor(sv_min, sv_max,
                                    IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0),
                                    IM_COL32(0, 0, 0, 255), IM_COL32(0, 0, 0, 255));
        dl->AddRect(sv_min, sv_max, C().border);

        ImGui::SetCursorScreenPos(sv_min);
        ImGui::InvisibleButton("##sv", ImVec2(sq, sq));
        if (ImGui::IsItemActive()) {
            ImVec2 mp = ImGui::GetIO().MousePos;
            st.s = Clamp01((mp.x - sv_min.x) / sq);
            st.v = 1.0f - Clamp01((mp.y - sv_min.y) / sq);
            changed = true;
        }
        {
            ImVec2 cursor(sv_min.x + st.s * sq, sv_min.y + (1.0f - st.v) * sq);
            dl->AddCircle(cursor, 5.0f, IM_COL32(0, 0, 0, 180), 16, 2.0f);
            dl->AddCircle(cursor, 4.0f, IM_COL32(255, 255, 255, 255), 16, 1.5f);
        }

        // Hue vertical
        ImVec2 hue_min(sv_max.x + gap, sv_min.y);
        ImVec2 hue_max(hue_min.x + bar_w, sv_max.y);
        static const ImU32 hue_cols[] = {
            IM_COL32(255, 0, 0, 255), IM_COL32(255, 255, 0, 255), IM_COL32(0, 255, 0, 255),
            IM_COL32(0, 255, 255, 255), IM_COL32(0, 0, 255, 255), IM_COL32(255, 0, 255, 255),
            IM_COL32(255, 0, 0, 255)
        };
        const float seg = sq / 6.0f;
        for (int i = 0; i < 6; ++i) {
            dl->AddRectFilledMultiColor(
                ImVec2(hue_min.x, hue_min.y + seg * i),
                ImVec2(hue_max.x, hue_min.y + seg * (i + 1)),
                hue_cols[i], hue_cols[i], hue_cols[i + 1], hue_cols[i + 1]);
        }
        dl->AddRect(hue_min, hue_max, C().border);
        ImGui::SetCursorScreenPos(hue_min);
        ImGui::InvisibleButton("##hue", ImVec2(bar_w, sq));
        if (ImGui::IsItemActive()) {
            st.h = Clamp01((ImGui::GetIO().MousePos.y - hue_min.y) / sq);
            changed = true;
        }
        {
            const float hy = hue_min.y + st.h * sq;
            dl->AddRect(ImVec2(hue_min.x - 1.0f, hy - 2.0f),
                        ImVec2(hue_max.x + 1.0f, hy + 2.0f),
                        IM_COL32(255, 255, 255, 255));
        }

        // Alpha vertical (color -> transparent checker / dark)
        ImVec2 a_min(hue_max.x + gap, sv_min.y);
        ImVec2 a_max(a_min.x + bar_w, sv_max.y);
        float r, g, b;
        HSVtoRGB(st.h, st.s, st.v, r, g, b);
        DrawCheckerboard(dl, a_min, a_max, 3.0f);
        const ImU32 c1 = ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 1.0f));
        const ImU32 c0 = ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 0.0f));
        dl->AddRectFilledMultiColor(a_min, a_max, c1, c1, c0, c0);
        dl->AddRect(a_min, a_max, C().border);
        ImGui::SetCursorScreenPos(a_min);
        ImGui::InvisibleButton("##alpha", ImVec2(bar_w, sq));
        if (ImGui::IsItemActive()) {
            col[3] = 1.0f - Clamp01((ImGui::GetIO().MousePos.y - a_min.y) / sq);
            changed = true;
        }
        {
            const float ay = a_min.y + (1.0f - col[3]) * sq;
            dl->AddRect(ImVec2(a_min.x - 1.0f, ay - 2.0f),
                        ImVec2(a_max.x + 1.0f, ay + 2.0f),
                        IM_COL32(255, 255, 255, 255));
        }

        if (changed) {
            HSVtoRGB(st.h, st.s, st.v, col[0], col[1], col[2]);
            st.sync_text = true;
            SyncColorText(st, col);
        }

        ImGui::SetCursorScreenPos(ImVec2(origin.x, sv_max.y + gap));
        ImGui::PushItemWidth(sq + gap + bar_w + gap + bar_w);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, style::U32ToVec(C().frame));
        if (ImGui::InputText("##rgba", st.rgba_buf, sizeof(st.rgba_buf),
                             ImGuiInputTextFlags_EnterReturnsTrue)) {
            if (ParseRgba(st.rgba_buf, col)) {
                RGBtoHSV(col[0], col[1], col[2], st.h, st.s, st.v);
                changed = true;
                SyncColorText(st, col);
            }
        }
        if (ImGui::InputText("##hex", st.hex_buf, sizeof(st.hex_buf),
                             ImGuiInputTextFlags_EnterReturnsTrue |
                                 ImGuiInputTextFlags_CharsUppercase) ||
            ImGui::IsItemDeactivatedAfterEdit()) {
            if (ParseHex(st.hex_buf, col)) {
                RGBtoHSV(col[0], col[1], col[2], st.h, st.s, st.v);
                changed = true;
                SyncColorText(st, col);
            }
        }
        ImGui::PopStyleColor();
        ImGui::PopItemWidth();
        ImGui::Dummy(ImVec2(sq + gap * 2 + bar_w * 2, 0));
    } else {
        // Animation tab
        ImGui::TextUnformatted("Animation");
        ImGui::Dummy(ImVec2(0, 2));

        static const ColorAnim kModes[] = {
            ColorAnim::None, ColorAnim::Rainbow, ColorAnim::Fading, ColorAnim::Flashing};
        static const char* kNames[] = {"None", "Rainbow", "Fading", "Flashing"};

        // Dropdown header
        const float row_w = ImGui::GetContentRegionAvail().x;
        ImVec2 drop_pos = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##anim_drop", ImVec2(row_w, 18.0f));
        if (ImGui::IsItemClicked())
            st.anim_drop_open = !st.anim_drop_open;
        dl->AddRect(drop_pos, drop_pos + ImVec2(row_w, 18.0f), C().accent);
        {
            const char* cur = ColorAnimName(st.anim);
            dl->AddText(ImVec2(drop_pos.x + 6.0f, drop_pos.y + 2.0f), C().text, cur);
            dl->AddText(ImVec2(drop_pos.x + row_w - 12.0f, drop_pos.y + 2.0f), C().text_dim,
                        st.anim_drop_open ? "-" : "+");
        }

        if (st.anim_drop_open) {
            for (int i = 0; i < 4; ++i) {
                ImVec2 rp = ImGui::GetCursorScreenPos();
                ImGui::InvisibleButton(kNames[i], ImVec2(row_w, 16.0f));
                const bool sel = (st.anim == kModes[i]);
                const bool hov = ImGui::IsItemHovered();
                if (sel || hov)
                    dl->AddRectFilled(rp, rp + ImVec2(row_w, 16.0f),
                                      sel ? C().list_active : C().list_hover);
                dl->AddText(ImVec2(rp.x + 6.0f, rp.y + 1.0f), C().text, kNames[i]);
                if (ImGui::IsItemClicked()) {
                    st.anim = kModes[i];
                    st.anim_drop_open = false;
                    changed = true;
                }
            }
        }

        // Fading: pick the second color to blend toward
        if (st.anim == ColorAnim::Fading) {
            ImGui::Dummy(ImVec2(0, 6));
            ImVec2 row = ImGui::GetCursorScreenPos();
            dl->AddText(row, C().text, "Fade to");
            const float sw = style::kColorWidth;
            const float sh = style::kColorHeight;
            ImGui::SetCursorScreenPos(ImVec2(row.x + row_w - sw, row.y + 1.0f));
            if (ColorButton("##fade_to", st.fade_to, nullptr))
                changed = true;
            ImGui::SetCursorScreenPos(ImVec2(row.x, row.y + 16.0f));
            ImGui::Dummy(ImVec2(row_w, 0));
        }

        ImGui::Dummy(ImVec2(0, 6));
        // Speed row
        {
            ImVec2 rp = ImGui::GetCursorScreenPos();
            dl->AddText(rp, C().text, "Speed");
            ImGui::InvisibleButton("##spd_row", ImVec2(row_w, 16.0f));
            // - / +
            ImVec2 minus(rp.x + row_w - 28.0f, rp.y);
            ImVec2 plus(rp.x + row_w - 14.0f, rp.y);
            ImGui::SetCursorScreenPos(minus);
            if (ImGui::InvisibleButton("##spd_m", ImVec2(12, 14))) {
                st.anim_speed = Clamp(st.anim_speed - 0.05f, 0.0f, 1.0f);
                changed = true;
            }
            dl->AddText(minus, C().text_dim, "-");
            ImGui::SetCursorScreenPos(plus);
            if (ImGui::InvisibleButton("##spd_p", ImVec2(12, 14))) {
                st.anim_speed = Clamp(st.anim_speed + 0.05f, 0.0f, 1.0f);
                changed = true;
            }
            dl->AddText(plus, C().text_dim, "+");
        }

        ImGui::Dummy(ImVec2(0, 4));
        // Speed bar
        {
            ImVec2 bp = ImGui::GetCursorScreenPos();
            const float bh = 16.0f;
            ImGui::InvisibleButton("##spd_bar", ImVec2(row_w, bh));
            if (ImGui::IsItemActive()) {
                st.anim_speed = Clamp01((ImGui::GetIO().MousePos.x - bp.x) / row_w);
                changed = true;
            }
            dl->AddRectFilled(bp, bp + ImVec2(row_w, bh), C().frame);
            dl->AddRectFilled(bp, bp + ImVec2(row_w * st.anim_speed, bh), C().accent);
            char pct[16];
            std::snprintf(pct, sizeof(pct), "%d%%", (int)std::lround(st.anim_speed * 100.0f));
            const ImVec2 ts = ImGui::CalcTextSize(pct);
            dl->AddText(ImVec2(bp.x + (row_w - ts.x) * 0.5f, bp.y + (bh - ts.y) * 0.5f),
                        C().text, pct);
        }

        ImGui::Dummy(ImVec2(width, 4));
    }

    // Always push anim out (not only while Animation tab is visible)
    if (anim) {
        if (anim->mode != st.anim || anim->speed != st.anim_speed)
            changed = true;
        for (int i = 0; i < 4; ++i) {
            if (anim->fade_to[i] != st.fade_to[i])
                changed = true;
            anim->fade_to[i] = st.fade_to[i];
        }
        anim->mode = st.anim;
        anim->speed = st.anim_speed;
    }

    ImGui::EndPopup();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar();

    if (!ImGui::IsPopupOpen(popup_id)) {
        st.open = false;
        st.anim_drop_open = false;
    }

    return changed;
}

struct CaptureState {
    int id = 0;
    bool wait_release = false;
};

CaptureState& Capture() {
    static CaptureState s;
    return s;
}

bool MouseButtonsDown() {
    return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) ||
           (GetAsyncKeyState(VK_RBUTTON) & 0x8000) ||
           (GetAsyncKeyState(VK_MBUTTON) & 0x8000) ||
           (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) ||
           (GetAsyncKeyState(VK_XBUTTON2) & 0x8000);
}

void BeginCapture(int id) {
    Capture().id = id;
    Capture().wait_release = true;
}

void EndCapture() {
    Capture().id = 0;
    Capture().wait_release = false;
}

// Returns true if a new key was bound into *key.
bool PollCapture(int widget_id, int* key) {
    auto& cap = Capture();
    if (cap.id != widget_id)
        return false;

    if (cap.wait_release) {
        if (!MouseButtonsDown())
            cap.wait_release = false;
        return false;
    }

    if (GetAsyncKeyState(VK_ESCAPE) & 1) {
        EndCapture();
        return false;
    }

    for (int vk = 1; vk < 256; ++vk) {
        if (vk == VK_ESCAPE)
            continue;
        if (GetAsyncKeyState(vk) & 1) {
            *key = vk;
            EndCapture();
            return true;
        }
    }
    return false;
}

const char* BindModeName(BindMode mode); // forward

bool DrawBindPopup(const char* popup_id, const char* label, int* key, BindMode* mode) {
    ImGui::SetNextWindowSize(ImVec2(104.0f, 0.0f), ImGuiCond_Always);
    if (!ImGui::BeginPopup(popup_id))
        return false;

    bool changed = false;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float popup_w = ImGui::GetContentRegionAvail().x;
    const float key_h = style::kBindHeight + 2.0f;
    const float row_h = 16.0f;

    // Optional tiny label
    if (label && label[0]) {
        ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.55f, 1.0f), "%s", label);
    }

    // Key field — click to listen (after mouse release)
    ImVec2 key_pos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##popup_key", ImVec2(popup_w, key_h));
    const ImGuiID kid = ImGui::GetItemID();
    const bool key_hov = ImGui::IsItemHovered();
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
        BeginCapture((int)kid);
    if (PollCapture((int)kid, key))
        changed = true;

    const bool capturing = Capture().id == (int)kid;
    DrawSunkenBevel(dl, key_pos, key_pos + ImVec2(popup_w, key_h),
                    capturing || key_hov ? C().frame_hover : C().frame);
    {
        const char* kn = capturing ? "..." : KeyName(*key);
        const ImVec2 ns = ImGui::CalcTextSize(kn);
        dl->AddText(ImVec2(key_pos.x + (popup_w - ns.x) * 0.5f,
                           key_pos.y + (key_h - ns.y) * 0.5f),
                    capturing ? C().accent : C().text, kn);
    }

    ImGui::Dummy(ImVec2(popup_w, 4.0f));

    static const BindMode kModes[3] = {BindMode::Always, BindMode::Hold, BindMode::Toggle};
    static const char* kLabels[3] = {"always on", "on hold", "on toggle"};

    if (mode) {
        for (int i = 0; i < 3; ++i) {
            const bool selected = *mode == kModes[i];
            ImVec2 row_pos = ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton(kLabels[i], ImVec2(popup_w, row_h));
            if (ImGui::IsItemClicked()) {
                *mode = kModes[i];
                changed = true;
            }
            const bool hov = ImGui::IsItemHovered();
            if (hov && !selected)
                dl->AddRectFilled(row_pos, row_pos + ImVec2(popup_w, row_h), C().frame_hover);

            if (selected) {
                dl->AddRectFilled(ImVec2(row_pos.x, row_pos.y + 2.0f),
                                  ImVec2(row_pos.x + 2.0f, row_pos.y + row_h - 2.0f),
                                  C().accent);
            }

            const ImU32 col = selected ? C().accent : C().text_dim;
            dl->AddText(ImVec2(row_pos.x + 8.0f, row_pos.y + (row_h - ImGui::GetFontSize()) * 0.5f),
                        col, kLabels[i]);
        }
    }

    ImGui::EndPopup();
    return changed;
}

bool DrawBindChip(const char* id, const char* label, int* key, BindMode* mode,
                  ImVec2 bmin, float bw, float bh) {
    ImGui::SetCursorScreenPos(bmin);
    ImGui::InvisibleButton(id, ImVec2(bw, bh));
    const bool hovered = ImGui::IsItemHovered();
    bool changed = false;

    // Right-click opens bind popup (left-click too)
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right) || ImGui::IsItemClicked(ImGuiMouseButton_Left))
        ImGui::OpenPopup("bind_popup");

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f, 6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(22 / 255.f, 22 / 255.f, 22 / 255.f, 1.f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(73 / 255.f, 73 / 255.f, 73 / 255.f, 1.f));
    changed |= DrawBindPopup("bind_popup", label, key, mode);
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool open = ImGui::IsPopupOpen("bind_popup");
    DrawSunkenBevel(dl, bmin, bmin + ImVec2(bw, bh),
                    open || hovered ? C().frame_hover : C().frame);

    const bool always = mode && *mode == BindMode::Always;
    const char* name = always ? "---" : KeyName(*key);
    const ImVec2 ns = ImGui::CalcTextSize(name);
    dl->AddText(ImVec2(bmin.x + (bw - ns.x) * 0.5f, bmin.y + (bh - ns.y) * 0.5f),
                always ? C().text_muted : C().text_dim, name);
    return changed;
}

} // namespace

const char* BindModeName(BindMode mode) {
    switch (mode) {
    case BindMode::Hold: return "on hold";
    case BindMode::Toggle: return "on toggle";
    case BindMode::Always: return "always on";
    }
    return "on hold";
}

const char* ColorAnimName(ColorAnim mode) {
    switch (mode) {
    case ColorAnim::None: return "None";
    case ColorAnim::Rainbow: return "Rainbow";
    case ColorAnim::Fading: return "Fading";
    case ColorAnim::Flashing: return "Flashing";
    }
    return "None";
}

void ResolveAnimatedColor(const float base[4], const ColorAnimState* anim, float out[4]) {
    out[0] = base[0]; out[1] = base[1]; out[2] = base[2]; out[3] = base[3];
    if (!anim || anim->mode == ColorAnim::None)
        return;

    const float speed = anim->speed;
    const float t = (float)ImGui::GetTime() * (0.4f + speed * 2.6f);
    float h, s, v;
    ImGui::ColorConvertRGBtoHSV(base[0], base[1], base[2], h, s, v);
    if (s < 0.15f) s = 1.0f;
    if (v < 0.15f) v = 1.0f;

    switch (anim->mode) {
    case ColorAnim::Rainbow:
        ImGui::ColorConvertHSVtoRGB(std::fmod(t * 0.35f, 1.0f), s, v, out[0], out[1], out[2]);
        break;
    case ColorAnim::Fading: {
        // Smooth ping-pong blend between base color and fade_to
        const float wave = 0.5f + 0.5f * std::sin(t * 3.0f);
        for (int i = 0; i < 4; ++i)
            out[i] = base[i] + (anim->fade_to[i] - base[i]) * wave;
        break;
    }
    case ColorAnim::Flashing:
        if (std::fmod(t * 3.0f, 1.0f) >= 0.5f) {
            out[0] *= 0.15f;
            out[1] *= 0.15f;
            out[2] *= 0.15f;
            out[3] = base[3] * 0.2f;
        }
        break;
    default:
        break;
    }
}

bool BeginGroupBox(const char* label, const ImVec2& size) {
    ImGui::PushID(label);

    const ImVec2 label_size = ImGui::CalcTextSize(label);
    // fake-bold is ~+1px wide
    const ImVec2 label_size_bold(label_size.x + 1.0f, label_size.y);
    const float pad = style::kGroupPad;
    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImVec2 box_size = size;
    if (box_size.x <= 0.0f) box_size.x = avail.x;
    if (box_size.y <= 0.0f) box_size.y = avail.y;

    ImVec2 cursor = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const float top = cursor.y + label_size.y * 0.5f;
    const ImVec2 rmin(cursor.x, top);
    const ImVec2 rmax(cursor.x + box_size.x, cursor.y + box_size.y);

    // Depth: sunken well + inner face
    DrawSunkenBevel(dl, rmin, rmax, C().frame);
    dl->AddRectFilled(ImVec2(rmin.x + 1.0f, rmin.y + 1.0f),
                      ImVec2(rmax.x - 1.0f, rmax.y - 1.0f),
                      C().panel);
    dl->AddLine(ImVec2(rmin.x + 2.0f, rmin.y + 1.0f),
                ImVec2(rmax.x - 2.0f, rmin.y + 1.0f),
                C().bevel_hi);

    const float tx = cursor.x + 10.0f;
    dl->AddRectFilled(ImVec2(tx - 3.0f, rmin.y - 1.0f),
                      ImVec2(tx + label_size_bold.x + 3.0f, rmin.y + 2.0f),
                      C().panel);
    DrawBoldText(dl, ImVec2(tx, cursor.y), C().text, label);

    ImGui::SetCursorScreenPos(ImVec2(cursor.x + pad, cursor.y + label_size.y + pad * 0.5f));
    ImGui::BeginGroup();
    ImGui::PushItemWidth(box_size.x - pad * 2.0f);

    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("gb_w"), box_size.x);
    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("gb_h"), box_size.y);
    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("gb_x"), cursor.x);
    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("gb_y"), cursor.y);
    return true;
}

void EndGroupBox() {
    ImGui::PopItemWidth();
    ImGui::EndGroup();
    const float w = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("gb_w"));
    const float h = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("gb_h"));
    const float x = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("gb_x"));
    const float y = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("gb_y"));
    ImGui::SetCursorScreenPos(ImVec2(x, y + h + 4.0f));
    ImGui::Dummy(ImVec2(w, 0.0f));
    ImGui::PopID();
}

bool BeginTabFrame(const char* id, const char* const* labels, int count, int* current,
                   const ImVec2& size) {
    ImGui::PushID(id);

    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImVec2 frame_size = size;
    if (frame_size.x <= 0.0f) frame_size.x = avail.x;
    if (frame_size.y <= 0.0f) frame_size.y = avail.y;

    const float tab_h = style::kTabHeight;
    const float gap = style::kTabGap;
    const float pad_x = style::kTabPadX;

    ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    float widths[16] = {};
    for (int i = 0; i < count && i < 16; ++i)
        widths[i] = ImGui::CalcTextSize(labels[i]).x + pad_x * 2.0f;

    const ImVec2 panel_min(origin.x, origin.y + tab_h);
    const ImVec2 panel_max(origin.x + frame_size.x, origin.y + frame_size.y);
    // Content well with depth
    DrawSunkenBevel(dl, panel_min, panel_max, C().frame);
    dl->AddRectFilled(ImVec2(panel_min.x + 1.0f, panel_min.y + 1.0f),
                      ImVec2(panel_max.x - 1.0f, panel_max.y - 1.0f),
                      C().panel);
    dl->AddLine(ImVec2(panel_min.x + 2.0f, panel_min.y + 1.0f),
                ImVec2(panel_max.x - 2.0f, panel_min.y + 1.0f),
                C().bevel_hi);

    float x = origin.x;
    for (int i = 0; i < count; ++i) {
        const bool active = (*current == i);
        const float tw = widths[i];
        ImVec2 tmin(x, origin.y);
        ImVec2 tmax(x + tw, origin.y + tab_h);

        ImGui::SetCursorScreenPos(tmin);
        char btn_id[64];
        std::snprintf(btn_id, sizeof(btn_id), "##tab%d", i);
        if (ImGui::InvisibleButton(btn_id, ImVec2(tw, tab_h)))
            *current = i;
        const bool hovered = ImGui::IsItemHovered();

        const ImU32 fill = active ? C().tab_active
                                  : (hovered ? C().frame_hover : C().tab_idle);
        DrawRaisedBevel(dl, tmin, tmax, fill);

        if (active) {
            // iconic orange top edge (matches reference glow line)
            dl->AddRectFilled(ImVec2(tmin.x + 1.0f, tmin.y),
                              ImVec2(tmax.x - 1.0f, tmin.y + 2.0f),
                              C().accent_bright);
            dl->AddRectFilled(ImVec2(tmin.x + 1.0f, tmin.y + 2.0f),
                              ImVec2(tmax.x - 1.0f, tmin.y + 3.0f),
                              C().accent);
            // open bottom into content C().panel
            dl->AddLine(ImVec2(tmin.x + 1.0f, tmax.y - 1.0f),
                        ImVec2(tmax.x - 1.0f, tmax.y - 1.0f), C().panel);
            dl->AddLine(ImVec2(tmin.x + 1.0f, panel_min.y),
                        ImVec2(tmax.x - 1.0f, panel_min.y), C().panel);
        }

        const ImVec2 ts = ImGui::CalcTextSize(labels[i]);
        dl->AddText(ImVec2(tmin.x + (tw - ts.x) * 0.5f,
                           tmin.y + (tab_h - ts.y) * 0.5f + (active ? 1.0f : 0.0f)),
                    active ? C().accent : C().text, labels[i]);
        x += tw + gap;
    }

    const float content_pad = 6.0f;
    ImGui::SetCursorScreenPos(ImVec2(panel_min.x + content_pad, panel_min.y + content_pad));
    ImGui::BeginGroup();
    ImGui::PushItemWidth(frame_size.x - content_pad * 2.0f);

    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("tf_x"), origin.x);
    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("tf_y"), origin.y);
    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("tf_w"), frame_size.x);
    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("tf_h"), frame_size.y);
    return true;
}

void EndTabFrame() {
    ImGui::PopItemWidth();
    ImGui::EndGroup();
    const float x = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("tf_x"));
    const float y = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("tf_y"));
    const float w = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("tf_w"));
    const float h = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("tf_h"));
    ImGui::SetCursorScreenPos(ImVec2(x, y + h + 2.0f));
    ImGui::Dummy(ImVec2(w, 0.0f));
    ImGui::PopID();
}

bool BeginSubTabFrame(const char* id, const char* const* labels, int count, int* current,
                      const ImVec2& size) {
    ImGui::PushID(id);

    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImVec2 frame_size = size;
    if (frame_size.x <= 0.0f) frame_size.x = avail.x;
    if (frame_size.y <= 0.0f) frame_size.y = avail.y;

    const float tab_h = style::kSubTabHeight;
    const float gap = style::kTabGap;
    const float pad_x = style::kTabPadX;

    ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    float widths[16] = {};
    for (int i = 0; i < count && i < 16; ++i)
        widths[i] = ImGui::CalcTextSize(labels[i]).x + pad_x * 2.0f;

    const ImVec2 panel_min(origin.x, origin.y + tab_h);
    const ImVec2 panel_max(origin.x + frame_size.x, origin.y + frame_size.y);
    DrawSunkenBevel(dl, panel_min, panel_max, C().frame);
    dl->AddRectFilled(ImVec2(panel_min.x + 1.0f, panel_min.y + 1.0f),
                      ImVec2(panel_max.x - 1.0f, panel_max.y - 1.0f),
                      C().panel);
    dl->AddLine(ImVec2(panel_min.x + 2.0f, panel_min.y + 1.0f),
                ImVec2(panel_max.x - 2.0f, panel_min.y + 1.0f),
                C().bevel_hi);

    float x = origin.x;
    for (int i = 0; i < count; ++i) {
        const bool active = (*current == i);
        const float tw = widths[i];
        ImVec2 tmin(x, origin.y);
        ImVec2 tmax(x + tw, origin.y + tab_h);

        ImGui::SetCursorScreenPos(tmin);
        char btn_id[64];
        std::snprintf(btn_id, sizeof(btn_id), "##sub%d", i);
        if (ImGui::InvisibleButton(btn_id, ImVec2(tw, tab_h)))
            *current = i;
        const bool hovered = ImGui::IsItemHovered();

        const ImU32 fill = active ? C().tab_active : (hovered ? C().frame_hover : C().tab_idle);
        DrawRaisedBevel(dl, tmin, tmax, fill);
        if (active) {
            dl->AddRectFilled(ImVec2(tmin.x + 1.0f, tmin.y),
                              ImVec2(tmax.x - 1.0f, tmin.y + 2.0f),
                              C().accent_bright);
            dl->AddRectFilled(ImVec2(tmin.x + 1.0f, tmin.y + 2.0f),
                              ImVec2(tmax.x - 1.0f, tmin.y + 3.0f),
                              C().accent);
            dl->AddLine(ImVec2(tmin.x + 1.0f, tmax.y - 1.0f),
                        ImVec2(tmax.x - 1.0f, tmax.y - 1.0f), C().panel);
            dl->AddLine(ImVec2(tmin.x + 1.0f, panel_min.y),
                        ImVec2(tmax.x - 1.0f, panel_min.y), C().panel);
        }

        const ImVec2 ts = ImGui::CalcTextSize(labels[i]);
        dl->AddText(ImVec2(tmin.x + (tw - ts.x) * 0.5f,
                           tmin.y + (tab_h - ts.y) * 0.5f + (active ? 1.0f : 0.0f)),
                    active ? C().accent : C().text, labels[i]);
        x += tw + gap;
    }

    const float content_pad = 6.0f;
    ImGui::SetCursorScreenPos(ImVec2(panel_min.x + content_pad, panel_min.y + content_pad));
    ImGui::BeginGroup();
    ImGui::PushItemWidth(frame_size.x - content_pad * 2.0f);

    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("stf_x"), origin.x);
    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("stf_y"), origin.y);
    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("stf_w"), frame_size.x);
    ImGui::GetStateStorage()->SetFloat(ImGui::GetID("stf_h"), frame_size.y);
    return true;
}

void EndSubTabFrame() {
    ImGui::PopItemWidth();
    ImGui::EndGroup();
    const float x = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("stf_x"));
    const float y = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("stf_y"));
    const float w = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("stf_w"));
    const float h = ImGui::GetStateStorage()->GetFloat(ImGui::GetID("stf_h"));
    ImGui::SetCursorScreenPos(ImVec2(x, y + h + 2.0f));
    ImGui::Dummy(ImVec2(w, 0.0f));
    ImGui::PopID();
}

bool Checkbox(const char* label, bool* v) {
    ImGui::PushID(label);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float sz = style::kCheckboxSize;
    ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 label_size = ImGui::CalcTextSize(label);
    const float row_h = (std::max)(sz, label_size.y) + 2.0f;
    const float width = ImGui::CalcItemWidth() > 0 ? ImGui::CalcItemWidth()
                                                   : (sz + 6.0f + label_size.x);

    ImGui::InvisibleButton("##cb", ImVec2(width, row_h));
    const bool hovered = ImGui::IsItemHovered();
    if (ImGui::IsItemClicked())
        *v = !*v;

    ImVec2 box_min(pos.x, pos.y + (row_h - sz) * 0.5f);
    ImVec2 box_max = box_min + ImVec2(sz, sz);
    DrawSunkenBevel(dl, box_min, box_max, hovered ? C().frame_hover : C().frame);
    if (*v)
        DrawCheckMark(dl, box_min + ImVec2(1.0f, 1.0f), C().accent, sz - 2.0f);

    dl->AddText(ImVec2(box_max.x + 6.0f, pos.y + (row_h - label_size.y) * 0.5f), C().text, label);
    ImGui::PopID();
    return ImGui::IsItemClicked();
}

bool ColorButton(const char* id, float col[4], ColorAnimState* anim) {
    ImGui::PushID(id);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    const float w = style::kColorWidth;
    const float h = style::kColorHeight;

    ImGui::InvisibleButton("##col", ImVec2(w, h));
    const bool clicked = ImGui::IsItemClicked();

    float preview[4];
    ResolveAnimatedColor(col, anim, preview);

    DrawCheckerboard(dl, pos, pos + ImVec2(w, h), 3.0f);
    dl->AddRectFilled(pos, pos + ImVec2(w, h),
                      ImGui::ColorConvertFloat4ToU32(ImVec4(preview[0], preview[1], preview[2], preview[3])));
    dl->AddRect(pos, pos + ImVec2(w, h), C().border);

    if (clicked)
        ImGui::OpenPopup("picker");
    bool changed = DrawColorPickerPopup("picker", col, anim);
    ImGui::PopID();
    return changed;
}

bool CheckboxColor(const char* label, bool* v, float col[4], ColorAnimState* anim) {
    ImGui::PushID(label);
    const float width = ImGui::CalcItemWidth();
    ImVec2 start = ImGui::GetCursorScreenPos();

    ImGui::PushItemWidth(width - style::kColorWidth - 4.0f);
    bool changed = Checkbox(label, v);
    ImGui::PopItemWidth();

    const float row_h = style::kCheckboxSize + 2.0f;
    ImGui::SetCursorScreenPos(ImVec2(start.x + width - style::kColorWidth,
                                     start.y + (row_h - style::kColorHeight) * 0.5f));
    changed |= ColorButton("##c", col, anim);

    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + row_h + style::kItemSpacingY));
    ImGui::Dummy(ImVec2(width, 0.0f));
    ImGui::PopID();
    return changed;
}

bool CheckboxColors(const char* label, bool* v, float col_a[4], float col_b[4],
                    ColorAnimState* anim_a, ColorAnimState* anim_b) {
    ImGui::PushID(label);
    const float width = ImGui::CalcItemWidth();
    ImVec2 start = ImGui::GetCursorScreenPos();
    const float gap = 3.0f;
    const float colors_w = style::kColorWidth * 2.0f + gap;

    ImGui::PushItemWidth(width - colors_w - 4.0f);
    bool changed = Checkbox(label, v);
    ImGui::PopItemWidth();

    const float row_h = style::kCheckboxSize + 2.0f;
    ImGui::SetCursorScreenPos(ImVec2(start.x + width - colors_w,
                                     start.y + (row_h - style::kColorHeight) * 0.5f));
    changed |= ColorButton("##c0", col_a, anim_a);
    ImGui::SetCursorScreenPos(ImVec2(start.x + width - style::kColorWidth,
                                     start.y + (row_h - style::kColorHeight) * 0.5f));
    changed |= ColorButton("##c1", col_b, anim_b);

    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + row_h + style::kItemSpacingY));
    ImGui::Dummy(ImVec2(width, 0.0f));
    ImGui::PopID();
    return changed;
}

bool SliderFloatEx(const char* label, float* v, float v_min, float v_max,
                   const std::function<std::string(float)>& format_fn) {
    ImGui::PushID(label);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float width = ImGui::CalcItemWidth();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    const ImVec2 label_size = ImGui::CalcTextSize(label);
    std::string value_text = format_fn ? format_fn(*v) : std::to_string(*v);
    const ImVec2 value_size = ImGui::CalcTextSize(value_text.c_str());

    const float track_h = style::kSliderHeight;
    const float row1 = label_size.y;
    const float gap = 2.0f;
    const float total_h = row1 + gap + track_h + 4.0f;

    ImGui::InvisibleButton("##sl", ImVec2(width, total_h));
    const bool active = ImGui::IsItemActive();
    const bool hovered = ImGui::IsItemHovered();
    bool changed = false;

    if (active && v_max > v_min) {
        float t = Clamp01((ImGui::GetIO().MousePos.x - pos.x) / width);
        float nv = v_min + t * (v_max - v_min);
        if (nv != *v) {
            *v = nv;
            changed = true;
        }
    }

    dl->AddText(pos, C().text, label);
    dl->AddText(ImVec2(pos.x + width - value_size.x, pos.y), C().text, value_text.c_str());

    const float ty = pos.y + row1 + gap;
    ImVec2 tmin(pos.x, ty);
    ImVec2 tmax(pos.x + width, ty + track_h);
    dl->AddRectFilled(tmin, tmax, C().slider_track);

    const float t = (v_max > v_min) ? ((*v - v_min) / (v_max - v_min)) : 0.0f;
    const float fx = tmin.x + Clamp01(t) * width;
    dl->AddRectFilled(tmin, ImVec2(fx, tmax.y), C().accent_dim);
    if (fx > tmin.x + 1.0f)
        dl->AddLine(ImVec2(tmin.x, tmin.y), ImVec2(fx, tmin.y), C().accent_bright);

    const float thumb_w = style::kThumbWidth;
    DrawRaisedBevel(dl,
                    ImVec2(fx - thumb_w * 0.5f - 0.5f, ty - 2.0f),
                    ImVec2(fx + thumb_w * 0.5f + 0.5f, ty + track_h + 2.0f),
                    hovered || active ? IM_COL32(200, 200, 200, 255) : C().thumb);

    ImGui::PopID();
    return changed;
}

bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format) {
    return SliderFloatEx(label, v, v_min, v_max, [format](float val) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), format, val);
        return std::string(buf);
    });
}

bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* format) {
    float fv = (float)*v;
    bool changed = SliderFloatEx(label, &fv, (float)v_min, (float)v_max, [format](float val) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), format, (int)std::lround(val));
        return std::string(buf);
    });
    if (changed)
        *v = (int)std::lround(fv);
    return changed;
}

const char* KeyName(int vk) {
    static char buf[32];
    if (vk <= 0) return "-";
    switch (vk) {
    case VK_LBUTTON: return "M1";
    case VK_RBUTTON: return "M2";
    case VK_MBUTTON: return "M3";
    case VK_XBUTTON1: return "M4";
    case VK_XBUTTON2: return "M5";
    case VK_SHIFT: return "SHIFT";
    case VK_CONTROL: return "CTRL";
    case VK_MENU: return "ALT";
    case VK_SPACE: return "SPACE";
    case VK_TAB: return "TAB";
    case VK_ESCAPE: return "ESC";
    case VK_INSERT: return "INS";
    case VK_DELETE: return "DEL";
    default: break;
    }
    UINT scan = MapVirtualKeyA((UINT)vk, MAPVK_VK_TO_CHAR);
    if (scan && scan < 127) {
        buf[0] = (char)toupper((int)scan);
        buf[1] = 0;
        return buf;
    }
    std::snprintf(buf, sizeof(buf), "%d", vk);
    return buf;
}

bool Keybind(const char* label, int* key, BindMode* mode) {
    ImGui::PushID(label);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float width = ImGui::CalcItemWidth();
    ImVec2 pos = ImGui::GetCursorScreenPos();

    const ImVec2 label_size = ImGui::CalcTextSize(label);
    const float h = (std::max)(style::kBindHeight, label_size.y) + 2.0f;
    const float bw = style::kBindWidth;
    const float bh = style::kBindHeight;

    ImGui::InvisibleButton("##kbrow", ImVec2(width, h));
    dl->AddText(ImVec2(pos.x, pos.y + (h - label_size.y) * 0.5f), C().text, label);

    ImVec2 key_min(pos.x + width - bw, pos.y + (h - bh) * 0.5f);
    bool changed = DrawBindChip("##key", label, key, mode, key_min, bw, bh);

    ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y + h + style::kItemSpacingY));
    ImGui::Dummy(ImVec2(width, 0.0f));
    ImGui::PopID();
    return changed;
}

bool KeybindRow(const char* label, bool* enabled, int* key, BindMode* mode) {
    ImGui::PushID(label);
    const float width = ImGui::CalcItemWidth();
    ImVec2 start = ImGui::GetCursorScreenPos();

    const float bw = style::kBindWidth;
    const float bh = style::kBindHeight;

    ImGui::PushItemWidth(width - bw - 4.0f);
    bool changed = Checkbox(label, enabled);
    ImGui::PopItemWidth();

    const float h = style::kCheckboxSize + 2.0f;
    ImVec2 key_min(start.x + width - bw, start.y + (h - bh) * 0.5f);
    changed |= DrawBindChip("##key", label, key, mode, key_min, bw, bh);

    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + h + style::kItemSpacingY));
    ImGui::Dummy(ImVec2(width, 0.0f));
    ImGui::PopID();
    return changed;
}

bool ColorEdit(const char* label, float col[4], ColorAnimState* anim) {
    ImGui::PushID(label);
    const float width = ImGui::CalcItemWidth();
    ImVec2 start = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 ls = ImGui::CalcTextSize(label);
    const float h = (std::max)(style::kColorHeight, ls.y) + 2.0f;

    dl->AddText(ImVec2(start.x, start.y + (h - ls.y) * 0.5f), C().text, label);
    ImGui::SetCursorScreenPos(ImVec2(start.x + width - style::kColorWidth,
                                     start.y + (h - style::kColorHeight) * 0.5f));
    bool changed = ColorButton("##ce", col, anim);
    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + h + style::kItemSpacingY));
    ImGui::Dummy(ImVec2(width, 0.0f));
    ImGui::PopID();
    return changed;
}

bool ToggleOn(const char* label, bool* v) {
    ImGui::PushID(label);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float width = ImGui::CalcItemWidth();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 ls = ImGui::CalcTextSize(label);
    const float tw = style::kToggleWidth;
    const float th = style::kToggleHeight;
    const float h = (std::max)(th, ls.y) + 2.0f;

    ImGui::InvisibleButton("##tog", ImVec2(width, h));
    if (ImGui::IsItemClicked())
        *v = !*v;
    const bool hovered = ImGui::IsItemHovered();

    dl->AddText(ImVec2(pos.x, pos.y + (h - ls.y) * 0.5f), C().text, label);

    ImVec2 tmin(pos.x + width - tw, pos.y + (h - th) * 0.5f);
    ImVec2 tmax = tmin + ImVec2(tw, th);
    if (*v) {
        dl->AddRectFilled(tmin, tmax, C().toggle_on);
        const ImVec2 ns = ImGui::CalcTextSize("ON");
        dl->AddText(ImVec2(tmin.x + (tw - ns.x) * 0.5f, tmin.y + (th - ns.y) * 0.5f),
                    IM_COL32(255, 255, 255, 255), "ON");
    } else {
        dl->AddRectFilled(tmin, tmax, hovered ? C().frame_hover : C().frame);
        dl->AddRect(tmin, tmax, C().border);
        const ImVec2 ns = ImGui::CalcTextSize("OFF");
        dl->AddText(ImVec2(tmin.x + (tw - ns.x) * 0.5f, tmin.y + (th - ns.y) * 0.5f),
                    C().text_dim, "OFF");
    }

    ImGui::PopID();
    return ImGui::IsItemClicked();
}

bool SelectableList(const char* id, const std::vector<const char*>& items, int* current,
                    const ImVec2& size) {
    ImGui::PushID(id);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImVec2 sz = size;
    if (sz.x <= 0.0f) sz.x = avail.x;
    if (sz.y <= 0.0f) sz.y = items.size() * style::kListRowHeight + 6.0f;

    ImVec2 pos = ImGui::GetCursorScreenPos();
    dl->AddRectFilled(pos, pos + sz, C().list_bg);
    dl->AddRect(pos, pos + sz, C().border);

    bool changed = false;
    const float row_pad = 2.0f;
    float y = pos.y + row_pad;

    for (int i = 0; i < (int)items.size(); ++i) {
        ImVec2 row_min(pos.x + 2.0f, y);
        ImVec2 row_max(pos.x + sz.x - 2.0f, y + style::kListRowHeight);

        ImGui::SetCursorScreenPos(row_min);
        ImGui::InvisibleButton(items[i], ImVec2(row_max.x - row_min.x, style::kListRowHeight));
        const bool hovered = ImGui::IsItemHovered();
        const bool active = (*current == i);
        if (ImGui::IsItemClicked()) {
            *current = i;
            changed = true;
        }

        if (active || hovered)
            dl->AddRectFilled(row_min, row_max, active ? C().list_active : C().list_hover);

        const float ty = row_min.y + (style::kListRowHeight - ImGui::GetFontSize()) * 0.5f;
        dl->AddText(ImVec2(row_min.x + 6.0f, ty), C().text, items[i]);
        y += style::kListRowHeight;
    }

    ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y + sz.y + style::kItemSpacingY));
    ImGui::Dummy(ImVec2(sz.x, 0.0f));
    ImGui::PopID();
    return changed;
}

bool ConfigWidget(const char* id) {
    ImGui::PushID(id);
    bool changed = false;

    static std::vector<std::string> configs = {"default", "legit", "rage"};
    static int selected = 0;
    static char name_buf[64] = "new_config";
    static std::string status;

    const float total_w = ImGui::GetContentRegionAvail().x;
    const float total_h = ImGui::GetContentRegionAvail().y;
    const float gap = 6.0f;
    const float left_w = total_w * 0.45f;
    const float right_w = total_w - left_w - gap;
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    ImGui::SetCursorScreenPos(origin);
    BeginGroupBox("Configs", ImVec2(left_w, total_h));
    {
        std::vector<const char*> items;
        items.reserve(configs.size());
        for (auto& c : configs)
            items.push_back(c.c_str());
        const float list_h = total_h - ImGui::GetFontSize() - style::kGroupPad * 2.0f - 10.0f;
        if (SelectableList("cfg_list", items, &selected, ImVec2(left_w - style::kGroupPad * 2.0f, list_h))) {
            if (selected >= 0 && selected < (int)configs.size()) {
                std::snprintf(name_buf, sizeof(name_buf), "%s", configs[selected].c_str());
                changed = true;
            }
        }
    }
    EndGroupBox();

    ImGui::SetCursorScreenPos(ImVec2(origin.x + left_w + gap, origin.y));
    BeginGroupBox("Manage", ImVec2(right_w, total_h));
    ImGui::PushItemWidth(right_w - style::kGroupPad * 2.0f);

    ImGui::TextUnformatted("Name");
    ImGui::InputText("##cfgname", name_buf, sizeof(name_buf));

    ImGui::Dummy(ImVec2(0, 6));
    const float btn_w = (right_w - style::kGroupPad * 2.0f - 6.0f) * 0.5f;

    if (ImGui::Button("Save", ImVec2(btn_w, 0))) {
        std::string name = name_buf;
        if (!name.empty()) {
            auto it = std::find(configs.begin(), configs.end(), name);
            if (it == configs.end()) {
                configs.push_back(name);
                selected = (int)configs.size() - 1;
            } else {
                selected = (int)(it - configs.begin());
            }
            status = "Saved \"" + name + "\"";
            changed = true;
        }
    }
    ImGui::SameLine(0, 6);
    if (ImGui::Button("Load", ImVec2(btn_w, 0))) {
        if (selected >= 0 && selected < (int)configs.size()) {
            std::snprintf(name_buf, sizeof(name_buf), "%s", configs[selected].c_str());
            status = "Loaded \"" + configs[selected] + "\"";
            changed = true;
        }
    }

    if (ImGui::Button("Delete", ImVec2(btn_w, 0))) {
        if (selected >= 0 && selected < (int)configs.size() && configs.size() > 1) {
            status = "Deleted \"" + configs[selected] + "\"";
            configs.erase(configs.begin() + selected);
            if (selected >= (int)configs.size())
                selected = (int)configs.size() - 1;
            std::snprintf(name_buf, sizeof(name_buf), "%s", configs[selected].c_str());
            changed = true;
        }
    }
    ImGui::SameLine(0, 6);
    if (ImGui::Button("Reset", ImVec2(btn_w, 0))) {
        status = "Reset to defaults (demo)";
        changed = true;
    }

    ImGui::Dummy(ImVec2(0, 8));
    if (!status.empty())
        ImGui::TextColored(ImVec4(195 / 255.f, 97 / 255.f, 41 / 255.f, 1.f), "%s", status.c_str());
    ImGui::TextDisabled("Right-click a bind chip to set key + mode.");

    ImGui::PopItemWidth();
    EndGroupBox();

    ImGui::PopID();
    return changed;
}

} // namespace menu::widgets
