# 007: The World Is Not Enough — Native Windows PC Port

Native Windows PC port built directly on the 100% Semantic C99 decompilation (`<path/to/decomp>`).

## Build Requirements
- Retail US ROM (`NO7E`) provided externally (read-only). By default, `TwinePort.exe` checks `userdata/settings.json` or falls back to `<path/to/007 The World Is Not Enough.v64>` (never distributes or copies retail ROMs).
- Build tools (resolved via `CMakePresets.json`): LLVM-MinGW Clang/Clang++, CMake, Ninja, SDL2.

## Building
```powershell
<path/to/cmake.exe> --preset windows-clang-release
<path/to/cmake.exe> --build build -j
```

## Testing & Smoke Launch
```powershell
.\build\test_controls.exe
.\out\TwinePort.exe --smoke-frames 120
```

## Xbox Controller Layout (`"default"` profile)
| Xbox Input | N64 Output | Notes |
| --- | --- | --- |
| A | A | `CONT_A` |
| X | B | `CONT_B` |
| Right Stick | C-Buttons | Analog threshold mapped to C-Up/Down/Left/Right |
| B | C-Right | Duplicate digital C-button |
| Y | C-Left | Duplicate digital C-button |
| LB | C-Up | Duplicate digital C-button |
| RB | C-Down | Duplicate digital C-button |
| LT | Z Trigger | Swappable with L via **Swap Z and L** (`swap_z_and_l`) |
| RT | R Trigger | `R_TRIG` |
| Select / Back | L Trigger | Swappable with Z via **Swap Z and L** (`swap_z_and_l`) |
| Start | Start | `START_BUTTON` |
| D-Pad | D-Pad | Swappable with Left Stick via **Swap Left Stick and D-Pad** (`swap_left_stick_and_dpad`) |
| Left Stick | Analog Stick | Swappable with D-Pad via **Swap Left Stick and D-Pad** (`swap_left_stick_and_dpad`) |

## Hotkeys
- `F1`: Open/close Settings Overlay (Video, Audio, Controls, Saves & Debug, ROM Path)
- `F5` / `F9`: Quick Save / Quick Load state (`userdata/savestates/`)
- `F8`: Fast-forward toggle (`3.0x` default)
- `F11`: Fullscreen toggle
- `F12`: Save diagnostic bug report `.zip` (`userdata/bug_reports/`)
