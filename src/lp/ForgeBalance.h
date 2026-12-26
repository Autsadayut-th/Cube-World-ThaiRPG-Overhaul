#pragma once
// Both hand slots share the same cap. Other slots keep the original ladder.
static int forgeHand(int slot){return slot==5 || slot==6;}
static unsigned forgeChance(int slot,int step){
    return !forgeHand(slot) && step>=0 && step<13 ? 100 : 0;
}
static unsigned forgeFee(unsigned cost,int success){
    return success ? cost : (cost+3u)/4u;
}

static int itemIsPlus(int rarity,unsigned modifier){
    if(rarity<0)return 0;
    return (modifier % ((unsigned)(rarity+1)*10u))==0;
}

static int forgeSuccess(unsigned chance,unsigned roll){
    return chance && roll%100u<chance;
}
static void forgeAdvance(signed char *rarPtr,unsigned *modPtr){
    int rar=*rarPtr;
    if(rar<0)rar=0;
    if(itemIsPlus(rar,*modPtr)){
        if(rar<6){
            rar++;
            *rarPtr=(signed char)rar;
            if(itemIsPlus(rar,*modPtr)){
                if(*modPtr==UINT32_MAX)*modPtr=1u;
                else (*modPtr)++;
            }
        }
    }else{
        unsigned div=(unsigned)(rar+1)*10u;
        unsigned rem=(*modPtr)%div;
        if(rem){
            unsigned add=div-rem;
            if(*modPtr>UINT32_MAX-add)*modPtr-=rem;
            else *modPtr+=add;
        }
    }
}
