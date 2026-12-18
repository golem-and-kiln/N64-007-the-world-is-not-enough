<div align="center">
  <h1>007: The World Is Not Enough (N64)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src=".github/badges/badge-decomp.svg" alt="Decomp Status" />
    <img src=".github/badges/badge-pc-port.svg" alt="PC Port Status" />
    <br />
    <img src=".github/badges/badge-playable.svg" alt="Playable" />
    <img src=".github/badges/badge-finished.svg" alt="Finished" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><img src="https://raw.githubusercontent.com/Golem-and-Kiln/golem/main/src/Assets/golem-logo.png" alt="Golem Logo" width="80" /></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

---

> [!IMPORTANT]
> **Not a Vanilla Recomp:** This is a **heavily modded PC port** built to the personal standards of [SheeshFr](https://github.com/sheeshfr), the author of all these projects. **Do not come looking for a vanilla experience.** If this game doesn't have a vanilla recomp yet and you want one, I am not going to make a vanilla PC port for you — use **[Kiln](https://github.com/Golem-and-Kiln/kiln)** to make it yourself.

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`Kiln Decomp/docs/GUIDE.md`)](Kiln%20Decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Kiln Decomp Progress

- 234 files totaling 76,595 lines of code
- 1,910 functions with 2,059 symbols named
- 626 structs, 3,950 fields, 2,538 globals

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

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.
