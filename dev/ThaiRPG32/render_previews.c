#include "../../src/LevelPoints.c"

unsigned char paintSkillFx(void *swap,float r,float g,float b,float flashAlpha,float edgeAlpha,float burstProgress,float pulsePhase){
    (void)swap;(void)r;(void)g;(void)b;(void)flashAlpha;(void)edgeAlpha;(void)burstProgress;(void)pulsePhase;
    return 1;
}
static void saveBmp32(const wchar_t *,const unsigned *,int,int);
static const wchar_t *hudPath;
unsigned char paintOverlay(void *swap,const void *pixels,int w,int h,int hud,int dirty,int showCursor,int cx,int cy,float *outRect){
    if((hud==2||hud==6) && hudPath)saveBmp32(hudPath,pixels,w,h);
    (void)swap;(void)pixels;(void)w;(void)h;(void)hud;(void)dirty;(void)showCursor;(void)cx;(void)cy;(void)outRect;
    return 1;
}

static void saveBmp32(const wchar_t *path, const unsigned *argb, int w, int h){
    FILE *f = _wfopen(path, L"wb");
    if(!f) return;
    BITMAPFILEHEADER bfh = {0};
    BITMAPINFOHEADER bih = {0};
    bfh.bfType = 0x4D42;
    bfh.bfOffBits = sizeof(bfh) + sizeof(bih);
    bfh.bfSize = bfh.bfOffBits + (DWORD)(w * h * 4);
    bih.biSize = sizeof(bih);
    bih.biWidth = w;
    bih.biHeight = -h; // top-down
    bih.biPlanes = 1;
    bih.biBitCount = 32;
    bih.biCompression = BI_RGB;
    fwrite(&bfh, 1, sizeof(bfh), f);
    fwrite(&bih, 1, sizeof(bih), f);
    fwrite(argb, 4, (size_t)(w * h), f);
    fclose(f);
}

static void compositeAndSave(const wchar_t *outPath, const unsigned *srcPixels, int w, int h, int pad){
    int cw = w + pad * 2, ch = h + pad * 2;
    unsigned *canvas = (unsigned*)calloc((size_t)(cw * ch), sizeof(unsigned));
    if(!canvas) return;
    // Bright Cube World sky + voxel forest backdrop so Alpha translucent black panels pop!
    for(int y = 0; y < ch; y++){
        float fy = (float)y / (float)(ch > 1 ? ch - 1 : 1);
        int bgR, bgG, bgB;
        if(fy < 0.38f){
            float t = fy / 0.38f;
            bgR = (int)(32 + t * 52);
            bgG = (int)(122 + t * 58);
            bgB = (int)(214 + t * 28);
        }else{
            float t = (fy - 0.38f) / 0.62f;
            bgR = (int)(44 - t * 14);
            bgG = (int)(138 - t * 44);
            bgB = (int)(40 - t * 12);
        }
        for(int x = 0; x < cw; x++){
            int grid = (((x / 20) + (y / 20)) & 1) ? 8 : 0;
            unsigned r = (unsigned)min(255, bgR + grid);
            unsigned g = (unsigned)min(255, bgG + grid);
            unsigned b = (unsigned)min(255, bgB + grid);
            canvas[y * cw + x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
    for(int y = 0; y < h; y++){
        for(int x = 0; x < w; x++){
            unsigned s = srcPixels[y * w + x];
            unsigned sa = (s >> 24) & 0xFF;
            if(sa == 0) continue;
            unsigned dst = canvas[(y + pad) * cw + (x + pad)];
            unsigned sr = (s >> 16) & 0xFF, sg = (s >> 8) & 0xFF, sb = s & 0xFF;
            unsigned dr = (dst >> 16) & 0xFF, dg = (dst >> 8) & 0xFF, db = dst & 0xFF;
            unsigned rr = (sr * sa + dr * (255 - sa)) / 255;
            unsigned rg = (sg * sa + dg * (255 - sa)) / 255;
            unsigned rb = (sb * sa + db * (255 - sa)) / 255;
            canvas[(y + pad) * cw + (x + pad)] = 0xFF000000u | (rr << 16) | (rg << 8) | rb;
        }
    }
    saveBmp32(outPath, canvas, cw, ch);
    free(canvas);
}

static void renderPanelToBmp(const wchar_t *path, int w, int h, int mode, Panel *p){
    HDC d = CreateCompatibleDC(NULL);
    BITMAPINFO info = {0};
    info.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
    unsigned *pixels = NULL;
    HBITMAP bmp = CreateDIBSection(d, &info, DIB_RGB_COLORS, (void**)&pixels, NULL, 0);
    HGDIOBJ old = SelectObject(d, bmp);
    if(mode == PANEL_STATUS) render(d, p);
    else if(mode == PANEL_QUESTS) renderQuests(d, p);
    else if(mode == PANEL_FORGE) renderForge(d, p);
    else if(mode == PANEL_SETTINGS) renderSettings(d, p);
    else if(mode == PANEL_WORLDS) renderWorldSelect(d, p);
    GdiFlush();
    for(int i = 0; i < w * h; i++) pixels[i] = resolveAlphaPixel(pixels[i] & 0xffffff);
    compositeAndSave(path, pixels, w, h, 20);
    SelectObject(d, old);
    DeleteObject(bmp);
    DeleteDC(d);
}

int wmain(int argc, wchar_t **argv){
    if(argc==4 && !wcscmp(argv[1],L"--mini")){
        loadThaiFont(argv[2]);hudPath=argv[3];miniVisible=1;miniSerial=1;
        mini.yaw=-30;mini.playerX=mini.px=-1112374;mini.playerY=mini.py=-5530783;mini.minutes=20*60+3;
        for(int y=0;y<MINI_ROWS;y++)for(int x=0;x<MINI_COLS;x++){
            int river=abs(x-38-(int)(16*sin(y*.06)));
            mini.terrain[y*MINI_COLS+x]=river<7?0x277ebb:river<9?0xe6c283:
                abs(x-95)<2||abs(y-70)<2?0xe2b273:
                (x/8+y/8)%4==0?0x357048:0x75a446;
        }
        mini.dots[0]=(MiniDot){16,-35,1};mini.dots[1]=(MiniDot){-18,16,2};mini.n=2;
        drawMiniFrame(NULL);return 0;
    }
    if(argc==2){hudPath=argv[1];active=1;state.player=&state;state.level=46;state.xp=83;multiplier=5;state.nearSmith=1;initMonsterConfigDefaults(&mCfg);drawLevelBar(NULL);return 0;}
    if(argc < 3){
        wprintf(L"Usage: render_previews.exe <fontPath> <outDir>\n");
        return 1;
    }
    const wchar_t *fontPath = argv[1];
    const wchar_t *outDir   = argv[2];
    loadThaiFont(fontPath);
    initMonsterConfigDefaults(&mCfg);
    multiplier = 2;
    showHud = 1;
    showTracker = 1;

    Panel p;
    memset(&p, 0, sizeof p);
    p.step = 10;
    p.draft.level = 128;
    p.draft.base = 1;
    p.draft.extra = 127;
    p.draft.xp = 1840;
    p.draft.cls = CLS_ROGUE;
    p.draft.spec = 1; // Ninja
    p.draft.race = RACE_ELF;
    p.draft.gems = 16;
    p.draft.gold = 12450;
    p.draft.nearSmith = NPC_SMITHY;
    p.draft.zoneRing = 2;
    p.draft.questsDone = 19;
    p.draft.stats = (HuntStats){642, 88, 19, 54, 14};

    p.draft.points[0] = 20; // HP
    p.draft.points[1] = 35; // Attack
    p.draft.points[2] = 0;  // Spell
    p.draft.points[3] = 15; // Armor
    p.draft.points[4] = 10; // Resist
    p.draft.points[5] = 12; // Regen
    p.draft.points[6] = 5;  // ManaGen

    p.draft.skills[0] = 18; // Crit
    p.draft.skills[1] = 12; // Leech
    p.draft.skills[2] = 15; // Agility
    p.draft.skills[3] = 10; // Luck
    p.draft.skills[4] = 20; // Rogue Mastery

    p.draft.quests[0] = (QuestSlot){9, 14, 3};
    p.draft.quests[1] = (QuestSlot){2, 3, 2};
    p.draft.quests[2] = (QuestSlot){1, 2, 3};
    p.draft.quests[3] = (QuestSlot){18, 24, 4};

    static const int rar[9] = {1, 2, 1, 2, 3, 4, 3, 2, 0};
    static const int pls[9] = {1, 0, 0, 1, 0, 1, 1, 0, 1};
    for(int i = 0; i < FORGE_SLOTS; i++){
        int step = rar[i] * 2 + pls[i];
        p.draft.forge[i].present = (i != 8);
        p.draft.forge[i].rarity  = rar[i];
        p.draft.forge[i].isPlus  = pls[i];
        p.draft.forge[i].step    = step;
        p.draft.forge[i].cost    = (step < 9) ? forgeStepCosts[step] : 0;
    }

    wchar_t path[MAX_PATH];

    // 1. Status Panel [P] — hovering Skill 4 (Class Mastery) to show Alpha Tooltip
    p.mode = PANEL_STATUS; p.hover = 24;
    swprintf(path, MAX_PATH, L"%ls\\ingame_status_P.bmp", outDir);
    renderPanelToBmp(path, W, H, PANEL_STATUS, &p);

    // 1b. Status Panel [P] — default Summary View (no hover)
    p.mode = PANEL_STATUS; p.hover = 0;
    swprintf(path, MAX_PATH, L"%ls\\ingame_status_P_summary.bmp", outDir);
    renderPanelToBmp(path, W, H, PANEL_STATUS, &p);

    // 2. Quest Board [L]
    p.mode = PANEL_QUESTS; p.hover = CMD_QROW_BASE + 2; // Boss Quest
    swprintf(path, MAX_PATH, L"%ls\\ingame_quests_L.bmp", outDir);
    renderPanelToBmp(path, QW, QH, PANEL_QUESTS, &p);

    // 3. Blacksmith Forge [U]
    p.mode = PANEL_FORGE; p.hover = CMD_FORGE_BASE + 4; // Shoulder Epic -> Epic+
    swprintf(path, MAX_PATH, L"%ls\\ingame_forge_U.bmp", outDir);
    renderPanelToBmp(path, FW, FH, PANEL_FORGE, &p);

    // 3b. In-Game Settings & WorldGen [O]
    p.mode = PANEL_SETTINGS; p.hover = CMD_WG_SEED_RAND;
    resetSettingsDraft(&p.cfg);
    p.cfg.killMult = 3;
    p.cfg.wg.enableWorldGen = 1;
    p.cfg.wg.noOcean = 1;
    p.cfg.wg.unrestrictedSpawn = 1;
    p.cfg.wg.autoRandomSeed = 1;
    p.cfg.wg.biomeMode = WG_BIOME_RING_RPG;
    p.cfg.wg.terrainScalePct = 125;
    p.cfg.wg.extraMobSpawns = 2;
    p.cfg.wg.worldSeed = 48291735;
    p.draft.worldSeed = 26879;
    p.draft.curBiome = BIOME_WOODLANDS;
    g_biomeHookReady = 1;
    g_terrainHookReady = 1;
    swprintf(path, MAX_PATH, L"%ls\\ingame_settings_O.bmp", outDir);
    renderPanelToBmp(path, SW, SH, PANEL_SETTINGS, &p);

    // 3c. In-Game World Selection (Mode A) & Create World (Mode B)
    memset(&p.ws, 0, sizeof p.ws);
    strcpy(p.ws.reg.activeId, "world_default");
    p.ws.reg.count = 3;
    strcpy(p.ws.reg.worlds[0].id, "world_default");
    p.ws.reg.worlds[0].cellId = 0;
    wcscpy(p.ws.reg.worlds[0].name, L"โลกหลัก (โลกเดิม)");
    p.ws.reg.worlds[0].seed = 48291735; p.ws.reg.worlds[0].enableWorldGen = 1;
    p.ws.reg.worlds[0].noOcean = 1; p.ws.reg.worlds[0].unrestrictedSpawn = 1;
    p.ws.reg.worlds[0].biomeMode = WG_BIOME_RING_RPG; p.ws.reg.worlds[0].terrainScalePct = 125;
    p.ws.reg.worlds[0].extraMobSpawns = 2; p.ws.reg.worlds[0].dbExists = 1; p.ws.reg.worlds[0].dbSizeBytes = 2411724;
    strcpy(p.ws.reg.worlds[0].createdAt, "2026-12-20 14:10"); strcpy(p.ws.reg.worlds[0].lastPlayed, "2026-12-24 13:10");

    strcpy(p.ws.reg.worlds[1].id, "world_20261224_131500_412");
    p.ws.reg.worlds[1].cellId = 1;
    wcscpy(p.ws.reg.worlds[1].name, L"แดนหิมะนิรันดร์");
    p.ws.reg.worlds[1].seed = 7771234; p.ws.reg.worlds[1].enableWorldGen = 1;
    p.ws.reg.worlds[1].noOcean = 1; p.ws.reg.worlds[1].unrestrictedSpawn = 1;
    p.ws.reg.worlds[1].biomeMode = WG_BIOME_FROZEN; p.ws.reg.worlds[1].terrainScalePct = 150;
    p.ws.reg.worlds[1].extraMobSpawns = 3; p.ws.reg.worlds[1].dbExists = 1; p.ws.reg.worlds[1].dbSizeBytes = 942080;
    strcpy(p.ws.reg.worlds[1].createdAt, "2026-12-23 19:20"); strcpy(p.ws.reg.worlds[1].lastPlayed, "2026-12-24 11:45");

    strcpy(p.ws.reg.worlds[2].id, "world_20261224_132000_889");
    p.ws.reg.worlds[2].cellId = 2;
    wcscpy(p.ws.reg.worlds[2].name, L"ภูเขาไฟทมิฬ");
    p.ws.reg.worlds[2].seed = 9912041; p.ws.reg.worlds[2].enableWorldGen = 1;
    p.ws.reg.worlds[2].noOcean = 0; p.ws.reg.worlds[2].unrestrictedSpawn = 1;
    p.ws.reg.worlds[2].biomeMode = WG_BIOME_DARK; p.ws.reg.worlds[2].terrainScalePct = 125;
    p.ws.reg.worlds[2].extraMobSpawns = 4; p.ws.reg.worlds[2].dbExists = 0;
    strcpy(p.ws.reg.worlds[2].createdAt, "2026-12-24 13:20"); strcpy(p.ws.reg.worlds[2].lastPlayed, "2026-12-24 13:20");

    wcscpy(p.ws.charSummary, L"ตัวละครช่อง #1 • โจร (นินจา) Lv.128");
    p.mode = PANEL_WORLDS; p.ws.selectedIdx = 0; p.ws.createMode = 0; p.hover = CMD_WS_ENTER;
    swprintf(path, MAX_PATH, L"%ls\\ingame_world_select.bmp", outDir);
    renderPanelToBmp(path, WW, WH, PANEL_WORLDS, &p);

    p.ws.createMode = 1; p.ws.focusField = 1; p.ws.caretOn = 1;
    wcscpy(p.ws.newName, L"หุบเขามรกต");
    wcscpy(p.ws.newSeedStr, L"61842907");
    initWorldGenDefaults(&p.ws.newWg);
    p.ws.newWg.enableWorldGen = 1; p.ws.newWg.noOcean = 1; p.ws.newWg.unrestrictedSpawn = 1;
    p.ws.newWg.biomeMode = WG_BIOME_LUSH; p.ws.newWg.terrainScalePct = 125; p.ws.newWg.extraMobSpawns = 2;
    p.ws.newWg.worldSeed = 61842907;
    p.hover = CMD_WS_CREATE_CONFIRM;
    swprintf(path, MAX_PATH, L"%ls\\ingame_world_create.bmp", outDir);
    renderPanelToBmp(path, WW, WH, PANEL_WORLDS, &p);

    // 4. In-Game Alpha HUD
    {
        HDC d = CreateCompatibleDC(NULL);
        BITMAPINFO info = {0};
        info.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), HUD_W, -HUD_H, 1, 32, BI_RGB};
        unsigned *pixels = NULL;
        HBITMAP bmp = CreateDIBSection(d, &info, DIB_RGB_COLORS, (void**)&pixels, NULL, 0);
        HGDIOBJ old = SelectObject(d, bmp);
        SetBkMode(d, TRANSPARENT);
        wchar_t buf[96];

        box(d, 0, 0, HUD_W, HUD_H, VOID_BG);
        alphaFrame(d, 0, 0, HUD_W, 112, EDGE, CW_GLASS);
        SelectObject(d, getFont(FONT_HUD16));
        swprintf(buf, 96, L"LV.%u • %ls", p.draft.level, specTitle(p.draft.cls, p.draft.spec));
        label(d, 12, 8, 186, 20, buf, ALPHA_OR, DT_LEFT);
        SelectObject(d, getFont(FONT_SMALL));
        swprintf(buf, 96, L"เหลือ %u แต้ม [P]", available(&p.draft));
        label(d, 194, 8, 150, 20, buf, MINT, DT_RIGHT);

        int bx = 12, by = 32, bw = HUD_W - 24, bh = 18;
        box(d, bx, by, bw, bh, INK);
        box(d, bx + 1, by + 1, bw - 2, bh - 2, EDGE);
        box(d, bx + 2, by + 2, bw - 4, bh - 4, RGB(12, 18, 26));
        unsigned total = needed(p.draft.level);
        int filled = (int)((uint64_t)(bw - 4) * p.draft.xp / total);
        vGrad(d, bx + 2, by + 2, filled, bh - 4, RGB(98, 202, 255), RGB(28, 112, 208));
        box(d, bx + 2, by + 2, filled, 2, RGB(184, 238, 255));
        SelectObject(d, getFont(FONT_TINY));
        swprintf(buf, 96, L"EXP %u/%u • [F7] x%u", p.draft.xp, total, multiplier);
        label(d, bx, by - 1, bw, bh + 1, buf, WHITE, DT_CENTER);

        alphaTile(d, 12, 56, 44, IC_ULT, RGB(162, 72, 234), RGB(76, 24, 132), 0, 0, 1, 0, L"X", NULL);
        SelectObject(d, getFont(FONT_TINY));
        swprintf(buf, 96, L"%ls R2 • EXP x2.0", zoneTitle(2));
        label(d, 64, 58, HUD_W - 76, 18, buf, GOLD, DT_LEFT);
        swprintf(buf, 96, L"[L] ล่ามอน %u/%u • บอส %u/%u", p.draft.quests[0].progress, p.draft.quests[0].target, p.draft.quests[2].progress, p.draft.quests[2].target);
        label(d, 64, 79, HUD_W - 76, 18, buf, CYAN, DT_LEFT);

        alphaFrame(d, 0, 118, HUD_W, 36, GOLD, CW_GLASS);
        SelectObject(d, getFont(FONT_SMALL));
        swprintf(buf, 96, L"[U] %lsอยู่ใกล้ — กด U ตีบวกอุปกรณ์", smithNpcTitle(NPC_SMITHY));
        label(d, 10, 120, HUD_W - 20, 30, buf, GOLD, DT_CENTER);

        SelectObject(d, old);
        GdiFlush();
        for(int i = 0; i < HUD_W * HUD_H; i++) pixels[i] = resolveAlphaPixel(pixels[i] & 0xffffff);
        swprintf(path, MAX_PATH, L"%ls\\ingame_hud.bmp", outDir);
        compositeAndSave(path, pixels, HUD_W, HUD_H, 20);
        DeleteObject(bmp);
        DeleteDC(d);
    }

    // 5. Boss Health Bar (Phase 2 Enraged) + Mythic Radar Preview
    {
        HDC d = CreateCompatibleDC(NULL);
        BITMAPINFO info = {0};
        info.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), BOSS_W, -BOSS_H, 1, 32, BI_RGB};
        unsigned *pixels = NULL;
        HBITMAP bmp = CreateDIBSection(d, &info, DIB_RGB_COLORS, (void**)&pixels, NULL, 0);
        HGDIOBJ old = SelectObject(d, bmp);
        RadarState rs;
        memset(&rs, 0, sizeof rs);
        rs.hasBoss = 1;
        rs.bossHP = 1280.0f;
        rs.bossMaxHP = 3500.0f;
        rs.bossFlags = NAMED_BOSS;
        rs.bossEnraged = 1;
        rs.bossDist = 24;
        rs.bossDir = 0; // North
        strcpy(rs.bossName, "Gorgoroth");
        rs.hasMythic = 1;
        rs.mythicDist = 42;
        rs.mythicDir = 1; // NE
        renderBossOverlay(d, &rs, 1);
        SelectObject(d, old);
        GdiFlush();
        for(int i = 0; i < BOSS_W * BOSS_H; i++) pixels[i] = resolveAlphaPixel(pixels[i] & 0xffffff);
        swprintf(path, MAX_PATH, L"%ls\\ingame_boss_radar.bmp", outDir);
        compositeAndSave(path, pixels, BOSS_W, BOSS_H, 20);
        DeleteObject(bmp);
        DeleteDC(d);
    }

    wprintf(L"RENDERED_7_ALPHA_BMPS_OK\n");
    return 0;
}
