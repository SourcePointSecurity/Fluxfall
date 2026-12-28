#pragma once
#include <cstdint>

namespace Caravan
{
enum EKind : int {None=0,Tollhorn=1,Waxwing=2,Caskguard=3};
constexpr bool Valid(int Kind){return Kind>=Tollhorn&&Kind<=Caskguard;}
constexpr int Host(int K){return K==Tollhorn?7:K==Waxwing?3:9;}
constexpr float Life(int K){return K==Tollhorn?196.f:K==Waxwing?126.f:159.f;}
constexpr float Reach(int K){return K==Tollhorn?460.f:K==Waxwing?1580.f:1460.f;}
constexpr float Prepare(int K){return K==Tollhorn?1.15f:K==Waxwing?1.05f:1.35f;}
constexpr float Recovery(int K){return K==Tollhorn?1.8f:K==Waxwing?1.7f:2.15f;}
constexpr float Impact(int K){return K==Tollhorn?16.f:K==Waxwing?8.f:12.f;}
constexpr float Radius(int K){return K==Tollhorn?174.f:165.f;}
constexpr float Fuse(int K){return K==Tollhorn?.54f:.88f;}
// Lift a nearby projected tag just enough to clear the aim ring. Never
// jump between the top and bottom of the sight as a gun zooms.
constexpr float LabelTop(float X,float Top,float C,float M)
{
 return X>C-220&&X<C+220&&Top>M-139&&Top<=M-66?M-139:Top;
}
// At melee range the crest can fill the upper screen. A small tab beside
// the sight avoids hiding it. Use one side even if stick aim crosses centre.
constexpr bool CloseTab(float X,float Top,float C)
{
 return X>C-93&&X<C+93&&Top<126.f;
}
constexpr int Restore(int Journey,int Wave,int Previous)
{
 return Journey==1&&Wave>=5&&Previous>=5?(Previous>Wave?Wave:Previous):0;
}
constexpr bool Allowed(int Journey,int Wave,bool Regular,bool Signed)
{
 return Journey==1&&Wave>=5&&Regular&&Signed;
}

// Four districts per chapter. A different first carrier for each non-warden
// district, with the rare second appointment chosen from the other two.
constexpr int KindFor(uint32_t Seed,int Wave,int Order)
{
 if(Wave<5||Order<0||Order>1)return None;
 const uint32_t I=uint32_t(Wave-1),Chapter=I/4;
 const uint32_t Mix=(Seed+0x85ebca6bu*(Chapter+1u))*0x9e3779b1u;
 const uint32_t Start=(Mix^(Mix>>16u))%3u;
 const uint32_t Direction=(Mix&64u)?1u:2u;
 return 1+int((Start+(I%4u)*Direction+(Order?3u-Direction:0u))%3u);
}
constexpr int Population(int Wave){return Wave>=26?60:Wave>=5?8+2*Wave+(Wave<9?9-Wave:0):0;}
constexpr int Appointment(int Wave,int Left)
{
 const int Total=Population(Wave);
 if(!Total||Left<5||Left>=Total)return -1;
 const int Draw=Total-Left;
 if(Draw>=5&&Draw<Total/2)return 0;
 if(Draw>=Total/2&&Draw<=Total-5)return 1;
 return -1;
}
struct FRun
{
 int Offered=0;
 float QuietUntil=0;
 int Request(uint32_t Seed,int Wave,int Left)const
 {
  const int Slot=Appointment(Wave,Left);
  if(Slot<0||(Offered&(1<<Slot)))return None;
  return KindFor(Seed,Wave,Slot);
 }
 void Admit(int Wave,int Left)
 {
  const int Slot=Appointment(Wave,Left);
  if(Slot>=0)Offered|=1<<Slot;
 }
};
struct FUnit
{
 int Kind=0,Room=0;
 float Tell=0,Strike=0,Broken=0,Pressure=0;
 bool Earned=false;
 void Raise(){Tell=.001f;Pressure=Strike=Broken=0;}
 void Tick(float Dt,float Wind,float Length)
 {
  Strike=Strike>Dt/.34f?Strike-Dt/.34f:0.f;
  Broken=Broken>Dt/.95f?Broken-Dt/.95f:0.f;
  Tell=Wind<=0||Length<=0?0.f:Wind>=Length?.001f:1.f-Wind/Length;
 }
 bool Contact(float Damage,float Health,bool Crit,bool Stagger)
 {
  if(!Valid(Kind)||Tell<=0||Health<=0)return false;
  if(Damage>0)Pressure+=Damage/Health;
  if(!Stagger&&(!Crit||!(Damage>0))&&Pressure<.30f-1.e-6f)return false;
  Earned=true;Broken=1;Strike=Tell=0;
  return true;
 }
};
template<class T>bool Pay(T& P,const FUnit& U)
{
 if(!U.Earned||!Valid(U.Kind)||U.Room!=P.Wave||P.JourneyId!=1||P.Wave<5||P.CaravanPaid>=P.Wave)return false;
 P.CaravanPaid=P.Wave;return true;
}
}
