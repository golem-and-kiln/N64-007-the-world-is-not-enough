<table align="center">
  <tr>
    <td align="center" valign="middle">
      <img src=".github/cover.jpg" alt="007: The World Is Not Enough (N64)" width="240" />
    </td>
    <td align="center" valign="middle">
      <p>
        <img src=".github/badges/badge-decomp.svg" alt="Decomp Status" />
        <img src=".github/badges/badge-pc-port.svg" alt="PC Port Status" />
        <br />
        <img src=".github/badges/badge-playable.svg" alt="Playable" />
        <img src=".github/badges/badge-finished.svg" alt="Finished" />
      </p>
      <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
      <p><a href="https://github.com/Golem-and-Kiln/golem"><img src="https://raw.githubusercontent.com/Golem-and-Kiln/golem/main/src/Assets/golem-logo.png" alt="Golem Logo" width="80" /></a></p>
      <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it on Golem</b></a></p>
    </td>
  </tr>
</table>

<p align="center"><img src=".github/badges/spice-scale.svg" alt="Mostly QoL" width="680" /></p>

> This probably isn't the best 007 game on the N64, but it's always been my favorite to go back to — I love the look, the snappy levels, and the fact that multiplayer actually has bots. The hard part has always been wrestling with the N64 controller for an FPS, so this port is all about bringing modern aiming precision to a less-than-modern shooter while keeping the core game pretty damn vanilla:
>
> - **Modern Twin-Stick & Mouse/Keyboard Aiming:** Full dual-analog and raw mouse look with default vertical auto-leveling disabled so your aim stays exactly where you point it.
> - **Auto-Aim Removed:** With real modern stick and mouse precision, magnetic lock-on makes things too easy — so auto-aim is outright stripped out (`disable_auto_aim`).
> - **Centered Crosshair, Move While Aiming & FOV Bump:** Snapped the floaty N64 aim-box reticle straight to screen center, unlocked full movement while aiming, and gave the camera a live adjustable FOV slider (defaulting to a roomier widescreen view via RT64).
> - **Dedicated Weapon & Gadget Controls:** Split Use and Reload onto separate inputs, gave weapons and gadgets dedicated quick-cycle buttons (D-Pad Left/Right for weapons, Up/Down for gadgets), and added quick-punch and pause/objectives shortcuts.
> - **Mostly Vanilla Underneath:** Levels, enemies, bots, and pacing are untouched — it still feels a little basic next to modern shooters, and that's honestly why it's still a blast to play.
>
> -[SheeshFr](https://github.com/sheeshfr)

<p align="center"><img src=".github/hero.jpg" alt="007: The World Is Not Enough Banner" width="100%" /></p>

---

## Kiln Decomp Progress

- 234 files totaling 76,595 lines of code
- 1,910 functions with 2,059 symbols named
- 626 structs, 3,950 fields, 2,538 globals

| Folder | Files | Purpose |
|---|---:|---|
| [`kiln_decomp/src/game/ai/`](kiln_decomp/src/game/ai/) | 14 | Enemy/NPC behavior states, pathing, and encounter drops |
| [`kiln_decomp/src/game/audio/`](kiln_decomp/src/game/audio/) | 28 | Sound banks, audio mixer channels, voice streams, and music playback |
| [`kiln_decomp/src/game/boot/`](kiln_decomp/src/game/boot/) | 16 | Main loop, display setup, DMA, and scene submission |
| [`kiln_decomp/src/game/camera/`](kiln_decomp/src/game/camera/) | 5 | Camera projection, target tracking, and viewport math |
| [`kiln_decomp/src/game/core/`](kiln_decomp/src/game/core/) | 11 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`kiln_decomp/src/game/input/`](kiln_decomp/src/game/input/) | 27 | Controller polling, pad remapping, and input state |
| [`kiln_decomp/src/game/level/`](kiln_decomp/src/game/level/) | 38 | Level loading, streaming, and stage state |
| [`kiln_decomp/src/game/math/`](kiln_decomp/src/game/math/) | 16 | Vector, matrix, interpolation, and math helpers |
| [`kiln_decomp/src/game/mission/`](kiln_decomp/src/game/mission/) | 10 | Mission logic, objectives, and scripting state |
| [`kiln_decomp/src/game/overlays/`](kiln_decomp/src/game/overlays/) | 22 | Dynamic overlay modules and per-stage/screen code |
| [`kiln_decomp/src/game/player/`](kiln_decomp/src/game/player/) | 21 | Player state machine, actions, and movement physics |
| [`kiln_decomp/src/game/render/`](kiln_decomp/src/game/render/) | 26 | Scene rendering, particle emitters, lighting, and draw queues |

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
