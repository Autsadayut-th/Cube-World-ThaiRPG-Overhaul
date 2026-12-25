#include "../../dev/CWSDK73/cwsdk.h"
#include <cstdio>
int main(){ std::unordered_map<IntVector2,cube::Zone*> m; m[IntVector2(12,34)]=(cube::Zone*)123; auto head=((void***)&m)[1]; auto n=(int*)head[0]; printf("size %zu node %d %d %d\n",((size_t*)&m)[2],n[4],n[5],n[6]);printf("zones %zx cs %zx fields %zx yaw %zx worldtime %zx guiScale %zx\n",offsetof(cube::World,zones),offsetof(cube::World,zones_critical_section),offsetof(cube::Zone,fields),offsetof(cube::Creature,entity_data)+offsetof(cube::Creature::EntityData,yaw),offsetof(cube::World,state)+offsetof(cube::World::WorldState,time),offsetof(cube::GUI,scale));printf("gui %zx open %zx worldmap %zx rot %zx\n",offsetof(cube::Game,gui),offsetof(cube::GUI,map_open),offsetof(cube::Game,worldmap),offsetof(cube::WorldMap,rotation));}


