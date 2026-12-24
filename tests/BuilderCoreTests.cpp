#include "BuilderCore.h"
#include <cassert>
using namespace builder;
static PartDef block(){return PartDef{"block",1,1,1.0f,{{0,0,UP},{1,0,RIGHT},{0,1,DOWN},{0,0,LEFT}}};}
int main(){BuilderCore c;assert(c.registerPart(block()));uint32_t a=0,b=0;
 assert(c.place("block",0,0,&a));assert(c.place("block",1,0,&b));assert(c.joints().size()==1);assert(c.stats().connectedGroups==1);
 assert(c.movePart(b,3,0));assert(c.joints().empty());assert(c.stats().connectedGroups==2);
 assert(c.movePart(b,1,0));assert(c.stats().connectedGroups==1);assert(c.rotatePart(a,1));assert(c.rotatePart(a,-1));
 assert(!c.canPlace("block",0,0));assert(c.removePart(b));assert(c.stats().partCount==1&&c.stats().totalMass==1.0f);
 PartDef bad{"bad",1,1,1,{{0,1,UP}}};assert(!c.registerPart(bad));return 0;}
