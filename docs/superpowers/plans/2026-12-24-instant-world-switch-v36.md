# Instant In-Game World Switching & Silent ModLoader (ThaiRPG v3.6) Implementation Plan

> [!IMPORTANT]
> **เอกสารประวัติศาสตร์ — ถูกแทนที่แล้วโดย ThaiRPG v3.7.2**
> แผนนี้เป็นของ v3.6 และยังเหลือช่องติ๊ก `[ ]` เพราะเป็นบันทึกตอนลงมือทำ ไม่ใช่งานค้างของเวอร์ชันปัจจุบัน
> v3.7.2 เลิกสลับโลกแบบ Cell และเลิกสุ่ม 163 ค่า Noise แล้ว
> ของจริงตอนนี้แยกไฟล์ `.db` ต่อโลก และรีเกมสั้นๆ ด้วย `ThaiRPG-Swap.exe`
> ดูสถานะปัจจุบันที่ [README-TH.md](../../../README-TH.md) และ [docs/next-steps-plan-th.md](../../next-steps-plan-th.md)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans (user selected Native) to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Upgrade ThaiRPG v3.5's world switcher to instant 0-second zero-restart in-game switching via isolated coordinate cells (`cellId`), deterministic 163-constant terrain noise + 77-int `seeded_rand_buf` patching, per-character per-world position memory with 4.5s feather-fall safe arrival, mid-game `/world` + `[O]` switcher, death-respawn/cross-cell & multiplayer guards, `SetupGUI.ps1` Tab 3 alignment, and Silent `CubeModLoader.fip`.

**Architecture:** Extend `src/WorldGen.h` with `kWgNoiseTable[163]` and `kWgRandBufDesc[16]` patching/restoration (`wgApplySeedTerrain`) and safe zone-height querying (`queryZoneHeight`). Extend `src/WorldSelect.h` with `cellId`/`nextCellId` JSON persistence, cell coordinate mapping (`CELL_STRIDE = 512` regions), cell bounds detection, and per-character per-world position INI helpers (`pos_<worldId>`). Wire instant switching, feather-fall safe landing, death-respawn containment, cross-cell sync, multiplayer guard, `/world` chat command, and `[O]` button in `src/LevelPoints.c`. Align `scripts/SetupGUI.ps1` Tab 3 and generate Silent `CubeModLoader.fip`.

**Tech Stack:** C (MSVC `/MT` static), Win32/GDI/D3D11, Python (reproducible Silent CML 7.3 patcher), PowerShell 5.1 (`SetupGUI.ps1`, `Setup.ps1`).

**Spec:** [2026-12-24-instant-world-switch-v36-design.md](file:///d:/Project/CubeWorld-Thai-Mod/CubeWorld-Thai-Mod/docs/superpowers/specs/2026-12-24-instant-world-switch-v36-design.md)

## Global Constraints

- Target binary: Cube World Steam `1.0.0-1` on CubeModLoader `7.3` (must skip WorldGen/WorldSelect hooks cleanly when `retouch == 1`).
- Zero new external DLL dependencies (`USER32`, `GDI32`, `D3DCOMPILER_47`, `KERNEL32` only).
- `worlds.json` remains backward-compatible with v3.4/v3.5 (`cellId` auto-assigned if absent; `nextCellId` monotonically increments so deleted `cellId`s are never reused).
- `world_default` always uses `cellId = 0`; `seed == 0` restores 100% exact vanilla noise bits & vanilla `seeded_rand_buf` ints.
- `GetZoneStructureHeight(0x35EA0)` MUST be queried with **zone** coordinates (`zx = rx * 64 + 32, zy = ry * 64 + 32`), never block coordinates.
- No `.git` repo in workspace; each task ends with MSVC build + full `test.exe` run.

## Review Focus

1. **Vanilla noise verification & 100% exact restoration**: Patching `kWgNoiseTable[163]` must verify vanilla IEEE-754 bits before mutating memory, produce finite positive integer doubles for `seed > 0`, and restore bit-exact `vanillaBits` + exact vanilla 77 `seeded_rand_buf` ints when `seed == 0`. *(Pinned in Task 1 tests)*
2. **`nextCellId` monotonicity & `cellId` collision freedom**: Deleting an inactive world must never allow a newly created world to reuse its `cellId`, and migrating a v3.5 `worlds.json` without `cellId` must assign distinct `1, 2, ...` while keeping `world_default` at `0`. *(Pinned in Task 2 tests)*
3. **Death-respawn containment vs. intentional cross-cell fast travel**: Dying in a Seed World (`cellId > 0`) and reviving in Open World must pull the player back into their Seed World's safe spawn; intentional map fast-travel to another cell without dying must auto-sync `g_activeWorldId`, `wgCfg`, and terrain noise to the destination cell. *(Pinned in Task 3 tests)*
4. **Multiplayer client safety**: When `game->host.running == 0` (`game + 0xC38`), vanilla noise (`seed = 0`) must be restored automatically and `/world` / `[O]` / menu World Selection must be blocked without corrupting terrain. *(Pinned in Task 3 tests)*
5. **Silent `CubeModLoader.fip` byte-exact verification & `SetupGUI.ps1` dual-hash support**: The patch script must abort if input bytes at `0xECE5` / `0xE8E9` or original SHA-256 do not match; both `SetupGUI.ps1` and `Setup.ps1` must recognize both original and Silent CML 7.3 hashes and pass `-SelfTest` under the new cell model. *(Pinned in Task 4 tests)*

---

## File Structure Map

| File | Action | Responsibility |
|------|--------|----------------|
| `src/WorldGen.h` | Modify | Embed `kWgNoiseTable[163]` & `kWgRandBufDesc[16]`; implement `wgDeriveNoiseDouble`, `wgDeriveRandBufInt`, `wgApplySeedTerrain`, `queryZoneHeight`. |
| `src/WorldSelect.h` | Modify | Add `cellId` & `nextCellId` to `WorldProfile`/`WorldRegistry` JSON load/save; add `wsCellOriginRegion`, `wsPosInWorldCell`, `wsFindWorldByRegion`, `wsSaveCharWorldPos`, `wsLoadCharWorldPos`; remove obsolete `_swap_world.ps1` launcher. |
| `src/LevelPoints.c` | Modify | Implement `wsFindSafeSpawnInCell`, `wsTeleportPlayerToWorld`, 4.5s feather-fall safe landing, death-respawn containment & cross-cell auto-sync, multiplayer client guard, `/world` chat command, `[O]` Settings "เลือก/สลับโลก" button, updated `PANEL_WORLDS` instant-switch UI & mid-game `fromSource == 3` support. |
| `scripts/patch_silent_cml.py` | Create | Deterministic, byte-verified patcher turning vanilla CML 7.3 into Silent CML 7.3 (backups original to `backup/CubeModLoader.fip.vanilla`). |
| `scripts/SetupGUI.ps1`, `scripts/LevelPoints/Setup.ps1`, docs | Modify | Align Tab 3 to cell model (preserve `cellId`/`nextCellId`, stop moving `world.db`), accept both CML 7.3 hashes, bump version to v3.6. |
| `dev/ThaiRPG32/test.c`, `dev/ThaiRPG32/render_previews.c` | Modify | Unit tests for Tasks 1–3 + re-rendered v3.6 previews. |

---

### Task 1: 163-Constant Terrain Noise & 77-Int `seeded_rand_buf` Engine (`src/WorldGen.h`)

**Files:**
- Modify: `src/WorldGen.h`
- Test: `dev/ThaiRPG32/test.c`

**Interfaces:**
- Consumes: `dev/ThaiRPG32/noise_table_dump.txt` (163 RVAs + 16 rand buf descriptors), `wgHash2D()`, `g_gameBase`, `g_isGameExe`.
- Produces in `src/WorldGen.h`:
  - `static uint64_t wgDeriveNoiseDouble(uint64_t vanillaBits, unsigned seed, unsigned idx);`
  - `static int wgDeriveRandBufInt(int vanillaVal, unsigned seed, unsigned idx);`
  - `static void wgApplyRandBufsToWorld(BYTE *world, unsigned seed);` (captures vanilla 77 ints once; applies seeded or restores vanilla)
  - `static int wgApplySeedTerrain(BYTE *game, unsigned seed);` (patches verified 163 `.rdata` doubles on `g_gameBase` + both `clientWorld` and `hostWorld` `seeded_rand_buf` + `seed` fields; tracks `g_appliedTerrainSeed` and `g_noisePatchCount`)
  - `static float queryZoneHeight(BYTE *world, int zx, int zy);` (calls `0x35EA0` with zone coords, clamped `[32.0f, 180.0f]`, fallback `64.0f`)

- [ ] **Step 1: Write failing unit tests (`TEST 20`) in `dev/ThaiRPG32/test.c`**
  - Verify `wgDeriveNoiseDouble(vanillaBits, 0, i) == vanillaBits` for all 163 entries.
  - Verify for `seed = 48291735` and `seed = 7771234`: all 163 derived doubles are finite, positive, integer-valued, strictly within `[0.65*v, 1.35*v]`, deterministic across calls, and differ between the two seeds.
  - Verify `wgDeriveRandBufInt(0, seed, i) == 0`, positive `v` stays strictly positive within `[max(1, v/2), v + v/2 + 1]`, negative `v` preserves negative sign, and `seed == 0` returns exact `v`.
  - Verify `wgApplyRandBufsToWorld(world, 7771234)` mutates all 77 ints in mock `world + 0x224..0x354`, and `wgApplyRandBufsToWorld(world, 0)` restores all 77 ints bit-for-bit identically!
- [ ] **Step 2: Run MSVC test build to verify RED**
- [ ] **Step 3: Implement noise table & `seeded_rand_buf` patching in `src/WorldGen.h`**
- [ ] **Step 4: Run full build + `test.exe` to verify GREEN (PASS 1..20)**

---

### Task 2: Cell Partitioning & Per-Character Per-World Position Storage (`src/WorldSelect.h`)

**Files:**
- Modify: `src/WorldSelect.h`
- Test: `dev/ThaiRPG32/test.c`

**Interfaces:**
- Produces in `src/WorldSelect.h`:
  - Constant: `WS_CELL_STRIDE_REGIONS = 512`
  - Extended structs: `WorldProfile.cellId`, `WorldRegistry.nextCellId`
  - `static void wsCellOriginRegion(unsigned cellId, int *outRx, int *outRy);`
  - `static int wsPosInWorldCell(unsigned cellId, int64_t dotX, int64_t dotY);`
  - `static int wsFindWorldByRegion(const WorldRegistry *reg, int rx, int ry);`
  - `static void wsSaveCharWorldPos(const wchar_t *ini, const wchar_t *charKey, const char *worldId, int64_t x, int64_t y, int64_t z);`
  - `static int wsLoadCharWorldPos(const wchar_t *ini, const wchar_t *charKey, const char *worldId, int64_t *outX, int64_t *outY, int64_t *outZ);`

- [ ] **Step 1: Write failing unit tests (`TEST 21`) in `dev/ThaiRPG32/test.c`**
  - Verify legacy v3.5 JSON (no `cellId` / no `nextCellId`) auto-assigns `cellId = 0` for `world_default`, `1, 2...` for custom worlds, and sets `nextCellId = max + 1`.
  - Verify creating World 2 (`cellId = 1`), deleting World 2, and creating World 3 assigns `cellId = 2` (NEVER reuses `1`!) and persists `nextCellId` across reload.
  - Verify `wsCellOriginRegion(0..32)` produces non-overlapping regions ≥ 512 regions apart with `abs(rx)*4096 < INT32_MAX / 4`.
  - Verify `wsPosInWorldCell` and `wsFindWorldByRegion` accurately distinguish Open World (`cellId = 0`) vs. Seed World cells (`cellId = 1, 2`).
  - Verify `wsSaveCharWorldPos` / `wsLoadCharWorldPos` round-trip 64-bit dot coordinates (`> 32-bit`) independently per `(charKey, worldId)`.
- [ ] **Step 2: Run MSVC test build to verify RED**
- [ ] **Step 3: Implement cell partitioning & position persistence in `src/WorldSelect.h`** (remove unused `_swap_world.ps1` / `PendingEnter` relaunch code cleanly, updating old TEST 16/18/19 assertions to test the new cell engine!)
- [ ] **Step 4: Run full build + `test.exe` to verify GREEN**

---

### Task 3: Instant In-Game Switching, Feather-Fall Safe Arrival, Death/Cross-Cell & Multiplayer Guards, `/world` & `[O]` Button (`src/LevelPoints.c`)

**Files:**
- Modify: `src/LevelPoints.c`
- Modify: `dev/ThaiRPG32/render_previews.c`
- Test: `dev/ThaiRPG32/test.c`

**Interfaces:**
- Consumes from Tasks 1–2: `wgApplySeedTerrain`, `queryZoneHeight`, `wsCellOriginRegion`, `wsPosInWorldCell`, `wsFindWorldByRegion`, `wsSaveCharWorldPos`, `wsLoadCharWorldPos`.
- Produces in `src/LevelPoints.c`:
  - `CMD_CFG_OPEN_WORLDS = 132` (button inside `[O]` Settings)
  - `static void wsFindSafeSpawnInCell(BYTE *world, unsigned cellId, int64_t *outX, int64_t *outY, int64_t *outZ);`
  - `static int wsSwitchToWorldInstant(BYTE *game, const WorldProfile *target, WorldRegistry *reg);`
  - `static int wsIsMultiplayerClient(BYTE *game);` (`g_isGameExe && *(BYTE*)(game + 0xC38) == 0`)
  - Mid-game `fromSource == 3` support in `PANEL_WORLDS`, `/world` handler in `onChat()`, death-respawn containment & cross-cell auto-sync + 4.5s feather-fall safe landing in `tick()`, and instant `wgApplySeedTerrain` on `[O]` Save (`commitSettings`).

- [ ] **Step 1: Write failing unit tests (`TEST 22`) in `dev/ThaiRPG32/test.c`**
  - Verify instant switch from `world_default` (cell 0) → new Seed World (cell 1) saves old Open World `(x,y,z)`, updates `g_activeWorldId`, `wgCfg`, `world->seed`, `seeded_rand_buf`, teleports player into cell 1, arms feather-fall (`g_wsSafeLandUntil`), and resets `state.hasHome = 0` so arrival becomes Ring 0.
  - Verify switching back to `world_default` restores exact saved Open World `(x,y,z)`, restores `vanillaBits` / vanilla `seeded_rand_buf`, and restores `world_default`'s `HomeRegion`.
  - Verify feather-fall guard clamps `player->velocity.z >= -2.5f` and protects `player->HP` from fall damage while `now < g_wsSafeLandUntil`.
  - Verify death respawn containment: dying (`HP = 0`) in Seed World (cell 1) and reviving (`HP = 100`) at Open World `(0, 0)` automatically pulls player back into cell 1.
  - Verify intentional cross-cell fast travel (alive in cell 1 → teleported to cell 0) auto-syncs `g_activeWorldId` to `world_default` and restores vanilla terrain noise.
  - Verify `/world` chat command opens `PANEL_WORLDS` with `fromSource == 3` in singleplayer, and blocks with Thai notice when `wsIsMultiplayerClient(game) == 1`.
- [ ] **Step 2: Run MSVC test build to verify RED**
- [ ] **Step 3: Implement instant switch, guards, `/world`, `[O]` button, and updated `PANEL_WORLDS` copy in `src/LevelPoints.c`**
- [ ] **Step 4: Run full build + `test.exe` + render & inspect updated v3.6 previews (`ingame_world_select.png`, `ingame_world_create.png`, `ingame_settings_O.png`)**

---

### Task 4: Silent `CubeModLoader.fip`, `SetupGUI.ps1` Tab 3 Cell Alignment, Version Bump (v3.6) & Steam Deployment

**Files:**
- Create: `scripts/patch_silent_cml.py`
- Modify: `scripts/LevelPoints/CubeModLoader.fip`, `mod/CubeModLoader.fip` (backup original to `backup/CubeModLoader.fip.vanilla`)
- Modify: `scripts/SetupGUI.ps1`, `scripts/LevelPoints/Setup.ps1`, `scripts/LevelPoints/README-TH.txt`, `README-TH.md`, `src/LevelPoints.c` (version `3.5` → `3.6`)

- [ ] **Step 1: Create and run `scripts/patch_silent_cml.py`**
  - Verify input `CubeModLoader.fip` matches exact vanilla SHA-256 `3B0C333BF733D158211C22918FE2DFA9605BAE8EB7FE4F7363BCB6B27E59C71C` and exact opcodes at `0xECE5` (`74 25`) and `0xE8E9` (`E8 02 F6 FF FF`).
  - Backup original to `backup/CubeModLoader.fip.vanilla`, write patched Silent CML 7.3 to `scripts/LevelPoints/CubeModLoader.fip` and `mod/CubeModLoader.fip`, and print its verified SHA-256.
- [ ] **Step 2: Update `scripts/SetupGUI.ps1` Tab 3 & `scripts/LevelPoints/Setup.ps1`**
  - Accept BOTH vanilla and Silent CML 7.3 hashes.
  - Update Tab 3 (`Load-WorldRegistry`, `Save-WorldRegistry`, `Switch-ActiveWorld`, `New-ManagedWorld`, `Copy-ManagedWorld`, `Remove-ManagedWorld`, `-SelfTest`) to preserve `cellId` & `nextCellId` without moving `Save\world.db`.
  - Bump version banners to `v3.6` across scripts & READMEs.
- [ ] **Step 3: Fresh Independent Final Code Review + Full Verification + Deploy to Steam**
  - Run full MSVC build + all unit tests + `dumpbin` imports/exports check + `SetupGUI.ps1 -SelfTest`.
  - Dispatch fresh `research` final reviewer on `Gemini Neon (High)` to audit all v3.6 changes; fix any Critical/Important findings via TDD.
  - Deploy verified `LevelPoints.dll` (v3.6) and Silent `CubeModLoader.fip` to `C:\Program Files (x86)\Steam\steamapps\common\Cube World\` (verifying SHA-256 match!).
