// Standalone compile-time checks. Run cl /std:c++20 /Zs QA/FluxSiege12.cpp
#include "../Source/Flux/SiegeSimulation.h"
using namespace FluxSiege;
constexpr bool CheckPacing(int Sector)
{
 FSchedule S;
 if(S.More()||S.Advance(Sector,0,0))return false;
 S.Begin(Sector);
 float Time=0.f;
 for(int Wave=2;Wave<=Waves(Sector);++Wave)
 {
  if(!S.More()||S.Advance(Sector,1,0)||S.Advance(Sector,0,3))return false;
  if(!S.Advance(Sector,0,2)||S.Round!=Wave||S.Count<23||S.Count>29)return false;
  Time+=4.5f;
  for(int I=1;I<S.Count;++I)Time+=Delay(I);
 }
 if(S.Advance(Sector,0,0)||S.More()||Time<300.f||Time>510.f)return false;
 float Swarm=0.f;
 const int Batch=Front(Sector)/3;
 for(int I=1;I<Front(Sector);++I)Swarm+=I%Batch?Delay(I):4.5f;
 return 3*Swarm>300.f&&3*Swarm<450.f&&Strike(Sector)>=10.f&&Strike(Sector)<=15.f;
}
constexpr bool CheckProgression()
{
 for(int I=1;I<=26;++I)if(!CheckPacing(I)||Strike(I)>Strike(I+1))return false;
 return CheckPacing(2147483647);
}
static_assert(CheckProgression());
static_assert(Brace(160.f,200.f,-85.f)&&!Brace(159.f,200.f,-85.f)&&!Brace(180.f,200.f,1.f));
static_assert(Health(500.f,true)==5000.f&&Health(80.f,false)==100.f);
constexpr bool CheckModes(bool Warden)
{
 for(int I=1;I<=26;++I)if(!ExerciseDistrict(I,Warden)||!ExerciseSwarm(I,Warden))return false;
 return ExerciseDistrict(1000,Warden)&&ExerciseSwarm(1000,Warden);
}
static_assert(CheckModes(true));
static_assert(CheckModes(false));
