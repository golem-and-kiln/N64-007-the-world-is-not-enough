<div align="center">
  <p><img src=".github/cover.jpg" alt="007: The World Is Not Enough (N64)" width="280" /></p>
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
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it on Golem</b></a></p>
</div>

> [!IMPORTANT]
> **Not a Vanilla Recomp:** This is a **heavily modded PC port** built to the personal standards of [SheeshFr](https://github.com/sheeshfr), the author of all these projects. **Do not come looking for a vanilla experience.** If this game doesn't have a vanilla recomp yet and you want one, I am not going to make a vanilla PC port for you — use **[Kiln](https://github.com/Golem-and-Kiln/kiln)** to make it yourself.

---

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`kiln_decomp/docs/GUIDE.md`)](kiln_decomp/docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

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
