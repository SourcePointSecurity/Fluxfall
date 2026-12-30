#include "BondArts.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "BondPose.h"
#include "EscortRig.h"
#include "GroundKinetics.h"
#include "SkyPetMotion.h"
#include "Misc/AutomationTest.h"

namespace FieldPet::Arts
{
static bool Recharge()
{
 if(Sound(Alone)!=-1||Sound(Count+1)!=-1||Sound(Faro)!=1164||Sound(Tock)!=1168)return false;
 for(int Hz:{20,24,30,60,90,120,144,240})for(int Bond=Unlock;Bond<=MaxBond;++Bond)
 {
  FClock Clock;
  if(Clock.Feed(1,ECause::Strike)||Clock.Feed(Bond,ECause::Shot,false)||Clock.Pay(Bond))return false;
  if(!Clock.Feed(Bond,ECause::Strike)||Clock.Feed(Bond,ECause::Shot)||!Clock.Feed(Bond,ECause::Assist))return false;
  Clock.Step(0);Clock.Step(-1.);
  const double Dt=1./Hz;
  for(int I=0;I<3*Hz/2-1;++I)
  {
   Clock.Step(Dt);
   if(Clock.Feed(Bond,ECause::Shot)||Clock.Ready())return false;
  }
  Clock.Step(Dt);
  if(!Clock.Feed(Bond,ECause::Shot)||!Clock.Feed(Bond,ECause::Assist)||
     !Clock.Ready()||Clock.Feed(Bond,ECause::Strike))return false;
  if(!Clock.Pay(Bond)||Clock.Points||Clock.Pay(Bond))return false;
  Clock.Swap();
  if(Clock.Points||Clock.Contact<1.49||Clock.Recovery!=Cooldown(Bond))return false;
  for(int J=0;J<Capacity;++J)Clock.Feed(Bond,ECause::Assist);
  for(int Frame=0;Frame<Hz*(Bond>=Quick?15:17)-1;++Frame)
  {
   Clock.Step(Dt);
   if(Clock.Ready()||Clock.Pay(Bond))return false;
  }
  Clock.Step(Dt);
  if(!Clock.Ready()||!Clock.Pay(Bond))return false;
 }
 return true;
}
static bool Upgrades()
{
 int Tested=0;
 for(int Id=Faro;Id<=FieldPet::Count;++Id)for(int Mask=0;Mask<8;++Mask)
 {
  int Code=0;
  for(int Tree=0;Tree<3;++Tree)
  {
   const int Root=Tree*Rows;
   Code=Upgrade(Upgrade(Code,12,Root),12,Root);
   if(Mask&(1<<Tree))Code=Upgrade(Code,12,Root+1);
  }
  FPlan Plan{Id,Code};
  for(int Tree=0;Tree<3;++Tree)if(Plan.Gift(Tree)!=bool(Mask&(1<<Tree)))return false;
  if(Plan.Life()<=Plan.Deadline(Plan.Count()-1)||Plan.Life()>=5.)return false;
  if(Plan.Strength()<0||Plan.Strength()>.45f||Plan.Limit(true)>.0091f)return false;
  if((Id==Gasket||Id==Cirrus||Id==Tock||Newcomer(Id))!=(Plan.Strength()>0))return false;
  if(Id==Gasket&&Plan.Limit(true)*Plan.Count()>=.008f)return false;
  if(Id==Cirrus&&(Plan.Count()!=1||Plan.Life()!=Wind+3.+int(bool(Mask&1))))return false;
  if((Id==Tock||Id==Fin)&&Plan.Count()!=3+int(bool(Mask&1)))return false;
  if(Id==Rime&&Plan.Count()!=2+int(bool(Mask&2)))return false;
  if(Id==Mica&&Plan.Count()!=2)return false;
  if(Newcomer(Id)&&Sound(Id)!=MechanicalCue(Id,2))return false;
  for(int Hz:{20,24,30,60,90,120,144,240})
  {
   int N=0;
   for(double T=0;T<=Plan.Life();T+=1./Hz)
    while(N<Plan.Count()&&T>=Plan.Deadline(N))++N;
   if(N!=Plan.Count())return false;
   ++Tested;
  }
 }
 return Tested==FieldPet::Count*8*8;
}
static bool RigMotion()
{
 int Cases=0;
 for(int Id=Faro;Id<=Tock;++Id)for(int Hz:{24,30,60,90,120,144,240})
 {
  FEscortPose P;P.Id=Id;P.Speed=168;P.Move=.63f;P.Flash=1.f;
  bool Changed=false;
  for(int I=0;I<Hz*2;++I)
  {
   const float Time=float(I)/Hz;
   P.Time=Time;P.Stride=std::fmod(Time*2.75f,1.f);
   P.ArtLoad=FReplyPose::Ease(Time/.46f)*(1.f-FReplyPose::Ease((Time-.46f)/.24f));
   P.ArtPulse=Time<.46f?0.f:1.f-FReplyPose::Ease((Time-.46f)/.32f);
   const auto Sign=FBondPose::Sample(P);
   P.Reduced=true;
   const auto Quiet=FBondPose::Sample(P);
   P.Reduced=false;
   if(Quiet.Hold||Quiet.Beat||Quiet.Tail||Quiet.Glow>Sign.Glow||Sign.Glow<0.f||Sign.Glow>1.f)return false;
   if(Id==Nori||Id==Cirrus){
    auto Pose=SkyPetMotion::Solve(Id,P,7,4);
    const auto Port=Pose.Place(Id,1,SkyPetMotion::Port(Id));
    const auto Base=Pose;
    Sign.Sky(Id,Pose);
    const auto Tip=Pose.Place(Id,1,SkyPetMotion::Port(Id));
    if(Tip.X!=Port.X||Tip.Y!=Port.Y||Tip.Z!=Port.Z)return false;
    Changed|=std::abs(Base.J[5].Pitch-Pose.J[5].Pitch)>1.f;
   }else{
    GroundKinetics::Frame Pose;
    GroundKinetics::Solve(Pose,P);
    const auto Base=Pose;
    Sign.Ground(Id,Pose);
    const auto Index=4;
    Changed|=std::abs(Base.Parts[Index].Pitch-Pose.Parts[Index].Pitch)+
      std::abs(Base.Parts[Index].Roll-Pose.Parts[Index].Roll)>1.f;
    for(int Paw=0;Paw<GroundKinetics::Feet(Id);++Paw)
    {
     const auto J=10+3*Paw;
     if((Base.Parts[J].At-Pose.Parts[J].At).Len()>.0001f||Base.Planted[Paw]!=Pose.Planted[Paw])return false;
    }
   }
   ++Cases;
  }
  if(!Changed)return false;
 }
 return Cases==7080;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBondArtTest,"Flux.Pets.BondArts",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxBondArtTest::RunTest(const FString&)
{
 TestTrue(TEXT("Shared recovery and real-time contact gate"),FieldPet::Arts::Recharge());
 TestTrue(TEXT("Five arts with eight branch masks at eight frame rates"),FieldPet::Arts::Upgrades());
 TestTrue(TEXT("Animation respects planted feet, muzzle and low motion"),FieldPet::Arts::RigMotion());
 return true;
}
#endif
