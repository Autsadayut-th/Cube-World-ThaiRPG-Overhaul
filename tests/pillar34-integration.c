#include "../src/LevelPoints.c"
#include <assert.h>

int main(void){
    active = 1; inWorld = 1; retouch = 0;
    static BYTE player[0x1600], pet[0x200];
    memset(player, 0, sizeof player);
    memset(pet, 0, sizeof pet);
    pet[0x60] = PET;

    state = (State){0};
    state.player = player;
    state.level = 20;
    state.cls = CLS_WARRIOR;
    state.p4.petLevel = 25;
    state.p4.petSpec = PET_SPEC_STRIKER;
    state.p4.lanternTier = 3;
    state.p4.lanternOn = 1;
    state.hasPetActive = 1;

    // Equip 6 Legend+ Metal pieces -> Set Bonus must apply in bonus()
    for(int s = 1; s <= 6; s++){
        BYTE *it = player + 0x278 + s * 0xA0;
        it[0] = (BYTE)(s <= 2 ? 3 : 4);
        it[0x14] = 3; // Legend
        it[0x1C] = 1; // Iron
    }
    refreshSetBonuses(&state, player);
    assert(state.setBonus.rarTier == 3 && state.setBonus.rarCount == 6);
    assert(state.setBonus.matGroup == 1 && state.setBonus.matCount == 4);

    float atkBase = 100.0f;
    bonus(player, &atkBase, 1);
    assert(atkBase > 110.0f); // Set Bonus + Pet Striker Bond active

    float petAtk = 100.0f, petCrit = 0.05f;
    bonus(pet, &petAtk, 1);
    bonus(pet, &petCrit, 5);
    assert(petAtk > 200.0f); // Player level + Pet Lv.25 + Striker +35%
    assert(petCrit > 0.15f); // Striker crit bonus

    // Verify UI tabs & Pillar 3/4 panel hitboxes + offscreen GDI rendering
    assert(hitTabs(190, 72) == CMD_TAB_STASH);
    assert(hitTabs(250, 72) == CMD_TAB_ADVENTURE);
    assert(hitStash(20, 140) == CMD_STASH_WITHDRAW_BASE);
    assert(hitStash(400, 570) == CMD_RECIPE_SCAN);
    assert(hitStash(600, 570) == CMD_RECIPE_RESTORE);
    assert(hitAdventure(260, 120) == CMD_ADV_UP_BASE);
    assert(hitAdventure(650, 90) == CMD_TRAVEL_BUY_BASE);
    assert(hitAdventure(410, 460) == CMD_PET_SPEC_BASE);
    assert(hitAdventure(40, 530) == CMD_LANTERN_UPGRADE);
    assert(hitAdventure(250, 530) == CMD_LANTERN_TOGGLE);

    HDC d = CreateCompatibleDC(NULL);
    HBITMAP bmp = CreateCompatibleBitmap(d, W, H);
    HGDIOBJ old = SelectObject(d, bmp);
    Panel p = {0};
    p.draft = state;
    p.mode = PANEL_STASH;
    renderStash(d, &p);
    p.mode = PANEL_ADVENTURE;
    renderAdventure(d, &p);
    SelectObject(d, old); DeleteObject(bmp); DeleteDC(d);

    printf("PASS Pillar 3+4 integration: stat callbacks, pet spec/bond, hitboxes, GDI render\n");
    return 0;
}
