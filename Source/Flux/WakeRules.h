#pragma once
#include "StrongholdRules.h"

// Expedition progression lives on the existing keep receipt. No independent
// claim counter, token wallet or inventory snapshot is necessary.
namespace Wakecraft
{
 constexpr int Families=3,First=3,Master=7;
 constexpr int Family(int Code){return Code>0&&Code<=6?(Code-1)%Families:-1;}
 constexpr int Need(int Code){return Code<=3?First:Master;}
 constexpr bool Valid(int Code){return Code>=0&&Code<=6;}
 template<class S> int Study(const S& P,int Id){
  if(P.JourneyId!=1||Id<0||Id>=Families||!P.WakeStudy.IsValidIndex(Id))return 0;
  const int N=P.WakeStudy[Id];
  return N>=0&&N<=Master?N:0;
 }
 template<class S> bool Learned(const S& P,int Code){
  return Valid(Code)&&(Code==0||Study(P,Family(Code))>=Need(Code));
 }
 template<class S> int Worn(const S& P){return Learned(P,P.WakeWorn)?P.WakeWorn:0;}
 template<class S> void Repair(S& P){
  if(P.JourneyId!=1)return;
  P.WakeStudy.SetNumZeroed(Families);
  for(int I=0;I<Families;++I)P.WakeStudy[I]=Study(P,I);
  if(Family(P.WakeTrack)<0)P.WakeTrack=1;
  P.WakeWorn=Worn(P);
 }
 // Prefer the displayed pick. When already full, work toward the first
 // unfinished pattern in ring order. The same projection runs on the board.
 struct FGrant{
  int Id=-1,Before=0,After=0;
  int Discovered()const{return Before<Master&&After==Master?Id+4:Before<First&&After>=First?Id+1:0;}
 };
 template<class S> FGrant Offer(const S& P,int Pick,int Seals){
  if(P.JourneyId!=1||Family(Pick)<0||Seals<0||Seals>3)return {};
  const bool Starter=Study(P,0)+Study(P,1)+Study(P,2)==0;
  for(int Step=0;Step<Families;++Step){
   const int I=(Family(Pick)+Step)%Families;
   const int N=Study(P,I);
   if(N<Master){
    const int New=N+1+Seals+(Starter?2:0);
    return {I,N,New>Master?Master:New};
   }
  }
  return {};
 }
 // Invoked exactly once after Driftbound::Claim succeeded, inside TrekPay.
 template<class S> void Imprint(S& P,int Seals){
  const auto G=Offer(P,P.WakeTrack,Seals);
  if(G.Id>=0&&P.WakeStudy.IsValidIndex(G.Id)){
   P.WakeStudy[G.Id]=G.After;
   // Put the unlocked weave under the cursor on return. Never auto-wear it.
   if(G.Discovered())P.WakeTrack=G.Discovered();
  }
 }

 struct FPointer{
  bool Stick=false,Trigger=false;
  void Fence(){Stick=false;Trigger=false;}
  int Input(float X,bool Held,bool Previous,bool Next,bool Wear){
   if(X>-.34f&&X<.34f)Stick=true;
   const bool Flip=Stick&&(X<-.74f||X>.74f);
   if(Flip)Stick=false;
   const bool Action=(Trigger&&Held)||Wear;
   Trigger=!Held;
   if(Previous||Next||Flip){
    if((Previous&&Next)||Action)return 9;
    return Previous?-1:Next?1:X<0.f?-1:1;
   }
   return Action?2:0;
  }
 };
 constexpr float Chance=6.f,Span=5.f,Rest=12.f;
 struct FWindow{
  int Primed=0,Active=0,Charges=0;
  float Ready=0,Live=0,Lock=0;
  void Cancel(){Primed=Active=Charges=0;Ready=Live=0;}
  void Step(float Dt,int Code){
   if(Primed&&Primed!=Code)Cancel();
   if(Active&&Active!=Code)Cancel();
   if(!(Dt>0))return;
   Lock=Lock>Dt?Lock-Dt:0;
   Ready=Ready>Dt?Ready-Dt:0;
   Live=Live>Dt?Live-Dt:0;
   if(!Ready)Primed=0;
   if(!Live)Active=Charges=0;
  }
  void Cast(int Code){
   if(Code&&Valid(Code)&&Lock<=0){Primed=Code;Ready=Chance;}
  }
  bool Dash(int Code){
   if(!Code||Code!=Primed||Ready<=0||Lock>0)return false;
   Primed=0;Ready=0;Active=Code;
   Charges=(Code==1||Code==2)?2:1;
   Live=Span;Lock=Rest;
   return true;
  }
  bool Spend(){
   if(!Active||Charges<=0)return false;
   if(!--Charges){Active=0;Live=0;}
   return true;
  }
 };
}
