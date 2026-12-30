#pragma once
// Portable half of Loot priorities. All promotion decisions use the receipt,
// not the gun's later state. Never removes inventory or changes a loot roll.
namespace FluxLootLens
{
 enum EMotive:int {Discovery,Quality,Affix,Marked,Affinity,Patron,Ordered,Threshold,Filters};
 enum EMode:int {Classic,Priority,Quiet};
 enum ETutor:int {Off,Firearm,Edge,One,Two};
 constexpr int FloorDefault=4,Complete=4,All=(1<<Filters)-1,Everyday=All^(1<<Affinity);
 constexpr int Bonus[]={0,60,5,12,12};
 constexpr int ClearPrice(int Mode){return Mode>=Off&&Mode<=Two?Bonus[Mode]:0;}
 constexpr int Shift(int N,int Mod){return (N%Mod+Mod)%Mod;}
 constexpr int Fix(int Value,int Hi,int Default=0){return Value<0||Value>Hi?Default:Value;}
 struct FPolicy
 {
  int Mode=Classic,Flags=Everyday,Floor=FloorDefault,Study=Off;
  constexpr bool Sane()const{
   return Mode>=Classic&&Mode<=Quiet&&Flags>=0&&Flags<=All&&Floor>=0&&Floor<12&&Study>=Off&&Study<=Two;
  }
  constexpr bool Has(int Id)const{return Id>=0&&Id<Filters&&(Flags&(1<<Id))!=0;}
  constexpr bool Same(const FPolicy& B)const{return Mode==B.Mode&&Flags==B.Flags&&Floor==B.Floor&&Study==B.Study;}
  constexpr void Set(int Row,int Step){
   if(!Sane()||!Step)return;
   if(Row==0)Mode=Shift(Mode+Step,3);
   else if(Row==1)Study=Shift(Study+Step,5);
   else if(Row==2)Floor=Shift(Floor+Step,12);
   else if(Row>=3&&Row<3+Filters)Flags^=1<<(Row-3);
  }
 };
 struct FEvent
 {
  bool Fresh=false,Promoted=false,Improved=false,Watch=false,Fits=false,Favorite=false,Requested=false;
  int Grade=0;
  bool IsGain()const{return Fresh||Promoted||Improved;}
 };
 struct FMatch
 {
  int Bits=0,Label=-1;
  bool Quieted=false;
  bool Active()const{return Label>=0;}
 };
 inline FMatch Judge(FPolicy Plan,const FEvent& Hit,bool Common,bool Share){
  if(!Plan.Sane()||Plan.Mode==Classic||Hit.Grade<0||Hit.Grade>11)return {};
  const bool Tests[]={Hit.Fresh,Hit.Promoted,Hit.Improved,Hit.Watch,Hit.Fits,Hit.Favorite,Hit.Requested,Hit.Grade>=Plan.Floor};
  constexpr int PriorityList[]={Ordered,Marked,Discovery,Quality,Affix,Patron,Affinity,Threshold};
  FMatch Match;
  for(int Rule:PriorityList)if(Plan.Has(Rule)&&Tests[Rule]){
   Match.Bits|=1<<Rule;
   if(Match.Label<0)Match.Label=Rule;
  }
  // Only the ordinary enemy's repeat toast can be suppressed. A new
  // copy, upgrade, order, watched gun or earned payment is always shown.
  Match.Quieted=Plan.Mode==Quiet&&!Match.Active()&&Common&&!Share&&!Hit.IsGain()&&!Hit.Requested&&!Hit.Watch;
  return Match;
 }
 struct FTransfer
 {
  int Prior=0,Value=0,Route=Off,XP=0,After=0;
  bool Due()const{return XP>0;}
 };
 constexpr FTransfer Preview(FPolicy Plan,int Bank,bool Foe,bool Fresh,bool Improved){
  const int Old=Fix(Bank,Complete-1);
  if(!Plan.Sane()||Plan.Study==Off||!Foe||Fresh)return {Old,0,Off,0,Old};
  const int Add=Improved?1:2;
  const bool Due=Old+Add>=Complete;
  return {Old,Add,Plan.Study,Due?Bonus[Plan.Study]:0,Old+Add-(Due?Complete:0)};
 }
 constexpr int Bounded(int Held,int Yield,int Max){
  return Held<0||Held>=Max||Yield<1?0:(Yield<Max-Held?Yield:Max-Held);
 }
 constexpr int Retained(FTransfer T,bool Paid){
  return T.Due()&&!Paid?Complete-1:T.After;
 }
 constexpr int Rules=Filters+3;
 static_assert(Filters==8&&Rules==11&&All==255);
 static_assert(Preview({Quiet,0,3,Edge},3,true,false,false).After==1);
}
