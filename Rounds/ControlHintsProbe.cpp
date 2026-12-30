#include "ControlHints.h"
#include "HudLayout.h"
#include <cstdio>
#include <cstdlib>
namespace {
int Count=0;
void Check(bool Good,const char* Label){
 ++Count;if(Good)return;
 std::fprintf(stderr,"Control hint check %d failed (%s)\n",Count,Label);std::exit(2);
}
void Cards(){
 for(int Wave=1;Wave<=4;++Wave)for(int Tick=0;Tick<209;++Tick)for(int Mask=0;Mask<256;++Mask){
  const bool Mute=Mask&1,Lesson=Mask&2,Practice=Mask&4,Compact=Mask&8,Safe=Mask&16,Air=Mask&32,Action=Mask&64,Gear=Mask&128;
  const float Age=Tick*.1f;
  const auto C=ControlHints::Resolve(Wave,Age,Mute,Lesson,Practice,Compact,Safe,Air,Action,Gear);
  Check(C.Quiet!=C.Reference,"single card style");
  Check(!(C.Melee&&C.Paths),"one reminder at a time");
  Check(!(C.Melee&&(Wave!=1||Mute||Lesson||Action||Practice||Compact||Air||Age<5||Age>=9)),"strike reminder");
  Check(!(C.Paths&&(Compact||(!Practice&&(Mute||Lesson||Action||Air||Age<9)))),"branch reminder");
  Check(C.Reference||(!Practice&&!Lesson&&!Safe),"practice and during lessons");
  Check(!C.Quiet||(!Practice&&!Lesson&&!Safe&&(Wave!=1||Age>=5||Mute)),"compact controls during battle");
  Check(C.Air==Air,"air coaching");
  Check(C.Weapon||(!Gear&&Age>=4),"weapon upgrades");
  Check((CampaignHud::Help(1,true,!Practice,Lesson)>0)==(Practice||Lesson),"aim fade and teaching");
  Check(CampaignHud::Help(1,false,!Practice,Lesson)==1.f,"fade off");
 }
}
void Banks(){
 for(int H=1440;H<=3840;++H)for(int T=0;T<16;++T){
  const float Height=H*.5f;
  const bool Song=T&1,Note=T&2,Receipt=T&4,Busy=T&8;
  const auto B=ControlHints::Place(Height,Song,Note,Receipt,Busy);
  const float Top=B.Base-(B.Inline?34.f:126.f);
  Check(B.Base<=Height-137,"mana lane");
  Check(Top>=Height*.5f+94,"reticle clearance");
  if(Song)Check(B.Base<=Height-169,"combo visible");
  if(Note)Check(B.Base<=Height-207||Top>=Height-171,"spell or sigil notice");
  if(Receipt)Check(B.Base<=Height*.5f+152||Top>=Height*.5f+189,"loot, melee and gun parts");
  if(Busy)Check(Top>=Height*.5f+118,"lens charge and mastery");
  Check(!T||B.Inline,"collapse occupied rows");
 }
}
}
int main(){
 Cards();Banks();
 std::printf("PASS %d control display assertions\n",Count);
}
