// ThaiRPG v3.8 — in-process world.db hot-swap (no cubeworld.exe restart)
// Keeps separate Save\ThaiRPG_Worlds\<id>.db files. Does not mutate 163 vanilla noise values.
#pragma once

enum {
    HS_WORLD_DB          = 0x3B8,
    HS_WORLD_SQLITE      = 0x3C0,
    HS_WORLD_MESH_CS     = 0x3C8,
    HS_WORLD_ZONES_CS    = 0x3F0,
    HS_WORLD_CS2         = 0x418,
    HS_WORLD_LOCAL       = 0x448,
    HS_WORLD_CREATURES   = 0x40,
    HS_WORLD_CREATURE_N  = 0x48,
    HS_WORLD_ZONES       = 0x460,
    HS_WORLD_ZONE_HEAD   = 0x468,
    HS_WORLD_NAME_SIZE   = 0x210,
    HS_WORLD_STATE       = 0x08,
    HS_HOST_WORLD        = 0x6F0,
    HS_RVA_LOCK_MESH     = 0x2ABB70,
    HS_RVA_UNLOCK_MESH   = 0x2B9890,
    HS_RVA_LOCK_ZONES    = 0x2ABB80,
    HS_RVA_UNLOCK_ZONES  = 0x2B98A0,
    HS_RVA_ZONE_SAVE     = 0x2D3E20,
    HS_RVA_ZONE_ERASE    = 0x2ABD20,
    HS_RVA_SAVE_STATE    = 0x2D38E0,
    HS_RVA_LOAD_STATE    = 0x2B98B0,
    HS_RVA_DB_OPEN       = 0x67070,
    HS_RVA_SQLITE_CLOSE  = 0x1EB6C0,
    HS_RVA_MAP_CLEAR_A   = 0x8A830,
    HS_RVA_MAP_CLEAR_B   = 0x3D6C0,
    HS_RVA_GAME_FREE     = 0x392BE8,
    HS_RVA_REMOVE_CREATURE = 0x2D2260,
    HS_RVA_WORKER_FLAG_SITE = 0x84340,
    HS_RVA_WORKER_PAUSE  = 0x5514C7
};

typedef struct {
    union { char sso[16]; char *ptr; } u;
    size_t size;
    size_t cap;
} HsMsvcStrA;

static volatile LONG g_wsHotSwapBusy;
static volatile LONG g_hsWorldsLocked;
static volatile LONG g_zoneGenActive;
typedef void *(*HsZoneGenFn)(void *self, int x, int y);
static HsZoneGenFn g_origZoneGen;

static void *hookZoneGen(void *self, int x, int y){
    void *ret = NULL;
    InterlockedIncrement(&g_zoneGenActive);
    __try {
        if(!InterlockedCompareExchange(&g_wsHotSwapBusy, 0, 0) && g_origZoneGen)
            ret = g_origZoneGen(self, x, y);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        ret = NULL;
    }
    InterlockedDecrement(&g_zoneGenActive);
    return ret;
}

static int hsWaitZoneGenIdle(void){
    DWORD start = GetTickCount();
    while(InterlockedCompareExchange(&g_zoneGenActive, 0, 0) != 0){
        if(GetTickCount() - start > 8000u) return 0;
        Sleep(1);
    }
    return 1;
}

static void installZoneGenHook(void){
    if(!g_isGameExe || !g_gameBase) return;
    wgInstallHook(g_gameBase + 0xE9530, (void*)hookZoneGen, (void**)&g_origZoneGen, "hotswap zone worker hook");
}

// Cube World's 3 background mesh/zone workers (0x83CA6, 0x842D0, 0x84F70) all check
// g_gameBase + 0x5514C7 at the top of their loop and Sleep(100) while non-zero.
// Setting it before freeing zones prevents 0x842D0 from crashing at +0x84A4A.
static int hsPauseWorkers(BYTE *outPrev){
    static const BYTE kExpect[7] = { 0x80, 0x3D, 0x80, 0xD1, 0x4C, 0x00, 0x00 };
    if(!g_isGameExe || !g_gameBase) return 0;
    __try {
        if(memcmp(g_gameBase + HS_RVA_WORKER_FLAG_SITE, kExpect, sizeof kExpect) != 0)
            return 0;
        volatile BYTE *flag = (volatile BYTE*)(g_gameBase + HS_RVA_WORKER_PAUSE);
        if(outPrev) *outPrev = *flag;
        *flag = 1;
        MemoryBarrier();
        return 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

static void hsResumeWorkers(int paused, BYTE prev){
    if(!paused || !g_isGameExe || !g_gameBase) return;
    __try {
        volatile BYTE *flag = (volatile BYTE*)(g_gameBase + HS_RVA_WORKER_PAUSE);
        *flag = prev;
        MemoryBarrier();
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
}

static int hsFileExistsW(const wchar_t *path){
    DWORD a;
    if(!path || !path[0]) return 0;
    a = GetFileAttributesW(path);
    return (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : 0;
}

static int hsSwapWorldDbFiles(const char *oldId, const char *targetId){
    if(!oldId || !targetId || !g_wsGameDir[0]) return 0;
    return wpSafeSwapWorldDb(g_wsGameDir, oldId, targetId);
}

static int hsCommitActiveWorld(const WorldProfile *target, WorldRegistry *reg){
    WorldRegistry local;
    WorldRegistry *use = reg;
    int ti;
    if(!target || !wsIsValidId(target->id)) return 0;
    if(!use){
        if(!wsLoadRegistry(&local, &wgCfg)) return 0;
        use = &local;
    }
    strncpy(use->activeId, target->id, sizeof(use->activeId) - 1);
    use->activeId[sizeof(use->activeId) - 1] = 0;
    ti = wsFindById(use, target->id);
    if(ti >= 0) wsFormatNow(use->worlds[ti].lastPlayed, sizeof use->worlds[ti].lastPlayed);
    if(!wsSaveRegistry(use)) return 0;
    strncpy(g_activeWorldId, target->id, sizeof(g_activeWorldId) - 1);
    g_activeWorldId[sizeof(g_activeWorldId) - 1] = 0;
    g_activeCellId = target->cellId;
    wsProfileToWorldGen(target, &wgCfg);
    wgCfg.autoRandomSeed = 0u;
    saveWorldGenConfig(file, &wgCfg);
    if(g_wsGameDir[0]){
        wchar_t modsDir[MAX_PATH], iniPath[MAX_PATH];
        swprintf(modsDir, MAX_PATH, L"%ls\\Mods", g_wsGameDir);
        CreateDirectoryW(modsDir, NULL);
        swprintf(iniPath, MAX_PATH, L"%ls\\Mods\\LevelPoints.ini", g_wsGameDir);
        saveWorldGenConfig(iniPath, &wgCfg);
    }
    wsRefreshDbStats(use);
    return 1;
}

static void hsInitWorldDbPath(HsMsvcStrA *s){
    memset(s, 0, sizeof *s);
    memcpy(s->u.sso, "Save/world.db", 13);
    s->size = 13;
    s->cap = 15;
}

static BYTE *hsClientWorld(BYTE *game){
    BYTE *world = NULL;
    if(!game) return NULL;
    __try { world = *(BYTE**)(game + 8); } __except(EXCEPTION_EXECUTE_HANDLER){ world = NULL; }
    return world;
}

static void hsSyncHomeForActiveWorld(BYTE *game, const WorldProfile *target){
    wchar_t charKey[80] = {0};
    BYTE *clientNow = hsClientWorld(game);
    BYTE *playerNow = NULL;
    State homeProbe;
    unsigned cellId = target ? target->cellId : 0u;
    memset(&homeProbe, 0, sizeof homeProbe);
    __try { playerNow = clientNow ? *(BYTE**)(clientNow + HS_WORLD_LOCAL) : NULL; }
    __except(EXCEPTION_EXECUTE_HANDLER) { playerNow = NULL; }
    if(playerNow) wsBuildCharKeyFromPlayer(game, playerNow, charKey, 80);
    if(!charKey[0]){
        AcquireSRWLockShared(&lock);
        wcsncpy(charKey, state.key, 79);
        charKey[79] = 0;
        ReleaseSRWLockShared(&lock);
    }
    if(cellId > 0u){
        int ox = 0, oy = 0;
        wsCellOriginRegion(cellId, &ox, &oy);
        homeProbe.hasHome = 1;
        homeProbe.homeX = ox;
        homeProbe.homeY = oy;
        if(charKey[0]){
            wcsncpy(homeProbe.key, charKey, 79);
            homeProbe.key[79] = 0;
            saveHomeRegion(&homeProbe);
        }
        AcquireSRWLockExclusive(&lock);
        state.hasHome = 1;
        state.homeX = ox;
        state.homeY = oy;
        state.hasRegion = 0;
        ReleaseSRWLockExclusive(&lock);
        wgSetActiveCellBounds(cellId, ox, oy, WS_CELL_RADIUS_REGIONS);
        InterlockedExchange(&g_wgHomeX, (LONG)ox);
        InterlockedExchange(&g_wgHomeY, (LONG)oy);
        InterlockedExchange(&g_wgHomeValid, 1);
        return;
    }
    wgSetActiveCellBounds(0u, 0, 0, 0);
    if(charKey[0]){
        wcsncpy(homeProbe.key, charKey, 79);
        homeProbe.key[79] = 0;
        loadHomeRegion(&homeProbe);
    }
    AcquireSRWLockExclusive(&lock);
    state.hasHome = homeProbe.hasHome;
    state.homeX = homeProbe.homeX;
    state.homeY = homeProbe.homeY;
    state.hasRegion = 0;
    ReleaseSRWLockExclusive(&lock);
    if(homeProbe.hasHome){
        InterlockedExchange(&g_wgHomeX, (LONG)homeProbe.homeX);
        InterlockedExchange(&g_wgHomeY, (LONG)homeProbe.homeY);
        InterlockedExchange(&g_wgHomeValid, 1);
    }else{
        InterlockedExchange(&g_wgHomeValid, 0);
    }
}

static void hsMovePlayerIntoTargetCell(BYTE *game, const WorldProfile *target){
    BYTE *clientNow = hsClientWorld(game);
    BYTE *playerNow = NULL;
    int64_t curX = 0, curY = 0, curZ = 0, dx = 0, dy = 0, dz = 0;
    wchar_t charKey[80] = {0};
    if(!game || !target || !clientNow) return;
    __try {
        playerNow = *(BYTE**)(clientNow + HS_WORLD_LOCAL);
        if(playerNow){
            curX = *(int64_t*)(playerNow + 0x10);
            curY = *(int64_t*)(playerNow + 0x18);
            curZ = *(int64_t*)(playerNow + 0x20);
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { playerNow = NULL; }
    if(!playerNow) return;
    wsBuildCharKeyFromPlayer(game, playerNow, charKey, 80);
    if(wsPosInWorldCell(target->cellId, curX, curY)){
        if(charKey[0]) wsSaveCharWorldPos(file, charKey, target->id, curX, curY, curZ);
        return;
    }
    if(charKey[0] && wsLoadCharWorldPos(file, charKey, target->id, &dx, &dy, &dz) &&
       wsPosInWorldCell(target->cellId, dx, dy)){
        wsApplyTeleport(game, playerNow, dx, dy, dz, 1);
        return;
    }
    wsFindSafeSpawnInCell(clientNow, target->cellId, &dx, &dy, &dz);
    wsApplyTeleport(game, playerNow, dx, dy, dz, 1);
    if(charKey[0]) wsSaveCharWorldPos(file, charKey, target->id, dx, dy, dz);
}

static BYTE *hsHostWorld(BYTE *game){
    if(!game || !g_isGameExe) return NULL;
    return game + HS_HOST_WORLD;
}

static int hsWorldLooksValid(BYTE *world){
    int ok = 0;
    if(!world) return 0;
    __try {
        BYTE *head = *(BYTE**)(world + HS_WORLD_ZONE_HEAD);
        (void)head;
        ok = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER){ ok = 0; }
    return ok;
}

static void *hsSqlite(BYTE *world){
    void *db = NULL;
    if(!world) return NULL;
    __try { db = *(void**)(world + HS_WORLD_SQLITE); } __except(EXCEPTION_EXECUTE_HANDLER){ db = NULL; }
    return db;
}

static void hsLockWorld(BYTE *world){
    if(!world || !g_gameBase) return;
    ((void(*)(void*))(g_gameBase + HS_RVA_LOCK_MESH))(world);
    ((void(*)(void*))(g_gameBase + HS_RVA_LOCK_ZONES))(world);
    EnterCriticalSection((CRITICAL_SECTION*)(world + HS_WORLD_CS2));
}

static void hsUnlockWorld(BYTE *world){
    if(!world || !g_gameBase) return;
    LeaveCriticalSection((CRITICAL_SECTION*)(world + HS_WORLD_CS2));
    ((void(*)(void*))(g_gameBase + HS_RVA_UNLOCK_ZONES))(world);
    ((void(*)(void*))(g_gameBase + HS_RVA_UNLOCK_MESH))(world);
}

static void hsSaveWorldIfNamed(BYTE *world){
    size_t nameSize = 0;
    if(!world || !g_gameBase) return;
    __try { nameSize = *(size_t*)(world + HS_WORLD_NAME_SIZE); } __except(EXCEPTION_EXECUTE_HANDLER){ nameSize = 0; }
    if(!nameSize) return;
    ((void(*)(void*, void*))(g_gameBase + HS_RVA_SAVE_STATE))(world, world + HS_WORLD_STATE);
}

static void hsUnloadAllZones(BYTE *world){
    int guard = 0;
    int ownsDb;
    if(!world || !g_gameBase) return;
    ownsDb = hsSqlite(world) != NULL;
    while(guard++ < 4096){
        BYTE *head = NULL, *node = NULL, *zone = NULL, *erased = NULL;
        __try {
            head = *(BYTE**)(world + HS_WORLD_ZONE_HEAD);
            if(!head) break;
            node = *(BYTE**)head;
            if(!node || node == head) break;
            zone = *(BYTE**)(node + 0x18);
        } __except(EXCEPTION_EXECUTE_HANDLER){ break; }
        ((void(*)(void*, void**, void*))(g_gameBase + HS_RVA_ZONE_ERASE))(world + HS_WORLD_ZONES, (void**)&erased, node);
        if(zone){
            if(ownsDb){
                ((void(*)(void*, void*))(g_gameBase + HS_RVA_ZONE_SAVE))(world, zone);
            }
            {
                void **vt = NULL;
                __try { vt = *(void***)zone; } __except(EXCEPTION_EXECUTE_HANDLER){ vt = NULL; }
                if(vt && vt[0]) ((void(*)(void*, int))vt[0])(zone, 1);
            }
        }
    }
}

static void hsPruneCreatures(BYTE *world){
    BYTE *local = NULL, *sent = NULL, *node = NULL;
    BYTE *doomed[1024];
    int n = 0, guard = 0;
    if(!world || !g_gameBase) return;
    __try {
        local = *(BYTE**)(world + HS_WORLD_LOCAL);
        sent = *(BYTE**)(world + HS_WORLD_CREATURES);
    } __except(EXCEPTION_EXECUTE_HANDLER){ return; }
    if(!sent) return;
    __try { node = *(BYTE**)sent; } __except(EXCEPTION_EXECUTE_HANDLER){ return; }
    while(node && node != sent && guard++ < 8192 && n < 1024){
        BYTE *next = NULL, *cr = NULL;
        __try {
            next = *(BYTE**)node;
            cr = *(BYTE**)(node + 0x10);
        } __except(EXCEPTION_EXECUTE_HANDLER){ break; }
        if(cr && cr != local) doomed[n++] = cr;
        node = next;
    }
    for(int i = 0; i < n; i++){
        __try {
            ((void(*)(void*, void*))(g_gameBase + HS_RVA_REMOVE_CREATURE))(world, doomed[i]);
        } __except(EXCEPTION_EXECUTE_HANDLER) {}
    }
}

static void hsCloseSqlite(BYTE *world){
    void *db = hsSqlite(world);
    if(!db || !g_gameBase) return;
    ((void(*)(void*))(g_gameBase + HS_RVA_SQLITE_CLOSE))(db);
    __try { *(void**)(world + HS_WORLD_SQLITE) = NULL; } __except(EXCEPTION_EXECUTE_HANDLER){}
}

static int hsOpenSqlite(BYTE *world){
    HsMsvcStrA path;
    char ok = 0;
    if(!world || !g_gameBase) return 0;
    hsInitWorldDbPath(&path);
    ok = ((char(*)(void*, void*))(g_gameBase + HS_RVA_DB_OPEN))(world + HS_WORLD_DB, &path);
    return ok ? 1 : 0;
}

static void hsClearWorldState(BYTE *world){
    if(!world || !g_gameBase) return;
    __try {
        *(int*)(world + HS_WORLD_STATE) = 0;
        *(float*)(world + HS_WORLD_STATE + 4) = 0.0f;
    } __except(EXCEPTION_EXECUTE_HANDLER){ return; }
    ((void(*)(void*))(g_gameBase + HS_RVA_MAP_CLEAR_A))(world + 0x10);
    ((void(*)(void*))(g_gameBase + HS_RVA_MAP_CLEAR_B))(world + 0x20);
    ((void(*)(void*))(g_gameBase + HS_RVA_MAP_CLEAR_B))(world + 0x30);
}

static void hsLoadWorldState(BYTE *world){
    if(!world || !g_gameBase) return;
    ((void(*)(void*))(g_gameBase + HS_RVA_LOAD_STATE))(world);
}

static void hsUnlockPrepared(BYTE *client, BYTE *host){
    if(host && host != client) hsUnlockWorld(host);
    if(client) hsUnlockWorld(client);
}

static int hsPrepareWorldsForSwap(BYTE *game, BYTE **outClient, BYTE **outHost, int *outClientDb, int *outHostDb){
    BYTE *client = hsClientWorld(game);
    BYTE *host = hsHostWorld(game);
    int clientDb = 0, hostDb = 0;
    if(!hsWorldLooksValid(client)) return 0;
    if(host && host != client && !hsWorldLooksValid(host)) host = NULL;
    if(outClient) *outClient = client;
    if(outHost) *outHost = host;

    // Zone workers copy zone pointers, unlock, then keep reading them.
    // Freeing zones while that worker is still running crashes at cubeworld+0xDFBD5.
    if(!hsWaitZoneGenIdle()) return 0;

    hsLockWorld(client);
    if(host && host != client) hsLockWorld(host);
    InterlockedExchange(&g_hsWorldsLocked, 1);

    clientDb = hsSqlite(client) != NULL;
    hostDb = host && host != client && hsSqlite(host) != NULL;
    if(outClientDb) *outClientDb = clientDb;
    if(outHostDb) *outHostDb = hostDb;

    if(clientDb) hsSaveWorldIfNamed(client);
    if(hostDb) hsSaveWorldIfNamed(host);

    hsUnloadAllZones(client);
    hsPruneCreatures(client);
    if(host && host != client){
        hsUnloadAllZones(host);
        hsPruneCreatures(host);
    }

    if(clientDb) hsSaveWorldIfNamed(client);
    if(hostDb) hsSaveWorldIfNamed(host);

    if(clientDb) hsCloseSqlite(client);
    if(hostDb) hsCloseSqlite(host);

    if(outClient) *outClient = client;
    if(outHost) *outHost = host;
    if(outClientDb) *outClientDb = clientDb;
    if(outHostDb) *outHostDb = hostDb;
    return 1;
}

static int hsReopenWorldsAfterSwap(BYTE *client, BYTE *host, int clientDb, int hostDb, int unlockAfter){
    int ok = 1;
    if(clientDb){
        if(!hsOpenSqlite(client)) ok = 0;
        else {
            hsClearWorldState(client);
            hsLoadWorldState(client);
        }
    }
    if(hostDb && host && host != client){
        if(!hsOpenSqlite(host)) ok = 0;
        else {
            hsClearWorldState(host);
            hsLoadWorldState(host);
        }
    }
    if(unlockAfter){
        if(host && host != client) hsUnlockWorld(host);
        if(client) hsUnlockWorld(client);
        InterlockedExchange(&g_hsWorldsLocked, 0);
    }
    return ok;
}

static int hsRecoverOpenWorld(BYTE *client, BYTE *host, int clientDb, int hostDb){
    int ok = 1;
    __try {
        ok = hsReopenWorldsAfterSwap(client, host, clientDb, hostDb, 1);
    } __except(EXCEPTION_EXECUTE_HANDLER){
        hsUnlockPrepared(client, host);
        InterlockedExchange(&g_hsWorldsLocked, 0);
        ok = 0;
    }
    return ok;
}

static int hsHotSwapWorldDb(BYTE *game, const WorldProfile *target, int slot, int fromSrc){
    BYTE *client = NULL, *host = NULL;
    int clientDb = 0, hostDb = 0;
    int prepared = 0, swapped = 0, ok = 0;
    int workersPaused = 0;
    BYTE prevWorkerPause = 0;
    char oldId[64];
    (void)fromSrc;
    if(!game || !target || !g_isGameExe || !g_gameBase) return 0;
    strncpy(oldId, g_activeWorldId, 63);
    oldId[63] = 0;

    InterlockedExchange(&g_wsHotSwapBusy, 1);
    // Pause background mesh/zone workers (0x83CA6, 0x842D0, 0x84F70) and stop new zone gen work
    // so freeing zones cannot race with +0xDFBD5 or +0x84A4A.
    workersPaused = hsPauseWorkers(&prevWorkerPause);
    if(!hsWaitZoneGenIdle()){
        hsResumeWorkers(workersPaused, prevWorkerPause);
        InterlockedExchange(&g_wsHotSwapBusy, 0);
        report("hotswap zone worker busy", 1);
        return 0;
    }
    if(workersPaused) Sleep(250);
    InterlockedExchange(&g_wgInMenu, 1);
    if(!menuVisible(game)) wsGoToStartMenu(game);

    __try {
        prepared = hsPrepareWorldsForSwap(game, &client, &host, &clientDb, &hostDb);
    } __except(EXCEPTION_EXECUTE_HANDLER){
        prepared = 0;
    }
    if(!prepared){
        if(client && InterlockedCompareExchange(&g_hsWorldsLocked, 0, 0)){
            int reopenClient = hsSqlite(client) == NULL;
            int reopenHost = host && host != client && hsSqlite(host) == NULL;
            if(reopenClient || reopenHost) hsRecoverOpenWorld(client, host, reopenClient, reopenHost);
            else {
                hsUnlockPrepared(client, host);
                InterlockedExchange(&g_hsWorldsLocked, 0);
            }
        }
        hsResumeWorkers(workersPaused, prevWorkerPause);
        InterlockedExchange(&g_wsHotSwapBusy, 0);
        report("hotswap prepare failed", 1);
        return 0;
    }

    swapped = hsSwapWorldDbFiles(oldId, target->id);
    if(!swapped){
        hsRecoverOpenWorld(client, host, clientDb, hostDb);
        hsResumeWorkers(workersPaused, prevWorkerPause);
        InterlockedExchange(&g_wsHotSwapBusy, 0);
        report("hotswap file swap failed", 1);
        return 0;
    }

    __try {
        ok = hsReopenWorldsAfterSwap(client, host, clientDb, hostDb, 1);
    } __except(EXCEPTION_EXECUTE_HANDLER){
        hsUnlockPrepared(client, host);
        InterlockedExchange(&g_hsWorldsLocked, 0);
        ok = 0;
    }

    if(!ok){
        hsSwapWorldDbFiles(target->id, oldId);
        hsRecoverOpenWorld(client, host, clientDb, hostDb);
        hsResumeWorkers(workersPaused, prevWorkerPause);
        InterlockedExchange(&g_wsHotSwapBusy, 0);
        report("hotswap reopen failed", 2);
        return 0;
    }

    if(!hsCommitActiveWorld(target, NULL)){
        hsCloseSqlite(client);
        if(host && host != client) hsCloseSqlite(host);
        hsSwapWorldDbFiles(target->id, oldId);
        hsRecoverOpenWorld(client, host, clientDb, hostDb);
        hsResumeWorkers(workersPaused, prevWorkerPause);
        InterlockedExchange(&g_wsHotSwapBusy, 0);
        report("hotswap registry commit failed", 1);
        return 0;
    }

    hsSyncHomeForActiveWorld(game, target);
    wgApplySeedTerrain(game, wgCfg.enableWorldGen ? wgCfg.worldSeed : 0u);
    g_spawnUnlockReady = applyUnrestrictedSpawnPatch(wgCfg.enableWorldGen && wgCfg.unrestrictedSpawn);

    if(slot >= 0){
        InterlockedExchange(&g_wgInMenu, 0);
        if(!wsEnterWorldWithSlot(game, slot)){
            InterlockedExchange(&g_wgInMenu, menuVisible(game) ? 1 : 0);
            hsResumeWorkers(workersPaused, prevWorkerPause);
            InterlockedExchange(&g_wsHotSwapBusy, 0);
            report("hotswap enter slot failed", (unsigned)slot);
            return 0;
        }
        hsMovePlayerIntoTargetCell(game, target);
        g_wsConfirmed = 1;
        g_wsPrevInMenu = 0;
        strncpy(g_wsPendingRestoreWorldId, target->id, sizeof(g_wsPendingRestoreWorldId) - 1);
        g_wsPendingRestoreWorldId[sizeof(g_wsPendingRestoreWorldId) - 1] = 0;
    }

    hsResumeWorkers(workersPaused, prevWorkerPause);
    InterlockedExchange(&g_wsHotSwapBusy, 0);
    report("hotswap world db", wgCfg.worldSeed);
    return 1;
}
