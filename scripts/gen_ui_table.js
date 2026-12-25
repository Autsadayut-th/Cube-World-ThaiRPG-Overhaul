const fs = require('fs');
const path = require('path');

const exePath = 'c:\\Program Files (x86)\\Steam\\steamapps\\common\\Cube World\\cubeworld.exe';
const outPath = 'C:\\Users\\Pc\\.gemini\\antigravity\\scratch\\CubeWorld-Thai-Mod\\mod\\Mods\\ThaiMod\\ui_th.txt';
const buf = fs.readFileSync(exePath);
const RDATA_DELTA = 0x1800; // VA (0x42C000) - RawPtr (0x42A800)

function readWStr(rawOff) {
  let end = rawOff;
  while (end + 1 < buf.length && (buf[end] !== 0 || buf[end + 1] !== 0)) end += 2;
  return buf.slice(rawOff, end).toString('utf16le');
}

// [rawOff, expectedOriginal, thaiTranslation]
const table = [
  // --- Multiplayer Invite ---
  [0x42E748, 'You were invited by ', 'คุณได้รับคำเชิญจาก '],

  // --- Controls / Keybinds ---
  [0x42EBB8, 'Normal Attack', 'โจมตีปกติ'],
  [0x42EBD8, 'Special Attack', 'โจมตีพิเศษ'],
  [0x42EBF8, 'Move Forward', 'เดินหน้า'],
  [0x42EC18, 'Move Backward', 'ถอยหลัง'],
  [0x42EC38, 'Move Left', 'เดินซ้าย'],
  [0x42EC50, 'Move Right', 'เดินขวา'],
  [0x42EC68, 'Jump', 'กระโดด'],
  [0x42EC78, 'Dodge', 'กลิ้งหลบ'],
  [0x42EC88, 'Use/Interact', 'ใช้/โต้ตอบ'],
  [0x42ECA8, 'Lamp', 'ตะเกียง'],
  [0x42ECB8, 'Ultimate Skill', 'สกิลอัลติ'],
  [0x42ECD8, 'Class Skill', 'สกิลอาชีพ'],
  [0x42ECF0, 'Walk', 'เดินช้า'],
  [0x42ED00, 'Call Pet', 'เรียกสัตว์เลี้ยง'],
  [0x42ED18, 'World Map', 'แผนที่โลก'],
  [0x42ED30, 'Use Quick Item', 'ใช้ไอเทมด่วน'],
  [0x42ED50, 'Ring Menu', 'เมนูวงกลม'],
  [0x42ED68, 'Inventory', 'กระเป๋า'],
  [0x42ED80, 'Multiplayer Menu', 'เมนูหลายคน'],
  [0x42EDA8, 'Crafting Menu', 'เมนูคราฟต์'],
  [0x42EDC8, 'System Menu', 'เมนูระบบ'],
  [0x42EDE0, 'Zoom In', 'ซูมเข้า'],
  [0x42EDF0, 'Zoom Out', 'ซูมออก'],
  [0x42EE08, 'Unknown ', 'ไม่ทราบ '],

  // --- Notifications & Prompts ---
  [0x435100, "You don't have any usable items.", 'คุณไม่มีไอเทมที่ใช้ได้'],
  [0x435168, ' XP.', ' XP'],
  [0x435178, 'You gain ', 'คุณได้รับ '],
  [0x4351B8, 'You reached level ', 'คุณเลเวลอัปเป็น '],
  [0x435A38, 'Reserved', 'สงวนไว้'],
  [0x435A50, 'Full', 'เต็ม'],
  [0x435A60, 'Pick up', 'เก็บ'],
  [0x435B50, 'Cancel', 'ยกเลิก'],

  // --- NPC Roles ---
  [0x435BB0, '[Item Vendor]', '[พ่อค้าไอเทม]'],
  [0x435BD0, '[Weapon Vendor]', '[พ่อค้าอาวุธ]'],
  [0x435BF0, ' [Armor Vendor]', ' [พ่อค้าชุดเกราะ]'],
  [0x435C10, '[Analyzer]', '[นักวิเคราะห์]'],
  [0x435C28, '[Innkeeper]', '[เจ้าของโรงเตี๊ยม]'],
  [0x435C40, '[Archaeologist]', '[นักโบราณคดี]'],
  [0x435C60, '[Alchemist]', '[นักเล่นแร่แปรธาตุ]'],
  [0x435C78, '[Smith]', '[ช่างตีเหล็ก]'],
  [0x435C88, '[Carpenter]', '[ช่างไม้]'],
  [0x435CA0, '[Tailor]', '[ช่างตัดเสื้อ]'],
  [0x435CB8, '[Flight Master]', '[ผู้คุมจุดบิน]'],
  [0x435CD8, '[Guild Receptionist]', '[พนักงานกิลด์]'],
  [0x435D08, '[Gem Trader]', '[พ่อค้าอัญมณี]'],
  [0x435D28, '[Shop Supplier]', '[ผู้ส่งสินค้า]'],
  [0x435D48, '[Master Sailor]', '[ปรมาจารย์เดินเรือ]'],
  [0x435D68, '[Master Glider]', '[ปรมาจารย์ร่อนเวหา]'],
  [0x435D88, '[Warrior Master]', '[อาจารย์นักรบ]'],
  [0x435DB0, '[Rogue Master]', '[อาจารย์โจร]'],
  [0x435DD0, '[Ranger Master]', '[อาจารย์นักธนู]'],
  [0x435DF0, '[Mage Master]', '[อาจารย์นักเวท]'],

  // --- Status / Artifact Tooltips / Class Labels ---
  [0x435E10, 'LV ', 'เลเวล '],
  [0x435E18, 'Possessed ', 'ถูกสิง '],
  [0x435E40, 'Increases hang gliding speed.', 'เพิ่มความเร็วการร่อน'],
  [0x435E80, 'You can climb faster.', 'ปีนเร็วขึ้น'],
  [0x435EB0, 'Increases sailing speed.', 'เพิ่มความเร็วเดินเรือ'],
  [0x435EE8, 'Increases swimming speed.', 'เพิ่มความเร็วว่ายน้ำ'],
  [0x435F20, 'You consume less stamina when diving.', 'ใช้พลังกายน้อยลงเมื่อดำน้ำ'],
  [0x435F70, 'Increases riding speed.', 'เพิ่มความเร็วขี่สัตว์'],
  [0x435FA0, 'Increases the radius of your lamp.', 'เพิ่มรัศมีแสงตะเกียง'],
  [0x435FE8, 'RANK ', 'ระดับ '],
  [0x435FF8, 'Warrior ', 'นักรบ '],
  [0x436010, 'Ranger ', 'นักธนู '],
  [0x436020, 'Mage ', 'นักเวท '],
  [0x436030, 'Rogue ', 'โจร '],
  [0x436040, 'Ridable', 'ขี่ได้'],
  [0x4360B8, ' seconds', ' วินาที'],
  [0x436200, 'Effect lasts 10 Minutes', 'แสดงผลนาน 10 นาที'],

  // --- World list & Interact verbs ---
  [0x4362D8, 'Singleplayer worlds...', 'โลกเล่นคนเดียว...'],
  [0x436308, 'Multiplayer worlds...', 'โลกเล่นหลายคน...'],
  [0x436368, 'You receive ', 'คุณได้รับ '],
  [0x436388, ' receives ', ' ได้รับ '],
  [0x4363A8, 'Fall', 'ตก'],
  [0x4363B8, 'Climb', 'ปีน'],
  [0x4363C8, 'Revive', 'ชุบชีวิต'],
  [0x4363D8, 'Throw', 'ขว้าง'],
  [0x4363E8, 'Examine', 'ตรวจสอบ'],
  [0x436418, 'Talk', 'คุย'],
  [0x436428, 'Pet', 'ลูบ'],
  [0x436430, 'Interact', 'โต้ตอบ'],
  [0x436448, 'Open', 'เปิด'],
  [0x436458, 'Use', 'ใช้'],
  [0x436460, 'Sleep', 'นอน'],
  [0x436478, 'Close', 'ปิด'],
  [0x436488, 'Sit', 'นั่ง'],
  [0x436490, 'Teleport', 'เทเลพอร์ต'],

  // --- Crafting stations ---
  [0x4364D0, 'Furnace', 'เตาหลอม'],
  [0x4364E0, 'Anvil', 'ทั่งตีเหล็ก'],
  [0x4364F0, 'Spinning Wheel', 'ล้อปั่นด้าย'],
  [0x436510, 'Loom', 'กี่ทอผ้า'],
  [0x436520, 'Saw', 'เลื่อยไม้'],
  [0x436528, 'Workbench', 'โต๊ะช่าง'],
  [0x436540, 'Customization Bench', 'โต๊ะปรับแต่งอาวุธ'],
  [0x436568, 'Campfire', 'กองไฟ'],
  [0x436640, ' lore increased to ', ' ความรู้เพิ่มเป็น '],

  // --- Character / World Select & Create ---
  [0x43F2D8, 'Please wait...', 'กรุณารอสักครู่...'],
  [0x43F8E0, 'Back', 'ย้อนกลับ'],
  [0x43F8F0, 'Select', 'เลือก'],
  [0x43F900, 'Delete Character', 'ลบตัวละคร'],
  [0x43F928, 'Create Character', 'สร้างตัวละคร'],
  [0x43F980, 'Delete World', 'ลบโลก'],
  [0x43F9A0, 'Name', 'ชื่อ'],
  [0x43F9C8, 'Seed (must be a number)', 'Seed (ต้องเป็นตัวเลข)'],
  [0x43FA10, 'Create World', 'สร้างโลก'],
  [0x43FA50, 'Multiplayer Worlds...', 'โลกเล่นหลายคน...'],

  // --- Equipment Slots ---
  [0x43FE72, 'Weapon', 'อาวุธ'],
  [0x43FE8C, 'Weapon', 'อาวุธ'],
  [0x43FEA0, 'Left Ring', 'แหวนซ้าย'],
  [0x43FEB8, 'Right Ring', 'แหวนขวา'],
  [0x43FED0, 'Neck', 'สร้อยคอ'],
  [0x43FEE0, 'Shoulder', 'ไหล่'],
  [0x43FEF8, 'Chest', 'เสื้อ'],
  [0x43FF08, 'Hands', 'ถุงมือ'],
  [0x43FF18, 'Feet', 'รองเท้า'],

  // --- HUD ---
  [0x440070, 'COORDS ', 'พิกัด '],
  [0x440088, 'TIME ', 'เวลา '],
  [0x440100, 'Stealth', 'ซ่อนตัว'],
  [0x440128, 'Block Power', 'พลังป้องกัน'],

  // --- Character Creation ---
  [0x46C050, 'New character', 'ตัวละครใหม่'],
  [0x46C648, 'Face ', 'ใบหน้า '],
  [0x46C668, 'Haircut ', 'ทรงผม '],
  [0x46C690, 'Hair color', 'สีผม'],

  // --- Character Stats ---
  [0x46C930, 'LEVEL ', 'เลเวล '],
  [0x46C940, 'Weapon Level', 'ระดับอาวุธ'],
  [0x46C960, 'Armor Level', 'ระดับชุดเกราะ'],
  [0x46C990, 'HIT POINTS', 'พลังชีวิต'],
  [0x46C9A8, 'SPELL POWER ', 'พลังเวท '],
  [0x46C9C8, 'ATTACK POWER ', 'พลังโจมตี '],
  [0x46C9E8, 'ARMOR', 'เกราะ'],
  [0x46C9F8, 'RESISTANCE', 'ต้านทาน'],
  [0x46CA10, 'CRITICAL', 'คริติคอล'],
  [0x46CA28, 'HASTE', 'ความเร็ว'],
  [0x46CA38, 'REGENERATION', 'ฟื้นฟู'],
  [0x46CA58, 'MANA GENERATION', 'ฟื้นฟูมานา'],
  [0x46CA78, 'Hang Gliding Speed', 'ความเร็วร่อน'],
  [0x46CAA0, 'Climbing Speed', 'ความเร็วปีน'],
  [0x46CAC0, 'Sailing Speed', 'ความเร็วเดินเรือ'],
  [0x46CAE0, 'Swimming Speed', 'ความเร็วว่ายน้ำ'],
  [0x46CB00, 'Diving Skill', 'ทักษะดำน้ำ'],
  [0x46CB20, 'Riding Speed', 'ความเร็วขี่สัตว์'],
  [0x46CB40, 'Light Radius', 'รัศมีแสง'],
  [0x46CB60, ' stam/s', ' พลังกาย/วิ'],

  // --- Controls Screen ---
  [0x46CDD8, 'Defaults', 'ค่าเริ่มต้น'],
  [0x46CDEC, 'OK', 'ตกลง'],
  [0x46CDF8, 'Press a key', 'กดปุ่มที่ต้องการ'],

  // --- Identification & Skill Cost Badges ---
  [0x46D020, 'Identification', 'ตรวจสอบไอเทม'],
  [0x46D218, '[25 STAMINA]', '[25 พลังกาย]'],
  [0x46D238, 'HOLD ', 'กดค้าง '],
  [0x46D248, '[ALL MP]', '[มานาทั้งหมด]'],
  [0x46D260, '[CHARGE]', '[ชาร์จ]'],
  [0x46D278, 'Hold ', 'กดค้าง '],
  [0x46D288, '[STAMINA]', '[พลังกาย]'],
  [0x46D2A0, 'Move + ', 'เคลื่อนที่ + '],
  [0x46D2B0, 'Tap ', 'แตะ '],
  [0x46D2C0, '[100 STAMINA]', '[100 พลังกาย]'],
  [0x46D2E0, '[100 MANA]', '[100 มานา]'],
  [0x46D2F8, '[50 STAMINA]', '[50 พลังกาย]'],
  [0x46D318, 'Call/Ride Pet', 'เรียก/ขี่สัตว์'],

  // --- Friends / Multiplayer ---
  [0x46D558, 'Leave', 'ออก'],
  [0x46D568, 'Friends', 'เพื่อน'],
  [0x46D578, ' (host)', ' (โฮสต์)'],
  [0x46D588, ' (joined)', ' (เข้าร่วมแล้ว)'],
  [0x46D5A0, ' (invited)', ' (เชิญแล้ว)'],
  [0x46D5B8, 'uninvite', 'ยกเลิกเชิญ'],
  [0x46D5D0, 'invite', 'เชิญ'],
  [0x46D5E0, 'leave', 'ออก'],
  [0x46D5F0, 'join', 'เข้าร่วม'],

  // --- Inventory / Crafting Tabs ---
  [0x46D8E8, 'Equipment', 'อุปกรณ์'],
  [0x46D900, 'Items', 'ไอเทม'],
  [0x46D910, 'Ingredients', 'วัตถุดิบ'],
  [0x46D928, 'Pets', 'สัตว์เลี้ยง'],
  [0x46D938, 'Specials', 'ของพิเศษ'],
  [0x46D950, 'Artifacts', 'อาร์ติแฟกต์'],
  [0x46D968, 'Crafting: ', 'คราฟต์: '],
  [0x46D980, 'Weapons', 'อาวุธ'],
  [0x46D990, 'Armor', 'ชุดเกราะ'],
  [0x46D9A0, 'Amulets', 'เครื่องประดับ'],
  [0x46D9B0, 'Cooking', 'ทำอาหาร'],
  [0x46D9C0, 'Alchemy', 'ปรุงยา'],
  [0x46D9D0, 'Repair', 'ซ่อมแซม'],
  [0x46D9E0, 'Formulas', 'สูตรคราฟต์'],
  [0x46D9F8, 'Vendor', 'ร้านค้า'],
  [0x46DD78, 'NEW', 'ใหม่'],

  // --- Options ---
  [0x46DFA8, 'Apply', 'นำไปใช้'],
  [0x46DFB8, 'Windowed', 'หน้าต่าง'],
  [0x46DFD0, 'Fullscreen', 'เต็มจอ'],
  [0x46DFE8, 'Mode', 'โหมด'],
  [0x46DFF8, 'Resolution', 'ความละเอียด'],
  [0x46E018, 'Refresh Rate', 'อัตรารีเฟรช'],
  [0x46E038, 'OFF', 'ปิด'],
  [0x46E040, 'ON', 'เปิด'],
  [0x46E048, 'VSync', 'VSync'],
  [0x46E058, 'Render Distance', 'ระยะมองเห็น'],
  [0x46E078, 'FULL', 'เต็ม'],
  [0x46E088, 'REDUCED', 'ลดลง'],
  [0x46E098, 'CPU Usage', 'การใช้ CPU'],
  [0x46E0B0, 'Sound FX Volume', 'เสียงเอฟเฟกต์'],
  [0x46E0D0, 'Music Volume', 'เสียงเพลง'],
  [0x46E0F0, 'Loop Music', 'เล่นเพลงวนซ้ำ'],
  [0x46E108, 'Camera Speed', 'ความเร็วกล้อง'],
  [0x46E128, 'Camera Smoothness', 'ความนุ่มนวลกล้อง'],
  [0x46E150, 'Invert Y Axis', 'กลับแกน Y'],
  [0x46E178, 'FPS Limit', 'จำกัด FPS'],
  [0x46E190, 'Language', 'ภาษา'],
  [0x46E1C8, 'Rarity', 'ความหายาก'],

  // --- Tooltip / Flight Point ---
  [0x46E528, 'Currently equipped:', 'ที่สวมใส่อยู่:'],
  [0x46E7E0, 'Lore ', 'ความรู้ '],
  [0x46E7F0, 'Flight point', 'จุดบิน'],
  [0x46E810, 'Distance: ', 'ระยะทาง: '],
  [0x46E828, 'Flight time: ', 'เวลาบิน: '],
  [0x46E848, ' gold', ' ทอง'],
  [0x46E858, 'Purchase for: ', 'ซื้อในราคา: '],
  [0x46E878, 'Cost: ', 'ราคา: '],

  // --- Start / Pause Menu ---
  [0x46EFA0, 'Start Game', 'เริ่มเกม'],
  [0x46EFB8, 'Continue', 'เล่นต่อ'],
  [0x46EFD0, 'Options', 'ตั้งค่า'],
  [0x46EFE0, 'Exit', 'ออก'],
  [0x46F228, 'Controls', 'การควบคุม'],
  [0x46F240, 'Start Menu', 'เมนูหลัก'],
  [0x46F258, 'Exit Game', 'ออกจากเกม'],

  // --- Customization & World Select ---
  [0x46F450, 'Weapon Customization', 'ปรับแต่งอาวุธ'],
  [0x46F480, 'Upgrades ', 'อัปเกรด '],
  [0x46F660, 'New world', 'โลกใหม่'],
  [0x46F688, 'Explored: ', 'สำรวจแล้ว: '],
  [0x46F6A0, 'Seed: ', 'Seed: '],
];

const outLines = [
  '# Cube World Thai UI Translation Table (format: 0xRVA|Original|Thai)',
  '# แก้ไขข้อความภาษาไทยหลังเครื่องหมาย | ตัวที่ 2 แล้วรีสตาร์ทเกมเพื่อดูผลได้ทันที',
];

let verified = 0, failed = 0;
for (const [rawOff, orig, th] of table) {
  const actual = readWStr(rawOff);
  if (actual !== orig) {
    console.error(`MISMATCH at raw 0x${rawOff.toString(16)}: expected ${JSON.stringify(orig)}, got ${JSON.stringify(actual)}`);
    failed++;
    continue;
  }
  const rva = rawOff + RDATA_DELTA;
  outLines.push(`0x${rva.toString(16).toUpperCase()}|${orig}|${th}`);
  verified++;
}

if (failed > 0) process.exit(1);
fs.mkdirSync(path.dirname(outPath), { recursive: true });
fs.writeFileSync(outPath, outLines.join('\r\n') + '\r\n', 'utf8');
console.log(`Wrote ${verified} verified UI translations to ${outPath}`);
