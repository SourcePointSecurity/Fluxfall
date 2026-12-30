#pragma once
#include "GunLegacyRules.h"

// A Final beat is an optional shot inside the original recovery. Its clocks,
// release ticket and effects are local to this equipped gun and this fight.
namespace GunLegacy
{
 enum class EBeat:unsigned char { Idle,Lead,Open,Flight,Impact,Won,Lost };
 enum class ESlip:unsigned char { None,Lift,Early,Late,Move,Sight,Hip,Mark,Miss,Cover,School };
 constexpr float LeadTime(const FKit& K){return .55f+.40f*K.Beat().Lift+.76f*K.Cadence();}
 constexpr float GoldTime(const FKit& K){return .48f+.32f*K.Beat().Lift+.16f*K.Cadence();}
 constexpr float StepCm(const FKit& K){return .5f*K.Beat().Travel;}
 constexpr int PartnerSchool(int Paid,int First,int Second){
  return School(Paid)&&School(First)&&School(Second)&&First!=Second?
   (Paid==First?Second:Paid==Second?First:-1):-1;
 }
 constexpr float Aftershock(float DPS,float MaxHP,bool Major){
  return DPS>0&&DPS<3.e38f&&MaxHP>0&&MaxHP<3.e38f?
    Clip(.10f*DPS,0.f,MaxHP*(Major?.0008f:.04f)):0.f;
 }
 inline constexpr float SettleTime=1.25f,SettleScale=.74f;
 inline constexpr float ImpactDelay=.12f,RelayScale=.50f;
 struct FFinalBeat {
  EBeat Phase=EBeat::Idle;
  ESlip Reason=ESlip::None;
  unsigned Fence=0,Ticket=0;
  int Paid=-1,Partner=-1;
  double Left=0,Quiet=0,Steady=0,Feedback=0;
  bool Released=false,Loading=false;
  constexpr bool Timing()const{return Phase==EBeat::Lead||Phase==EBeat::Open;}
  constexpr bool Active()const{return Timing()||Phase==EBeat::Flight||Phase==EBeat::Impact;}
  constexpr bool Accepts(unsigned Serial)const{
   return Phase==EBeat::Flight&&Serial&&Serial==Ticket;
  }
  constexpr bool Begin(const FKit& K,unsigned Issued,int SchoolId=-1,int Other=-1){
   *this=FFinalBeat{};
   if(!K.Ready()||K.MK<TopMK||K.Model>=Arsenal::ModelCount)return false;
   if(K.Path()==EPath::Rainmaker){
    if(!School(SchoolId)||!School(Other)||SchoolId==Other)return false;
    Paid=SchoolId;Partner=Other;
   }
   Phase=EBeat::Lead;Fence=Issued;Left=LeadTime(K);
   return true;
  }
  constexpr void Fail(ESlip Why){
   if(!Active())return;
   Phase=EBeat::Lost;Reason=Why;Feedback=1.10;Left=0;Loading=false;
  }
  constexpr void Age(const FKit& K,double Dt,bool Neutral,bool Reloading){
   if(!(Dt>0&&Dt<1.e7))return;
   Feedback=FClock::Reduce(Feedback,Dt);
   Steady=FClock::Reduce(Steady,Dt);
   if(Phase==EBeat::Flight){
    Left=FClock::Reduce(Left,Dt);
    if(!Left)Fail(ESlip::Miss);
    return;
   }
   if(!Timing())return;
   // A held trigger never qualifies. Allow a burst already in progress to
   // finish while the player lifts off. At 20 Hz a single neutral frame counts.
   Quiet=Neutral?Quiet+Dt:0.;
   if(Quiet>=.05-1.e-6)Released=true;
   Loading=Reloading;
   if(Loading)return;
   if(Phase==EBeat::Lead){
    if(Left>Dt+1.e-6){Left-=Dt;return;}
    Dt=Dt>Left?Dt-Left:0.;
    Phase=EBeat::Open;Left=GoldTime(K);
   }
   Left=FClock::Reduce(Left,Dt);
   if(!Left)Fail(Released?ESlip::Late:ESlip::Lift);
  }
  // Trigger is called before tracing, even on a miss. Reserve the next
  // launch serial, so a projectile already in flight cannot steal the beat.
  constexpr void Launch(const FKit& K,unsigned Issued,bool Aim,double Moved2){
   if(!Timing()||!Released||Issued<Fence)return;
   if(Phase!=EBeat::Open){Fail(ESlip::Early);return;}
   if(K.Path()==EPath::Switchback){
    const double Distance=StepCm(K);
    if(!(Moved2>=Distance*Distance&&Moved2<1.e12)){Fail(ESlip::Move);return;}
   }else if(K.Path()==EPath::Faultline){
    if(!Aim){Fail(ESlip::Sight);return;}
   }else if(K.Path()==EPath::Rainmaker){
    if(Aim){Fail(ESlip::Hip);return;}
   }else return;
   Ticket=Issued+1;
   if(!Ticket){Fail(ESlip::Miss);return;}
   Phase=EBeat::Flight;Left=1.65+K.Beat().Lift;Loading=false;
  }
  constexpr bool Hit(const FKit& K,unsigned Serial,bool Same){
   if(!Accepts(Serial))return false;
   if(K.Path()==EPath::Faultline&&!Same){Fail(ESlip::Mark);return false;}
   Phase=EBeat::Impact;Left=0;return true;
  }
  constexpr bool Complete(const FKit& K){
   if(Phase!=EBeat::Impact)return false;
   Phase=EBeat::Won;Feedback=1.32;
   if(K.Path()==EPath::Switchback)Steady=SettleTime;
   return true;
  }
 };
}
