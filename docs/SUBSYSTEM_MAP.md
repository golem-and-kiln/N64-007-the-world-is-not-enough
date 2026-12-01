# 007: The World Is Not Enough (N64) — Subsystem Map

- **Total Catalog Functions:** 2058 (814,184 bytes)
- **Quarantined SDK (`libultra`/`libgu`/`libc`/`libm`/`libgcc`, 0x8009F460..0x800ABFA0):** 207 functions (51,004 bytes)
- **Studio Code (`.main` + 16 overlays):** 1851 functions (763,180 bytes)

## Studio Shards (`.main`)

| Shard | Path (`src/game/`) | Range | Functions | Bytes | Description |
|---|---|---|---:|---:|---|
| `boot_and_scheduler` | `boot/entry_and_scheduler.c` | `0x80000400..0x8000A18C` | 89 | 40,296 | Boot entry, main loop, idle/scheduler threads, VI/SP/DP task dispatch |
| `input_and_save` | `input/controller_and_save.c` | `0x8000A18C..0x80015F75` | 152 | 48,980 | Controller input polling, thread locks, Controller Pak, save formatting, string helpers |
| `core_lists_and_alloc` | `core/lists_and_pools.c` | `0x80015F75..0x8001C400` | 83 | 25,324 | Doubly-linked lists, object pools, arena allocators, entity registration |
| `stage_lookup_part1` | `level/stage_lookup_tables.c` | `0x8001C400..0x80025F79` | 120 | 39,924 | Stage/asset lookup tables, overlay descriptor loading, ROM streaming |
| `stage_actors_and_timers` | `level/stage_actors.c` | `0x80025F79..0x80032000` | 192 | 49,616 | Stage actor state machine, timers, mission counters, script triggers |
| `camera_and_viewport` | `camera/camera_and_gbi.c` | `0x80032000..0x8003C228` | 63 | 40,956 | Camera matrices, viewport projection, F3DEX display-list submission |
| `render_and_models` | `render/models_and_anim.c` | `0x8003C228..0x800480A0` | 128 | 48,696 | 3D model rendering, bone/animation banks, RNG, matrix/vector math |
| `world_and_collision` | `level/portal_and_collision.c` | `0x800480A0..0x8005AB98` | 55 | 76,456 | Room/portal visibility, world geometry, raycasting, collision detection |
| `player_and_weapons` | `player/player_and_weapons.c` | `0x8005AB98..0x800671E0` | 157 | 50,700 | Player controller, weapons, visual components, ballistics, HUD state |
| `ai_and_gameplay` | `ai/guard_ai_and_gadgets.c` | `0x800671E0..0x80076168` | 84 | 61,280 | Guard AI, gadgets, combat logic, doors, elevators, mission scripting |
| `mission_and_vfx` | `mission/mission_and_effects.c` | `0x80076168..0x80081134` | 65 | 44,980 | Mission state, explosions, particles, multiplayer/actor updates |
| `math_and_graphics_util` | `math/math_and_gfx_util.c` | `0x80081134..0x8008B824` | 166 | 42,660 | Vector/matrix math, memory copy, color/lighting utilities, decompression |
| `audio_engine` | `audio/audio_sequencer.c` | `0x8008B824..0x80097020` | 173 | 47,040 | Eurocom audio driver, N64 RSP mixer, music sequencer, SFX channels |
| `audio_voice_and_stream` | `audio/voice_codec_and_stream.c` | `0x80097020..0x8009F460` | 104 | 33,796 | Audio channel control, ROM audio streaming, N64 compressed voice codec |

## Overlay Shards (`overlays/`)

| Shard | Path (`src/game/`) | Overlays | Functions | Bytes | Description |
|---|---|---|---:|---:|---|
| `ovl_frontend` | `overlays/frontend_menus.c` | ovl_00, ovl_01 | 73 | 42,236 | Frontend menus, mission select, multiplayer setup overlays (ovl_00, ovl_01) |
| `ovl_missions_a` | `overlays/missions_early.c` | ovl_02, ovl_03, ovl_04, ovl_05, ovl_06, ovl_07 | 67 | 32,280 | Mission logic overlays 02..07 |
| `ovl_missions_b` | `overlays/missions_late.c` | ovl_08, ovl_09, ovl_10, ovl_11, ovl_12, ovl_13, ovl_14, ovl_15 | 80 | 37,960 | Mission logic overlays 08..15 |
