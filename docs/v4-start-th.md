# ThaiRPG v4.0 — ไฟล์เริ่มต้นสำหรับแชตใหม่ (Token-Saver Summary)

- **สถานะล่าสุด:** ปิดเฟส **v3.9** (`v3.9.0.2`) ครบแล้ว — เทส **44/44 ผ่าน**, `testItem.exe` ผ่าน, ทดสอบในเกมจริงครบ 3 โลก (`world_default` / `mage` / `GG`) ปุ่ม `E` + สลับโลก + Fire Nova (`[V]`) + ItemDetails v1.7 ผ่านโดยไม่แครช
- **สภาพแวดล้อม:** Windows PowerShell 5.1 • Visual Studio 2022 MSVC x64 • Cube World Steam 1.0.0-1 (`C:\Program Files (x86)\Steam\steamapps\common\Cube World`) • CubeModLoader 7.3 Silent
- **Build & Test:** `.\dev\ThaiRPG32\build_nova.bat` (สร้าง `dev\ThaiRPG32\nova\LevelPoints.dll`, รัน `test.exe` 44/44, ตรวจ exports) • ปิด `cubeworld.exe` และสำรองเซฟก่อนคัดลอก DLL ทุกครั้ง • ห้ามทับ `Save\characters.db`, `world.db`, `LevelPoints.ini`

## แผนที่โมดูล `src/` (แยกจาก `LevelPoints.c` แล้ว — อ่านเฉพาะไฟล์ที่แก้!)

| ไฟล์ | บรรทัด | หน้าที่ |
|---|---:|---|
| `src/LevelPoints.c` | 126 | Entrypoint: `#include "lp/*.h"`, `init()`, `MakeMod()` |
| `src/lp/LpCore.h` | 428 | Enums, `State`/`Panel`, globals, `report()`, queue chat/SFX, `addNativeBuff` |
| `src/lp/LpRpg.h` | 819 | Stats/Skills/Races/Specs, Forge, Quests, INI load/save, XP/Rewards (`Monsters.h`, `WorldGen.h`, `WorldSelect.h`) |
| `src/lp/LpCombat.h` | 704 | `ItemRarity.h`, RegionUnlock, Mob/NPC scanner, `FireNova.h`, Active Skill `[X]`, `/chat`, Mouse binds |
| `src/lp/LpRuntime.h` | 723 | Menu/HUD checks, `NpcQuest.h`, `MiniMap.h`, `tick()`, `onDeath()`, `playerDeath()`, Economy, `bonus()` |
| `src/lp/LpUiCore.h` | 771 | User32 Cursor IAT hooks, GDI/Alpha primitives, TTF loader, hitboxes, shared header/tabs/tooltip |
| `src/lp/LpUiPanels.h` | 1,057 | Panel renderers (`[P]` Status, `[L]` Quests, `[U]` Forge, `[O]` Settings, `/world` WorldSelect) |
| `src/lp/LpHudActions.h` | 751 | Settings/Panel commands, `drawSkillFx`, `drawLevelBar`, `drawBossBar` |
| `src/lp/LpWorldTravel.h` | 1,088 | WorldSelect UI input, `WorldHotSwap.h`, `wsBeginTravel`/`wsEndTravel`/`wsAdvanceTravel`/`processWorldSelectTick` |
| `src/lp/LpInputPresent.h` | 522 | `MiniMapDraw.h`, `present()`, E-key WM/DI diagnostics, `thaiCrashFilter`, `keys()`, `mouse()`, `window()` |

## แผนระบบใหญ่ v4.0+ (เลือกเริ่มได้ทีละ Pillar)

1. **Pillar 0 (ที่เหลือ):** Data Store แยกจาก `LevelPoints.ini` (JSON/SQLite ต่อตัวละคร), Borderless Windowed, Unified Build Script
2. **Pillar 1 — Skill Engine & 8-Spec Mastery:** ขยายจาก `src/FireNova.h` เป็น Action Bar 3–4 ช่อง (`[V]`/`[C]`/`[X]`) ครบ 8 สายอาชีพ + ผังปรับแต่งสกิล + Action Bar HUD
3. **Pillar 2 — Multiverse Realms & Waypoints:** มิติธาตุ / มิติ Rift Ring 3–5+ / เสาวาร์ปข้ามโลกต่อยอดจาก `WorldHotSwap.h` + `WorldGen.h`
4. **Pillar 3 — Endgame Gear & Shared Stash:** คลังเก็บของกลางข้ามโลก, ตำราคราฟต์ถาวร, ฝังรูน/รีโรลในโรงตีเหล็ก `[U]`, เซ็ตโบนัส
5. **Pillar 4 — Alpha Exploration & Pet RPG:** ทักษะผจญภัยติดตัวไร้ล็อกเขต + ร้านร่อน/เรือ + ระบบเลเวลและสายสัตว์เลี้ยง + ช่องตะเกียง
6. **Pillar 5 — Dynamic Events & Multi-Phase Bosses:** กระดานค่าหัว/เควสต่อเนื่อง, ท่าพิเศษบอสผ่าน `World::projectiles`, Blood Moon

> **วิธีเริ่มแชตใหม่แบบประหยัดโทเคน:** แท็กไฟล์นี้แล้วระบุงานเดียวชัดๆ เช่น `@docs/v4-start-th.md โหมดประหยัดโทเคน เริ่มทำ Pillar 1 สกิล [V] ครบ 4 อาชีพ`
