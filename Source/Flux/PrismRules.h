#pragma once

// Portable rules shared by the live controller, automation, and the balancing harness.
namespace Prism
{
constexpr int FirstSector=8,Count=8,Cap=24,PerSector=3;
constexpr int Anchor=1,Drift=2,Blink=3,Still=4,Lockstep=5,Tandem=6,Loom=7,Pendulum=8;
constexpr bool Valid(int Id){return Id>=1&&Id<=Count;}
constexpr int Bit(int Id){return Valid(Id)?1<<(Id-1):0;}
constexpr int Pair(int Rail,int Coupler){return Rail>=0&&Rail<=4&&(!Coupler||(Coupler>=5&&Coupler<=8))?Rail+(Coupler?5*(Coupler-4):0):-1;}
constexpr int Part(int Kit,int Slot){
 return Kit<0||Kit>24?0:Slot==0?Kit%5:Slot==1&&Kit>=5?Kit/5+4:0;
}
constexpr bool Available(int Mask,int Kit){
 if(Kit<0||Kit>24)return false;
 const int Required=Bit(Part(Kit,0))|Bit(Part(Kit,1));
 return (Mask&Required)==Required;
}
constexpr int Swap(int Kit,int Id){
 if(!Valid(Id))return Kit;
 const int A=Part(Kit,0),B=Part(Kit,1);
 return Id<=4?Pair(A==Id?0:Id,B):Pair(A,B==Id?0:Id);
}
inline const wchar_t* Name(int Id){
 constexpr const wchar_t* Names[]={L"Bare",L"Anchor",L"Drift",L"Blink",L"Still",L"Lockstep",L"Tandem",L"Loom",L"Pendulum"};
 return Names[Valid(Id)?Id:0];
}
constexpr unsigned Tint(int Id){
 constexpr unsigned Colors[]={0x93b1c3,0x31e5de,0xffb444,0xbb83ff,0xa8dcff,0xff6b69,0x9ceb74,0xff71d9,0xff8c43};
 return Colors[Valid(Id)?Id:0];
}
constexpr int Draw(int Mask,int Target,unsigned Seed,int Sector){
 if(Sector<FirstSector||(Mask&255)==255)return 0;
 if(Bit(Target)&&!(Mask&Bit(Target)))return Target;
 unsigned H=Seed^unsigned(Sector)*0x9e3779b9u;
 H^=H>>16; H*=0x7feb352du; H^=H>>15;
 const int Start=int(H%4);
 // Alternate sockets when possible so an untargeted player can always make
 // their first complete pairing by the second discovery.
 const int First=(Mask&15)&&!(Mask&240)?4:!(Mask&15)?0:int((H>>3)&1u)*4;
 for(int I=0;I<8;++I){
  const int Next=1+(I<4?First:4-First)+(Start+I)%4;
  if(!(Mask&Bit(Next)))return Next;
 }
 return 0;
}
constexpr float RailScale(int Id,bool Ready){
 switch(Id){
  case Anchor:return Ready?.62f:1.13f;
  case Drift:return Ready?.69f:1.09f;
  case Blink:return Ready?.64f:1.12f;
  case Still:return Ready?.54f:1.08f;
  default:return 1.f;
 }
}
constexpr int Pulse(int Id){return Id==Lockstep?18:Id==Tandem?11:Id==Loom?14:Id==Pendulum?10:0;}
constexpr float Extra(float Base,int Percent){
 // The bonus preserves resistance and caps at twice unmodified base for
 // calculating its contribution on stacked late-game criticals.
 return Base>0&&Percent>0?Base+(Base<2.f?Base:2.f)*float(Percent)*.01f:Base;
}
constexpr float Next(float Interval){return Interval+.25f;}

struct FRelease
{
 int Kit=0;
 unsigned Session=0;
 bool RailReady=false,Charged=false;
};
struct FMotion
{
 float Planted=0,LastAim=-20,LastSnap=-20,LastFire=-20,LastContact=-20,CastUntil=-20;
 int Streak=0,Charges=0;
 bool Aimed=false;
 void Tick(float Now,float Dt,bool Slow,bool Ads){
  Planted=(Slow&&Ads)?Planted+Dt:0;
  if(!Aimed&&Ads&&Now-LastSnap>=1.25f)LastAim=LastSnap=Now;
  Aimed=Ads;
  if(Now>CastUntil)Charges=0;
  if(Now-LastContact>1.85f)Streak=0;
 }
 bool Ready(int Id,float Now,float Aim,float Lateral) const {
  switch(Id){
   case Anchor:return Planted>=.42f&&Aim>=.75f;
   case Drift:return Aim<.35f&&Lateral>=165;
   case Blink:return Aim>=.60f&&Now-LastAim<.46f;
   case Still:return Now-LastFire>=1.10f;
   default:return false;
  }
 }
 void Cast(float Now){Charges=3;CastUntil=Now+4.f;}
 FRelease Release(int Kit,unsigned Session,float Now,float Aim,float Lateral,float Interval){
  const int Coupler=Part(Kit,1);
  const bool Charged=Coupler==Pendulum?Now-LastFire>=Next(Interval):
    Coupler==Loom&&Now<=CastUntil&&Charges>0;
  if(Coupler==Loom&&Charged)--Charges;
  const bool Focus=Ready(Part(Kit,0),Now,Aim,Lateral);
  LastFire=Now;
  return {Kit,Session,Focus,Charged};
 }
 // Once per direct trigger, in impact order. Losing sight of a dead target
 // still counts as changing targets. A miss never earns a charge.
 int Hit(FRelease Shot,float Now,bool Same,bool Live){
  const int Id=Part(Shot.Kit,1);
  if(Id==Pendulum||Id==Loom)return Shot.Charged?Pulse(Id):0;
  if(!Live||!Id)return 0;
  const bool Recent=Now-LastContact<=1.85f;
  LastContact=Now;
  if(Id==Tandem)return Recent&&!Same?Pulse(Id):0;
  Streak=Recent&&Same?Streak+1:1;
  if(Streak<3)return 0;
  Streak=0;return Pulse(Id);
 }
};
}
