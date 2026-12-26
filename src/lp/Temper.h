#pragma once
typedef struct { unsigned win,down,crack,price; } TemperRate;
static const TemperRate temperRates[11]={
    {95,0,0,100},{90,0,0,180},{85,0,0,280},
    {80,5,0,400},{75,8,0,550},{70,10,0,750},
    {60,12,3,1000},{50,15,5,1400},{40,18,7,1900},{30,20,10,2600},{0}
};
enum { HOLD, UP, DOWN, CRACK, GUARDED, REPAIRED };
static unsigned temperPrice(unsigned rank,unsigned rarity,unsigned cracked){
    unsigned price=temperRates[rank].price*(2+rarity)/2;
    return cracked?price/2:price;
}
static int temperRoll(unsigned *rank,unsigned *cracked,unsigned roll,int guard){
    if(*cracked){*cracked=0;return REPAIRED;}
    if(*rank>=10)return HOLD;
    TemperRate r=temperRates[*rank];
    if(roll<r.win){++*rank;return UP;}
    if(roll>=r.win+r.down+r.crack)return HOLD;
    if(guard)return GUARDED;
    if(roll<r.win+r.down){--*rank;return DOWN;}
    *cracked=1;return CRACK;
}
