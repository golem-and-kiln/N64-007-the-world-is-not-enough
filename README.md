<div align="center">
  <h1>007: The World Is Not Enough (N64) — Semantic C99 Decompilation</h1>
  <p>
    <img src="https://img.shields.io/badge/Progress%20Status-100%25-brightgreen" alt="Progress Status" />
    <img src="https://img.shields.io/badge/Named%20Symbols-100%25-brightgreen" alt="Named Symbols" />
    <img src="https://img.shields.io/badge/Structs-100%25-brightgreen" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
</div>

---

Clean-room semantic C99 decompilation, recovered type definitions, symbol maps, and hardware documentation for **007: The World Is Not Enough**.

> **Start Here:** New to this codebase? Read the plain-English **[Explorer's Guide (`docs/GUIDE.md`)](docs/GUIDE.md)** to jump straight to gameplay, combat, menu, audio, or save code.

## Current Progress

- **C99 Source Units:** `234` clean files (`76,595` lines, `0` lint findings)
- **Functions & Symbols:** `1,910` semantic C99 functions / `2,059` named symbols
- **Recovered Types:** `626` structs / `3,950` named fields / `2,538` named globals

## Subsystem Map (`src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`src/game/ai/`](src/game/ai/) | 14 | Enemy/NPC behavior states, pathing, and encounter drops |
| [`src/game/audio/`](src/game/audio/) | 28 | Sound banks, MusyX/AI audio channels, voice streams, and music playback |
| [`src/game/boot/`](src/game/boot/) | 16 | Main loop, RDP/RSP/VI setup, display buffers, and scene submission |
| [`src/game/camera/`](src/game/camera/) | 5 | Camera projection, target tracking, and viewport math |
| [`src/game/core/`](src/game/core/) | 11 | Core engine tasks, draw slots, overlays, and mesh submission |
| [`src/game/input/`](src/game/input/) | 27 | Controller polling, pad remapping, and input state |
| [`src/game/level/`](src/game/level/) | 38 | Level subsystem routines and state |
| [`src/game/math/`](src/game/math/) | 16 | Vector, matrix, interpolation, and N64 math helpers |
| [`src/game/mission/`](src/game/mission/) | 10 | Mission subsystem routines and state |
| [`src/game/overlays/`](src/game/overlays/) | 22 | Overlays subsystem routines and state |
| [`src/game/player/`](src/game/player/) | 21 | Player state machine, actions, and movement physics |
| [`src/game/render/`](src/game/render/) | 26 | Scene rendering, particle emitters, lighting, and draw queues |

## Repository Structure

- `src/game/` — Clean-room semantic C99 source units organized by subsystem
- `include/` — Game, engine, and subsystem header files
- `config/` — Symbol tables (`symbol_addrs.txt`), function catalogs, and override manifests
- `docs/` — Explorer's Guide (`GUIDE.md`), architecture notes, hardware atlases, and progress badges
- `bridge/` — Auto-generated ABI glue connecting C99 units to a local recompiler (no manual editing needed)

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail binaries, raw disassembly, static recompilation output, or console SDK files**.

To verify or build locally, supply your own legally dumped copy of **007 The World Is Not Enough** (`007_the_world_is_not_enough.z64`):

- **Size:** `33,554,432` bytes
- **SHA-1:** `d347159808f0374a93cf44cfb6135d8f56279f7b`
- **SHA-256:** `72e3e7b4ff1615bc17336d3d10e18aa9342898db063ace68922a47f5e46c48b1`
