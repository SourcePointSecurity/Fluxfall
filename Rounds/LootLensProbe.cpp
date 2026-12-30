#include "LootLensRules.h"
#include <cstdio>
#include <climits>
using namespace FluxLootLens;
int main(){
 unsigned long long checks=0;
 unsigned priorities=0,silent=0,transfers=0;
 #define MUST(E) do{++checks;if(!(E)){std::printf("bad at line %d\n",__LINE__);return 1;}}while(0)
 for(int grade=0;grade<=11;++grade)for(int flags=0;flags<=All;++flags)for(int mode=0;mode<=Quiet;++mode){
  FPolicy Plan{mode,flags,(grade+flags)%12,flags%5};
  MUST(Plan.Sane());
  for(int row=0;row<Rules;++row){
   FPolicy Copy=Plan;Copy.Set(row,1);MUST(Copy.Sane()&&!Copy.Same(Plan));
   Copy.Set(row,-1);MUST(Copy.Same(Plan));
  }
  for(int bits=0;bits<128;++bits){
   FEvent Hit{(bits&1)!=0,(bits&2)!=0,(bits&4)!=0,(bits&8)!=0,(bits&16)!=0,(bits&32)!=0,(bits&64)!=0,grade};
   const auto X=Judge(Plan,Hit,true,false);
   const auto Y=Judge(Plan,Hit,false,false);
   const auto Z=Judge(Plan,Hit,true,true);
   const int mask=mode?((bits|(grade>=Plan.Floor?128:0))&flags):0;
   MUST(X.Bits==mask&&Y.Bits==mask&&Z.Bits==mask);
   MUST(X.Active()==(mask!=0)&&!Y.Quieted&&!Z.Quieted);
   if(X.Active()){
    MUST((mask&(1<<X.Label))!=0);
    if(mask&(1<<Ordered))MUST(X.Label==Ordered);
    else if(mask&(1<<Marked))MUST(X.Label==Marked);
    ++priorities;
   }
   MUST(X.Quieted==(mode==Quiet&&mask==0&&(bits&79)==0));
   silent+=X.Quieted;
  }
 }
 for(int route=0;route<=Two;++route)for(int held=-5;held<9;++held)for(int flags=0;flags<8;++flags){
  const auto pay=Preview({Priority,7,3,route},held,flags&1,flags&2,flags&4);
  const bool earn=route&&(flags&3)==1;
  MUST((pay.Value>0)==earn);
  MUST(pay.Prior>=0&&pay.After>=0&&pay.After<4);
  MUST(pay.Value+pay.Prior==pay.After+(pay.Due()?4:0));
  MUST(!pay.Due()||pay.XP==Bonus[route]);
  MUST(Retained(pay,true)==pay.After);
  MUST(!pay.Due()||Retained(pay,false)==3);
  ++transfers;
 }
 MUST(!Bounded(-1,1,100)&&!Bounded(100,1,100)&&Bounded(INT_MAX-1,60,INT_MAX)==1);
 MUST(!Bounded(0,-4,4)&&!Bounded(20,9,-4));
 MUST(!Judge({Quiet,332,0,0},FEvent{},true,false).Quieted);
 std::printf("PASS Loot priorities checks=%llu highlights=%u quiet=%u transfers=%u\n",checks,priorities,silent,transfers);
}
