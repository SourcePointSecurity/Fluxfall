#pragma once
#include "RelicRules.h"

// The original core rank remains authoritative. Mastery buys time, not power.
// Isolated from the engine so timing and invalid input can run on real game rules.
namespace Tidepool
{
 constexpr int Limit=6;
 constexpr bool Core(int Id){return Id==FluxRelic::Echo||Id==FluxRelic::Blood;}
 constexpr int Bit(int Id){return Id==FluxRelic::Echo?1:Id==FluxRelic::Blood?2:0;}
 constexpr int Clean(int Marks){return Marks>=0&&Marks<=Limit?Marks:0;}
 constexpr int Next(int Marks){return Marks<1?1:Marks<3?3:Marks<Limit?Limit:0;}
 constexpr int Award(int Id,int Broken,int Interrupts){
  return !Core(Id)||Broken<=0?0:Interrupts>0?2:1;
 }
 constexpr int Add(int Prior,int Id,int Broken,int Interrupts){
  const int New=Clean(Prior)+Award(Id,Broken,Interrupts);
  return New<Limit?New:Limit;
 }
 constexpr float Window(int Id,int Marks){
  return Core(Id)?(Id==FluxRelic::Echo?2.f:5.f)+.5f*(int(Clean(Marks)>=3)+int(Clean(Marks)>=6)):0.f;
 }
 constexpr float Ripple=.75f,Recovery=8.f;
 constexpr int Trio=3;
 struct FRun
 {
  int CoreId=0,Hits=0;
  float Since=0,End=0,NextBlood=0,BankUntil=0,Trim=0;
  bool Pending=false;
  void Cancel(){CoreId=Hits=0;Since=End=BankUntil=Trim=0;Pending=false;}
  void Bank(float Now,float Seconds){BankUntil=Now+3.f;Trim=Seconds;}
  bool Apply(float Now,float& Reload){
   if(!(Reload>0&&Trim>0&&Now<BankUntil))return false;
   Reload=Reload>Trim+.01f?Reload-Trim:.01f;
   Trim=BankUntil=0;return true;
  }
  bool Open(int Id,float Now)const{
   return CoreId==Id&&Core(Id)&&Now>=Since&&Now<End&&!Pending;
  }
  bool Arm(int Id,int Marks,float Now){
   if(!Core(Id)||Clean(Marks)<1||Now<0||Pending||Open(Id,Now)||
     (Id==FluxRelic::Blood&&Now<NextBlood))return false;
   CoreId=Id;Hits=0;Since=Now;End=Now+Window(Id,Marks);return true;
  }
  bool Credit(int Id,float Sent,float Now,bool SameSeal,bool& Used){
   if(!SameSeal||Used||!Open(Id,Now)||!(Sent>=Since&&Sent<=Now))return false;
   Used=true;
   if(++Hits<(Id==FluxRelic::Blood?Trio:1))return false;
   Pending=true;return true;
  }
  int Consume(int Equipped,float Now){
   if(!Pending)return 0;
   const int Id=CoreId;
   const bool Ok=Id==Equipped&&Now>=Since&&Now-End<.5f;
   Cancel();
   if(!Ok)return 0;
   if(Id==FluxRelic::Blood)NextBlood=Now+Recovery;
   return Id;
  }
 };
}
