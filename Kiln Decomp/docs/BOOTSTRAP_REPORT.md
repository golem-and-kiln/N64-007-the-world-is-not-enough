# N64 Semantic Bootstrap — 007 - The World Is Not Enough (`NO7E`)

- **ROM (Read-Only):** `007 The World Is Not Enough.v64` (32.0 MiB, `v64 (byte-swapped)`, `.z64` SHA-1 `d347159808f0374a93cf44cfb6135d8f56279f7b`)
- **CIC / Entry:** `CIC-6102 / 7101` | `0x80000400`
- **Source Compiler Fingerprint:** `GCC` (semantic host build uses `clang -std=gnu99`)
- **Code Span:** `~722 KB` `.text` across `3` regions (`2041` `jr $ra`, `1560` non-leaf prologs)
- **Markers:** none

## Semantic-Only Workflow
1. Generate the untouched `N64Recomp` + `RT64` oracle inside `recomp/`.
2. Quarantine `libultra` / RSP microcodes / decompression first in `config/symbol_addrs.txt`.
3. Lift studio C99 into `decomp/src/game/` via `splat64` + `m2c` + Ghidra 12.2 (`MIPS:BE:32:default`).
4. Register lifted functions in `config/overrides.json` and run `python tools/decomp_tools.py bridge`.
5. Run `python tools/decomp_tools.py verify --observer` after each milestone.
