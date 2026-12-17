<div align="center">
  <h1>007: The World Is Not Enough (N64)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src="Kiln%20Decomp/docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="Kiln%20Decomp/docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="Kiln%20Decomp/docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

---

**`twine64`** splits the clean vanilla decompilation and the native PC port / mods into two unmistakable top-level folders for **007: The World Is Not Enough** (N64):

| Folder | Purpose |
|---|---|
| **[`Kiln Decomp/`](Kiln%20Decomp/)** | Clean-room vanilla semantic C99 decompilation (`src/`, `include/`, `config/`, `docs/`, `bridge/`) &mdash; kept strictly separate from PC port changes and mods so researchers can inspect or appraise the vanilla decomp directly. |
| **[`Golem PC Port/`](Golem%20PC%20Port/)** | Native PC port source, HAL, patches, CMake build configuration, and siloed `mods/` built with **Kiln** for **Golem**. |

Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, and hardware documentation live under **`Kiln Decomp/`**, while the native PC port source and mods live under **`Golem PC Port/`**.

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`Kiln Decomp/docs/GUIDE.md`)](Kiln%20Decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- **C99 Source Units:** `234` clean files (`76,595` lines, `0` lint findings)
- **Functions & Symbols:** `1,910` semantic C99 functions / `2,059` named symbols
- **Recovered Types:** `626` structs / `3,950` named fields / `2,538` named globals

## Subsystem Map (`Kiln Decomp/src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`Kiln Decomp/src/game/ai/`](Kiln%20Decomp/src/game/ai/) | 14 | Enemy/NPC behavior states, pathing, and encounter drops |
| [`Kiln Decomp/src/game/audio/`](Kiln%20Decomp/src/game/audio/) | 28 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`Kiln Decomp/src/game/boot/`](Kiln%20Decomp/src/game/boot/) | 16 | Main loop, display setup, DMA, and scene submission |
| [`Kiln Decomp/src/game/camera/`](Kiln%20Decomp/src/game/camera/) | 5 | Camera projection, target tracking, and viewport math |
| [`Kiln Decomp/src/game/core/`](Kiln%20Decomp/src/game/core/) | 11 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`Kiln Decomp/src/game/input/`](Kiln%20Decomp/src/game/input/) | 27 | Controller polling, pad remapping, and input state |
| [`Kiln Decomp/src/game/level/`](Kiln%20Decomp/src/game/level/) | 38 | Level loading, streaming, and stage state |
| [`Kiln Decomp/src/game/math/`](Kiln%20Decomp/src/game/math/) | 16 | Vector, matrix, interpolation, and math helpers |
| [`Kiln Decomp/src/game/mission/`](Kiln%20Decomp/src/game/mission/) | 10 | Mission logic, objectives, and scripting state |
| [`Kiln Decomp/src/game/overlays/`](Kiln%20Decomp/src/game/overlays/) | 22 | Dynamic overlay modules and per-stage/screen code |
| [`Kiln Decomp/src/game/player/`](Kiln%20Decomp/src/game/player/) | 21 | Player state machine, actions, and movement physics |
| [`Kiln Decomp/src/game/render/`](Kiln%20Decomp/src/game/render/) | 26 | Scene rendering, particle emitters, lighting, and draw queues |

## Golem PC Port Contents (`Golem PC Port/`)

Includes **7** siloed `mods/` override modules:
- `mods/dedicated_equipment_cycling/`
- `mods/disable_auto_aim/`
- `mods/disable_default_auto_level/`
- `mods/move_while_aiming/`
- `mods/pause_objectives_hotkey/`
- `mods/scoped_weapon_default_zoom/`
- `mods/split_use_and_reload/`

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
