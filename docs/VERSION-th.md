# ThaiRPG Overhaul v3.9

อัปเดต: 26 ธ.ค. 2026

โปรเจกต์นี้อยู่ที่ **ThaiRPG Overhaul v3.9** (แท็กปิดเฟส `v3.9.0.2`) สำหรับ Cube World Steam 1.0.0-1 บน CubeModLoader 7.3

## เลขเวอร์ชันที่ใช้ตอนนี้

| ส่วน | เวอร์ชัน | เวอร์ชันไฟล์ PE (`VS_VERSION_INFO`) |
|---|---|---|
| ThaiRPG Overhaul (`LevelPoints.dll`) | **v3.9** | `3.9.0.0` |
| คู่มือและการ์ดไอเทม (`ItemDetails.dll`) | **v1.7** | `1.7.0.0` |
| ม็อดภาษาไทย (`ThaiMod.dll`) | v3.9.12 | — |
| CubeModLoader | 7.3 Silent | — |
| เกมที่รองรับ | Cube World Steam 1.0.0-1 | — |

ล็อกในเกมจะขึ้น `ThaiRPG 3.9` (`Mods\LevelPoints.log`) และ `ItemDetails 1.7` (`Mods\ItemDetails\items.log`) ส่วนหน้าตั้งค่า `[O]` จะขึ้น `ตั้งค่า ThaiRPG • v3.9`

## ไฟล์ที่ติดตั้งอยู่

| ไฟล์ | ขนาด | SHA-256 |
|---|---|---|
| `LevelPoints.dll` | 519,680 B | `25D260832B684570D35460DF228B06BE982264053833D880DBC3B1915C647087` |
| `ItemDetails.dll` | 188,928 B | `21E1128D841236525E22D3C814BA2C6447C10AADF841633A7F1A5A56421BB817` |
| `ThaiMod.dll` | 84,480 B | `A0C0C88264654E2664C6C3CE6E33022EB313DE149BB7D2264DD566ABF16DDEF2` |
| `dict_en.xml` | 309,891 B | `379CD56E0F10C5A9F2CD6E53869FD9A6C50DC71AEA8B8F95CD1A59F78373AD18` |
| `ThaiRPG-Swap.exe` ใน `scripts\LevelPoints\` และ Steam `Mods\` | 177,152 B | `26919E10DABC74E1E44C4411C84EE1CF54BB3148FA7DC670D22980C66281D200` |
| Silent `CubeModLoader.fip` | 145,408 B | `99C87AF89D1E27ED4FBC881105F4E60111FB2589549CD3097F290A297765A2AD` |

- `LevelPoints.dll` ตรงกันทั้ง `dev\ThaiRPG32\nova\`, `scripts\LevelPoints\`, และ Steam `Mods\`
- `ItemDetails.dll` ตรงกันทั้ง `mod\Mods\` และ Steam `Mods\`
- ผลทดสอบชุดอัตโนมัติ: **44/44 ผ่าน** (รวมเทส Inventory, North-Up Minimap, Fire Nova + Spell Power scaling/cache, Host Player Survival และ E-key WM/DI diagnostics) + `testItem.exe` (`frame.cpp`) **ผ่านทั้งหมด**
- `SetupGUI.ps1 -SelfTest`: **ผ่าน**

## สิ่งที่เพิ่มและปรับปรุงใน v3.9

- **Opt-In WorldGen รายฟีเจอร์ (`Phase 0.2`):** โลกวานิลลา (`EnableWorldGen=0`) จะไม่ติดตั้ง Hook `0x2B9080` (ไบโอม), `0x35EA0` (ความสูง), `0x2D1291` (จุดเกิด) และไม่เขียนทับ `seeded_rand_buf` หรือ `seed` ในหน่วยความจำเลย โดยจะเปิดใช้เฉพาะตัวที่โลกนั้นตั้งค่าไว้แบบอัตโนมัติ
- **รวม `VirtualProtect` รายหน้า 4KB & ลบโค้ดเก่า (`Phase 1.2`):** จัดกลุ่ม `VirtualProtect` ของค่า Terrain Noise 163 ค่าเป็นรายหน้า 4KB (เรียก 0 ครั้งเมื่อค่าเป็นวานิลลา และไม่เกิน 6 หน้าเมื่อต้องซ่อม) พร้อมลบโค้ดสร้าง `_swap_world.ps1` เก่าออกจาก `WorldSelect.h`
- **แผนที่ย่อทิศเหนือคงที่ (North-Up Fixed Minimap):** แสดงแผนที่ภูมิประเทศจริงขนาด `400x300` มุมขวาบนแบบล็อกทิศเหนือ (`N/S/W/E`) พร้อมลูกศรหมุนตามทิศผู้เล่น จุดศัตรู/NPC และซ่อนอัตโนมัติเมื่อเปิดแผนที่โลกใหญ่
- **HUD เลเวลและ EXP ด้านล่างกลางจอแบบ Responsive:** แสดง `LV.X` + EXP เปิดตลอดขณะอยู่ในโลก ปรับสเกลตามความละเอียดหน้าจอจริง พร้อมจัดตำแหน่งแถบ XP และทองของตัวเกมไม่ให้ซ้อนทับ
- **ระบบเติบโตตัวละคร Package B & จำกัดดาวมอนสเตอร์:** โบนัสค่าพลังต้นควบคู่เปอร์เซ็นต์, เส้นโค้งสกิลแบบ Soft-Cap, Milestone สกิลดูดเลือด/คริฟื้นสตามินา, สกิลปลุกพลัง `[X]` สเกลระยะเวลาและคูลดาวน์ตามความชำนาญอาชีพ, ฟื้น HP/MP/Stamina เต็มเมื่อเลเวลอัป, จำกัดระดับมอนเกิดเพิ่ม `1..5` ดาว และป้องกันค่าพลังมอนล้น (`NaN/Inf`)
- **ป้องกันแครชขณะ Hot-Swap โลกในโปรเซส & ยืนยันเสถียรภาพข้าม 3 โลก:** ฮุค `0xE9530` และสั่งพักเธรดสร้างเมช/โซนพื้นหลัง (`0x5514C7`), รักษาผู้เล่น/ตัวแทน GUID เดียวกันฝั่ง host/สัตว์เลี้ยงขณะล้างโซน, เพิ่ม log วินิจฉัยปุ่ม `E` (WM/DI) และ `SetUnhandledExceptionFilter` crash RVA logger — ยืนยันสลับไป-กลับ 3 โลกในเกมจริงพร้อมคุย NPC, เก็บของ (`E`), และต่อสู้โดยไม่แครช
- **Fire Nova (`[V]` สำหรับนักเวท Lv.10+):** ลูกไฟ 8 ทิศผ่าน `World::projectiles` สเกลดาเมจตามเลเวล + พลังเวท (`45 + 4.5 × Lv + 3.5 × Spell Power`) พร้อมแคช `maxHP`/`power`/`magic` ตามตัวละครข้ามการสลับโลกให้นัดแรกหลังสลับโลกแรงเต็มทันที
- **ItemDetails v1.7:** จับชื่อไอเทมแบบมีขอบเขตคำ, กรองเส้นขอบมืดใน `detectTip()` และแยกแถบเลื่อนกระเป๋า/รองรับการ์ดชิดขอบขวา, วาด D3D11 immediate context พร้อมแคช Staging Texture และคู่มือ `[F2]` ครบ 291 รายการ
- **ฝังข้อมูลเวอร์ชันไฟล์ (`VS_VERSION_INFO`):** `LevelPoints.dll` (`3.9.0.0`) และ `ItemDetails.dll` (`1.7.0.0`) แสดงเลขเวอร์ชันและคำอธิบายในหน้าต่าง Properties ของ Windows

## แพ็กเกจแจกใน `dist`

| ไฟล์ | ใช้ทำอะไร |
|---|---|
| `dist\CubeWorld-ThaiRPG-Overhaul-v3.9\` และ `.zip` | ชุดติดตั้งเต็ม: ภาษาไทย + ThaiRPG v3.9 + ItemDetails v1.7 |
| `dist\CubeWorld-ThaiMod-v3.9\` และ `.zip` | ภาษาไทยอย่างเดียว |
| `dist\CubeWorld-LevelPoints-v3.9\` และ `.zip` | ชุด ThaiRPG v3.9 อย่างเดียว |

## เอกสารที่เกี่ยวข้อง

- คู่มือหลัก: [`README-TH.md`](../README-TH.md)
- คู่มือในชุดติดตั้ง: [`scripts/LevelPoints/README-TH.txt`](../scripts/LevelPoints/README-TH.txt)
- แผนงาน: [`docs/next-steps-plan-th.md`](next-steps-plan-th.md)

## ข้อควรระวังเรื่องเซฟ

- ห้ามลบหรือทับ `Save\characters.db`
- ก่อนย้ายหรือรีเซ็ตโลก ต้องสำรอง `Save\world.db`, `Mods\LevelPoints.ini` และ `worlds.json`
- ชุดสำรองก่อนอัปเกรดเป็น v3.9 ถูกเก็บไว้ใน `Mods\ThaiMod_Backup\` เรียบร้อยแล้ว
