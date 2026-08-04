#pragma once

#include "imgui.h"

#include <functional>
#include <string>
#include <vector>

namespace menu::widgets {

enum class BindMode : int {
    Hold = 0,
    Toggle = 1,
    Always = 2,
};

enum class ColorAnim : int {
    None = 0,
    Rainbow = 1,
    Fading = 2,
    Flashing = 3,
};

struct ColorAnimState {
    ColorAnim mode = ColorAnim::None;
    float speed = 1.0f; // 0..1 mapped to UI percent
    float fade_to[4] = {1.0f, 1.0f, 1.0f, 1.0f}; // second color for Fading
};

const char* BindModeName(BindMode mode);
const char* ColorAnimName(ColorAnim mode);

// Resolves base RGBA through anim into out (copies base when mode is None / anim null).
void ResolveAnimatedColor(const float base[4], const ColorAnimState* anim, float out[4]);

bool BeginGroupBox(const char* label, const ImVec2& size = ImVec2(0, 0));
void EndGroupBox();

bool BeginTabFrame(const char* id, const char* const* labels, int count, int* current,
                   const ImVec2& size = ImVec2(0, 0));
void EndTabFrame();

bool BeginSubTabFrame(const char* id, const char* const* labels, int count, int* current,
                      const ImVec2& size = ImVec2(0, 0));
void EndSubTabFrame();

bool Checkbox(const char* label, bool* v);
bool CheckboxColor(const char* label, bool* v, float col[4], ColorAnimState* anim = nullptr);
bool CheckboxColors(const char* label, bool* v, float col_a[4], float col_b[4],
                    ColorAnimState* anim_a = nullptr, ColorAnimState* anim_b = nullptr);

bool SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format = "%.0f");
bool SliderInt(const char* label, int* v, int v_min, int v_max, const char* format = "%d");

bool SliderFloatEx(const char* label, float* v, float v_min, float v_max,
                   const std::function<std::string(float)>& format_fn);

bool Keybind(const char* label, int* key, BindMode* mode = nullptr);
bool KeybindRow(const char* label, bool* enabled, int* key, BindMode* mode = nullptr);

bool ColorButton(const char* id, float col[4], ColorAnimState* anim = nullptr);
bool ColorEdit(const char* label, float col[4], ColorAnimState* anim = nullptr);

bool ToggleOn(const char* label, bool* v);

bool SelectableList(const char* id, const std::vector<const char*>& items, int* current,
                    const ImVec2& size = ImVec2(0, 0));

bool ConfigWidget(const char* id);

const char* KeyName(int vk);

} // namespace menu::widgets
