# In-Game World Selection & Creation Screen (ThaiRPG v3.5) Implementation Plan

> [!IMPORTANT]
> **เอกสารประวัติศาสตร์ — ถูกแทนที่แล้วโดย ThaiRPG v3.7.2**
> แผนนี้เป็นของ v3.5 และยังเหลือช่องติ๊ก `[ ]` เพราะเป็นบันทึกตอนลงมือทำ ไม่ใช่งานค้างของเวอร์ชันปัจจุบัน
> ของจริงตอนนี้ใช้ `ThaiRPG-Swap.exe` และแยกไฟล์ `Save\ThaiRPG_Worlds\<id>.db` ต่อโลก
> ดูสถานะปัจจุบันที่ [README-TH.md](../../../README-TH.md) และ [docs/next-steps-plan-th.md](../../next-steps-plan-th.md)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add a seamless Cube World Alpha-styled in-game World Selection and inline World Creation screen (`PANEL_WORLDS`) triggered after character selection / Continue / character creation, sharing `Save\ThaiRPG_Worlds\worlds.json` + `<id>.db` with `Setup-ThaiRPG.bat`, with instant entry for the active world and safe auto-swap + auto-resume relaunch for switching to other or newly created worlds.

**Architecture:** Extract all world-registry JSON I/O, pending-enter state, per-world `HomeRegion` keying, and detached swap-helper script generation into a self-contained header `src/WorldSelect.h` included by `src/LevelPoints.c`. Extend `src/Overlay.cpp` with a centered modal viewport mode (`hud == -1`), add `PANEL_WORLDS` rendering and `WM_CHAR`/mouse/keyboard handling in `src/LevelPoints.c`, and intercept menu→gameplay transitions in `tick()` using CWSDK 7.3 offsets (`GoToStartMenu`, `MaybeLoadCharacter`, `CW_2E0B50`, `game->shutdown`).

**Tech Stack:** C (MSVC `/MT` or LLVM-MinGW clang), C++ (`Overlay.cpp`, Direct3D 11), Win32 GDI/Unicode (`WM_CHAR`, `WritePrivateProfileStringW`, `CreateProcessW`), PowerShell 5.1 (detached swapper script & `SetupGUI.ps1` compatibility).

**Spec:** [2026-12-24-ingame-world-selection-design.md](file:///d:/Project/CubeWorld-Thai-Mod/CubeWorld-Thai-Mod/docs/superpowers/specs/2026-12-24-ingame-world-selection-design.md)

## Global Constraints

- Target binary: Cube World Steam `1.0.0-1` on CubeModLoader `7.3` (must remain fully compatible with Retouch mode: disable World Selection interception when `retouch == 1`).
- Zero new external DLL dependencies: link only against `user32`, `gdi32`, `d3d11`, `d3dcompiler`, and `kernel32` (static `/MT` / `-static-libgcc`).
- 100% file compatibility with `scripts/SetupGUI.ps1`: UTF-8 (no BOM) `Save\ThaiRPG_Worlds\worlds.json` with identical field names (`activeId`, `worlds[]`: `id`, `name`, `seed`, `enableWorldGen`, `noOcean`, `unrestrictedSpawn`, `autoRandomSeed`, `biomeMode`, `terrainScalePct`, `extraMobSpawns`, `createdAt`, `lastPlayed`) and `<id>.db` storage.
- Never move or delete `Save\world.db` while `cubeworld.exe` holds an open SQLite handle; all file swaps execute out-of-process after `game->shutdown = 1` exits cleanly.
- Visual style must match existing `LevelPoints.c` Alpha UI (`CW_GLASS`, `alphaFrame`, `alphaTile`, `alphaBtn`, `PixelIcons.h`, `Chakra Petch Bold`), centered over the live 3D menu background with zero Windows dialog boxes.
- Repository is not a git repo (no `.git` directory), so tasks end with build + test verification instead of `git commit`.

## Review Focus

1. **Thai UTF-8 & `\uXXXX` JSON round-trip with special characters**: `worlds.json` may contain raw UTF-8 Thai names, PowerShell `\uXXXX`-escaped Thai sequences, quotes (`"`), or backslashes (`\`); loading and saving must preserve names intact without truncation or corruption. *(Pinned in Task 1 tests)*
2. **Stale or out-of-range `PendingEnter` recovery**: A `PendingEnter=1` entry older than 90 seconds (e.g., user closed CubeModLoader prompt and launched hours later) or with an invalid `PendingSlot` must expire and clear cleanly without trapping the user or crashing. *(Pinned in Task 1 & Task 4 tests)*
3. **Brand-new world & interrupted swap safety**: Switching to a new world with no `<id>.db` yet must move the old `Save\world.db` away and leave `Save\world.db` absent so the game generates a fresh world; if `cubeworld.exe` fails to exit, the swapper must abort without mutating `worlds.json` or `.db` files. *(Pinned in Task 1 tests)*
4. **Live text input edge cases & focus protection**: Typing Thai/English into `ชื่อโลก` (max 32 chars, empty fallback `"โลกใหม่ #N"`), typing digits/overflow into `Seed` (max 9 digits, clamped `0..999999999`), pressing `P/L/U/O/X` while typing (must NOT trigger in-game panels), and Alt-Tabbing (`WM_KILLFOCUS`) while `PANEL_WORLDS` is open (must NOT dismiss the modal). *(Pinned in Task 3 tests)*
5. **Per-world `HomeRegion` backward compatibility & live `[O]` / `AutoRandomSeed` sync**: `world_default` must continue reading/writing INI key `home`, custom worlds must use `home_<worldId>`, and edits in `[O]` (`commitSettings`) or `AutoRandomSeed` rolls in `init()` must sync back to `worlds.json[activeId]`. *(Pinned in Task 1 tests)*

---

## File Structure Map

| File | Action | Responsibility |
|------|--------|----------------|
| `src/WorldSelect.h` | Create | `WorldProfile`, `WorldRegistry`, `PendingWorldEnter`; UTF-8/UTF-16 JSON parser (with `\uXXXX`) & atomic writer; auto-bootstrap; create/delete/sync helpers; per-world `HomeRegion` key helper; detached PowerShell swapper script generator. |
| `src/Overlay.cpp` | Modify | Support centered modal placement (`hud == -1`) with cursor rendering in `paintOverlay()`. |
| `src/LevelPoints.c` | Modify | Include `WorldSelect.h`; add `PANEL_WORLDS`, `WorldSelectUI`, Alpha UI rendering (`renderWorldSelect`), hit-testing (`hitWorldSelect`), `WM_CHAR`/keyboard/mouse interaction, menu transition interception in `tick()`, `present()` menu-mode rendering, per-world `HomeRegion`, and `[O]`/`init()` write-back. |
| `dev/ThaiRPG32/test.c` | Modify | Headless unit tests covering Tasks 1, 3, and 4 (including all 5 Review Focus cases). |
| `dev/ThaiRPG32/render_previews.c` | Modify | Render static PNG previews of `PANEL_WORLDS` Mode A (World Select) and Mode B (Create New World) for visual inspection. |
| `scripts/LevelPoints/LevelPoints.dll` & docs | Modify | Version bump to v3.5, update README/Setup strings, deploy verified DLL to Steam game directory. |

---

### Task 1: World Registry Engine (`src/WorldSelect.h`), Per-World `HomeRegion` & Settings Sync

**Files:**
- Create: `src/WorldSelect.h`
- Modify: `src/LevelPoints.c:878-900`, `src/LevelPoints.c:3470-3510`, `src/LevelPoints.c:4350-4395`
- Test: `dev/ThaiRPG32/test.c`

**Interfaces:**
- Consumes from `WorldGen.h` / `LevelPoints.c`: `WorldGenConfig`, `initWorldGenDefaults()`, `sanitizeTerrainScale()`, `generateRandomWorldSeed()`, `wgCfg`, `file` (INI path), `report()`.
- Produces in `src/WorldSelect.h`:
  - Constants: `WS_MAX_WORLDS = 32`, `WS_NAME_MAX = 32`, `WS_PENDING_TTL_SEC = 90`
  - `typedef struct { char id[64]; wchar_t name[64]; unsigned seed, enableWorldGen, noOcean, unrestrictedSpawn, autoRandomSeed, biomeMode, terrainScalePct, extraMobSpawns; char createdAt[32], lastPlayed[32]; int dbExists; uint64_t dbSizeBytes; } WorldProfile;`
  - `typedef struct { char activeId[64]; int count; WorldProfile worlds[WS_MAX_WORLDS]; } WorldRegistry;`
  - `typedef struct { int active; int slot; char worldId[64]; uint64_t timestampSec; } PendingWorldEnter;`
  - `static void wsInitGameDir(const wchar_t *iniOrExePath);`
  - `static void wsSetGameDir(const wchar_t *gameDir);` (for tests with temp dirs)
  - `static int wsLoadRegistry(WorldRegistry *reg, const WorldGenConfig *fallbackWg);`
  - `static int wsSaveRegistry(const WorldRegistry *reg);`
  - `static int wsFindById(const WorldRegistry *reg, const char *id);`
  - `static void wsProfileToWorldGen(const WorldProfile *p, WorldGenConfig *out);`
  - `static void wsWorldGenToProfile(const WorldGenConfig *wg, WorldProfile *p);`
  - `static int wsSyncActiveWorldGen(WorldRegistry *reg, const WorldGenConfig *wg);`
  - `static int wsCreateWorld(WorldRegistry *reg, const wchar_t *name, const WorldGenConfig *wg, int *outIdx);`
  - `static int wsDeleteWorld(WorldRegistry *reg, int idx);` (rejects if `count <= 1` or `worlds[idx].id == activeId`)
  - `static void wsHomeRegionKey(const char *worldId, wchar_t *outKey, size_t cap);` (`"home"` for `world_default`/empty, `"home_<id>"` otherwise)
  - `static uint64_t wsNowUnixSec(void);`
  - `static int wsSavePendingEnter(const wchar_t *ini, int slot, const char *worldId, uint64_t nowSec);`
  - `static int wsLoadPendingEnter(const wchar_t *ini, uint64_t nowSec, PendingWorldEnter *out);`
  - `static void wsClearPendingEnter(const wchar_t *ini);`
  - `static int wsWriteSwapScript(const wchar_t *scriptPath, DWORD pid, const wchar_t *gameDir, const char *oldId, const char *targetId, const char *lastPlayed, int relaunchSteam);`
  - `static int wsLaunchSwapHelper(const wchar_t *scriptPath);`

- [ ] **Step 1: Write failing unit tests in `dev/ThaiRPG32/test.c` for `WorldSelect.h`, per-world `HomeRegion`, and `[O]` sync**

Add test block `TEST_WORLD_SELECT_CORE` to `dev/ThaiRPG32/test.c` asserting:
1. Auto-bootstrap on an empty temp `GameDir`: `wsLoadRegistry()` creates 1 world (`id == "world_default"`, `name == L"โลกหลัก (โลกเดิม)"`, matching `wgCfg`) and writes `Save\ThaiRPG_Worlds\worlds.json`.
2. Thai UTF-8 + `\uXXXX` + special character (`\"` and `\\`) JSON round-trip: creating a world named `L"แดน\"หิมะ\\เหนือ"` with `seed = 7771234`, `biomeMode = WG_BIOME_FROZEN`, `noOcean = 1`, saving, and reloading preserves exact wide string and all fields; also parsing a hand-crafted PowerShell-style `\u0E42\u0E25\u0E01` JSON string decodes to `L"โลก"`.
3. Empty world name creates `L"โลกใหม่ #2"` (or `#<count+1>`).
4. Delete guard: `wsDeleteWorld` returns `0` when deleting `activeId` or when `count == 1`; returns `1` and removes `<id>.db` when deleting an inactive world.
5. Per-world `HomeRegion`: `wsHomeRegionKey("world_default", ...)` -> `L"home"`, `wsHomeRegionKey("world_2026_1", ...)` -> `L"home_world_2026_1"`; calling `saveHomeRegion`/`loadHomeRegion` across two different `g_activeWorldId` values stores independent home coordinates without overwriting the legacy `home` key.
6. `[O]` Settings write-back: `commitSettings()` updates both `LevelPoints.ini [WorldGen]` and `worlds.json[activeId]`.
7. `PendingEnter` lifecycle: `wsSavePendingEnter(ini, 2, "world_2026_1", 1000)` loads back valid at `nowSec = 1050`, expires (returns `0` and clears INI) at `nowSec = 1100` (>90s), and rejects negative `slot`.
8. `wsWriteSwapScript` writes a valid PowerShell script containing PID wait, `Save\world.db` move to `<oldId>.db`, conditional move of `<targetId>.db` (safe for brand-new world), `worlds.json` `activeId` update, and abort-on-timeout guard.

- [ ] **Step 2: Run build to confirm tests fail before implementation**

Run: `cmd /c dev\ThaiRPG32\build_alpha.bat`
Expected: FAIL (missing `WorldSelect.h` / undefined `wsLoadRegistry` etc.)

- [ ] **Step 3: Implement `src/WorldSelect.h`**

Implement all functions declared in the Interfaces block:
- Keep JSON parsing zero-dependency and tolerant of arbitrary whitespace, key ordering, unknown keys, `\uXXXX` escapes (4 hex digits → UTF-16 code unit), `\"`, `\\`, `\/`, `\n`, `\t`.
- Save JSON as UTF-8 without BOM via temp file `worlds.json.tmp` + `MoveFileExW(..., MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)` and refresh `dbExists` / `dbSizeBytes` via `GetFileAttributesExW` on `Save\world.db` (for `activeId`) or `Save\ThaiRPG_Worlds\<id>.db` (for inactive worlds).
- For `wsWriteSwapScript`, generate UTF-8-with-BOM PowerShell script (so PowerShell 5.1 parses Thai/Unicode paths reliably!) that:
  1. Waits up to 15s for `$pid` to exit (`Get-Process -Id $pid -ErrorAction SilentlyContinue`); if still alive, clears `PendingEnter` in `LevelPoints.ini` and exits without touching `world.db` or `worlds.json`.
  2. Retries up to 10×200ms verifying `Save\world.db` is unlocked (if present).
  3. Moves `Save\world.db` → `Save\ThaiRPG_Worlds\<oldId>.db` (if `world.db` exists and `oldId != targetId`).
  4. Moves `Save\ThaiRPG_Worlds\<targetId>.db` → `Save\world.db` (only if `<targetId>.db` exists; brand-new world intentionally starts without `world.db`).
  5. Updates `activeId` and target's `lastPlayed` in `worlds.json` (UTF-8 no BOM).
  6. Relaunches Cube World (`Start-Process 'steam://rungameid/1128000'` when `relaunchSteam=1`, else `Start-Process -FilePath (Join-Path $gameDir 'cubeworld.exe') -WorkingDirectory $gameDir`) and removes itself.

- [ ] **Step 4: Integrate `WorldSelect.h` into `src/LevelPoints.c`**

- `#include "WorldSelect.h"` right after `#include "WorldGen.h"`.
- Maintain `static char g_activeWorldId[64] = "world_default";` updated from `wsLoadRegistry()` in `init()`.
- Update `loadHomeRegion()` and `saveHomeRegion()` to use `wsHomeRegionKey(g_activeWorldId, keyBuf, 80)`.
- In `init()`: call `wsInitGameDir(file)`, load registry (auto-bootstrapping if needed), set `g_activeWorldId`, and if `AutoRandomSeed` rolls a new seed, call `wsSyncActiveWorldGen()` so `worlds.json[activeId]` stays in sync.
- In `commitSettings()`: after `saveWorldGenConfig(file, &c->wg)` succeeds, call `wsSyncActiveWorldGen()` to write back active world's WorldGen settings to `worlds.json`.

- [ ] **Step 5: Run `build_alpha.bat` to verify Task 1 compiles and passes all tests**

Run: `cmd /c dev\ThaiRPG32\build_alpha.bat`
Expected: PASS (all existing tests + `TEST_WORLD_SELECT_CORE` pass, zero new DLL imports).

---

### Task 2: Centered Modal Overlay (`src/Overlay.cpp`) + Alpha UI World Selection & Create World Renderer

**Files:**
- Modify: `src/Overlay.cpp:95-135`
- Modify: `src/LevelPoints.c` (panel enums, commands, `WorldSelectUI` struct, `panelDims`, `renderWorldSelect`, `hitWorldSelect`, `makeVisualKey`)
- Modify: `dev/ThaiRPG32/render_previews.c`

**Interfaces:**
- Consumes from Task 1: `WorldProfile`, `WorldRegistry`, `WS_MAX_WORLDS`, `WS_NAME_MAX`, `wsFindById()`.
- Produces:
  - `src/Overlay.cpp`: `paintOverlay(..., hud = -1, ...)` centers the panel at `x = floor((desc.Width - w*scale)/2)`, `y = floor((desc.Height - h*scale)/2)` and draws the pixel cursor when `showCursor != 0` (treat `hud <= 0` as panel surface `panelSurf` with cursor support).
  - `src/LevelPoints.c`:
    - `PANEL_WORLDS = 5`, `WW = 756`, `WH = 616`
    - World Select command IDs (`CMD_WS_ROW_BASE = 200` .. `204`, `CMD_WS_PAGE_PREV`, `CMD_WS_PAGE_NEXT`, `CMD_WS_BACK`, `CMD_WS_NEW`, `CMD_WS_DELETE`, `CMD_WS_ENTER`, `CMD_WS_CREATE_NAME`, `CMD_WS_CREATE_SEED`, `CMD_WS_CREATE_RAND`, `CMD_WS_CREATE_ENABLE`, `CMD_WS_CREATE_NOOCEAN`, `CMD_WS_CREATE_SPAWN`, `CMD_WS_CREATE_AUTORND`, `CMD_WS_CREATE_BIOME_PREV`, `CMD_WS_CREATE_BIOME_NEXT`, `CMD_WS_CREATE_TERR_PREV`, `CMD_WS_CREATE_TERR_NEXT`, `CMD_WS_CREATE_MOBS_DEC`, `CMD_WS_CREATE_MOBS_INC`, `CMD_WS_CREATE_CANCEL`, `CMD_WS_CREATE_CONFIRM`)
    - `typedef struct { WorldRegistry reg; int selectedIdx, page, createMode, focusField; /* 0=none, 1=name, 2=seed */ wchar_t newName[40], newSeedStr[16]; WorldGenConfig newWg; int deleteConfirmIdx; ULONGLONG deleteConfirmUntil; int switching; wchar_t statusMsg[96]; wchar_t charSummary[96]; int fromSource; /* 0=startmenu, 1=charselect, 2=charcreate */ int selectedSlot; } WorldSelectUI;`
    - `static void renderWorldSelect(HDC d, const Panel *p);`
    - `static int hitWorldSelect(int x, int y, const WorldSelectUI *ws);`

- [ ] **Step 1: Update `src/Overlay.cpp` to support centered modal panel (`hud == -1`)**

In `paintOverlay()`:
- Map `Surface &surf = (hud >= 3) ? bossSurf : ((hud > 0) ? hudSurf : panelSurf);`
- When `hud == -1`: set `x = (float)(int)((desc.Width - w * scale) / 2.f); y = (float)(int)((desc.Height - h * scale) / 2.f);`
- Draw pixel cursor when `hud <= 0 && showCursor && gpu.cursorView`.

- [ ] **Step 2: Add `PANEL_WORLDS` data structures, hit-testing, and Alpha UI renderer in `src/LevelPoints.c`**

- Add `WorldSelectUI ws;` to `Panel` and include relevant world-select fields (selected index, page, createMode, focusField, caret blink bit, name/seed hash, deleteConfirmIdx, statusMsg, world count/activeId) in `VisualKey` so the bitmap re-renders cleanly on every keystroke/hover/blink without unnecessary GPU uploads when static.
- Implement `renderWorldSelect(HDC d, const Panel *p)` matching `renderSettings` aesthetics (`756×616`: left `368×616`, right `376×616` at `x = 380`):
  - **Left Panel**: Header with `IC_RACE`/`IC_GOLD` pixel icon + `เลือกโลกผจญภัย` + `ws->charSummary`; 5 world cards (`340×68` each, 6px spacing) showing active mint badge `● โหลดอยู่`, world name, Seed, biome mode label, and lastPlayed; pagination bar `< หน้า X/Y >`; footer row 1 (`ย้อนกลับ`, `+ สร้างโลกใหม่`, `ลบโลก` / red `ยืนยันลบ?`) and full-width primary green button (`▶ เข้าเล่นโลกนี้ (เข้าทันที)` vs `▶ สลับและเข้าเล่นโลกนี้`).
  - **Right Panel Mode A (`!ws->createMode`)**: Selected world's full details (Name, Seed, Created/LastPlayed, DB size or `"โลกใหม่ (สร้างเมื่อเข้าเกม)"`), WorldGen summary tray, biome mode description, and switch-behavior note (or live `"กำลังสลับไปยังโลก..."` banner when `ws->switching`).
  - **Right Panel Mode B (`ws->createMode`)**: `สร้างโลกใหม่` mint-bordered frame with clickable `ชื่อโลก` input box (gold border + blinking `|` caret when `focusField == 1`, muted placeholder when empty), clickable `World Seed` box + `สุ่ม Seed` button, `< โหมดไบโอม >` selector with 2-line description, 2×2 WorldGen checkboxes, `< ความสูงภูเขา >`, `- ฝูงมอนเพิ่ม +`, and footer buttons (`ยกเลิก`, `สร้าง & เข้าเล่นเลย`).
- Implement `hitWorldSelect(int x, int y, const WorldSelectUI *ws)` matching every rendered card, button, and input box pixel-for-pixel.
- Update `panelDims()` for `PANEL_WORLDS` (`*pw = WW; *ph = WH;`) and `panelHit()` to pass `&ui.ws`.

- [ ] **Step 3: Add preview rendering for Mode A & Mode B in `dev/ThaiRPG32/render_previews.c`**

Generate `ingame_world_select.bmp` (Mode A with 3 sample Thai worlds, one active) and `ingame_world_create.bmp` (Mode B with Thai name typed and Seed focused), convert BMPs to PNGs in `docs/previews/`, and visually inspect both PNGs via `read_file` to verify alignment, readability, zero overlapping text, and seamless Alpha UI aesthetics.

- [ ] **Step 4: Build & render previews**

Run: `cmd /c dev\ThaiRPG32\build_alpha.bat` + run `dev\ThaiRPG32\render_previews.exe mod\fonts\ChakraPetch-Bold.ttf docs\previews` + convert `.bmp` to `.png`.
Expected: Clean compile, all tests pass, and both `docs/previews/ingame_world_select.png` and `docs/previews/ingame_world_create.png` look crisp and balanced with zero clipped Thai vowels or overlapping controls.

---

### Task 3: Interactive Input (`WM_CHAR`, Keyboard, Mouse, Double-Click, Delete Guard) & Menu-Mode `present()`

**Files:**
- Modify: `src/LevelPoints.c` (`present()`, `window()`, `openWorldSelect()`, `applyWorldSelectCmd()`, `handleWorldSelectChar()`, `handleWorldSelectKey()`)
- Test: `dev/ThaiRPG32/test.c`

**Interfaces:**
- Consumes from Task 1 & 2: `WorldSelectUI`, `PANEL_WORLDS`, `CMD_WS_*`, `wsLoadRegistry`, `wsCreateWorld`, `wsDeleteWorld`, `hitWorldSelect`, `renderWorldSelect`.
- Produces in `src/LevelPoints.c`:
  - `static void initWorldSelectUI(WorldSelectUI *ws, int slot, int fromSource, const wchar_t *charSummary);`
  - `static int handleWorldSelectChar(WorldSelectUI *ws, wchar_t ch);`
  - `static int handleWorldSelectKey(WorldSelectUI *ws, WPARAM vk);` (returns action code: `WS_ACT_NONE=0`, `WS_ACT_BACK=1`, `WS_ACT_ENTER=2`)
  - `static int applyWorldSelectCmd(WorldSelectUI *ws, int cmd, ULONGLONG nowMs);` (returns `WS_ACT_*`)

- [ ] **Step 1: Write failing unit tests in `dev/ThaiRPG32/test.c` for World Select input & interactions**

Add `TEST_WORLD_SELECT_UI_INPUT` asserting:
1. `handleWorldSelectChar` on `focusField == 1` appends Thai (`L'แ'`, `L'ด'`, `L'น'`) and English chars up to `WS_NAME_MAX` (32), ignores control chars `< 0x20` except `VK_BACK` (`\b`), and `VK_BACK` deletes the last character cleanly.
2. `handleWorldSelectChar` on `focusField == 2` accepts only `'0'..'9'`, ignores letters (`'a'`, `L'ก'`), caps length at 9 digits, and parses into `newWg.worldSeed` (empty string -> `0`).
3. Clicking `+ สร้างโลกใหม่` (`CMD_WS_NEW`) opens Mode B with `createMode == 1`, `focusField == 1`, `newWg.enableWorldGen == 1`, and a freshly rolled non-zero `newWg.worldSeed`.
4. Typing `P`, `L`, `U`, `O`, `X` while `opened == PANEL_WORLDS` does NOT switch panels or close `PANEL_WORLDS`.
5. `WM_KILLFOCUS` while `opened == PANEL_WORLDS` keeps `opened == PANEL_WORLDS` (does NOT dismiss modal).
6. 2-step delete: clicking `CMD_WS_DELETE` on an inactive world arms `deleteConfirmIdx` (does not delete yet); clicking `CMD_WS_DELETE` again within 5000ms deletes the world and removes it from `ws.reg`; clicking on the active world refuses and sets a Thai warning in `ws.statusMsg`.
7. Hit-test consistency: clicking coordinates of row 0, `+ สร้างโลกใหม่`, `เข้าเล่นโลกนี้`, and Mode B `ชื่อโลก` / `สุ่ม Seed` / `สร้าง & เข้าเล่นเลย` return the exact expected `CMD_WS_*` IDs.

- [ ] **Step 2: Run build to confirm new tests fail**

Run: `cmd /c dev\ThaiRPG32\build_alpha.bat`
Expected: FAIL (undefined `initWorldSelectUI` / `handleWorldSelectChar` etc.)

- [ ] **Step 3: Implement input handlers, `window()` routing, and `present()` menu rendering in `src/LevelPoints.c`**

- In `window()`:
  - Record `if (h) owner = h;` early so `PANEL_WORLDS` opened from `tick()` always has a valid `HWND`.
  - When `opened == PANEL_WORLDS`:
    - Ignore `WM_KILLFOCUS` / `WM_ACTIVATEAPP` auto-close (only clear held mouse binds, do NOT clear `opened`).
    - Handle `WM_CHAR`: call `handleWorldSelectChar(&ui.ws, (wchar_t)key)` and return `1`.
    - Handle `WM_LBUTTONDOWN` & `WM_LBUTTONDBLCLK`: route clicks via `hitWorldSelect()` → `applyWorldSelectCmd()`; double-clicking a world card triggers `WS_ACT_ENTER`.
    - Handle `WM_MOUSEWHEEL`: scroll/paginate world list (Mode A) or cycle hovered Biome/Terrain/Mobs controls (Mode B).
    - Handle `WM_KEYDOWN`: route `VK_TAB`, `VK_UP`, `VK_DOWN`, `VK_RETURN`, `VK_ESCAPE` via `handleWorldSelectKey()`; consume all keys (`return 1`) so nothing leaks to Cube World's menu!
- In `present()`:
  - Change guard `if (broken || (!inWorld && opened != PANEL_WORLDS)) return;`
  - When `curMode == PANEL_WORLDS`: do NOT close on `GetForegroundWindow() != owner` (just skip hover updates while unfocused); render via `renderWorldSelect(d, &copy)` and call `paintOverlay(swap, pixels, pw, ph, -1, dirty, drawPixelCursor, ...)`.

- [ ] **Step 4: Run `build_alpha.bat` to verify Task 3 passes**

Run: `cmd /c dev\ThaiRPG32\build_alpha.bat`
Expected: PASS (all tests including `TEST_WORLD_SELECT_UI_INPUT` pass).

---

### Task 4: Menu / Character-Select Interception, Resume/Back Routing, and Safe Swap & Auto-Relaunch

**Files:**
- Modify: `src/LevelPoints.c` (`tick()`, CWSDK menu helpers, `executeWorldSelectAction()`, `init()`)
- Test: `dev/ThaiRPG32/test.c`

**Interfaces:**
- Consumes from Tasks 1–3: `WorldSelectUI`, `PendingWorldEnter`, `wsLoadPendingEnter`, `wsSavePendingEnter`, `wsClearPendingEnter`, `wsSyncActiveWorldGen`, `wsWriteSwapScript`, `wsLaunchSwapHelper`, `initWorldSelectUI`, `WS_ACT_*`.
- Produces in `src/LevelPoints.c`:
  - `static void setNodeVisible(BYTE *node, int vis);` (writes `data[frame] = vis ? 1 : 0` safely under `__try`)
  - `static void enterWorldWithSlot(BYTE *game, int slot);` (calls `MaybeLoadCharacter`, hides `startmenu_node`, sets camera distance `8.0f`, calls `world->CW_2E0B50()`)
  - `static volatile LONG g_wsPendingAction;` (`WS_ACT_NONE`, `WS_ACT_BACK`, `WS_ACT_ENTER`) executed safely on the game tick thread (`tick()`), where `BYTE *game` is valid!
  - Menu state machine in `tick(Mod *m, BYTE *game)` handling:
    1. Startup `PendingEnter` auto-resume on `startmenu_node`
    2. Entry interception (`prevInMenu == 1 && inMenu == 0 && !worldSelectConfirmed && !retouch`) from `startmenu_node`, `character_selection_node`, or `character_creation_node`
    3. Executing queued `WS_ACT_BACK` (restoring `startmenu_buttons_node`, returning to `character_selection_node` if `fromSource != 0` else `startmenu_node`)
    4. Executing queued `WS_ACT_ENTER`:
       - Same world (`target.id == g_activeWorldId`): restore `startmenu_buttons_node`, update `lastPlayed`, set `worldSelectConfirmed = 1`, close `PANEL_WORLDS`, call `enterWorldWithSlot(game, selectedSlot)`.
       - Different / newly created world: sync `worlds.json[g_activeWorldId]` with current `wgCfg`, write target world's `[WorldGen]` to `LevelPoints.ini`, write `[WorldSelect] PendingEnter=1`, write & launch detached `_swap_world.ps1`, set `*(BYTE*)(game + 0x1D68) = 1` (`game->shutdown = 1`).

- [ ] **Step 1: Write failing unit tests in `dev/ThaiRPG32/test.c` for Menu Interception & Action Routing**

Add `TEST_WORLD_SELECT_FLOW` asserting (using mock `game`, `startmenu_node`, `startmenu_buttons_node`, `character_selection_node`, `character_creation_node` buffers with display frames):
1. Transition `startmenu_node` visible → hidden sets `opened == PANEL_WORLDS`, captures `fromSource == 0` and `selectedSlot == *(int*)(game + 0x2264)`, hides `startmenu_buttons_node`.
2. Transition `character_selection_node` visible → hidden sets `opened == PANEL_WORLDS`, captures `fromSource == 1`; triggering `WS_ACT_BACK` restores `startmenu_buttons_node`, shows `character_selection_node`, hides `startmenu_node`, and closes `PANEL_WORLDS`.
3. Transition `character_creation_node` visible → hidden captures `fromSource == 2`; triggering `WS_ACT_BACK` routes back to `character_selection_node` (not `character_creation_node`).
4. Triggering `WS_ACT_ENTER` on the active world sets `worldSelectConfirmed == 1`, closes `PANEL_WORLDS`, and subsequent ticks in-world do NOT re-open `PANEL_WORLDS` until `inMenu` becomes `1` again.
5. In `retouch == 1` mode, `inMenu: 1 → 0` NEVER opens `PANEL_WORLDS`.
6. When `PendingEnter` is active and fresh on startup while `startmenu_node` is visible, `tick()` consumes and clears `PendingEnter` from INI and sets `worldSelectConfirmed == 1`.

- [ ] **Step 2: Run build to confirm tests fail**

Run: `cmd /c dev\ThaiRPG32\build_alpha.bat`
Expected: FAIL (missing `g_wsPendingAction` / flow logic).

- [ ] **Step 3: Implement menu interception & action execution in `src/LevelPoints.c`**

- Guard raw game-engine function calls (`GoToStartMenu` at `0x9FDF0`, `MaybeLoadCharacter` at `0x9BB20`, `CW_2E0B50` at `0x2E0B50`) with `if (g_isGameExe && g_gameBase)` so headless `test.exe` exercises the exact state machine without calling unmapped game code!
- Keep all CWSDK node/game mutations strictly on the `tick()` thread (`window()` only sets `g_wsPendingAction` under `panelLock`), avoiding cross-thread races with Cube World's UI thread.
- Capture a readable character summary before calling `GoToStartMenu()` (e.g., `ช่อง #N • <className> Lv.<level>`).
- For `WS_ACT_ENTER` on a different world: set `ui.ws.switching = 1`, set `ui.ws.statusMsg`, perform INI writes + script creation + `wsLaunchSwapHelper`, then on the next tick (or immediately after helper spawn succeeds) set `*(BYTE*)(game + 0x1D68) = 1`. If `wsLaunchSwapHelper` fails, clear `PendingEnter`, clear `switching`, and display an error message inside `PANEL_WORLDS` without shutting down the game!

- [ ] **Step 4: Run `build_alpha.bat` to verify Task 4 passes**

Run: `cmd /c dev\ThaiRPG32\build_alpha.bat`
Expected: PASS (all existing + new unit tests pass).

---

### Task 5: Version Bump (v3.5), Full Verification, Previews & Steam Deployment

**Files:**
- Modify: `src/LevelPoints.c` (version string `3.4` → `3.5`), `scripts/LevelPoints/README-TH.txt`, `scripts/LevelPoints/Setup.ps1`, `scripts/SetupGUI.ps1`, `README-TH.md`
- Update: `scripts/LevelPoints/LevelPoints.dll`, `C:\Program Files (x86)\Steam\steamapps\common\Cube World\Mods\LevelPoints.dll`

**Interfaces:**
- Consumes: Final compiled `dev/ThaiRPG32/LevelPoints.dll` and `docs/previews/ingame_world_select.png` + `docs/previews/ingame_world_create.png`.

- [ ] **Step 1: Bump version strings to `v3.5` and document In-Game World Selection**

Update version banners (`3.4` → `3.5`) and feature summaries in `src/LevelPoints.c`, `scripts/SetupGUI.ps1`, `scripts/LevelPoints/Setup.ps1`, `scripts/LevelPoints/README-TH.txt`, and `README-TH.md`.

- [ ] **Step 2: Full build, unit test suite, `SetupGUI.ps1 -SelfTest`, and preview verification**

Run:
1. `cmd /c dev\ThaiRPG32\build_alpha.bat` → Expected: exit 0, all `PASS` lines printed, imports show ONLY `KERNEL32`, `USER32`, `GDI32`, `d3d11`, `D3DCOMPILER_47`.
2. `powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts\SetupGUI.ps1 -SelfTest` → Expected: `SELFTEST_PASS`.
3. Render & inspect `docs/previews/ingame_world_select.png` and `docs/previews/ingame_world_create.png` via `read_file` to verify final v3.5 visuals.

- [ ] **Step 3: Copy `dev\ThaiRPG32\LevelPoints.dll` to `scripts\LevelPoints\LevelPoints.dll` and deploy to Steam Cube World folder**

Verify `cubeworld.exe` is not running, back up existing `Mods\LevelPoints.dll` to `LevelPoints.dll.bak`, copy the new v3.5 `LevelPoints.dll`, and verify SHA-256 matches `dev\ThaiRPG32\LevelPoints.dll`.
