# Design Spec: Instant In-Game World Switching & Silent ModLoader (ThaiRPG Overhaul v3.6)

> [!IMPORTANT]
> **เอกสารประวัติศาสตร์ — ถูกแทนที่แล้วโดย ThaiRPG v3.7.2**
> สเปกนี้เป็นของ v3.6: สลับโลกทันทีในเกมด้วย Cell พิกัดใน `world.db` ก้อนเดียว และสุ่ม 163 ค่า Noise
> v3.7.2 เลิกแนวนี้แล้ว เพราะทำให้เกิดปล่องกำแพงขาว/เสาลอยฟ้า และเซฟหลายโลกปนในไฟล์เดียว
> ของจริงตอนนี้แยกไฟล์ `.db` ต่อโลก, คง Noise วานิลลา 163 ค่า, และรีเกมสั้นๆ ด้วย `ThaiRPG-Swap.exe`
> ดูสถานะปัจจุบันที่ [README-TH.md](../../../README-TH.md) และ [docs/next-steps-plan-th.md](../../next-steps-plan-th.md)

**Date:** 2026-12-24  
**Target:** Cube World (Steam 1.0.0-1) + CubeModLoader 7.3 (`src/WorldGen.h`, `src/WorldSelect.h`, `src/LevelPoints.c`, `scripts/LevelPoints/CubeModLoader.fip`, `scripts/SetupGUI.ps1`, `scripts/LevelPoints/Setup.ps1`)

---

## 1. Intent & Why

In ThaiRPG v3.5, we introduced the Alpha-styled In-Game World Selection & Creation screen (`PANEL_WORLDS`), but switching to a different or newly created world required closing `cubeworld.exe`, swapping `Save\world.db` out-of-process, and relaunching Steam (plus clicking through CubeModLoader's two startup popups).

The user wants **v3.6** to eliminate restarts and popups completely:
1. **Instant In-Game World Switching (0-second swap, no restart)**: Switch between Open World and any custom Seed World directly inside the running game — both from the **Start / Character Selection** screen AND **mid-game** via `/world` chat command or a quick button in `[O]` Settings.
2. **Real Seed Terrain Generation**: Patch Cube World's 163 `.rdata` terrain noise constants (`kWgNoiseTable[163]`) and 77 `World::seeded_rand_buf` integers in memory so every Seed World genuinely has its own unique terrain, mountains, rivers, and biomes (and restores 100% exact vanilla terrain when returning to Open World).
3. **Per-Character, Per-World Saved Position & Safe Arrival**: Every character remembers its exact `(x, y, z)` coordinates in every world; switching away and back returns them right where they left off, and first-time entry into a brand-new world finds dry land and uses a brief feather-fall safe-landing guard while chunks stream in.
4. **Silent `CubeModLoader.fip`**: Remove the repetitive `"Would you like to run with mods?"` and `"Loaded Mods"` startup popups so launching Cube World from Steam goes straight to the game.

---

## 2. Goals, Non-Goals, and Anti-Goals

### Goals
1. **Zero-Restart World Switching**: Selecting any existing or newly created world in `PANEL_WORLDS` switches live inside the running process with zero shutdown/relaunch.
2. **Isolated Coordinate Cells (`cellId`)**:
   - `world_default` (Open World) always uses `cellId = 0` (vanilla coordinates around origin).
   - Every custom Seed World gets a unique `cellId >= 1`, mapped to an isolated coordinate block spaced **512 regions (2,097,152 blocks)** apart in 2D space, safely within `int32` block limits (`max block_x < 68,000,000 << INT32_MAX`).
   - Because each world lives in its own isolated cell inside `Save\world.db`, Cube World naturally unloads old zones and generates fresh zones at the new cell upon teleport — zero SQLite handle manipulation, zero 8-thread deadlocks.
3. **Deterministic 163-Constant Terrain Noise + 77-Int `seeded_rand_buf` Patching**:
   - Use the verified 163 `.rdata` RVAs and vanilla IEEE-754 bit patterns (`dev/ThaiRPG32/noise_table_dump.txt`) to verify before patching and deterministically perturb terrain noise per `seed` (keeping natural magnitude bounds) — and restore 100% exact `vanillaBits` when `seed == 0` (Open World).
   - Deterministically update the 16 `seeded_rand_buf` arrays (77 `int`s at `world + 0x224..0x354`) on BOTH `game->world` (`game + 0x08`) and `game->host.world` (`game + 0x6F0`), plus `world->seed` (`+0x220`) and `game->seed` (`+0x206C`), restoring captured vanilla values when returning to `seed == 0`.
4. **Per-Character, Per-World Position Memory (`pos_<worldId>`)**:
   - Persist `pos_<worldId>=x,y,z` in `Mods\LevelPoints.ini` under each character's section `[slotX-classY-HEX]` whenever leaving a world (and periodically / on return to menu).
   - On entering a world:
     - If a saved position exists for `(character, worldId)` (and lies within that world's cell bounds for `cellId > 0`), teleport cleanly to that saved position.
     - Otherwise (first visit to a new world), scan a spiral around `(cellRx, cellRy)` for a non-Ocean region (respecting `wgCfg`), compute `groundH = GetZoneStructureHeight(world, bx, by)` (clamped `[16, 220]`), place the player safely above ground (`groundH + 20` blocks), and activate a **4-second Feather-Fall Safe-Landing Guard** (`velocity.z >= -2.5f`, fall-damage HP protection while chunks stream in).
5. **Mid-Game World Switcher (`/world` & `[O]` Button)**:
   - Typing `/world` in chat OR clicking **"สลับโลก (World Select)"** in `[O]` Settings opens `PANEL_WORLDS` directly in-game (closing `[O]` first) so players can switch or create worlds mid-session without returning to the title screen.
   - `Back / Esc` when opened mid-game simply closes `PANEL_WORLDS` back to gameplay (instead of going to the Start Menu).
6. **Silent `CubeModLoader.fip`**:
   - Provide a patched Silent `CubeModLoader.fip` (bypassing the 2 startup `MessageBoxA` calls at `0xECE7` and `0xE8E2` while keeping 100% of CML 7.3 hooks identical) and update `SetupGUI.ps1` & `Setup.ps1` to accept both the original CML 7.3 SHA-256 and the Silent CML 7.3 SHA-256 (installing Silent CML 7.3 by default, with a checkbox/note in `Setup-ThaiRPG.bat`).

### Non-Goals
- **Alpha Dungeon interiors / Alpha Blue Fog-of-War / Red Gear / Skill Trees / Borderless Window**: Deferred cleanly to **Project 2 (v3.7+)** where we will design them fresh from scratch with the user.
- **Rebuilding `CubeModLoader.fip` from source with MinGW** (MinGW is not installed in this environment; surgical 2-site verification-checked binary patch on the known exact CML 7.3 SHA-256 is deterministic, verifiable, and reversible).
- **Retouch mode**: Remains untouched (`if (retouch) return;`).

### Anti-Goals
- Corrupting `Save\world.db` or losing a character's Open World (`cellId == 0`) coordinates.
- Spawning the player underwater, inside solid rock, or falling to death before arrival chunks finish generating.
- Producing NaN/Inf/extreme terrain spikes from noise table patching.
- Breaking compatibility with existing v3.4/v3.5 `Save\ThaiRPG_Worlds\worlds.json` files or `Setup-ThaiRPG.bat`.

---

## 3. Approaches Considered

### Approach 1 (Selected): Isolated Coordinate Cell Partitioning + 163 Terrain Noise & `seeded_rand_buf` Patching + Silent CML 7.3
- **How it works**: Each custom world is assigned a unique `cellId >= 1` mapped to an isolated `(cellRx, cellRy)` region block 512 regions away from all other worlds. Switching worlds saves the character's current `(x, y, z)` for the old world, updates `wgCfg` + patches the 163 `.rdata` noise constants and 77 `seeded_rand_buf` ints for the target world's seed, updates `g_activeWorldId` + per-world `HomeRegion`, and teleports the character to their saved position (or safe dry land) in the target cell with a 4s feather-fall safe-landing guard.
- **Trade-offs**:
  - *Pros*: True 0-second in-game switching with zero restart, works mid-game via `/world` and `[O]`, zero SQLite/8-thread crash risk, 100% exact vanilla terrain restoration on Open World, preserves per-world character coordinates and Ring 0 home regions.
  - *Cons*: Deleting a world removes it from the registry and clears its saved metadata, though Cube World's shared `Save\world.db` retains explored map fog for that distant cell (never visible again because deleted `cellId`s are not reused — `nextCellId` monotonically increments).

### Approach 2 (Rejected): Keep v3.5 Out-of-Process `world.db` Swap + Restart
- **Why rejected**: Even with Silent CML 7.3, closing and relaunching Steam takes 5–10 seconds, breaks immersion, cannot switch smoothly mid-game, and risks Steam "App already running" cooldowns.

---

## 4. Detailed Technical Design

### 4.1 Cell Coordinate Mapping & `worlds.json` Schema Extension
- Extend `WorldProfile` in `src/WorldSelect.h` with `unsigned cellId;` (JSON field `"cellId"`):
  - `world_default`: always `cellId = 0` (Open World at vanilla origin).
  - Existing custom worlds loaded from v3.4/v3.5 `worlds.json` without `"cellId"`: automatically assigned unique sequential `cellId = 1, 2, 3, ...` and saved back cleanly.
  - Registry tracks `"nextCellId"` (or computes `max(existing cellIds) + 1`, persisted as `"nextCellId"` in `worlds.json` so deleted `cellId`s are **never** reused!).
- **Cell Origin Formula** (`wsCellOriginRegion(unsigned cellId, int *outRx, int *outRy)`):
  - `cellId == 0`: `(0, 0)` (Open World).
  - `cellId >= 1`: deterministic spiral/grid spacing of **512 regions** (`CELL_STRIDE = 512`), e.g.:
    - `unsigned k = cellId;`
    - Place on a safe positive/alternating grid: `int gx = (int)((k - 1u) % 16u) + 1; int gy = (int)((k - 1u) / 16u) + 1;`
    - `outRx = gx * 512; outRy = gy * 512;`
    - Even for `cellId = 256`, `outRx <= 8192`, `outRy <= 8192` → `block <= 33,554,432` (well within `int32`, zero overflow, and every cell is ≥ 512 regions = 2,097,152 blocks from Open World and from every other cell!).
- **Cell Bounds Check** (`wsPosInWorldCell(unsigned cellId, int64_t dotX, int64_t dotY)`):
  - Region from dots: `rx = floor(dotX / (4096 * 65536))`, `ry = floor(dotY / (4096 * 65536))`.
  - For `cellId == 0`: returns `1` if `abs(rx) < 256 && abs(ry) < 256` (Open World area).
  - For `cellId >= 1`: returns `1` if `abs(rx - cellRx) < 240 && abs(ry - cellRy) < 240`.

### 4.2 Terrain Noise Patching (`src/WorldGen.h`)
- Embed `kWgNoiseTable[163]` (`uint32_t rva; uint64_t vanillaBits;`) and `kWgRandBufDesc[16]` (`uint32_t offset; uint32_t count;`, total 77 ints) from `dev/ThaiRPG32/noise_table_dump.txt`.
- **Verification on First Use (`wgInitNoisePatch()`)**:
  - Verify PE image bounds (`SizeOfImage > 0x473A18`) and check that each `*(uint64_t*)(g_gameBase + rva) == vanillaBits` (requiring ≥ 160/163 matches so we never corrupt an unexpected executable). Store per-entry verified mask.
- **Deterministic Seed Perturbation (`wgDeriveNoiseDouble(uint64_t vanillaBits, unsigned seed, unsigned idx)`)**:
  - When `seed == 0`: returns exact `vanillaBits` (100% vanilla Open World).
  - When `seed > 0`: unpack vanilla `double v`; compute deterministic hash `h = wgHash2D((int)seed, (int)idx, 0x4E4F4953u)`; perturb `v` cleanly within `[0.65 * v, 1.35 * v]` (rounded to integer double, matching Cube World's integer-valued noise seeds like `155.0`, `1003.0`, `8741.0`, always finite & positive!).
- **Safe Bounded Derivation for 77 `World::seeded_rand_buf` Integers** *(Settled call)*:
  - Capture the 77 vanilla `int`s from `world + 0x224..0x354` once before first modification.
  - When `seed == 0`: restore all 77 exact captured vanilla `int`s.
  - When `seed > 0`: for each vanilla value `v`, preserve `0` as `0`, and for `v != 0` perturb strictly within the same sign and `[0.5 * |v|, 1.5 * |v|]` (at least magnitude `1`) using `wgHash2D((int)seed, (int)i, 0x52414E44u)`. This avoids negative-modulo / zero-divisor / out-of-range structure bugs.
- **Live Patch Function (`wgApplySeedTerrain(BYTE *game, unsigned seed)`)**:
  - Patches all verified entries of `kWgNoiseTable[163]` in `g_gameBase` using `VirtualProtect(PAGE_READWRITE)` → write → restore `oldProt`.
  - Updates `game->seed` (`+0x206C`), `clientWorld->seed` (`+0x220`), `hostWorld->seed` (`+0x220`), and the 77 `seeded_rand_buf` ints on both `clientWorld` (`game + 0x08`) and `hostWorld` (`game + 0x6F0`).
  - Records `g_noisePatchCount` for diagnostics and UI status display.
- **`[O]` Settings & `world_default` Sync** *(Settled call)*:
  - `world_default` (`cellId = 0`) respects `enableWorldGen` and `worldSeed` (when `seed == 0` or `!enableWorldGen` → 100% vanilla; if user explicitly edits `[O]` on `world_default`, changes apply live via `wgApplySeedTerrain` and sync to `worlds.json`). `AutoRandomSeed` stays supported for backward compatibility and defaults OFF on newly created worlds.

### 4.3 Per-Character, Per-World Position Save & Safe Arrival
- **INI Storage (`Mods\LevelPoints.ini` under character section `state.key`)**:
  - Key: `pos_<worldId>` (e.g. `pos_world_default`, `pos_world_20261224_145000_123`), value: `"%lld,%lld,%lld"` (`int64_t x, y, z` in dots).
  - Auto-saved whenever switching away from a world, when returning to menu (`inMenu: 0 → 1`), and throttled every 10 seconds while alive and grounded in-world (so even a sudden Alt+F4 preserves your position in that world!).
- **Safe Spawn Finder (`wsFindSafeSpawnInCell(BYTE *world, unsigned cellId, int64_t *outX, int64_t *outY, int64_t *outZ)`)**:
  - Starting at `(cellRx, cellRy)`, search a small spiral `(dx, dy)` radius `0..6` regions for the first region where `queryCurrentBiome(world, rx, ry) != BIOME_OCEAN`. (Fallback to `(cellRx, cellRy)` if all are ocean.)
  - Pick center zone of that region: `zx = rx * 64 + 32`, `zy = ry * 64 + 32` (center block `bx = zx * 64 + 32`, `by = zy * 64 + 32`).
  - Query `float h = queryZoneHeight(world, zx, zy)` using **zone coordinates** matching `CWSDK73/cube/World.h` (`GetZoneStructureHeight(int zone_x, int zone_y)` at `0x35EA0`), clamped safely to `[32.0f, 180.0f]`.
  - Output `(bx * 65536LL + 32768LL, by * 65536LL + 32768LL, (int64_t)(h + 28.0f) * 65536LL)`.
- **Death Respawn & Cross-Cell Protection** *(Settled call)*:
  - Track `g_wsWasDead` / `g_wsDeathWorldId` in `tick()`. If the player dies (`HP <= 0`) inside a Seed World (`cellId > 0`) and Cube World's Shrine of Life respawn pulls them outside that Seed World's cell upon revival (`HP > 0`), automatically warp them back to that Seed World's `HomeRegion` / safe spawn with the 4.5s feather-fall guard!
  - If the player intentionally moves to a different world's cell (e.g. via `[M]` map fast travel to another cell's shrine/flight master) without having just died, auto-detect the destination world by cell coordinates and sync `g_activeWorldId`, `wgCfg`, `kWgNoiseTable[163]`, `seeded_rand_buf`, and `HomeRegion` to that world so Open World is never polluted with Seed World terrain noise!
- **Multiplayer Client Guard** *(Settled call)*:
  - Inspect `game->host.running` (`*(BYTE*)(game + 0x6E8 + 0x550)`, i.e. `game + 0xC38`) when in-world:
    - If `host.running == 0` (joined a friend's Steam game as client): automatically restore vanilla `kWgNoiseTable[163]` (`seed = 0`) so client terrain never desyncs from the host, and block `/world` and `[O]` World Switch with a clear Thai notice (`"[ThaiRPG] ไม่สามารถสลับโลกขณะเข้าร่วมห้องเพื่อนได้"`).
- **Teleport & Feather-Fall Safe-Landing Guard (`wsTeleportPlayerToWorld(BYTE *game, BYTE *world, BYTE *player, const WorldProfile *target)`)**:
  - Save current `(x, y, z)` to `pos_<oldWorldId>` if `player` is valid and alive.
  - Apply target world's `wgCfg` + `saveWorldGenConfig(file, &wgCfg)` + `wgApplySeedTerrain(game, target->enableWorldGen ? target->seed : 0)` + `applyUnrestrictedSpawnPatch(...)`.
  - Update `g_activeWorldId = target->id`, update `worlds.json` `activeId` & `lastPlayed`, and reload `HomeRegion` (`loadHomeRegion`) for the new world (if new world has no `home_<id>` yet, clear `state.hasHome = 0` so the arrival region becomes its fresh Ring 0!).
  - Determine destination `(dx, dy, dz)`:
    - If `target->cellId == 0` (Open World): load `pos_world_default` if valid; if we are ALREADY in Open World (`oldCellId == 0`), keep current position untouched!
    - If `target->cellId > 0`: load `pos_<target->id>` if valid and inside cell bounds; otherwise call `wsFindSafeSpawnInCell(...)`.
  - If destination differs from current position:
    - Write `player->position = (dx, dy, dz)` (`+0x10`), zero `player->velocity = (0, 0, 0)` (`+0x34`), update `player->current_region` (`+0x150`), sync `game->global_camera_position` (`+0x1DC0`), `game->global_camera_focus_position` (`+0x1DD8`), and `game->map_position` (`+0x1E20`).
    - Arm `g_wsSafeLandUntil = GetTickCount64() + 4500ULL` and record `g_wsSafeLandHp = player->HP`.
  - During `tick()` while `GetTickCount64() < g_wsSafeLandUntil`:
    - Clamp `player->velocity.z = max(player->velocity.z, -2.5f)` (gentle feather-fall while arrival chunks stream in).
    - If `player->HP < g_wsSafeLandHp` and no combat damage occurred (or protect floor `player->HP = max(player->HP, g_wsSafeLandHp)` during the brief landing window), prevent arrival fall death.
  - Announce arrival in chat: `"[ThaiRPG] เข้าสู่โลก \"<name>\" (Seed <seed> • <biomeMode>) แล้ว!"` + play `SFX_SKILL_UP`.

### 4.4 Seamless UI & Mid-Game `/world` Integration
- **In `PANEL_WORLDS` (`src/LevelPoints.c`)**:
  - Update primary button text: always **`▶ เข้าเล่นโลกนี้ (สลับทันที)`** (or **`▶ เข้าเล่นโลกนี้`** for current world) — no more scary "ปิดเกมชั่วคราว" warning!
  - Update Right Panel Mode A & Mode B notes to explain instant zero-restart switching + per-world saved position + Ring 0 separation.
  - Deleting a world: still disabled for `world_default` (`cellId == 0`) or currently active world or when `count <= 1`.
  - **Mid-game entry (`fromSource == 3`)**:
    - Triggered by typing `/world` in chat OR clicking **"เลือก/สลับโลก [World]"** button in `[O]` Settings.
    - Does NOT call `GoToStartMenu()`; opens centered `PANEL_WORLDS` cleanly over gameplay (same cursor release/restore as `[O]`).
    - Clicking `ย้อนกลับ` / `Esc` closes `PANEL_WORLDS` straight back to gameplay.
    - Clicking `เข้าเล่นโลกนี้` (or creating & entering a new world) executes `wsTeleportPlayerToWorld(...)` **instantly** and closes `PANEL_WORLDS` straight into the new world!
  - **Menu entry (`fromSource == 0/1/2` — Continue / CharSelect / CharCreate)**:
    - Enters gameplay with `wsEnterWorldWithSlot(game, slot)` AND immediately applies `wsTeleportPlayerToWorld(...)` if the chosen world differs from `g_activeWorldId` (or if the character's loaded position is in a different cell than the chosen world!).
    - Wait — think about **switching characters**: Character A was last playing in World 2 (Cell 2), then the player switches to Character B and picks World 1 (Cell 0) — because we check `wsPosInWorldCell(target.cellId, playerX, playerY)` on EVERY entry, Character B is ALWAYS placed cleanly in the exact world they selected!

### 4.6 `SetupGUI.ps1` Tab 3 Alignment (Cell Model)
- Update `scripts/SetupGUI.ps1` Tab 3 (`Load-WorldRegistry`, `Save-WorldRegistry`, `Switch-ActiveWorld`, `New-ManagedWorld`, `Copy-ManagedWorld`, `Remove-ManagedWorld`, and `-SelfTest`) to match v3.6's single-DB cell partitioning model:
  - Preserve `nextCellId` at top level and `cellId` on every world (`world_default` = `0`, new/cloned worlds allocate `nextCellId++` so deleted `cellId`s are never reused).
  - `Switch-ActiveWorld` updates `activeId` + `lastPlayed` in `worlds.json` and syncs `[WorldGen]` into `LevelPoints.ini` **without** moving `Save\world.db` files.
  - `Copy-ManagedWorld` clones a world's Seed & WorldGen profile into a fresh `cellId` (for starting a clean copy of the same world seed/settings).
  - Existing v3.5 users: `Save\world.db` is left untouched (never overwritten); if `Save\world.db` is missing and a legacy `Save\ThaiRPG_Worlds\world_default.db` exists, restore it safely on load.

### 4.5 Silent `CubeModLoader.fip`
- Produce Silent `CubeModLoader.fip` from the verified original CML 7.3 (`3B0C333BF733D158211C22918FE2DFA9605BAE8EB7FE4F7363BCB6B27E59C71C`) via a reproducible generator script (`scripts/patch_silent_cml.py`) that verifies exact bytes before patching:
  1. `0xECE5`: `74 25` → `EB 25` (skip `"Would you like to run with mods?"` `MessageBoxA`)
  2. `0xE8E9`: `E8 02 F6 FF FF` → `90 90 90 90 90` (skip `"Loaded Mods"` `Popup`)
- Compute and record the exact SHA-256 of Silent CML 7.3.
- Update `scripts/SetupGUI.ps1` and `scripts/LevelPoints/Setup.ps1` to recognize BOTH original and Silent CML 7.3 hashes, bundle Silent CML 7.3 in `scripts/LevelPoints/CubeModLoader.fip` & `mod/CubeModLoader.fip` (keeping original backed up in `backup/CubeModLoader.fip.vanilla` if anyone ever wants the popups back).

---

## 5. What's Left to the Builder

- Exact placement of the **"เลือก/สลับโลก"** button inside `[O]` Settings (`renderSettings` / `hitSettings`).
- Tuning `wsFindSafeSpawnInCell` height offset (`+24` blocks) and feather-fall velocity cap (`-2.5f`) + duration (`4.5s`).
- Removing dead out-of-process `_swap_world.ps1` launch code from `processWorldSelectTick` (while keeping `WorldSelect.h` clean and compact).
- Updating unit tests (`dev/ThaiRPG32/test.c`) to cover cell ID assignment, `nextCellId` non-reuse on delete, 163-constant noise perturbation/vanilla restoration, 77-int `seeded_rand_buf` sync, per-character per-world position save/load, cell bounds check, instant switch flow, `/world` chat trigger, and feather-fall clamping.
- Re-rendering `ingame_world_select.png`, `ingame_world_create.png`, and `ingame_settings_O.png` previews and visually inspecting them before deploying v3.6 + Silent `CubeModLoader.fip` to the Steam game folder.
