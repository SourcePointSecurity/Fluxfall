#include "VocationKeys.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
int main(){
 using namespace FluxPathKeys;
 long calls=0;
 for (int hz: {20,24,30,60,90,120,144,165,240})
 for(int hold=0;hold<=hz*2;++hold)
 for(int variant=0;variant<8;++variant)
 for(int flags=1;flags<32;++flags){
   FGrip g;
   bool legal=LivePad(!(flags&1),flags&2,flags&4,flags&8,flags&16);
   assert(!legal);
   g.Step({true,true,true,false,bool(variant&1)});
   for(int i=0;i<hold;++i)g.Step({true,false,true,false,false,false,false,false,1.f/hz});
   const auto out=g.Step({legal,bool(variant&1),false,true,true,bool(variant&1),bool(variant&2),bool(variant&4)});
   assert(!out.Mask&&out.Branch<0&&!out.Swap&&!out.Signature&&!g.Armed&&!g.Open());
   assert(!g.Step({true,false,true,false,false,true}).Mask);
   assert(!g.Step({true,false,false,true}).Swap);
   assert(g.Step({true,true,false,true}).Swap);
   assert(g.Step({true,true,true,false,true}).Signature);
   assert(!g.Step({true,false,false,true}).Swap);
   assert(g.Step({true,true,false,true,false,false,false,true}).Branch==2);
   ++calls;
 }
 std::printf("PASS %ld interrupted holds, 9 rates, 31 outages, 8 chords, zero crossed releases, fresh taps accepted.\n",calls);
}
