#pragma once

// A single simulation clock for the crane, its vanes and the aim display.
// Kept independent of actors so a slow-frame replay exercises the same decisions.
namespace Moonsail
{
enum EAction : int { Rest, Fan, Rain, Toll };
constexpr float Arrival=1.65f, Collapse=1.8f, Reprieve=2.f, Follow=.60f, Downbeat=.46f;
constexpr bool Card(int Journey,int Wave){return Journey==1&&Wave>=8&&Wave%4==0;}
constexpr int BonusLimit=25,BreakGoal=4;
constexpr bool Bonus(float Seconds,int Breaks){return Seconds<=BonusLimit||Breaks>=BreakGoal;}
constexpr float Clamp01(float X){return X<0?0:X>1?1:X;}
constexpr int Smaller(int X,int Y){return X<Y?X:Y;}
constexpr int Chapter(int Wave){return Wave>=8?Smaller((Wave-8)/4,12):0;}
// A court has no replenishing side waves or farmable minions. Base power
// follows sector with a ceiling and a small late growth component. Changing
// guns, armor or suit never resizes a fight that is already in progress.
constexpr float Incoming(int Wave)
{
 return 1.18f+.083f*Chapter(Wave);
}
constexpr float Reinforced(int Wave){return 1.54f+.06f*Smaller(Chapter(Wave),5);}
constexpr float Slant(int Wave,int Phase,int Side)
{
 // Upper courts alternate which end of the row reaches toward the player.
 const float Tilt=Smaller(Chapter(Wave),4)*(7.f+Phase*2.f);
 return Side==2?-Tilt:Tilt;
}
constexpr float Health(int Wave,int Level)
{
 return Reinforced(Wave)*(3020.f+205.f*Chapter(Wave)+71.f*float(Smaller(Level,300)-1));
}
constexpr float SolarRadius=156.f;
constexpr float SolarDelay(int Lane){return 1.62f+.19f*Lane;}
constexpr float SolarDamage(int Phase){return 15.f+3.f*Phase;}
constexpr int Stage(float HP,float Max){return HP>Max*.70f?0:HP>Max*.35f?1:2;}
constexpr float PinRadius=142.f;
constexpr float PinWait(int Index){return 1.14f+.085f*Index;}
constexpr float WaveStart=3.18f;
constexpr float SafeRange=4050.f;
constexpr float FlightRadius=1480.f;
constexpr int AimSide(int Slot){return Slot==2?1:-1;}
constexpr int Length(int Phase){return Phase==2?6:4;}
constexpr int Steps[3][6]={{Fan,Rain,Fan,Toll,Rest,Rest},{Rain,Fan,Toll,Fan,Rest,Rest},{Toll,Fan,Rain,Fan,Toll,Rain}};
constexpr int Next(int Phase,int Sequence){return Steps[Phase][Sequence%Length(Phase)];}
constexpr float Tell(int Action,int Phase)
{
 return (Action==Toll?2.35f:Action==Rain?1.92f:1.72f)-.115f*Phase;
}
constexpr float RestTime(int Action,int Phase)
{
 return (Action==Toll?3.22f:Action==Rain?1.60f:1.40f)-.14f*Phase;
}
constexpr int Count(int Action,int Phase){return Action==Fan?5+2*Phase:Action==Rain?3+Phase:1;}
constexpr float Hit(int Action,int Phase,int Wave)
{
 return (Action==Toll?20.f:Action==Rain?16.f:11.f)+1.5f*Phase+.4f*Chapter(Wave);
}
constexpr float Rate(int Phase,float Distance)
{
 const float Normal=870.f+Phase*80.f;
 return Distance>Normal*3.40f?Distance/3.40f:Normal;
}
constexpr int Require(int Action){return Action==Toll?2:1;}
constexpr float PinOffset(int I){return I==0?0.f:(I%2?1.f:-1.f)*float((I+1)/2)*335.f;}
constexpr float Bearing(int I,int K)
{
 const float Stride=K>6?7.f:9.f;
 return (float(I)-float(K-1)*.5f)*Stride;
}

struct FRigState
{
 bool Active=false;
 int Phase=-1,Action=Rest,Target=-1,Side=-1;
 float Raise=0,Strike=0,Stagger=0,Entrance=0,Fall=0;
};
enum class EEvent { Idle,Awake,Change,Warn,Commit,Launch,Miss };
struct FDance
{
 float Seconds=0,Delay=0,Elapsed=0;
 int Index=0,NextWing=1,Breaks=0,Marks=0,Casts=0;
 bool Locked=false;
 bool Hit(FRigState& M,int Slot)
 {
  if(!M.Active||M.Phase<0||M.Phase>2||M.Target<0||M.Target!=Slot||M.Action==Rest||M.Stagger>0||M.Strike>0)return false;
  if(++Marks>=Require(M.Action)){
   ++Breaks;
   M.Stagger=1; M.Raise=0; M.Action=Rest; M.Target=-1;
   Marks=0; Delay=Reprieve+.32f; Locked=false;
  }
  return true;
 }
 void RestFor(FRigState& M,float Pause)
 {
  M.Action=Rest;M.Raise=0;M.Target=-1;M.Strike=0;
  Elapsed=0;Marks=0;Locked=false;Delay=Pause;
 }
 EEvent Advance(FRigState& M,float Dt,float HP,float Max,bool Visible,bool Stopped,bool Perched=false)
 {
  if(!M.Active||Dt<=0||M.Phase==3)return EEvent::Idle;
  Seconds+=Dt;
  if(M.Phase<0){
   M.Entrance=Clamp01(Seconds/Arrival);
   if(M.Entrance<1)return EEvent::Idle;
   M.Phase=0;Delay=.45f;return EEvent::Awake;
  }
  M.Stagger=Clamp01(M.Stagger-Dt/Reprieve);
  M.Strike=Clamp01(M.Strike-Dt/Downbeat);
  if(M.Strike>0)return EEvent::Idle;
  if(M.Action&&M.Target<0){M.Action=Rest; M.Raise=0;}
  Delay-=Dt;
  // Refresh the visual phase even on a heavy stagger. Finishing a
  // telegraph always uses its original timings and projectile count.
  const int Desired=Stage(HP,Max);
  if(Desired>M.Phase&&M.Action==Rest){
   M.Phase=Desired;Index=0;RestFor(M,Delay>.95f?Delay:.95f);return EEvent::Change;
  }
  if(M.Stagger>0)return EEvent::Idle;
  if(!M.Action){
   if(Delay>0||Stopped||!Visible)return EEvent::Idle;
   M.Action=Perched?Fan:Next(M.Phase,Index++); Marks=0;
   if(M.Action==Toll)M.Target=0;
   else {M.Target=NextWing;NextWing=3-NextWing;}
   M.Side=M.Target;M.Raise=0;Elapsed=0;Locked=false;
   return EEvent::Warn;
  }
  const float Span=Tell(M.Action,M.Phase);
  Elapsed+=Dt;
  M.Raise=Clamp01(Elapsed/Span);
  if(!Locked&&Elapsed>=Span-Follow){Locked=true;return EEvent::Commit;}
  if(Elapsed<Span)return EEvent::Idle;
  if(!Visible||Stopped){RestFor(M,.9f);return EEvent::Miss;}
  Delay=RestTime(M.Action,M.Phase);
  M.Strike=1;M.Target=-1;M.Raise=0;Locked=false;
  ++Casts;
  return EEvent::Launch;
 }
};
}
