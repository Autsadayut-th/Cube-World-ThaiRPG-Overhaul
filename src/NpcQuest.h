// ThaiRPG NPC map-quests: talk to villagers, accept, complete for primary EXP.
#pragma once

enum {
    NQ_NONE   = 0,
    NQ_MAP    = 1,
    NQ_WITCH  = 2,
    NQ_PORTAL = 3,
    NQ_GNOME  = 4,
    NQ_GATHER = 5,
    NQ_HUNT   = 6,
    NQ_BOSS   = 7,
    NQ_WILD   = 8,
    NQ_WATCH=9, NQ_SMITH=10, NQ_WARDEN=11,
    NQ_CASTLE = 12,
    NQ_MAX    = 6
};

static volatile LONG g_nqSoundNew, g_nqSoundDone;
static wchar_t g_nqLastSpeech[256];
static ULONGLONG g_nqLastCompleteMs, g_nqChatterMs;
static unsigned g_nqLastCompleteType, g_nqLineSeq;

static const wchar_t *nqPick(const wchar_t *const *arr, unsigned count){
    return arr[((unsigned)GetTickCount() / 37u + (++g_nqLineSeq) * 7u) % count];
}

static int nqContains(const wchar_t *hay, const wchar_t *needle){
    return (hay && needle && wcsstr(hay, needle)) ? 1 : 0;
}

static int villageJob(unsigned t){return t>=NQ_WATCH && t<=NQ_WARDEN;}
static unsigned jobGoal(unsigned t){return t==NQ_WATCH?5u:1u;}
static const wchar_t *jobLine(unsigned t){
    switch(t){
        case NQ_WATCH:return L"พอฟ้ามืด ไม่มีใครกล้าเดินกลับบ้าน ช่วยกำจัดศัตรูตอนกลางคืน 5 ตัวที";
        case NQ_SMITH:return L"ข้าอยากรู้ว่าเตายังร้อนพอไหม ลองตีบวกอุปกรณ์ให้สำเร็จ 1 ครั้งที่ช่าง";
        default:return L"กองคาราวานยังไม่กล้าออกเดินทาง ช่วยปราบบอสหรือมินิบอส 1 ตัว";
    }
}

static const wchar_t *nqOfferVillagerLine(unsigned t){
    static const wchar_t *const castle[]={
        L"[ชาวบ้าน] หอระฆังพังไปสิบปีแล้ว แต่เมื่อคืนข้าได้ยินมันเรียกชื่อลูกชายข้า",
        L"[ชาวบ้าน] พอหมอกลงที่ปราสาทร้าง เสียงระฆังแตกก็ดังก้องจนเด็กในหมู่บ้านนอนไม่หลับ",
        L"[ชาวบ้าน] ปู่ข้าเคยบอกว่าถ้าระฆังหอคอยไม่ถูกหลอมใหม่ เงามืดจะไม่ยอมไปจากที่นี่",
        L"[ชาวบ้าน] เมื่อคืนเงาจากปราสาทร้างเดินลงมาถึงรั้วหมู่บ้าน เจ้าช่วยสืบเรื่องคำสาปนี้ได้ไหม?",
        L"[ชาวบ้าน] ทุกคนไม่กล้าเข้าใกล้ปราสาทร้างอีกเลย มีแต่ผู้กล้าอย่างเจ้าเท่านั้นที่พอถอนคำสาปได้"
    };
    static const wchar_t *const wild[]={
        L"[ชาวบ้าน] เมื่อคืนข้าเห็นสัตว์เดินคู่กัน แต่รอยเท้าไม่เหมือนกันเลย เจ้าช่วยตามดูได้ไหม",
        L"[ชาวบ้าน] นายพรานเล่าว่ามีสัตว์สายพันธุ์พิเศษ 6 ตัวหลงเข้ามาแถวนี้ แต่ไม่มีใครจดบันทึกทัน",
        L"[ชาวบ้าน] เช้านี้พบรอยเท้าประหลาดรอบลำธาร มันไม่ใช่สัตว์ธรรมดาแน่ ช่วยตามจดบันทึกให้ข้าที",
        L"[ชาวบ้าน] เด็ก ๆ บอกว่าเห็นเต่าหลังไฟกับหมาป่าหิมะเดินผ่านทุ่ง เจ้าช่วยตามหาทั้งหกตัวได้ไหม?",
        L"[ชาวบ้าน] ข้าอยากเก็บภาพจำของสัตว์หายากทั้งหกก่อนพวกมันย้ายถิ่น แค่เข้าใกล้จดรอยเท้า ไม่ต้องทำร้ายมันนะ"
    };
    static const wchar_t *const watch[]={
        L"[ชาวบ้าน] พอฟ้ามืด ไม่มีใครกล้าเดินกลับบ้าน ช่วยกำจัดศัตรูตอนกลางคืน 5 ตัวที",
        L"[ชาวบ้าน] เมื่อคืนเสียงคำรามดังอยู่ข้างคอกแกะทั้งคืน ช่วยลาดตระเวนปราบศัตรูตอนมืด 5 ตัวได้ไหม?",
        L"[ชาวบ้าน] คบไฟหน้าหมู่บ้านดับไปสองดวงแล้ว ช่วงกลางคืนมันอันตรายมาก ช่วยจัดการมอนสัก 5 ตัวที",
        L"[ชาวบ้าน] คนเฝ้ายามของเราป่วยไปสองคน คืนนี้เจ้าช่วยปราบศัตรูยามวิกาลให้ครบ 5 ตัวหน่อยเถอะ",
        L"[ชาวบ้าน] ตะวันตกดินทีไร พวกมอนสเตอร์ก็ย่องเข้ามาใกล้รั้วทุกที ช่วยไล่พวกมันตอนกลางคืน 5 ตัวนะ",
        L"[ชาวบ้าน] ข้าอยากให้ชาวบ้านหลับตาลงได้เสียที คืนนี้ช่วยจัดการศัตรูข้างนอก 5 ตัวทีนะสหาย"
    };
    static const wchar_t *const smith[]={
        L"[ชาวบ้าน] ข้าอยากรู้ว่าเตายังร้อนพอไหม ลองตีบวกอุปกรณ์ให้สำเร็จ 1 ครั้งที่ช่าง",
        L"[ชาวบ้าน] ช่างตีเหล็กเพิ่งลงถ่านชุดใหม่มา อยากให้เจ้าลองเปิดเตาตีบวกอุปกรณ์สำเร็จสัก 1 ครั้งดูหน่อย",
        L"[ชาวบ้าน] ทั่งเหล็กเงียบเหงามาหลายวันแล้ว ลองไปตีบวกอาวุธหรือเกราะให้สำเร็จ 1 ครั้งที่ช่างสิ",
        L"[ชาวบ้าน] เจ้าช่วยทดสอบไฟในโรงตีเหล็กที แค่ตีบวกอุปกรณ์สำเร็จ 1 ครั้ง แล้วกลับมาบอกข้าว่าไฟแรงพอไหม",
        L"[ชาวบ้าน] ถ้าเจ้าอยากสู้ศึกใหญ่ อาวุธต้องคมกว่านี้ ลองตีบวกให้สำเร็จ 1 ครั้งที่โรงช่างแล้วมาคุยกัน",
        L"[ชาวบ้าน] ข้าพนันกับช่างไว้ว่าวันนี้นักผจญภัยจะตีบวกติด! ช่วยตีบวกให้สำเร็จ 1 ครั้งที่ช่างทีนะ"
    };
    static const wchar_t *const warden[]={
        L"[ชาวบ้าน] กองคาราวานยังไม่กล้าออกเดินทาง ช่วยปราบบอสหรือมินิบอส 1 ตัว",
        L"[ชาวบ้าน] พ่อค้าติดอยู่ที่ประตูเมืองมาสามวันแล้วเพราะมีบอสขวางทาง ช่วยปราบบอสหรือมินิบอส 1 ตัวที",
        L"[ชาวบ้าน] เสบียงของหมู่บ้านเริ่มร่อยหรอ แต่ไม่มีใครกล้าฝ่าเจ้าตัวใหญ่ข้างนอก ช่วยปราบบอส 1 ตัวได้ไหม?",
        L"[ชาวบ้าน] ล้อเกวียนพร้อม ม้าพร้อม เหลือแค่เจ้าบอสจอมป่วนตัวเดียว ช่วยปราบบอสหรือมินิบอสให้ทีนะ",
        L"[ชาวบ้าน] ถ้าเจ้าปราบบอสหรือมินิบอสแถวนี้ได้สัก 1 ตัว เส้นทางค้าขายของเราจะกลับมาคึกคักอีกครั้งแน่!",
        L"[ชาวบ้าน] พวกทหารยามสู้ตัวหัวหน้าไม่ไหว เจ้าช่วยออกหน้าปราบบอสหรือมินิบอส 1 ตัวเปิดทางให้ที"
    };
    switch(t){
        case NQ_CASTLE: return nqPick(castle, 5);
        case NQ_WILD:   return nqPick(wild, 5);
        case NQ_WATCH:  return nqPick(watch, 6);
        case NQ_SMITH:  return nqPick(smith, 6);
        default:        return nqPick(warden, 6);
    }
}

static const wchar_t *nqAcceptVillagerLine(unsigned t){
    static const wchar_t *const watch[]={
        L"[ชาวบ้าน] ขอบใจมาก! คืนนี้ข้าจะจุดตะเกียงรอเจ้าอยู่หน้าประตูหมู่บ้านนะ (กำจัดศัตรูกลางคืน 5 ตัว)",
        L"[ชาวบ้าน] ได้ยินอย่างนี้ข้าก็อุ่นใจขึ้นเยอะ ระวังตัวในความมืดด้วยล่ะ! (กำจัดศัตรูกลางคืน 5 ตัว)",
        L"[ชาวบ้าน] ฝากลาดตระเวนรอบนอกด้วยนะ ถ้าจัดการครบ 5 ตัวแล้วรีบกลับมาบอกข้า",
        L"[ชาวบ้าน] ชาวบ้านทุกคนฝากความหวังไว้กับเจ้า คืนนี้ขอให้ปลดภัยทุกก้าวนะ! (กลางคืน 5 ตัว)"
    };
    static const wchar_t *const smith[]={
        L"[ชาวบ้าน] ดีเลย! เดินไปใกล้ช่างแล้วกด [U] เปิดโรงตีเหล็ก ลองตีบวกสำเร็จ 1 ครั้งแล้วกลับมาคุยกัน",
        L"[ชาวบ้าน] เตาหลอมพร้อมแล้ว รอฟังเสียงค้อนของเจ้าอยู่นะ! (ตีบวกสำเร็จ 1 ครั้งที่ช่าง)",
        L"[ชาวบ้าน] ขอให้ค้อนแรกติดสวยงามเลยนะ! ตีบวกสำเร็จแล้วแวะกลับมาบอกข้าด้วย",
        L"[ชาวบ้าน] ยอดเยี่ยม! ไปพิสูจน์ฝีมือที่โรงตีเหล็ก [U] ให้สำเร็จ 1 ครั้งแล้วมารับรางวัลได้เลย"
    };
    static const wchar_t *const warden[]={
        L"[ชาวบ้าน] ขอให้ดาบและเวทของเจ้าคมกล้า! ปราบบอสหรือมินิบอส 1 ตัวแล้วรีบกลับมาแจ้งข่าวดีนะ",
        L"[ชาวบ้าน] กองคาราวานจะรอสัญญาณจากเจ้าอยู่ตรงนี้ ระวังตัวตอนสู้กับบอสด้วยล่ะ!",
        L"[ชาวบ้าน] ใจเจ้าถึงจริง ๆ! จัดการบอสหรือมินิบอสให้ได้ 1 ตัว แล้วมารับสินน้ำใจจากพวกเรา",
        L"[ชาวบ้าน] ข้าจะเตรียมน้ำอุ่นกับรางวัลไว้รอเจ้ากลับมา! (ปราบบอสหรือมินิบอส 1 ตัว)"
    };
    static const wchar_t *const wild[]={
        L"[ชาวบ้าน] ช่วยจดรอยเท้าสัตว์พิเศษทั้งหกให้ข้าที • เข้าใกล้ 25 บล็อก • ใช้ /wild",
        L"[ชาวบ้าน] ขอบใจมาก! แค่เดินเข้าใกล้ตัวพิเศษในระยะ 25 บล็อกแล้วจดบันทึก ครบ 6 ตัวค่อยกลับมาคุยกัน (/wild)",
        L"[ชาวบ้าน] อย่าทำให้พวกมันตกใจหนีไปล่ะ จดรอยเท้าให้ครบ 6 สายพันธุ์แล้วกลับมาเล่าให้ข้าฟัง (/wild)",
        L"[ชาวบ้าน] ถ้าหาเบาะแสไม่เจอลองใช้ /wild ดูนะ พอเก็บครบ 6 รอยเท้าแล้วกลับมาหาข้า!"
    };
    static const wchar_t *const castle[]={
        L"[ชาวบ้าน] ขอบใจที่ยอมฟังเสียงคนแก่... รอฟ้ามืดแล้วตามหาเศษระฆัง 3 ชิ้นจากเงามืดก่อนนะ",
        L"[ชาวบ้าน] ระวังลมหนาวจากปราสาทร้างด้วย หาเศษระฆังให้ครบ 3 ชิ้นในคืนมืดแล้วค่อยนำมาหลอมใหม่",
        L"[ชาวบ้าน] เจ้าคือความหวังเดียวของหมู่บ้านนี้ เก็บเศษระฆัง 3 ชิ้นตอนกลางคืนแล้วเราจะได้ลบล้างคำสาปเสียที",
        L"[ชาวบ้าน] ขอแสงไฟคุ้มครองเจ้าในคืนนี้ ตามหาเศษระฆังทั้ง 3 ชิ้นกลับมาให้ได้นะ"
    };
    switch(t){
        case NQ_WATCH:  return nqPick(watch, 4);
        case NQ_SMITH:  return nqPick(smith, 4);
        case NQ_WARDEN: return nqPick(warden, 4);
        case NQ_WILD:   return nqPick(wild, 4);
        case NQ_CASTLE: return nqPick(castle, 4);
        default:        return NULL;
    }
}

static const wchar_t *nqDeclineVillagerLine(unsigned t){
    static const wchar_t *const castle[]={
        L"[ชาวบ้าน] ข้าเข้าใจ... เรื่องปราสาทร้างมันหนักหนาเกินไป หากเจ้าพร้อมเมื่อไหร่ค่อยมาคุยกับข้าใหม่นะ",
        L"[ชาวบ้าน] ไม่เป็นไรหรอก เตรียมตัวให้พร้อมก่อนเถอะ เสียงระฆังนั่นคงยังรออยู่",
        L"[ชาวบ้าน] เอาไว้เจ้าแข็งแกร่งกว่านี้แล้วค่อยแวะมาถามข้าอีกทีก็ได้นะ"
    };
    static const wchar_t *const general[]={
        L"[ชาวบ้าน] ไม่เป็นไรจ้า เอาไว้เจ้าว่างแล้วค่อยแวะมาคุยกับข้าใหม่นะ",
        L"[ชาวบ้าน] เข้าใจแล้ว นักผจญภัยอย่างเจ้าคงมีธุระล้นมือ พร้อมเมื่อไหร่ค่อยมารับงานก็ได้",
        L"[ชาวบ้าน] ไว้ทีหลังก็ได้สหาย ข้ายังอยู่แถวนี้ไม่ไปไหนหรอก",
        L"[ชาวบ้าน] ได้เลย พักหายเหนื่อยก่อนเถอะ หากเปลี่ยนใจค่อยกลับมาทักข้าอีกนะ",
        L"[ชาวบ้าน] ไม่รีบหรอก งานนี้ยังรอคนฝีมือดีอย่างเจ้าอยู่เสมอ"
    };
    return (t==NQ_CASTLE) ? nqPick(castle, 3) : nqPick(general, 5);
}

static const wchar_t *nqCompleteVillagerLine(unsigned t){
    static const wchar_t *const castle[]={
        L"[ชาวบ้าน] เสียงระฆังกลับมาใสกังวานอีกครั้งแล้ว... ขอบคุณเจ้ามากที่ปลดปล่อยหมู่บ้านของเราจากคำสาป!",
        L"[ชาวบ้าน] หมอกดำเหนือปราสาทร้างจางหายไปแล้ว! ชื่อของเจ้าจะถูกจารึกไว้ในหมู่บ้านนี้ตลอดไป!",
        L"[ชาวบ้าน] คืนนี้ลูกหลานของเราคงนอนหลับฝันดีเสียที รับทองและคำขอบคุณจากพวกเราทั้งหมู่บ้านไปเถอะ!",
        L"[ชาวบ้าน] ข้าไม่นึกเลยว่าจะมีวันได้เห็นปราสาทร้างสงบลงจริง ๆ ขอบคุณจากก้นบึ้งหัวใจเลยสหาย!"
    };
    static const wchar_t *const wild[]={
        L"[ชาวบ้าน] โอ้โห! เจ้าจดรอยเท้ามาครบทั้งหกสายพันธุ์เลยรึนี่ ข้าจะเก็บบันทึกเล่มนี้ไว้เล่าให้รุ่นหลานฟัง!",
        L"[ชาวบ้าน] เยี่ยมจริง ๆ! เจ้าไม่ได้ทำร้ายพวกมันแถมยังเก็บข้อมูลมาครบถ้วน ขอบใจเจ้ามากนะ!",
        L"[ชาวบ้าน] ข้านึกว่าบางสายพันธุ์จะสูญหายไปแล้วเสียอีก บันทึกของเจ้ามีค่ามากจริง ๆ รับรางวัลไปเลย!",
        L"[ชาวบ้าน] สุดยอดนักแกะรอย! เด็ก ๆ ในหมู่บ้านจะต้องตื่นเต้นกับเรื่องสัตว์ทั้งหกนี้แน่ ๆ!"
    };
    static const wchar_t *const watch[]={
        L"[ชาวบ้าน] คืนนี้เงียบสงบกว่าทุกคืนเลย! ขอบคุณที่ช่วยลาดตระเวนปกป้องหมู่บ้านนะ รับรางวัลไปเลย!",
        L"[ชาวบ้าน] กลับมาอย่างปลอดภัยก็ดีแล้ว! พวกมอนสเตอร์คงไม่กล้าเฉียดเข้ามาใกล้อีกพักใหญ่เลยล่ะ",
        L"[ชาวบ้าน] เยี่ยมมากสหาย! ชาวบ้านฝากขนมปังกับทองมาขอบคุณเจ้าด้วย เชิญรับไปเถอะ!",
        L"[ชาวบ้าน] พอมีเจ้ายืนยามให้ ชาวบ้านก็กล้าเดินออกบ้านตอนค่ำอีกครั้ง ขอบใจมากนะ!",
        L"[ชาวบ้าน] งานยามค่ำคืนนี้เรียบร้อยงดงามจริง ๆ อย่าลืมหาเวลาพักผ่อนด้วยล่ะ!"
    };
    static const wchar_t *const smith[]={
        L"[ชาวบ้าน] ได้ยินเสียงค้อนก้องไปถึงตลาดเลย! แสดงว่าเตาหลอมยังแรงดีไม่มีตก ขอบใจที่ช่วยทดสอบนะ!",
        L"[ชาวบ้าน] โอ้โห อาวุธเจ้าดูคมวาวขึ้นตั้งเยอะ! ช่างตีเหล็กยิ้มแก้มปริเลย รับรางวัลไปสิ!",
        L"[ชาวบ้าน] สำเร็จแล้วสินะ! นี่แหละไฟเตาของหมู่บ้านเรา ขอบใจเจ้ามากนะสหาย!",
        L"[ชาวบ้าน] เห็นประกายไฟเมื่อครู่ข้าก็รู้แล้วว่าเจ้าทำได้! รับสินน้ำใจเล็ก ๆ น้อย ๆ จากข้าไปด้วยนะ",
        L"[ชาวบ้าน] ข้าชนะพนันช่างแล้ว! ฮ่า ๆ ขอบใจเจ้ามากเลย เอาส่วนแบ่งรางวัลไปเลย!"
    };
    static const wchar_t *const warden[]={
        L"[ชาวบ้าน] กองคาราวานออกเดินทางได้แล้ว! พ่อค้าทุกคนฝากคำขอบคุณมาให้เจ้าด้วยนะ!",
        L"[ชาวบ้าน] เจ้าปราบเจ้าตัวใหญ่ลงได้จริง ๆ ด้วย! ถนนสายนี้กลับมาปลอดภัยเพราะเจ้าแท้ ๆ!",
        L"[ชาวบ้าน] ข่าวชัยชนะของเจ้าดังไปทั่วตลาดแล้ว! รับทองและคำยกย่องจากชาวบ้านไปเลย!",
        L"[ชาวบ้าน] เสียงล้อเกวียนกลับมาวิ่งคึกคักอีกครั้งแล้ว ขอบคุณมากผู้กล้า!",
        L"[ชาวบ้าน] ถ้าไม่ได้เจ้าเปิดทางให้ พวกเราคงขาดเสบียงแน่ ๆ นี่คือรางวัลที่เจ้าสมควรได้รับ!"
    };
    static const wchar_t *const other[]={
        L"[ชาวบ้าน] ขอบคุณมากนักผจญภัย! หมู่บ้านของเราสงบสุขขึ้นเยอะเลยเพราะเจ้า!",
        L"[ชาวบ้าน] เจ้าทำสำเร็จจริง ๆ ด้วย! ชาวบ้านทุกคนซาบซึ้งในน้ำใจของเจ้ามาก!",
        L"[ชาวบ้าน] ยอดเยี่ยมมากสหาย! รับรางวัลนี้เป็นคำขอบคุณจากพวกเราด้วยนะ",
        L"[ชาวบ้าน] ข้ารู้อยู่แล้วว่าฝากความหวังไว้กับเจ้าไม่ผิดหวังจริง ๆ ขอบคุณมาก!",
        L"[ชาวบ้าน] กลับมาปลอดภัยแถมยังทำงานเสร็จเรียบร้อย สมแล้วที่เป็นผู้กล้าตัวจริง!",
        L"[ชาวบ้าน] เรื่องเล่าความกล้าของเจ้าคงถูกพูดถึงในโรงเตี๊ยมคืนนี้แน่ ๆ ขอบคุณนะ!"
    };
    switch(t){
        case NQ_CASTLE: return nqPick(castle, 4);
        case NQ_WILD:   return nqPick(wild, 4);
        case NQ_WATCH:  return nqPick(watch, 5);
        case NQ_SMITH:  return nqPick(smith, 5);
        case NQ_WARDEN: return nqPick(warden, 5);
        default:        return nqPick(other, 6);
    }
}

static const wchar_t *castleGoal(unsigned stage);
static int nqFindSlot(const State *s, unsigned type);
static unsigned activeJob(const State *s);
static unsigned wildCount(unsigned mask);

static const wchar_t *nqCastleWhisper(unsigned stage){
    static const wchar_t *const shard1[]={
        L"เศษระฆังชิ้นแรกเย็นเฉียบราวกับน้ำแข็ง... ยังเหลืออีก 2 ชิ้นในความมืด",
        L"บนเศษทองสัมฤทธิ์มีรอยจารึกโบราณจาง ๆ... เก็บเศษระฆัง 1/3 แล้ว"
    };
    static const wchar_t *const shard2[]={
        L"เศษระฆังสองชิ้นส่งเสียงสั่นเบา ๆ เมื่ออยู่ใกล้กัน... อีกเพียง 1 ชิ้นเท่านั้น",
        L"เสียงกระซิบจากปราสาทร้างดังชัดขึ้นแล้ว... เก็บเศษระฆัง 2/3 แล้ว"
    };
    static const wchar_t *const shard3[]={
        L"ครบทั้ง 3 ชิ้นแล้ว! รีบนำกลับไปเปิดโรงตีเหล็ก [U] ใกล้ช่างเพื่อหลอมระฆังให้สมบูรณ์",
        L"เศษระฆังทั้ง 3 ชิ้นเรืองแสงอุ่นขึ้น! ไปที่โรงตีเหล็ก [U] ใกล้ช่างเพื่อหลอมมันรวมกัน"
    };
    static const wchar_t *const forged[]={
        L"เสียงค้อนปลุกระฆังให้ตื่นขึ้นแล้ว! ตอนนี้ไปปราบบอสหรือมินิบอสที่ถูกคำสาป 1 ตัว",
        L"ระฆังคืนรูปแล้ว แต่เงาคำสาปยังสิงอยู่ในตัวบอส! ปราบบอสหรือมินิบอส 1 ตัวเพื่อปิดฉาก"
    };
    static const wchar_t *const doneBoss[]={
        L"คำสาปแตกสลายพร้อมเสียงระฆังกังวาน! กลับไปคุยกับชาวบ้านเพื่อคืนระฆังได้เลย",
        L"ฟ้าเหนือปราสาทร้างเริ่มโปร่งแล้ว! นำระฆังกลับไปมอบให้ชาวบ้านในหมู่บ้านกันเถอะ"
    };
    if(stage==2) return nqPick(shard1, 2);
    if(stage==3) return nqPick(shard2, 2);
    if(stage==4) return nqPick(shard3, 2);
    if(stage==5) return nqPick(forged, 2);
    if(stage==6) return nqPick(doneBoss, 2);
    return castleGoal(stage);
}

static void nqVillageChatter(const State *s){
    ULONGLONG now = GetTickCount64();
    if(now - g_nqChatterMs < 8000) return;
    g_nqChatterMs = now;
    if(s->castle>=1 && s->castle<6){
        wchar_t msg[180];
        swprintf(msg, 180, L"[ชาวบ้าน] เรื่องปราสาทร้างคืบหน้าไปถึงไหนแล้ว? (%ls)", castleGoal(s->castle));
        queueChat(msg, 0.95f, 0.85f, 0.55f);
        return;
    }
    unsigned cur = activeJob(s);
    if(cur){
        wchar_t msg[180];
        if(cur==NQ_WATCH) swprintf(msg, 180, L"[ชาวบ้าน] คืนนี้ระวังตัวด้วยนะ เจ้าปราบศัตรูกลางคืนไปแล้ว %u/%u ตัว", s->jobProgress, jobGoal(cur));
        else if(cur==NQ_SMITH) wcscpy(msg, L"[ชาวบ้าน] ช่างตีเหล็กยังรอเจ้าอยู่เลยนะ ลองเปิด [U] ใกล้ช่างแล้วตีบวกให้ติดสัก 1 ครั้งสิ");
        else wcscpy(msg, L"[ชาวบ้าน] กองคาราวานยังรอฟังข่าวดีอยู่นะ ถ้าปราบบอสหรือมินิบอสได้ 1 ตัวแล้วรีบกลับมาบอกข้าล่ะ");
        queueChat(msg, 0.95f, 0.88f, 0.62f);
        return;
    }
    if(nqFindSlot(s, NQ_WILD)>=0 && s->wildQuest<63){
        wchar_t msg[180];
        swprintf(msg, 180, L"[ชาวบ้าน] จดรอยเท้าสัตว์พิเศษได้ %u/6 ตัวแล้วสินะ! ลองใช้ /wild ช่วยหาตัวที่เหลือดูสิ", wildCount(s->wildQuest));
        queueChat(msg, 0.65f, 0.95f, 0.85f);
        return;
    }
    static const wchar_t *const peaceful[]={
        L"[ชาวบ้าน] ตั้งแต่เจ้าช่วยงานหมู่บ้านไว้ ทุกวันนี้พ่อค้ากับเด็ก ๆ ยิ้มออกกันถ้วนหน้าเลย!",
        L"[ชาวบ้าน] อากาศวันนี้ดีจัง ขอบใจที่ทำให้แถวนี้ปลอดภัยขึ้นเยอะนะสหาย!",
        L"[ชาวบ้าน] เมื่อคืนที่โรงเตี๊ยมยังมีคนเล่าเรื่องฝีมือของเจ้าอยู่เลยนะ!",
        L"[ชาวบ้าน] แวะมาพักดื่มน้ำอุ่น ๆ ที่หมู่บ้านได้เสมอเลยนะ ที่นี่ต้อนรับเจ้าตลอด!",
        L"[ชาวบ้าน] ถ้าเจ้าเดินทางไปโลกใหม่ อย่าลืมแวะคุยกับชาวบ้านที่นั่นด้วยล่ะ แต่ละโลกมีงานให้ช่วยต่างกันนะ!",
        L"[ชาวบ้าน] ช่างตีเหล็กบอกว่าถ้ามีของดี ๆ ก็แวะมาตีบวกที่เตาของเราได้ทุกเมื่อเลย!"
    };
    queueChat(nqPick(peaceful, 6), 0.85f, 0.92f, 0.72f);
}
static const wchar_t *nqTitleFor(unsigned type){
    switch(type){
        case NQ_CASTLE:return L"คำสาปปราสาทร้าง";
        case NQ_WATCH: return L"ยามสุดท้ายก่อนรุ่งสาง";
        case NQ_SMITH: return L"ประกายแรกจากเตาหลอม";
        case NQ_WARDEN: return L"เปิดทางให้คาราวาน";
        case NQ_WILD:   return L"รอยเท้าทั้งหก";
        case NQ_WITCH:  return L"ปราบแม่มด";
        case NQ_PORTAL: return L"ทำลายประตูมิติปีศาจ";
        case NQ_GNOME:  return L"ช่วยโนมเสบียง";
        case NQ_GATHER: return L"รวบรวมของให้ชาวบ้าน";
        case NQ_HUNT:   return L"ปราบมอนที่ถูกพบเห็น";
        case NQ_BOSS:   return L"ปราบบอสตามเบาะแส";
        default:        return L"ภารกิจแผนที่";
    }
}

static unsigned nqExpPct(unsigned type){
    switch(type){
        case NQ_CASTLE:return 125;
        case NQ_WATCH:return 65;
        case NQ_SMITH:return 40;
        case NQ_WARDEN:return 95;
        case NQ_WILD:   return 100;
        case NQ_GATHER: return 45;
        case NQ_GNOME:  return 60;
        case NQ_HUNT:   return 60;
        case NQ_MAP:    return 60;
        case NQ_WITCH:  return 75;
        case NQ_PORTAL: return 75;
        case NQ_BOSS:   return 90;
        default:        return 60;
    }
}

static unsigned nqClassifySpeech(const wchar_t *text){
    if(!text || !text[0]) return NQ_NONE;
    if(nqContains(text, L"แม่มด") || nqContains(text, L"witch") || nqContains(text, L"Witch"))
        return NQ_WITCH;
    if(nqContains(text, L"ประตูมิติ") || nqContains(text, L"ประตูอสูร") ||
       nqContains(text, L"demon portal") || nqContains(text, L"Demon portal"))
        return NQ_PORTAL;
    if(nqContains(text, L"โนมเสบียง") || nqContains(text, L"supplier gnome") || nqContains(text, L"Supplier gnome"))
        return NQ_GNOME;
    if(nqContains(text, L"gather some") || nqContains(text, L"help me gather") ||
       nqContains(text, L"please gather") ||
       ((nqContains(text, L"รวบรวม") || nqContains(text, L"ช่วยเก็บ") || nqContains(text, L"ช่วยหา")) &&
        (nqContains(text, L"ช่วย") || nqContains(text, L"ได้โปรด") || nqContains(text, L"ควร") ||
         nqContains(text, L"มาสัก") || nqContains(text, L"สักหน่อย"))))
        return NQ_GATHER;
    if(nqContains(text, L"บอส") || nqContains(text, L"boss") || nqContains(text, L"Boss"))
        return NQ_BOSS;
    if(nqContains(text, L"ถูกพบเห็น") || nqContains(text, L"was sighted") || nqContains(text, L"was seen"))
        return NQ_HUNT;
    if(nqContains(text, L"ทำเครื่องหมายตำแหน่ง") || nqContains(text, L"marked the location") ||
       nqContains(text, L"on your map") ||
       (nqContains(text, L"บนแผนที่") && nqContains(text, L"เครื่องหมาย")))
        return NQ_MAP;
    return NQ_NONE;
}

static unsigned nqClassifyComplete(const wchar_t *text){
    if(!text || !text[0]) return NQ_NONE;
    if((nqContains(text, L"เอาชนะ") || nqContains(text, L"ปราบ") || nqContains(text, L"defeated")) &&
       (nqContains(text, L"แม่มด") || nqContains(text, L"witch")))
        return NQ_WITCH;
    if((nqContains(text, L"ทำลาย") || nqContains(text, L"ปิด") || nqContains(text, L"โค่น") ||
        nqContains(text, L"destroyed") || nqContains(text, L"closed")) &&
       (nqContains(text, L"ประตูมิติ") || nqContains(text, L"ประตูอสูร") || nqContains(text, L"demon portal")))
        return NQ_PORTAL;
    if((nqContains(text, L"ช่วย") || nqContains(text, L"ช่วยชีวิต") || nqContains(text, L"ปลดปล่อย") ||
        nqContains(text, L"rescued") || nqContains(text, L"freed") || nqContains(text, L"helped")) &&
       (nqContains(text, L"โนมเสบียง") || nqContains(text, L"supplier gnome")))
        return NQ_GNOME;
    if(nqContains(text, L"คุณรวบรวม") || nqContains(text, L"gathered enough") ||
       ((nqContains(text, L"รวบรวม") || nqContains(text, L"gathered")) &&
        (nqContains(text, L"มาพอแล้ว") || nqContains(text, L"มาครบแล้ว") || nqContains(text, L"แล้ว"))))
        return NQ_GATHER;
    if(nqContains(text, L"คุณเอาชนะ") || nqContains(text, L"คุณกำจัด") || nqContains(text, L"You defeated"))
        return NQ_HUNT;
    return NQ_NONE;
}

static void nqIniKey(wchar_t *out, size_t cap){
    wchar_t wid[64];
    MultiByteToWideChar(CP_UTF8, 0, g_activeWorldId[0] ? g_activeWorldId : "world_default", -1, wid, 64);
    swprintf(out, cap, L"npcq_%ls", wid);
}

static volatile LONG64 wildMovie;
static volatile LONG castleScene;
static void playStory(int chapter){
    InterlockedExchange(&castleScene,chapter);
    InterlockedExchange64(&wildMovie,(LONG64)GetTickCount64());
}
static const wchar_t *castleGoal(unsigned stage){
    if(!stage)return L"รับงานจากชาวบ้านด้วย Y • กด N เพื่อขอผ่าน";
    if(stage<=3)return L"กำจัดศัตรูตอนกลางคืน เก็บเศษระฆัง 3 ชิ้น";
    if(stage==4)return L"เปิดโรงตีเหล็ก [U] ใกล้ช่างเพื่อหลอมระฆัง";
    if(stage==5)return L"ปราบบอสหรือมินิบอสที่ถูกคำสาป 1 ตัว";
    if(stage==6)return L"กลับไปคุยกับชาวบ้านเพื่อคืนระฆัง";
    return L"คำสาปถูกถอนแล้ว";
}
static int nqFindSlot(const State *s,unsigned type);
static unsigned activeJob(const State *s){
    for(unsigned t=NQ_WATCH;t<=NQ_WARDEN;t++)if(nqFindSlot(s,t)>=0)return t;
    return 0;
}
static unsigned wildCount(unsigned mask){
    unsigned n=0;for(int j=0;j<6;j++)n+=(mask>>j)&1u;return n;
}
static int wildSave(State *s,unsigned value){
    wchar_t key[96];nqIniKey(key,80);wcscat(key,L"_tracks");
    if(!storeCount(s,key,value))return 0;
    s->wildQuest=value;return 1;
}
static int saveNpcQuests(const State *s){
    if(!s || !s->key[0]) return 0;
    wchar_t key[80], buf[256];
    nqIniKey(key, 80);
    int n = swprintf(buf, 256, L"%u,%u,%u", s->npcQuestCount, s->npcQuestsDone, s->npcOfferPending ? s->npcOfferType : 0);
    for(unsigned i = 0; i < s->npcQuestCount && i < NQ_MAX && n > 0 && n < 240; i++)
        n += swprintf(buf + n, 256 - n, L",%u,%u", s->npcQuestType[i], s->npcQuestStatus[i]);
    if(n>0 && n<220)swprintf(buf+n,256-n,L";%u,%u,%u,%u,%u",s->jobProgress,s->jobDone,s->jobNext,s->castle,s->castleLater);
    return WritePrivateProfileStringW(s->key, key, buf, file);
}

static void loadNpcQuests(State *s){
    if(!s) return;
    s->jobProgress=s->jobDone=s->jobNext=0;
    s->castle=s->castleLater=0;
    s->wildQuest=0;
    InterlockedExchange64(&wildMovie,0);
    g_nqLastSpeech[0]=0;
    s->npcOfferType = 0;
    s->npcOfferPending = 0;
    s->npcQuestCount = 0;
    s->npcQuestsDone = 0;
    s->npcOfferTitle[0] = 0;
    memset(s->npcQuestType, 0, sizeof s->npcQuestType);
    memset(s->npcQuestStatus, 0, sizeof s->npcQuestStatus);
    memset(s->npcQuestTitle, 0, sizeof s->npcQuestTitle);
    strncpy(s->npcWorldId, g_activeWorldId[0] ? g_activeWorldId : "world_default", 63);
    s->npcWorldId[63] = 0;
    if(!s->key[0]) return;
    wchar_t key[80], buf[256] = {0};
    nqIniKey(key, 80);
    wchar_t trackKey[96];swprintf(trackKey,96,L"%ls_tracks",key);
    s->wildQuest=GetPrivateProfileIntW(s->key,trackKey,0,file)&127u;
    GetPrivateProfileStringW(s->key, key, L"", buf, 256, file);
    wchar_t *tail=wcschr(buf,L';');
    if(tail){
        *tail++=0;
        swscanf(tail,L"%u,%u,%u,%u,%u",&s->jobProgress,&s->jobDone,&s->jobNext,&s->castle,&s->castleLater);
        if(s->castle>7)s->castle=0;
        s->jobDone&=7u;s->jobNext%=4u;
    }
    unsigned count = 0, done = 0, offer = 0;
    int got = swscanf(buf, L"%u,%u,%u", &count, &done, &offer);
    if(got < 2) return;
    s->npcQuestsDone = done;
    if(offer && !(offer==NQ_CASTLE && s->castle) && !(offer==NQ_WILD && (s->wildQuest&64))){
        s->npcOfferPending = 1;
        s->npcOfferType = offer;
        wcsncpy(s->npcOfferTitle, nqTitleFor(offer), 47);
        s->npcOfferTitle[47] = 0;
    }
    if(count > NQ_MAX) count = NQ_MAX;
    const wchar_t *p = buf;
    int commas = 0;
    while(*p && commas < 3){ if(*p == L',') commas++; p++; }
    for(unsigned i = 0; i < count && *p; i++){
        unsigned type = 0, status = 0;
        if(swscanf(p, L"%u,%u", &type, &status) < 2) break;
        if(type && status == 1 && !(type==NQ_CASTLE && s->castle==7) && !(type==NQ_WILD && (s->wildQuest&64))){
            unsigned slot = s->npcQuestCount++;
            s->npcQuestType[slot] = type;
            s->npcQuestStatus[slot] = 1;
            wcsncpy(s->npcQuestTitle[slot], nqTitleFor(type), 47);
            s->npcQuestTitle[slot][47] = 0;
        }
        commas = 0;
        while(*p && commas < 2){ if(*p == L',') commas++; p++; }
    }
}

static int nqHasActive(const State *s){
    return s && s->npcQuestCount > 0;
}

static const wchar_t *nqActiveTitle(const State *s){
    if(!s || !s->npcQuestCount) return L"";
    return s->npcQuestTitle[0][0] ? s->npcQuestTitle[0] : nqTitleFor(s->npcQuestType[0]);
}

static void nqOffer(State *s, unsigned type){
    if(!s || !type || retouch) return;
    if(s->npcOfferPending && s->npcOfferType == type) return;
    if(type==NQ_WILD && (s->npcOfferPending || (s->wildQuest&64) || nqFindSlot(s,type)>=0))return;
    s->npcOfferPending = 1;
    s->npcOfferType = type;
    wcsncpy(s->npcOfferTitle, nqTitleFor(type), 47);
    s->npcOfferTitle[47] = 0;
    saveNpcQuests(s);
    wchar_t msg[180];
    swprintf(msg, 180, L"[ThaiRPG] ชาวบ้านมีเควส: %ls  • กด [Y] รับเควส หรือ [N] ไว้ทีหลัง", s->npcOfferTitle);
    queueChat(msg, 1.0f, 0.88f, 0.32f);
    report("npc quest offer", type);
}

static int nqAccept(State *s){
    if(!s || !s->npcOfferPending || !s->npcOfferType) return 0;
    if(s->npcQuestCount >= NQ_MAX){
        queueChat(L"[ThaiRPG] รับเควสไว้ครบแล้ว ทำอันที่มีอยู่ให้เสร็จก่อน", 1.0f, 0.55f, 0.35f);
        return 0;
    }
    if(s->npcOfferType==NQ_WILD && (nqFindSlot(s,NQ_WILD)>=0 || (s->wildQuest&64)))return 0;
    if(s->npcOfferType==NQ_CASTLE){
        if(s->castle || nqFindSlot(s,NQ_CASTLE)>=0)return 0;
        s->castle=1;s->castleLater=0;
    }
    if(villageJob(s->npcOfferType)){
        if(activeJob(s) || (s->jobDone & (1u<<(s->npcOfferType-NQ_WATCH))))return 0;
        s->jobProgress=0;
    }
    if(s->npcOfferType>=NQ_WILD && s->npcOfferType<NQ_CASTLE)s->jobNext=(s->npcOfferType-NQ_WILD+1)%4;
    unsigned slot = s->npcQuestCount++;
    s->npcQuestType[slot] = s->npcOfferType;
    s->npcQuestStatus[slot] = 1;
    wcsncpy(s->npcQuestTitle[slot], s->npcOfferTitle[0] ? s->npcOfferTitle : nqTitleFor(s->npcOfferType), 47);
    s->npcQuestTitle[slot][47] = 0;
    s->npcOfferPending = 0;
    s->npcOfferType = 0;
    s->npcOfferTitle[0] = 0;
    saveNpcQuests(s);
    wchar_t msg[180];
    swprintf(msg, 180, L"[ThaiRPG] รับเควสแล้ว: %ls  • เปิดแผนที่ [M] แล้วไปทำให้สำเร็จ", s->npcQuestTitle[slot]);
    const wchar_t *reply = nqAcceptVillagerLine(s->npcQuestType[slot]);
    if(villageJob(s->npcQuestType[slot]))
        swprintf(msg,180,L"%ls",reply ? reply : jobLine(s->npcQuestType[slot]));
    if(s->npcQuestType[slot]==NQ_CASTLE){
        playStory(1);
        swprintf(msg,180,L"%ls",reply ? reply : castleGoal(1));
    }
    if(s->npcQuestType[slot]==NQ_WILD){
        playStory(0);
        swprintf(msg,180,L"%ls",reply ? reply : L"[ชาวบ้าน] ช่วยจดรอยเท้าสัตว์พิเศษทั้งหกให้ข้าที • เข้าใกล้ 25 บล็อก • ใช้ /wild");
    }
    queueChat(msg, 0.45f, 0.92f, 1.0f);
    queueSound(SFX_QUEST_COMPLETE);
    report("npc quest accepted", s->npcQuestType[slot]);
    return 1;
}

static void nqDecline(State *s){
    if(!s || !s->npcOfferPending) return;
    unsigned declinedType = s->npcOfferType;
    if(s->npcOfferType==NQ_CASTLE)s->castleLater=1;
    if(s->npcOfferType>=NQ_WILD && s->npcOfferType<NQ_CASTLE)s->jobNext=(s->npcOfferType-NQ_WILD+1)%4;
    s->npcOfferPending = 0;
    s->npcOfferType = 0;
    s->npcOfferTitle[0] = 0;
    saveNpcQuests(s);
    queueChat(nqDeclineVillagerLine(declinedType), 0.75f, 0.82f, 0.90f);
}

static int nqFindSlot(const State *s, unsigned type){
    if(!s || !type) return -1;
    for(unsigned i = 0; i < s->npcQuestCount; i++)
        if(s->npcQuestType[i] == type && s->npcQuestStatus[i] == 1) return (int)i;
    return -1;
}

static unsigned nqRewardExp(const State *s, unsigned type){
    unsigned level = (s && s->level) ? s->level : 1;
    unsigned exp = needed(level) * nqExpPct(type) / 100u;
    unsigned ring = s ? s->zoneRing : 0;
    if(ring) exp = exp * (100u + ring * 10u) / 100u;
    if(exp < 40) exp = 40;
    return exp;
}

static unsigned nqRewardGold(const State *s,unsigned type){
    return (type==NQ_CASTLE?500u:40u)+s->level*4u+s->zoneRing*15u;
}

#include "lp/QuestTracker.h"

static int nqComplete(State *s, BYTE *p, unsigned type){
    if(!s || !p) return 0;
    ULONGLONG now = GetTickCount64();
    if(now - g_nqLastCompleteMs < 1200 && (!type || type == g_nqLastCompleteType)) return 0;
    int slot = nqFindSlot(s, type);
    if(slot < 0) return 0;
    if(type==NQ_CASTLE){
        if(s->castle!=6)return 0;
        s->castle=7;playStory(3);
    }
    if(type==NQ_WILD && (s->wildQuest!=63 || !wildSave(s,127)))return 0;
    if(villageJob(type)){
        unsigned bit=1u<<(type-NQ_WATCH);
        if(s->jobProgress<jobGoal(type) || (s->jobDone&bit))return 0;
        s->jobDone|=bit;s->jobProgress=0;
    }
    unsigned doneType = s->npcQuestType[slot];
    unsigned rewardExp = nqRewardExp(s, doneType);
    unsigned rewardGold = nqRewardGold(s,doneType);
    addPlayerGold(p, rewardGold);
    awardKillFull(s, rewardExp, 1, doneType == NQ_BOSS || doneType == NQ_WITCH, 0);
    for(unsigned i = (unsigned)slot; i + 1 < s->npcQuestCount; i++){
        s->npcQuestType[i] = s->npcQuestType[i + 1];
        s->npcQuestStatus[i] = s->npcQuestStatus[i + 1];
        wcsncpy(s->npcQuestTitle[i], s->npcQuestTitle[i + 1], 47);
        s->npcQuestTitle[i][47] = 0;
    }
    if(s->npcQuestCount) s->npcQuestCount--;
    s->npcQuestsDone++;
    s->questBanner = 1;
    s->questUntil = now + 2800;
    saveNpcQuests(s);
    g_nqLastCompleteMs = now;
    g_nqLastCompleteType = doneType;
    queueChat(nqCompleteVillagerLine(doneType), 1.0f, 0.92f, 0.62f);
    wchar_t msg[180];
    swprintf(msg, 180, L"[ThaiRPG] เควสสำเร็จ: %ls! (+%u EXP, +%u ทอง)", nqTitleFor(doneType), rewardExp, rewardGold);
    queueChat(msg, 0.45f, 0.92f, 1.0f);
    queueSound(SFX_QUEST_COMPLETE);
    report("npc quest completed", doneType);
    return 1;
}

static int nqReadWStr(const BYTE *ws, wchar_t *out, size_t cap){
    if(!ws || !out || cap < 2) return 0;
    size_t size = *(const size_t*)(ws + 16);
    size_t res = *(const size_t*)(ws + 24);
    const wchar_t *src = (res >= 8) ? *(const wchar_t* const*)ws : (const wchar_t*)ws;
    if(!src || size == 0 || size >= cap || size > 240) return 0;
    wmemcpy(out, src, size);
    out[size] = 0;
    return (int)size;
}

static int nqReadSpeechText(BYTE *game, wchar_t *out, size_t cap){
    if(!game || !out || cap < 2) return 0;
    out[0] = 0;
    __try {
        BYTE *node = *(BYTE**)(game + 0x118 + 0x318);
        if(!nodeVisible(node)) return 0;
        BYTE *speech = *(BYTE**)(game + 0x118 + 0x300);
        if(!speech) return 0;
        BYTE *first = *(BYTE**)(speech + 0x1E8);
        BYTE *last = *(BYTE**)(speech + 0x1F0);
        if(!first || !last || last <= first) return 0;
        size_t bytes = (size_t)(last - first);
        if(bytes % 0x1B0) return 0;
        int count = (int)(bytes / 0x1B0);
        if(count <= 0 || count > 32) return 0;
        int idx = *(int*)(speech + 0x204);
        if(idx < 0 || idx >= count) idx = 0;
        BYTE *dlg = first + idx * 0x1B0;
        BYTE *head = *(BYTE**)dlg;
        if(!head) return 0;
        BYTE *nodePhrase = *(BYTE**)head;
        size_t used = 0;
        for(int n = 0; n < 12 && nodePhrase && nodePhrase != head; n++){
            wchar_t piece[192];
            if(nqReadWStr(nodePhrase + 16, piece, 192) > 0){
                size_t len = wcslen(piece);
                if(used && used + 1 < cap){ out[used++] = L' '; out[used] = 0; }
                if(used + len >= cap) len = cap - used - 1;
                wmemcpy(out + used, piece, len);
                used += len;
                out[used] = 0;
            }
            nodePhrase = *(BYTE**)nodePhrase;
        }
        return out[0] ? 1 : 0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        out[0] = 0;
        return 0;
    }
}

static volatile LONG g_nqSpeechCompleted;

static int nqTryCompleteSpeech(State *s, BYTE *player, unsigned type){
    if(!type) return 0;
    if(nqComplete(s, player, type)) return 1;
    if(type == NQ_HUNT) return nqComplete(s, player, NQ_BOSS);
    return 0;
}

static void trackWildNpc(State *s){
    if(retouch || g_wgMpClientBypass || !wildEnabled || nqFindSlot(s,NQ_WILD)<0 || s->wildQuest>=63)return;
    for(int i=0;i<WILD_ORIGINAL;i++){
        WildSight sight=wildNearby[i];
        if(!sight.seen || sight.tamed || sight.dist>25 || (s->wildQuest&(1u<<i)))continue;
        if(!wildSave(s,s->wildQuest|(1u<<i)))return;
        wchar_t message[160];
        swprintf(message,160,L"[รอยเท้าทั้งหก] พบ%ls • %u/6%ls",wildBreeds[i].name,wildCount(s->wildQuest),
            s->wildQuest==63?L" • กลับไปคุยกับชาวบ้านเพื่อส่งงาน":L"");
        queueChat(message,.5f,1.f,.84f);
        report("NPC tracks mask",s->wildQuest);
    }
}
static void jobEvent(State *s,unsigned t){
    if(!villageJob(t) || retouch || g_wgMpClientBypass || nqFindSlot(s,t)<0 ||
       s->jobProgress>=jobGoal(t) || strcmp(s->npcWorldId,g_activeWorldId))return;
    s->jobProgress++;
    saveNpcQuests(s);
    wchar_t msg[150];swprintf(msg,150,L"[%ls] %u/%u%ls",nqTitleFor(t),s->jobProgress,jobGoal(t),
        s->jobProgress==jobGoal(t)?L" • กลับไปคุยกับชาวบ้าน":L"");
    queueChat(msg,.5f,1.f,.85f);
}
static void castleAdvance(State *s,int forge,int boss){
    if(!s->castle || s->castle>=6 || retouch || g_wgMpClientBypass ||
       strcmp(s->npcWorldId,g_activeWorldId) || nqFindSlot(s,NQ_CASTLE)<0)return;
    if(forge){
        if(s->castle!=4 || !s->nearSmith)return;
        playStory(2);
    }else if(s->castle<=3){
        if(!s->isNight)return;
    }else if(s->castle!=5 || !boss)return;
    ++s->castle;
    saveNpcQuests(s);
    wchar_t msg[170];
    swprintf(msg,170,L"[คำสาปปราสาทร้าง] %ls",nqCastleWhisper(s->castle));
    queueChat(msg,1.f,.83f,.45f);
    report("castle stage",s->castle);
}
static void villageKill(State *s,int kind,int boss){
    if(kind!=HOSTILE)return;
    castleAdvance(s,0,boss);
    if(s->isNight)jobEvent(s,NQ_WATCH);
    if(boss)jobEvent(s,NQ_WARDEN);
}
static void wildVillager(State *s,BYTE *p){
    if(retouch || g_wgMpClientBypass || !p || s->npcOfferPending)return;
    if(s->castle==6){nqComplete(s,p,NQ_CASTLE);return;}
    unsigned current=activeJob(s);
    if(current && s->jobProgress>=jobGoal(current)){nqComplete(s,p,current);return;}
    if(nqFindSlot(s,NQ_WILD)>=0 && s->wildQuest==63){nqComplete(s,p,NQ_WILD);return;}
    if(s->npcQuestCount>=NQ_MAX)return;
    if(!s->castle && !s->castleLater){
        queueChat(nqOfferVillagerLine(NQ_CASTLE),1,.8f,.45f);
        nqOffer(s,NQ_CASTLE);return;
    }
    s->castleLater=0;
    for(unsigned j=0;j<4;j++){
        unsigned t=NQ_WILD+(s->jobNext+j)%4;
        if(t==NQ_WILD){
            if(!wildEnabled || s->wildQuest>=64 || nqFindSlot(s,t)>=0)continue;
            queueChat(nqOfferVillagerLine(NQ_WILD),1,.9f,.6f);
        }else{
            if(current || (s->jobDone & (1u<<(t-NQ_WATCH))))continue;
            queueChat(nqOfferVillagerLine(t),1,.9f,.6f);
        }
        nqOffer(s,t);return;
    }
    nqVillageChatter(s);
}
static void nqPollSpeech(State *s, BYTE *game, BYTE *player){
    if(!s || !game || retouch) return;
    if(strcmp(s->npcWorldId, g_activeWorldId) != 0) loadNpcQuests(s);
    wchar_t text[256];
    if(!nqReadSpeechText(game, text, 256)){g_nqLastSpeech[0]=0;return;}
    if(!wcscmp(text, g_nqLastSpeech)) return;
    wcsncpy(g_nqLastSpeech, text, 255);
    g_nqLastSpeech[255] = 0;
    unsigned done = nqClassifyComplete(text);
    if(done){
        if(nqTryCompleteSpeech(s, player, done))
            InterlockedExchange(&g_nqSpeechCompleted, 1);
        return;
    }
    unsigned offer = nqClassifySpeech(text);
    if(offer) nqOffer(s, offer);
    else if(!g_nqSoundNew && !g_nqSoundDone)wildVillager(s,player);
}

static void nqPollSounds(State *s, BYTE *player){
    if(!s || !player || retouch) return;
    if(InterlockedExchange(&g_nqSoundNew, 0) && (!s->npcOfferPending || s->npcOfferType>=NQ_WILD))
        nqOffer(s, NQ_MAP);
    if(InterlockedExchange(&g_nqSoundDone, 0)){
        if(InterlockedExchange(&g_nqSpeechCompleted, 0)) return;
        nqComplete(s, player, NQ_MAP);
    } else {
        InterlockedExchange(&g_nqSpeechCompleted, 0);
    }
}

static void hookPlaySfx(void *game, unsigned sfx, void *pos, float vol, float speed, char unk){
    typedef void (*Fn)(void*, unsigned, void*, float, float, char);
    if(!InterlockedCompareExchange(&g_nqSelfSfx, 0, 0)){
        if(sfx == 0x0A)hitArrowCue(pos,GetTickCount64());
        else if(sfx == 0x21) InterlockedExchange(&g_nqSoundNew, 1);
        else if(sfx == 0x1F) InterlockedExchange(&g_nqSoundDone, 1);
    }
    if(g_origPlaySfx) ((Fn)g_origPlaySfx)(game, sfx, pos, vol, speed, unk);
}

static void installNpcQuestHooks(void){
    if(!g_isGameExe || !g_gameBase || retouch) return;
    wgInstallHook(g_gameBase + 0x0A0420, (void*)hookPlaySfx, &g_origPlaySfx, "npc quest sound hook");
}
