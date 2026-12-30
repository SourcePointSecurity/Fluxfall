#include "AttireRules.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>

namespace A=FluxAttire;
int main(){
 unsigned tested=0,sets=0,tiers=0,items=0,legacy=0;
 auto issue=[&](const char* What,int Id,int Slot,int Detail=0){
  std::printf("FAIL %s id=%d slot=%d detail=%d after %u checks\n",What,Id,Slot,Detail,tested);
  return 1;
 };
 std::set<std::string> Labels;
 for(int Id=0;Id<A::Count;++Id){
  ++items;
  const int Cut=A::CutOf(Id),Set=A::Set(Id),Place=A::SlotOf(Id);
  const bool Band=A::Ring(Id);
  if(Place<0||Place>A::Body||Cut<0||Cut>=A::Options(Place)||Set<0||Set>=A::Cuts||A::Item(Place,Cut)!=Id||
    A::Primary(Id)<0||A::Primary(Id)>=A::Stats||A::Wear(Id)==0||A::Wear(Id)>255||
    A::ReadWear(Place,A::Wear(Id))!=Id||A::Cost(Id,0)!=(Band?30:40))
   return issue("base",Id,Place,Cut);
  std::string Title=Band?A::BandNames[Cut]:std::string(A::Sets[Set])+" "+A::Location[Place];
  if(!Labels.insert(Title).second)return issue("duplicate title",Id,Place);
  for(int Slot=0;Slot<A::Places;++Slot){
   ++tested;
   if(A::Fits(Slot,Id)!=(Band?Slot>=A::Body:Slot==Place))return issue("wrong slot",Id,Slot);
   if(!A::Fits(Slot,Id))continue;
   for(int Dye=0;Dye<A::Dyes;++Dye)for(int V=0;V<64;++V){
    ++tested;
    const int Code=A::Pack(Id,Dye,V);
    if(!A::Legal(V,6)){
     if(Code)return issue("overspend",Id,Slot,V);
     continue;
    }
    if(A::Unpack(Code)!=Id||A::DyeOf(Code)!=Dye||A::Tree(Code)!=V||!A::Shape(Slot,Code))
     return issue("packing",Id,Slot,Code);
    if(Id<128){
     if(Code!=((Id+1)|(Dye<<8)|(V<<12))||A::Wear(Id)!=Id+1||A::Set(Id)!=Id%8||
        (Slot<14?Id!=Slot*8+Cut:Id!=112+Cut))return issue("changed legacy bytes",Id,Slot);
     ++legacy;
    }
   }
  }
  for(int Tier=0;Tier<A::Tiers;++Tier)for(int XP:A::XP)for(int V=0;V<64;++V){
   ++tiers;
   A::FBenefits B{};
   B.Add(Id,Tier,XP,V);
   if(!A::Legal(V,A::Limit(XP))){
    if(B.Worn)return issue("unearned points",Id,Tier,V);
   }else{
    if(B.Worn!=1||B.Pieces[Set]!=1||B.Get(A::Primary(Id))<=0)return issue("benefits",Id,Tier,V);
    for(int N=0;N<A::Stats;++N)if(B.Get(N)<0||B.Get(N)>135)return issue("stat cap",Id,N);
   }
  }
 }
 for(int Slot=0;Slot<A::Places;++Slot){
  std::set<int> Codes;
  for(int I=0;I<A::Options(Slot);++I){
   const int Key=A::Item(Slot,I),Value=A::Wear(Key);
   if(!Codes.insert(Value).second||A::ReadWear(Slot,Value)!=Key)return issue("slot alias",Key,Slot);
  }
  for(int Byte=0;Byte<=255;++Byte){
   const int Key=A::ReadWear(Slot,Byte);
   if(A::Fits(Slot,Key)&&A::Wear(Key)!=Byte)return issue("alternate encodings",Key,Slot,Byte);
  }
 }
 for(int I=0;I<A::Cuts;++I){
  A::FBenefits Worn{};
  std::set<int> Members;
  for(int N=0;N<16;++N){
   const int Key=A::Member(I,N);
   ++sets;
   if(!Members.insert(Key).second||A::Set(Key)!=I)return issue("targeted award",Key,I);
   Worn.Add(Key,5,2700,15);
   if(Worn.Bonus(I)!=(N<2?0:N<5?1:2))return issue("tier threshold",Key,I);
   if(A::SlotOf(Key)==A::Cloak&&A::Cape(Key)!=(I<8?-1:I-8))return issue("cape assignment",Key,I);
  }
 }
 for(int Offset=0;Offset<32;++Offset){
  std::array<int,A::Places> Kit{};
  for(int Slot=0;Slot<A::Places;++Slot)
   Kit[Slot]=A::Pack(A::Item(Slot,(Slot+Offset)%A::Options(Slot)),8,15);
  if(!A::ValidKit(Kit.data(),int(Kit.size())))return issue("legal suite",Offset,-1);
  for(int Left=14;Left<24;++Left)for(int Right=14;Right<24;++Right)if(Left!=Right){
   ++tested;
   auto Dup=Kit;Dup[Right]=Dup[Left];
   if(A::ValidKit(Dup.data(),int(Dup.size())))return issue("duplicate ring",Offset,Left,Right);
  }
 }
 if(A::Valid(256)||A::Valid(-1)||A::Shape(23,1<<18)||A::Shape(0,1<<19)||A::ValidKit(nullptr,0))
  return issue("malformed input",-1,-1);
 std::printf("PASS items=%u legacy=%u memberships=%u slots=%u tier-builds=%u\n",items,legacy,sets,tested,tiers);
 return 0;
}
