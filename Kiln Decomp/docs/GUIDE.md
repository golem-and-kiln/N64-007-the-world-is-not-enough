# 007 The World Is Not Enough â€” Explorer's Guide

A plain-English map of the **007 The World Is Not Enough** semantic C99 codebase for researchers, modders, and contributors.

## Quick Stats

- **Source Units:** `234` C99 files (`76,595` lines, `0` readability lint findings)
- **Functions & Symbols:** `1,910` lifted functions / `2,059` named symbols
- **Recovered Types:** `626` structs, `3,950` named fields, `2,538` named globals

## Where to Find Things (`src/game/`)

| Subsystem | Files | What It Controls | Example Entry Points |
|---|---:|---|---|
| [`ai/`](../src/game/ai/) | 14 | Enemy/NPC behavior states, pathing, and encounter drops | `Math_Vec3Scale`, `Camera_ApplyExplosionShake`, `Decal_ComputeSurfaceNormal` |
| [`audio/`](../src/game/audio/) | 28 | Sound banks, MusyX/AI audio channels, voice streams, and music playback | `Audio3D_ComputeListenerSpatialMix`, `Audio3D_ApplyEmitterMixToVoice`, `Audio3D_UpdateEmitterTransform` |
| [`boot/`](../src/game/boot/) | 16 | Main loop, RDP/RSP/VI setup, display buffers, and scene submission | `Boot_DmaReadSync`, `Anim_CopyPoseWords`, `Anim_PlaySfxAtPos` |
| [`camera/`](../src/game/camera/) | 5 | Camera projection, target tracking, and viewport math | `Camera_DestroyPlayerCameraActor`, `Camera_UpdatePlayerCameraActor`, `Camera_SpawnPropActor` |
| [`core/`](../src/game/core/) | 11 | Core engine tasks, draw slots, overlays, and mesh submission | `Actor_AllocAndInsertHead`, `Actor_AllocAndInsertTail`, `Actor_DestroyAndFree` |
| [`input/`](../src/game/input/) | 27 | Controller polling, pad remapping, and input state | `Actor_UpdateGroundStepOffset`, `Actor_GetTypeMaskBit`, `Actor_GetListHead` |
| [`level/`](../src/game/level/) | 38 | Level subsystem routines and state | `BitStream_WriteBits`, `BitStream_ReadBits`, `BitStream_InitWriter` |
| [`math/`](../src/game/math/) | 16 | Vector, matrix, interpolation, and N64 math helpers | `AudioMixer_Init`, `AudioMixer_SetupSynthBuffer`, `AudioMixer_AllocChannelPool` |
| [`mission/`](../src/game/mission/) | 10 | Mission subsystem routines and state | `Path_EvaluateSplinePoint`, `Path_AdvanceEntityAlongSpline`, `GuardAI_HandleHearAlert` |
| [`overlays/`](../src/game/overlays/) | 22 | Overlays subsystem routines and state | `Ovl00_Frontend_InitMainScreen`, `Ovl00_Frontend_InitCharacterSelectScreen`, `Ovl00_Frontend_CloseScreen` |
| [`player/`](../src/game/player/) | 21 | Player state machine, actions, and movement physics | `Ammo_HasMatchingWeapon`, `AnimProp_Spawn`, `AnimProp_TriggerAnim` |
| [`render/`](../src/game/render/) | 26 | Scene rendering, particle emitters, lighting, and draw queues | `AnimBank_ResetAllSlots`, `AnimBank_IsSlotLoaded`, `Collision_TestSegmentTriangle` |

## Repository Layout Explained

- **`src/game/`** â€” The readable C99 game code, organized by subsystem folder. Every file is standard C99 with named functions, structs, and fields.
- **`include/`** â€” Header files (`*.h`) defining recovered game structs, constants, and function prototypes, mirroring `src/game/`.
- **`config/symbol_addrs.txt`** â€” Master address-to-name map (`Symbol = 0xADDR;`) for every function and global variable. Ideal for importing into Ghidra or Binary Ninja.
- **`bridge/`** â€” Auto-generated ABI glue (`semantic_bridge.c` / `.h`) that connects these C99 functions to a local static recompiler. You do **not** need to read or edit these files to understand the game.
- **`docs/`** â€” Progress telemetry (`progress/`), hardware/memory documentation, and this guide.

## Browsing & Local Syntax Check

- **Search a function or global address:** look up any name in `config/symbol_addrs.txt` (or `config/functions_catalog.json`).
- **Compile-check any C file locally** (requires Clang):

```sh
clang -std=gnu99 -fsyntax-only -Wall -Wextra -Werror -Iinclude -Isrc/game src/game/<subsystem>/<file>.c
```

