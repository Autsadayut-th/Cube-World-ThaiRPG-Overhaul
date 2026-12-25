# Design Spec: In-Game World Selection & Creation Screen (ThaiRPG Overhaul v3.5)

> [!IMPORTANT]
> **เอกสารประวัติศาสตร์ — ถูกแทนที่แล้วโดย ThaiRPG v3.7.2**
> สเปกนี้เป็นของ v3.5: เลือกโลกในเกม แล้วปิดเกมเพื่อสลับ `world.db` ด้วยสคริปต์ PowerShell
> ของจริงตอนนี้ใช้ `ThaiRPG-Swap.exe` และแยกไฟล์ `Save\ThaiRPG_Worlds\<id>.db` ต่อโลก
> ดูสถานะปัจจุบันที่ [README-TH.md](../../../README-TH.md) และ [docs/next-steps-plan-th.md](../../next-steps-plan-th.md)

**Date:** 2026-12-24  
**Target:** Cube World (Steam 1.0.0-1) + CubeModLoader 7.3 (`src/LevelPoints.c`, `src/Overlay.cpp`, `src/WorldGen.h`, new `src/WorldSelect.h`, and `scripts/SetupGUI.ps1` compatibility)

---

## 1. Intent & Why

In Cube World Steam (1.0.0-1), Picroma removed Cube World Alpha's **World Selection** screen and hardcoded the game to a single `Save/world.db`. While ThaiRPG Overhaul v3.4 added a multi-world manager inside the external installer (`Setup-ThaiRPG.bat` Tab 3), players currently have to quit the game, open the external GUI, swap worlds, and relaunch manually.

The user wants an **in-game World Selection screen** that appears right after selecting a character (both via **Continue** and via **Start Game → Character Select**), styled to blend seamlessly with Cube World's Alpha UI aesthetic, allowing players to:
- Pick which existing world to continue playing in.
- Create a new world directly on the same screen (world name, random/custom Seed, Biome Mode, and WorldGen options).
- Switch between worlds without manually closing the game and running an external tool.

---

## 2. Goals, Non-Goals, and Anti-Goals

### Goals
1. **Seamless Native Alpha-UI Look**: Centered over Cube World's live 3D title/menu background using the mod's established dark-glass Alpha UI frame (`CW_GLASS`, crisp pixel-beveled borders, pixel icons, `Chakra Petch Bold` Thai font). Zero native Windows dialog popups inside the selection/creation flow.
2. **Alpha-Style Flow After Character Selection**:
   - Triggered when entering play from **Continue** or **Start Game → Character Select**.
   - Highlights the currently loaded world so pressing `เข้าเล่นโลกนี้` or `Enter` enters immediately (**0-second delay**).
   - Supports **Back (`ย้อนกลับ` / `Esc`)** to return cleanly to Character Select / Start Menu.
3. **Inline World Creation**: Create a new world on the right panel of the same screen with:
   - World name (direct keyboard input supporting Thai & English via `WM_CHAR`, plus default name fallback if left blank).
   - World Seed (direct numeric keyboard input + one-click `สุ่ม Seed` button).
   - Biome Mode selector (all 5 modes: `ปกติ`, `เรียงตามโซน Ring 0–5+`, `ป่าเขียวและทุ่งหญ้า`, `แดนมืดและภูเขาไฟ`, `หิมะและภูเขาสูง`).
   - WorldGen toggles & sliders (`เปิดปรับแต่งสร้างโลก`, `ปิดมหาสมุทร`, `จุดเกิดอิสระ`, `ความสูงภูเขา 75%–150%`, `ฝูงมอนเพิ่ม +0..4`).
4. **Full Compatibility with `Setup-ThaiRPG.bat` Tab 3**: Share the exact `Save\ThaiRPG_Worlds\worlds.json` + `Save\ThaiRPG_Worlds\<id>.db` storage format so worlds created in-game appear in the installer and vice versa.
5. **100% Save-Safe World Switching**: Never corrupt `Save/world.db` or leave stale zones/maps from a previous world.
6. **Per-World Ring 0 Home Region**: Characters remain playable across all worlds (via vanilla `Save/characters.db` and per-character stats in `Mods/LevelPoints.ini`), while each world tracks its own Zone Danger Ring 0 origin (`HomeRegion`) so entering a newly created world starts fresh at Ring 0.

### Non-Goals
- **True in-memory hot-swap** of `cube::World`, `cube::Host::world`, `cube::WorldMap`, and 8 background threads without process restart (explicitly deferred; see Approaches).
- **Character management** (creating/deleting characters remains handled by vanilla Cube World's Character Selection screen).
- **Multiplayer world sharing / server browser** (singleplayer local worlds only).
- **Modifying `CubeModLoader.fip` binary** to suppress its built-in `"Would you like to run with mods?"` dialog.

### Anti-Goals (What Would Make This a Failure)
- Corrupting or losing `Save/world.db` (or failing to preserve the previous world's `.db` before switching).
- Leaving the player vulnerable to monster attacks while the World Selection overlay is open.
- Breaking existing `[P]` / `[L]` / `[U]` / `[O]` panels, HUD, Boss Bar, or Retouch compatibility.
- Adding external runtime DLL dependencies (must remain pure C/C++ Win32 static `/MT` build matching `build_alpha.bat`).

---

## 3. Technical Constraints (Verified from Codebase)

1. **Cube World Steam `world.db` Architecture (`dev/CWSDK73`)**:
   - `cube::Game` owns both client `cube::World* world` and server `cube::Host host` (`host.world`), plus `cube::WorldMap* worldmap` and 8 live background threads (`generation_thread`, `chunk_thread`, `map_thread`, `ai_thread`, `music_thread`, `receive_thread`, `send_thread`, `host_thread`).
   - `host.world.world_db_database` opens `Save/world.db` (SQLite table `blobs(key TEXT PRIMARY KEY, value BLOB)` with key `'state'`) on game boot, before the player leaves the title menu.
   - Clicking **Continue** or selecting a character in `character_selection_node` calls `Game::MaybeLoadCharacter(slot, player)` (`CWOffset(0x9BB20)`), hides the menu node, and drops the player directly into the already-loaded `world` without reopening `world.db`.
2. **Menu Visibility Nodes (`cube::GUI` at `game + 0x118`)**:
   - `+0x00`: `startmenu_node`
   - `+0x18`: `character_selection_node`
   - `+0x58`: `character_creation_node`
   - `+0x80`: `world_selection_node` (unused Alpha leftover)
   - `+0xE8`: `world_creation_node` (unused Alpha leftover)
   - `game + 0x2264`: `int current_character_slot`
   - `game + 0x206C`: `int seed`
   - `game + 0x1D68`: `char shutdown` (setting `1` performs a clean game exit flushing SQLite)
   - `Game::GoToStartMenu()` at `CWOffset(0x9FDF0)`
3. **Existing World Registry Format (`scripts/SetupGUI.ps1`)**:
   - File: `<GameDir>\Save\ThaiRPG_Worlds\worlds.json` (UTF-8 without BOM)
   - Stored DB files: `<GameDir>\Save\ThaiRPG_Worlds\<id>.db` (inactive worlds); active world lives at `<GameDir>\Save\world.db`.
   - JSON schema:
     ```json
     {
       "activeId": "world_default",
       "worlds": [
         {
           "id": "world_default",
           "name": "โลกหลัก (โลกเดิม)",
           "seed": 0,
           "enableWorldGen": false,
           "noOcean": false,
           "unrestrictedSpawn": false,
           "autoRandomSeed": false,
           "biomeMode": 0,
           "terrainScalePct": 100,
           "extraMobSpawns": 0,
           "createdAt": "2026-12-24 13:00",
           "lastPlayed": "2026-12-24 13:00"
         }
       ]
     }
     ```
4. **Build & Test Toolchain (`dev/ThaiRPG32/build_alpha.bat`)**:
   - Compiles `src/LevelPoints.c` + `src/Overlay.cpp` into `LevelPoints.dll` (MSVC `/MT` or LLVM-MinGW clang) with only `user32`, `gdi32`, `d3d11`, `d3dcompiler` (+ `kernel32`).
   - Has headless unit test harness (`test.c`) and GDI preview renderer (`render_previews.c`).

---

## 4. Approaches Considered

### Approach 1 (Selected): In-Game Alpha UI World Selection + Safe Auto-Swap & Auto-Resume Relaunch
- **How it works**:
  - Full World Selection & World Creation UI rendered inside the game via `LevelPoints.dll` D3D11 overlay right after character selection (or **Continue**).
  - Entering the **currently active world** closes the overlay and enters gameplay immediately (**0s**).
  - Entering a **different or newly created world** writes a one-shot pending-enter record (`[WorldSelect]` in `Mods/LevelPoints.ini`), spawns a lightweight detached swap helper that waits for `cubeworld.exe` to exit cleanly, sets `game->shutdown = 1` so SQLite flushes `Save/world.db` cleanly, swaps `Save/world.db` ↔ `Save/ThaiRPG_Worlds/<id>.db`, syncs `[WorldGen]` in `LevelPoints.ini`, and relaunches `cubeworld.exe`. On the next boot, `LevelPoints.dll` detects the valid pending-enter record and automatically loads the selected character into the newly active world (skipping the world-select prompt for that boot).
- **Trade-offs**:
  - *Pros*: 100% save-safe (`world.db` flushed cleanly before moving), zero stale zones/map tiles, zero 8-thread race conditions, works cleanly with `Setup-ThaiRPG.bat`.
  - *Cons*: Switching to a *different* world restarts `cubeworld.exe` (~3–5s) and triggers CubeModLoader's startup confirmation popups once per world switch.

### Approach 2 (Deferred): True In-Memory Hot-Swap of `cube::World` / `Host` / `WorldMap`
- **How it works**: Reverse-engineer and hook internal teardown/reinit functions for `game->world`, `game->host.world`, `world_db_database`, `worldmap`, and synchronize all 8 background threads to swap SQLite handles and clear zone caches in RAM without restarting.
- **Trade-offs**:
  - *Pros*: Zero restart, no CubeModLoader popup.
  - *Cons*: Undocumented in CWSDK 7.3; high crash/deadlock and save-corruption risk; requires a major reverse-engineering spike first.
- **Why Approach 1 was chosen**: User selected Approach 1 prioritizing seamless in-game UI aesthetics and save reliability. Moreover, Approach 1's entire UI, `worlds.json` engine, and menu-interception layer are cleanly separated from the switch backend, so Approach 2 could replace only the swap backend in the future if ever desired.

---

## 5. User Experience & Visual Design

### 5.1 Seamless Alpha-UI Aesthetic
- **Positioning**: Centered horizontally and vertically over the live 3D Cube World menu backdrop (unlike in-game `[P]/[L]/[U]/[O]` which left-dock at `x = 28` to keep the player visible on the right). `Overlay.cpp` will support a centered modal mode (`hud = -1`, or dedicated `centered` flag).
- **Backdrop Integration**: Subtle dark vignette/frame drop shadow around the two-column Alpha frame so it floats crisply over the moving 3D voxel landscape without hiding the world behind it.
- **Dimensions**: Total canvas `756 × 616` (matching `[O]` Settings dimensions: left panel `368 × 616`, 12px gap, right panel `376 × 616`), scaled proportionally to viewport by `Overlay.cpp`.
- **Visual Tokens**: Identical to existing `LevelPoints.c` Alpha UI (`CW_GLASS`, `EDGE`, `GOLD`, `MINT`, `CYAN`, `RED`, `alphaFrame`, `alphaTile`, `alphaBtn`, pixel icons from `PixelIcons.h`, `Chakra Petch Bold` font).

### 5.2 Layout & Interactive Controls

**Left Panel — `เลือกโลกผจญภัย` (`368 × 616`):**
1. **Header**: World/globe pixel icon + title `เลือกโลกผจญภัย` + subtitle showing currently selected character summary (e.g. `ตัวละครช่อง #1 • นักรบ Lv.38` or `ตัวละครที่เลือก • เข้าได้ทุกโลก`).
2. **World List Tray**: Displays **5 world cards per page** (with `< หน้า X/Y >` pagination + mouse-wheel scrolling when > 5 worlds):
   - Each card (`340 × 68`) shows:
     - **Line 1**: Star/globe marker + **World Name** (truncated cleanly with ellipsis if long) + badge **`● โหลดอยู่`** (mint) if `id == activeId`.
     - **Line 2**: `Seed: <num|เดิม>` • `<BiomeModeLabel>` • `<lastPlayed>`.
   - Highlighted selection uses gold border + luminous fill; hovered card brightens softly.
   - Double-clicking a world card triggers **`เข้าเล่นโลกนี้`** immediately.
3. **Footer Actions**:
   - Row 1 (3 buttons): **`ย้อนกลับ`** (Esc), **`+ สร้างโลกใหม่`** (toggles right panel to Create Mode), **`ลบโลก`** (disabled when only 1 world exists; first click turns into red **`ยืนยันลบ?`** for 5 seconds or until clicking elsewhere, second click deletes).
   - Row 2 (full-width primary green button):
     - Shows **`▶ เข้าเล่นโลกนี้ (เข้าทันที)`** when selected world is `activeId`.
     - Shows **`▶ สลับและเข้าเล่นโลกนี้`** when selected world is different from `activeId`.

**Right Panel — Mode A: `รายละเอียดโลก` (`376 × 616`, default):**
- Header with biome/map pixel icon + selected world's name.
- Structured detail trays:
  - **ข้อมูลหลัก**: World Name, Seed (`เดิม (ตามเกม)` or numeric), Created / Last Played timestamps, Save status (`มีไฟล์โลกแล้ว (X.X MB)` vs `โลกใหม่ (จะสร้างเมื่อเข้าเกม)`).
  - **ตั้งค่า WorldGen ของโลกนี้**:
    - ปรับแต่งสร้างโลก: เปิด/ปิด
    - โหมดไบโอม + คำอธิบายสั้น (reusing existing biome mode description logic from `[O]`)
    - ปิดมหาสมุทร / จุดเกิดอิสระ / ความสูงภูเขา (`75%–150%`) / ฝูงมอนเพิ่ม (`+0..4`)
  - **หมายเหตุการเข้าเล่น**:
    - Active world: `"โลกนี้โหลดอยู่ในเกมแล้ว — กดเข้าเล่นได้ทันที"` (mint)
    - Different world: `"การสลับไปโลกอื่นจะปิดเกมชั่วคราวเพื่อสลับไฟล์โลกอย่างปลอดภัย แล้วเปิดกลับเข้าตัวละครนี้ให้อัตโนมัติ"` (gold/muted)

**Right Panel — Mode B: `สร้างโลกใหม่` (`376 × 616`, when `+ สร้างโลกใหม่` is clicked):**
- Header: `สร้างโลกใหม่` with mint border accent.
- **Interactive Inputs**:
  1. **ชื่อโลก (Text Box)**: Click to focus (gold border + blinking caret `|`). Supports Thai + English + digits + spaces via `WM_CHAR` (max 32 wide chars), `Backspace`, `Ctrl+V` (optional/nice-to-have), and `Tab` to move focus to Seed box. Placeholder: `"เช่น แดนหิมะนิรันดร์ (เว้นว่าง = ตั้งชื่ออัตโนมัติ)"`.
  2. **World Seed (Numeric Text Box + `สุ่ม Seed` Button)**: Click to focus, accepts digits `0–9` (max 9 digits, `0` = vanilla default) + `Backspace`. Clicking **`สุ่ม Seed`** rolls a fresh 6–8 digit seed immediately (`generateRandomWorldSeed()`). Defaults to a freshly rolled random seed on opening Create Mode!
  3. **โหมดไบโอม**: `<` `>` cycle buttons + mouse wheel across all 5 `WG_BIOME_*` modes, with live 2-line description preview underneath.
  4. **ตัวเลือก WorldGen (2×2 checkboxes + 2 steppers)**:
     - `[✓] เปิดปรับแต่งสร้างโลก` (default ON for new worlds)
     - `[✓] ปิดมหาสมุทร (NoOcean)` (default OFF)
     - `[✓] ปลดล็อกจุดเกิดทุกไบโอม` (default ON when custom biome selected, togglable)
     - `[ ] สุ่ม Seed ทุกเปิดเกม` (default OFF, since each world has its own fixed seed)
     - `ความสูงภูเขา`: `< 75% / 100% / 125% / 150% >` (default `100%`)
     - `ฝูงมอนเพิ่ม/โซน`: `- / +` (`0..4`, default `0`)
- **Footer Actions**:
  - **`ยกเลิก`** (returns Right Panel to Mode A)
  - **`สร้าง & เข้าเล่นเลย`** (creates world in `worlds.json`, selects it, and triggers the switch & auto-enter flow)
  - *(Builder decision: optional secondary button **`สร้างเก็บไว้`** if width permits cleanly, or keep two crisp buttons `ยกเลิก` and `สร้าง & เข้าเล่นเลย` so the footer stays uncluttered.)*

### 5.3 Keyboard Shortcuts on World Selection Screen
- `Up` / `Down`: Move world selection (when not typing in a text box)
- `Enter`:
  - In Mode A: Enter selected world
  - In Mode B: Confirm `สร้าง & เข้าเล่นเลย`
- `Esc`:
  - In Mode B: Exit Create Mode back to Mode A
  - In Mode A: Go Back (`ย้อนกลับ`) to Start Menu / Character Selection
- While a text field is focused (`ชื่อโลก` or `Seed`): `WM_CHAR` inserts characters into the active field, `Backspace` deletes last char, and letter hotkeys (`P/L/U/O/X`) do NOT fire.

---

## 6. System Architecture & Lifecycle

### 6.1 Triggering World Selection After Character Selection (Menu Interception)
We track menu visibility transitions in `tick(Mod *m, BYTE *game)` without hooking fragile internal UI draw loops:

1. **Menu State Tracking**:
   - Track previous frame's menu state: `prevInMenu` and which menu screen was active (`wasStartMenu` via `startmenu_node`, `wasCharSelect` via `character_selection_node`, `wasCharCreate` via `character_creation_node`).
   - Also track `worldSelectConfirmed` (reset to `0` whenever `inMenu` becomes `1`, i.e., whenever the player returns to the Start Menu via `GoToStartMenu()` or boots the game!).
2. **Intercepting Entry (`prevInMenu == 1` → `inMenu == 0`)**:
   - **Case 1 — Pending Auto-Enter (after a world switch relaunch)**:
     - On startup, while `startmenu_node` is visible and `[WorldSelect] PendingEnter=1` (and timestamp is fresh, e.g. within 90 seconds so stale flags never trap the user), `tick()` automatically executes the same sequence as CubeModLoader's `Continue` handler (`current_character_slot = pendingSlot`, `MaybeLoadCharacter(slot, player)`, hide `startmenu_node`, set camera distance `8.0f`, `world->CW_2E0B50()`), clears `PendingEnter`, and sets `worldSelectConfirmed = 1` so the player drops straight into the chosen world & character without seeing the World Selection screen again!
   - **Case 2 — Normal Entry (User clicked `Continue`, chose a character in `Start Game`, or finished creating a new character)**:
     - *(Builder call — confirmed cleanly)*: Trigger `PANEL_WORLDS` for all three entry paths (`wasStartMenu || wasCharSelect || wasCharCreate`) when `inMenu` transitions `1 → 0` and `!worldSelectConfirmed` and `!retouch`. That way a player who just created a brand-new character can immediately pick or create a fresh world for them!
     - Immediately capture the character snapshot (`selectedSlot = *(int*)(game + 0x2264)`, character name/class/level from `p`), call `Game::GoToStartMenu()` (`0x9FDF0`) to pause gameplay cleanly on the live 3D backdrop without monster aggro or HUD clutter, hide `startmenu_buttons_node`, and open centered `PANEL_WORLDS`.
     - **When user clicks `เข้าเล่นโลกนี้` (active world)**:
       - Restore `startmenu_buttons_node` visibility, set `worldSelectConfirmed = 1`, close `PANEL_WORLDS`, restore cursor, and enter the world with the saved `selectedSlot` using the exact 4-line CWSDK sequence (`MaybeLoadCharacter(selectedSlot, player)` → hide `startmenu_node` → set camera distance `8.0f` → `world->CW_2E0B50()`).
     - **When user clicks `ย้อนกลับ` (`Esc`)**:
       - Restore `startmenu_buttons_node` visibility, close `PANEL_WORLDS`, restore cursor. If the user came from `character_selection_node` OR `character_creation_node` (since the new character is already saved in `characters.db`), show `character_selection_node` and hide `startmenu_node`; if they came from `Continue` (`startmenu_node`), keep `startmenu_node` visible.
     - **When user clicks `เข้าเล่นโลกนี้` on a different / newly created world**:
       - Execute Safe Swap & Relaunch (§6.3). Because Cube World saves the newly created character to `Save/characters.db` before leaving `character_creation_node` (and `game->shutdown = 1` flushes cleanly), `PendingSlot` remains valid on relaunch (verified explicitly during testing).
   - **Note on `Retouch` Mode**: When `CubeWorldRetouch.fip` is detected (`retouch == 1`), WorldGen hooks and World Selection interception remain disabled (matching v3.4's `if (retouch) return;` safety rule).

### 6.2 World Registry Engine (`src/WorldSelect.h`)
A self-contained, zero-dependency C header (`src/WorldSelect.h`) included by `LevelPoints.c`:
- **Data structures**:
  - `WorldProfile` struct matching every field in `SetupGUI.ps1`'s `worlds.json`: `id[64]`, `name[64]` (UTF-16), `seed`, `enableWorldGen`, `noOcean`, `unrestrictedSpawn`, `autoRandomSeed`, `biomeMode`, `terrainScalePct`, `extraMobSpawns`, `createdAt[32]`, `lastPlayed[32]`, plus runtime-computed `dbExists`, `dbSizeBytes`.
  - `WorldRegistry` struct: `activeId[64]`, `count` (up to `MAX_WORLDS = 32`), `WorldProfile worlds[32]`.
- **Load & Auto-Bootstrap**:
  - Reads `<GameDir>\Save\ThaiRPG_Worlds\worlds.json` (UTF-8 → UTF-16 via `MultiByteToWideChar`).
  - If `worlds.json` does not exist yet (first time ever), automatically creates `world_default` (`โลกหลัก (โลกเดิม)`) initialized from current `[WorldGen]` in `LevelPoints.ini`, matching `Load-WorldRegistry` in `SetupGUI.ps1` identically!
  - Minimal, rock-solid JSON parser handling UTF-8 strings, `\uXXXX` escapes (including Thai `\u0E00`–`\u0E7F` in case PowerShell/tools emit escaped Unicode), booleans, integers, and unknown extra fields gracefully.
- **Save & Source-of-Truth Synchronization** *(Builder call — settled to prevent silent setting loss)*:
  - Writes UTF-8 (no BOM) pretty-printed JSON atomically (write to `worlds.json.tmp` → `MoveFileExW(..., MOVEFILE_REPLACE_EXISTING)`) so a crash can never truncate `worlds.json`.
  - Generates new world IDs in the same format as `SetupGUI.ps1`: `world_YYYYMMDD_HHMMSS_RRR`.
  - **Live Sync Rule between `Mods/LevelPoints.ini [WorldGen]` and `worlds.json[activeId]`**:
    1. On startup (`init()`), `LevelPoints.ini [WorldGen]` is loaded into `wgCfg` (so any edits made externally in `Setup-ThaiRPG.bat` Tab 2 or manually in the INI are respected), and if `AutoRandomSeed=1` rolls a new seed, the updated `wgCfg` is saved to BOTH `LevelPoints.ini` and `worlds.json[activeId]`.
    2. Whenever the user saves changes in-game via `[O]` Settings (`commitSettings()`), `LevelPoints.dll` writes `wgCfg` to BOTH `LevelPoints.ini [WorldGen]` AND `worlds.json[activeId]` so edits persist when switching away and back.
    3. Before switching away from `activeId` to another world, `worlds.json[activeId]` is synced with current `wgCfg` first, then the target world's profile is written into `LevelPoints.ini [WorldGen]`. Thus `worlds.json` and `LevelPoints.ini` never silently overwrite each other.

### 6.3 Safe Swap & Auto-Relaunch Flow
When switching from `activeId` (`worldA`) to `targetId` (`worldB`, where `worldB != worldA`):
1. **Update Registry & Pending Flag** (while game is still running, before touching `world.db`):
   - Do **NOT** move `Save/world.db` yet (SQLite still holds an open handle inside `cubeworld.exe`).
   - Write `[WorldSelect]` in `Mods/LevelPoints.ini`:
     - `PendingEnter=1`
     - `PendingSlot=<selectedSlot>`
     - `PendingWorldId=<targetId>`
     - `PendingTime=<unix_or_filetime_sec>` (expires after 90s so an aborted launch never auto-enters later)
   - Write target world's `[WorldGen]` settings into `Mods/LevelPoints.ini` (`saveWorldGenConfig`) so the relaunched game boots with the new world's Seed, Biome Mode, NoOcean, UnrestrictedSpawn, Terrain Scale, and Extra Mobs!
   - Update `worlds.json`? Wait: update `activeId` and `lastPlayed` **inside the swapper right after `world.db` is successfully swapped** (atomic consistency: if the user cancels or something fails before swap, `activeId` still accurately matches `Save/world.db`!).
2. **Spawn Detached Swap Helper**:
   - Write a small self-deleting swap script (e.g. `Save\ThaiRPG_Worlds\_swap_world.ps1` invoked via `powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File ...` with `CreateProcessW` + `CREATE_NO_WINDOW | DETACHED_PROCESS`, passing current `PID`, `GameDir`, `OldWorldId`, `TargetWorldId`, `LastPlayed`).
   - Show a brief in-game status message inside the Alpha overlay (`"กำลังสลับไปยังโลก <name>..."`) for 1 frame.
3. **Clean Game Shutdown**:
   - Set `*(BYTE*)(game + 0x1D68) = 1;` (`game->shutdown = 1`). Cube World exits cleanly, flushes and closes `Save/world.db`.
4. **Swap Helper Execution (out-of-process)**:
   - Waits up to 15 seconds for `PID` (`cubeworld.exe`) to exit (`WaitForSingleObject` / `Wait-Process`). If it doesn't exit, aborts cleanly without touching `world.db` and clears `PendingEnter`.
   - Waits 250ms extra and verifies `Save\world.db` is unlocked (retries up to 10×200ms).
   - Moves `Save\world.db` → `Save\ThaiRPG_Worlds\<OldWorldId>.db` (if `Save\world.db` exists).
   - Moves `Save\ThaiRPG_Worlds\<TargetWorldId>.db` → `Save\world.db` (if target `.db` exists; if target is a brand-new world, `Save\world.db` is intentionally absent so Cube World generates a fresh world with the new Seed & WorldGen settings!).
   - Updates `activeId = TargetWorldId` and `lastPlayed` in `Save\ThaiRPG_Worlds\worlds.json`.
   - Launches `cubeworld.exe` with working directory = `<GameDir>` (using `Start-Process` on `cubeworld.exe`, which works under Steam when `steam_appid.txt` is present or via `steam://rungameid/1128000` — **see builder note below**).
   - Removes the temporary `_swap_world.ps1` script.

*Builder Call on Relaunch Method*: Cube World Steam (`steam_api64.dll`) checks Steam on launch; `ModWidget.cpp` in CubeModLoader restarts via direct `cubeworld.exe`, and Steam's `steam://rungameid/1128000` is the safest way when Steam is running (matching `SetupGUI.ps1`'s "เปิดเกมผ่าน Steam" button). The swapper should check if `cubeworld.exe` can launch cleanly via `steam://rungameid/1128000` (with fallback to `cubeworld.exe` if needed) and verify during live testing.

### 6.4 Per-World Zone Danger Ring 0 (`HomeRegion`)
- Update `loadHomeRegion(State *s)` and `saveHomeRegion(const State *s)` in `LevelPoints.c`:
  - Read `activeWorldId` (loaded from `worlds.json` at startup, defaulting to `"world_default"`).
  - Key name in `LevelPoints.ini` under character section `[slotX-classY-HEX]`:
    - If `activeWorldId` is `"world_default"`: keep using key `home` (100% backward compatible with existing v3.4 saves!).
    - For any other world (`world_2026...`): use key `home_<worldId>` (e.g. `home_world_20261224_132500_412`).
  - Result: Existing characters keep their Ring 0 in their original world, and start fresh at Ring 0 in every new world!

### 6.5 Edge Cases & Recovery
- **Brand-new world**: No `<id>.db` exists on disk yet; UI clearly shows `"โลกใหม่ (สร้างเมื่อเข้าเกม)"`. After switching, `Save/world.db` starts absent so Cube World generates a fresh world using the new world's Seed & WorldGen config.
- **Deleting a world**:
  - Disabled if `registry.count <= 1` ("ต้องมีอย่างน้อย 1 โลก").
  - Requires 2-step confirmation click (`ลบโลก` → `ยืนยันลบ?`).
  - Cannot delete the currently loaded `activeId` while it is live-mounted in `Save/world.db`? **Decision**: Disable delete on the currently loaded world with tooltip/note `"สลับไปโลกอื่นก่อนจึงจะลบโลกที่กำลังโหลดอยู่ได้"` — simple, zero risk of deleting an open SQLite handle!
- **Alt-Tab / Focus Loss**: While `PANEL_WORLDS` is open on the menu screen, losing focus (`WM_KILLFOCUS`) must **NOT** dismiss the World Selection screen and drop the user into the menu brokenly (unlike in-game `[P]/[O]`); keep `PANEL_WORLDS` open until the user explicitly chooses a world or clicks `ย้อนกลับ`.
- **Stale `PendingEnter`**: Expire `PendingEnter` after 90 seconds so if the user cancels the CubeModLoader dialog and launches the game hours later, it won't unexpectedly auto-enter.
- **Invalid/Empty Create World Inputs**:
  - Empty world name → auto-generates `"โลกใหม่ #<count+1>"` (matching `SetupGUI.ps1`).
  - Non-digit or overflow Seed → clamped to `0..999999999`.
- **Direct Input Blocking**: When `PANEL_WORLDS` is open, `keys()` and `mouse()` zero out DirectInput buffers (same as other panels) and `WndProc` consumes mouse/keyboard messages so clicks never leak through to Cube World's hidden menu buttons.

---

## 7. What's Left to the Builder

- Exact pixel coordinates of rows/buttons inside the `368×616` + `376×616` panels (consistent with existing `renderSettings` style in `LevelPoints.c`).
- Whether to include a third `"สร้างเก็บไว้"` button in Mode B or keep the clean two-button footer (`ยกเลิก` + `สร้าง & เข้าเล่นเลย`).
- Exact verification of `GoToStartMenu()` + `startmenu_buttons_node` visibility toggle vs. `character_selection_node` return path in live Cube World Steam 1.0.0-1 (and exact relaunch trigger: `steam://rungameid/1128000` vs direct `cubeworld.exe`).
- Updating `dev/ThaiRPG32/test.c` with automated unit tests for `WorldSelect.h` (JSON round-trip with Thai names & `\uXXXX`, auto-bootstrap, world creation, delete guard, per-world `HomeRegion` key resolution, pending-enter expiry).
- Updating `dev/ThaiRPG32/render_previews.c` to render static PNG previews of Mode A (World Selection) and Mode B (Create New World) in `docs/previews/` for visual inspection before shipping.
- Packaging & updating the installed Steam game folder (v3.5) after verification passes.
