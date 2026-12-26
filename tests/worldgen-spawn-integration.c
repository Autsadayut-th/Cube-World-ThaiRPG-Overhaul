#include "../src/LevelPoints.c"
#include <assert.h>

int main(void){
    // Verify Poisson-style 3x3 local-maximum filter prevents checkerboard/grid spawning
    enum { N = 64 };
    unsigned char grid[N][N];
    for(unsigned ring = 1; ring <= 4; ring++){
        int total = 0;
        for(int y = 0; y < N; y++){
            for(int x = 0; x < N; x++){
                grid[y][x] = (unsigned char)wgZoneAllowsOrganicPack(x - 32, y - 32, 12345u, ring, ring);
                total += grid[y][x];
            }
        }
        // Check ZERO adjacent zones (orthogonal or diagonal) ever both spawn
        for(int y = 0; y < N; y++){
            for(int x = 0; x < N; x++){
                if(!grid[y][x]) continue;
                for(int dy = -1; dy <= 1; dy++){
                    for(int dx = -1; dx <= 1; dx++){
                        if(!dx && !dy) continue;
                        int nx = x + dx, ny = y + dy;
                        if(nx >= 0 && nx < N && ny >= 0 && ny < N){
                            assert(!grid[ny][nx]);
                        }
                    }
                }
            }
        }
        // Natural sparse density (~5%..14% of 4096 zones), never dense grid
        assert(total >= 180 && total <= 620);
        printf("Ring %u organic packs: %d/%d zones (%.1f%%), 0 adjacent overlaps\n",
               ring, total, N * N, (100.0 * total) / (N * N));
    }

    // Verify Ring 0 with extra=0 spawns nothing
    assert(!wgZoneAllowsOrganicPack(0, 0, 12345u, 0, 0));

    // Verify friendly NPC town zone detection
    static _Alignas(16) BYTE zoneTest[0x500], head[64], node[64], sp[0x950];
    memset(zoneTest, 0, sizeof zoneTest);
    memset(head, 0, sizeof head);
    memset(node, 0, sizeof node);
    memset(sp, 0, sizeof sp);
    *(BYTE**)(zoneTest + 0x460) = head;
    *(BYTE**)(head + 8) = node;
    *(BYTE**)(node + 0x28) = sp;
    *(int*)(sp + 0x1C) = HOSTILE;
    assert(!zoneHasFriendlyNpc(zoneTest));
    *(int*)(sp + 0x1C) = 3; // NPC
    assert(zoneHasFriendlyNpc(zoneTest));
    *(int*)(sp + 0x1C) = 4; // NPCInteract
    assert(zoneHasFriendlyNpc(zoneTest));

    puts("PASS organic worldgen spawn: Poisson spacing, 0 checkerboard, town NPC safe");
    return 0;
}
