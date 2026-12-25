#include "BuilderCore.h"
#include <cassert>
using namespace builder;
static PartDef block(){return PartDef{"block",1,1,1.0f,{{0,0,UP},{1,0,RIGHT},{0,1,DOWN},{0,0,LEFT}}};}
int main(){BuilderCore c;assert(c.registerPart(block()));uint32_t a=0,b=0;
 assert(c.place("block",0,0,&a));assert(c.place("block",1,0,&b));assert(c.joints().size()==1);assert(c.joints()[0].strong);assert(c.setJointStateAt(1,0,false));assert(!c.joints()[0].strong);assert(c.stats().connectedGroups==1);
 assert(c.movePart(b,3,0));assert(c.joints().empty());assert(c.stats().connectedGroups==2);
 assert(c.movePart(b,1,0));assert(c.joints().size()==1&&c.joints()[0].strong);assert(c.setJointStateAt(1,0,false));assert(c.joints()[0].strong==false);assert(c.movePart(b,1,0));assert(!c.joints()[0].strong);assert(c.setJointStateAt(1,0,true));assert(c.joints()[0].strong);assert(c.stats().connectedGroups==1);assert(c.rotatePart(a,1));assert(c.rotatePart(a,-1));
 assert(c.canPlace("block",0,0)); // layered modules may occupy the same footprintassert(c.removePart(b));assert(c.stats().partCount==1&&c.stats().totalMass==1.0f);
 PartDef bad{"bad",1,1,1,{{0,1,UP}}};assert(!c.registerPart(bad));
 PartDef inner{"inner",2,2,1,{{1,1,UP},{1,1,RIGHT},{1,1,DOWN},{1,1,LEFT}}};assert(c.registerPart(inner));
 BuilderCore rotated;PartDef bar{"bar",2,1,2.0f,{{1,0,UP},{2,0,RIGHT},{1,1,DOWN},{0,0,LEFT}}};assert(rotated.registerPart(bar));assert(rotated.registerPart(block()));uint32_t barId=0,blockId=0;assert(rotated.place("bar",0,0,&barId));assert(rotated.place("block",2,0,&blockId));assert(rotated.rotatePart(barId,1));assert(rotated.movePart(barId,1,0));assert(rotated.parts()[0].x==1&&rotated.parts()[0].y==0);
 return 0;}
