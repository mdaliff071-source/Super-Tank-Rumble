#include "BuilderCore.h"
#include <cassert>
using namespace builder;
int main() {
    BuilderCore core;
    PartDef block{"block",1,1,1.0f,{{0,0,UP},{1,0,RIGHT},{0,1,DOWN},{0,0,LEFT}}};
    assert(core.registerPart(block));
    uint32_t a=0,b=0;
    assert(core.place("block",0,0,&a));
    assert(core.place("block",1,0,&b));
    assert(core.joints().size()==1);
    BuildStats s=core.stats();
    assert(s.partCount==2);
    assert(s.connectedGroups==1);
    assert(s.totalMass==2.0f);
    assert(core.movePart(b,2,0));
    assert(core.joints().empty());
    assert(core.stats().connectedGroups==2);
    assert(core.rotatePart(a,1));
    assert(core.removePart(b));
    assert(core.parts().size()==1);
    return 0;
}
