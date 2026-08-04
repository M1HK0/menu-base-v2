# Menu Base v2

Reusable Dear ImGui menu shell (Win32 + DirectX 11) with custom widgets styled after the reference screenshots.

## Features

- Window chrome + `chudvision.net` title
- Main tabs / subtabs
- Group boxes
- Checkbox (orange check)
- Slider (orange fill + thin thumb)
- Keybind chip (hold / toggle / always)
- Color picker with **Color** + **Animation** tabs
  - SV / Hue / Alpha + RGBA & Hex
  - Animations: None, Rainbow, Fading (blend between 2 colors), Flashing
- Green `ON` toggle
- Selectable list
- Live theme editor (accent drives UI chrome)

Demo pages recreate Aimbot + Visuals layouts with dummy state only — no cheat logic.

## Build (Windows)

```bat
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
```

Run:

```bat
build\Release\menu_base_v2.exe
```

`INSERT` toggles the menu.

## Drop into your project

1. Keep using your own ImGui + DX11 host.
2. Copy `src/menu/` into your tree.
3. After ImGui context creation call `menu::apply_style()`.
4. Each frame call `menu::render()`.
5. Replace demo state in `menu.cpp` with your settings.

Public API:

```cpp
namespace menu {
  void apply_style();
  bool& open();
  void render();
}
```
