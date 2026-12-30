#include "PetTraits.h"
#include "PetLaurel.h"
#include "PetBond.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "PetReplyPose.h"
#include "EscortRig.h"
#include "GroundKinetics.h"
#include "SkyPetMotion.h"
#include "Progress.h"
#include "Continuity.h"
#include "Misc/AutomationTest.h"
namespace FieldPet
{
struct FBanks final : FFluxStorage
{
 int Mode=0,Profile=0;
 TArray<uint8> Slots[2];
 int32 Journey()const override{return Mode;}
 int32 ProfileIndex()const override{return Profile;}
 EFluxRead Read(int32 Id,TArray<uint8>& Bytes) override
 {
  if(Id<0||Id>1)return EFluxRead::Unreadable;
  Bytes=Slots[Id];
  return Bytes.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
 }
 bool Write(int32 Id,const TArray<uint8>& Bytes) override
 {
  if(Id<0||Id>1)return false;
  Slots[Id]=Bytes;return true;
 }
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetArrival,"Flux.Pets.Arrival",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetArrival::RunTest(const FString&)
{
 using namespace FieldPet;
 for(int Mode=0;Mode<FluxJourney::Count;++Mode)for(int Slot=0;Slot<FluxJourney::ProfilesPerMode;++Slot){
  FBanks Bank;Bank.Mode=Mode;Bank.Profile=Slot;
  auto* P=FFluxContinuity::Load(Bank);
  if(!P||P->PetSlot!=Alone||P->CampaignSeed||!Enroll(*P)||P->PetSlot!=Starter(Mode))return false;
  P->CampaignSeed=757+Mode*100+Slot;
  if(!FFluxContinuity::Store(*P,Bank))return false;
  auto* Existing=FFluxContinuity::Load(Bank);
  if(!Existing||Enroll(*Existing)||Existing->PetSlot!=Starter(Mode))return false;
  Existing->PetSlot=Alone;
  if(!FFluxContinuity::Store(*Existing,Bank))return false;
  auto* Solo=FFluxContinuity::Load(Bank);
  if(!Solo||Enroll(*Solo)||Solo->PetSlot!=Alone)return false;
  // A legacy checkpoint without a seed still represents a deliberate choice.
  Solo->CampaignSeed=0;
  if(Enroll(*Solo))return false;
  FBanks Old;Old.Mode=Mode;Old.Profile=Slot;
  auto* From12=FFluxContinuity::Load(Old);
  if(!From12)return false;
  From12->CampaignSeed=321;From12->PetSlot=Slot%6;
  if(!FFluxContinuity::Store(*From12,Old))return false;
  auto* Kept=FFluxContinuity::Load(Old);
  if(!Kept||Enroll(*Kept)||Kept->PetSlot!=Slot%6)return false;
 }
 for(int Id=Alone;Id<=Count;++Id){
  const int Next=BrowsePartner(Id,1);
  if(Next==Id||BrowsePartner(Next,-1)!=Id)return false;
 }
 return TestTrue(TEXT("One starter per journey"),Starter(0)==Nori&&Starter(1)==Cirrus&&Starter(2)==Tock);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetSpellLink,"Flux.Pets.SpellLink",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetSpellLink::RunTest(const FString&)
{
 using namespace FieldPet;
 for(int Id=1;Id<=Count;++Id){
  for(int Bond=1;Bond<=MaxBond;++Bond)for(int Route=0;Route<3;++Route){
   const auto Code=PetLaurel::Plan(Id,Route,Bond);
   auto Skill=Prepare(Id,Code,{});
   PetLaurel::Apply(Skill,Id,Code,100);
   const auto Base=Skill;
   FSpellLink L;
   float Cooldown=4.f;
   if(L.Arm(Alone,Cooldown)||!L.Arm(Id,Cooldown)||Cooldown>.73f||
      L.Arm(Id,Cooldown)||L.Answer(BrowsePartner(Id,1),Skill))return false;
   L.Advance(4.f);
   if(!L.Answer(Id,Skill)||L.Live(Id)||L.Answer(Id,Skill))return false;
   if(Skill.Hits()<1||Skill.Hits()>4||Skill.Period(Id)<3.2f)return false;
   const auto Gain=[&](EStat Key){return Skill.Read(Key)-Base.Read(Key);};
   if((Id==Faro&&(Gain(EStat::Guard)!=5.f||Gain(EStat::Screen)!=2.f))||
      (Id==Gasket&&(Gain(EStat::Rounds)!=18.f||Gain(EStat::Power)<.29f))||
      (Id==Nori&&(Gain(EStat::Cure)!=6.f||Gain(EStat::Mana)!=12.f))||
      (Id==Cirrus&&(Gain(EStat::Mark)!=8.f||Gain(EStat::Duration)<1.49f))||
      (Id==Tock&&(Gain(EStat::Chain)!=1.f||Gain(EStat::Stun)<.24f)))return false;
   L.Advance(5.99f);
   if(L.Ready()||L.Arm(Id,Cooldown))return false;
   L.Advance(.02f);
   Cooldown=.1f;
   if(!L.Arm(Id,Cooldown)||Cooldown>.11f)return false;
   L.Advance(5.1f);
   if(L.Answer(Id,Skill)||L.Ready())return false;
  }
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetAnswerRig,"Flux.Pets.ReplyPose",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetAnswerRig::RunTest(const FString&)
{
 using namespace FieldPet;
 for(int Id=Faro;Id<=Tock;++Id)for(int Hz:{24,60,120}){
  FEscortPose P;P.Id=Id;P.Move=.5f;P.Speed=220;
  bool Changed=false;
  for(int Step=0;Step<Hz*3;++Step){
   const float Time=float(Step)/Hz;
   P.Time=Time;P.Stride=FMath::Fmod(Time*2.65f,1.f);
   P.Wind=FMath::Clamp((Time-.67f)/.33f,0.f,1.f);
   if(Time>=1.f){P.Wind=0;P.Strike=FMath::Clamp(1.f-(Time-1.f)/.32f,0.f,1.f);}
   const float End=Time<1.f?0.f:FMath::Max(0.f,1.f+FReplyPose::ReplySpan-Time);
   const float Lead=Time<1.f?FSpellLink::Window-Time:End>0?FSpellLink::Window-1.f:0.f;
   const auto Cue=FReplyPose::Sample(Lead,End,1,false);
   const auto Quiet=FReplyPose::Sample(Lead,End,0,true);
   if(Quiet.Load||Quiet.Flow||Quiet.Push||Quiet.Light||Cue.Light<0||Cue.Light>1.f)return false;
   if(Id==Nori||Id==Cirrus){
    auto Pose=SkyPetMotion::Solve(Id,P,8,5);
    const auto Muzzle=Pose.Place(Id,1,SkyPetMotion::Port(Id));
    Cue.Sky(Id,Pose);
    const auto Tip=Pose.Place(Id,1,SkyPetMotion::Port(Id));
    if(Tip.X!=Muzzle.X||Tip.Y!=Muzzle.Y||Tip.Z!=Muzzle.Z)return false;
    const auto Index=Id==Nori?17:14;
    const auto Base=SkyPetMotion::Solve(Id,P,8,5);
    Changed|=FMath::Abs(Base.J[Index].Pitch-Pose.J[Index].Pitch)>1.f;
   }else{
    GroundKinetics::Frame Pose;
    GroundKinetics::Solve(Pose,P);
    const auto Base=Pose;
    Cue.Ground(Id,Pose);
    Changed|=FMath::Abs(Base.Parts[4].Roll-Pose.Parts[4].Roll)>1.f;
    for(int Paw=0;Paw<GroundKinetics::Feet(Id);++Paw){
     const auto Index=10+3*Paw;
     if((Base.Parts[Index].At-Pose.Parts[Index].At).Len()>.001f||
        Base.Planted[Paw]!=Pose.Planted[Paw])return false;
    }
   }
  }
  if(!Changed)return false;
 }
 const auto Wind=FReplyPose::Sample(4,0,1.f,false);
 const auto Release=FReplyPose::Sample(4,FReplyPose::ReplySpan,1.f,false);
 return TestTrue(TEXT("Continuous release"),FMath::IsNearlyEqual(Wind.Load,Release.Load)&&
     FMath::IsNearlyEqual(Wind.Flow,Release.Flow));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetStore,"Flux.Pets.Persistence",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetStore::RunTest(const FString&)
{
 using namespace FieldPet;
 for(int Mode=0;Mode<3;Mode++){
  FBanks Bank;Bank.Mode=Mode;
  auto* P=FFluxContinuity::Load(Bank);
  if(!P||P->ReadOnly())return false;
  P->CampaignSeed=757+Mode;
  TestEqual(TEXT("No starter assigned during preview"),P->PetSlot,0);
  TestEqual(TEXT("No pet selected"),Credit(*P,true).Gain,0);
  P->PetSlot=959;P->PetXP={-1,MAX_int32,192};P->PetTrees={-1,0,7};
  FieldPet::Repair(*P);
  TestEqual(TEXT("Invalid profiles repaired"),P->PetSlot,0);
  TestEqual(TEXT("Missing rows restored"),P->PetXP.Num(),Count);
  TestEqual(TEXT("XP ceiling"),XP(*P,2),MaxXP);
  TestEqual(TEXT("Missing build zeroed"),Code(*P,4),0);
  P->PetTrees.Reset();P->PetXP.Reset();FieldPet::Repair(*P);
  for(int Id=1;Id<=Count;Id++){
   P->PetSlot=Id;
   for(int I=0;I<152;I++)Credit(*P,I%9==0);
   TestEqual(TEXT("Pet reaches bond cap"),Level(XP(*P,Id)),MaxBond);
   const int B=(Id%3)*Rows;
   const int Fork=B+1+(Id%2);
   int R=0;
   for(int Index:{B,B,Fork,Fork,B+3,B+4})R=Upgrade(R,MaxBond,Index);
   TestEqual(TEXT("Six points in a branch"),Spent(R),6);
   TestEqual(TEXT("Other path is closed"),Upgrade(R,MaxBond,B+3-(Fork-B)),R);
   TestEqual(TEXT("Refund also releases capstone"),Spent(Refund(R,MaxBond,Fork)),4);
   TestEqual(TEXT("Free whole-branch reset"),Refund(R,MaxBond,B,true),0);
   P->PetTrees[Id-1]=R;
   TestTrue(TEXT("Pet checkpoint"),FFluxContinuity::Store(*P,Bank));
   auto* Loaded=FFluxContinuity::Load(Bank);
   if(!Loaded||Loaded->ReadOnly())return false;
   TestEqual(TEXT("Active pet restored"),Loaded->PetSlot,Id);
   TestTrue(TEXT("All trees round trip"),Loaded->PetTrees==P->PetTrees);
   TestTrue(TEXT("All bonds round trip"),Loaded->PetXP==P->PetXP);
   P=Loaded;
  }
  P->PetSlot=0;
  TestTrue(TEXT("Dismiss"),FFluxContinuity::Store(*P,Bank));
  auto* Q=FFluxContinuity::Load(Bank);
  if(!Q)return false;
  TestTrue(TEXT("Release keeps earned skills"),!Q->PetSlot&&Q->PetTrees==P->PetTrees&&Q->PetXP==P->PetXP);
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetChoices,"Flux.Pets.Progression",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetChoices::RunTest(const FString&)
{
 using namespace FieldPet;
 for(int Id=1;Id<=Count;Id++)for(int Tier=1;Tier<=MaxBond;Tier++)for(int Root=0;Root<Nodes;Root+=Rows){
  int Track=Upgrade(0,Tier,Root);
  for(int I:{Root+1,Root,Root+1,Root+3,Root+4,Root+2})Track=Upgrade(Track,Tier,I);
  TestEqual(TEXT("Independent point budget"),Spent(Track),FMath::Min(Tier,6));
  TestEqual(TEXT("Budget replay stable"),Canon(Track,Tier),Track);
  TestEqual(TEXT("Reset by child"),Refund(Track,Tier,Root+3,true),0);
  const FAction Action=Prepare(Id,Track,{});
  TestTrue(TEXT("Bounded release"),Action.Hits()>=1&&Action.Hits()<=4&&Action.Period(Id)>=3.2f);
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPetMedals,"Flux.Pets.Medals",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPetMedals::RunTest(const FString&)
{
 using namespace PetLaurel;
 int Plans=0,Steps=0,Stored=0,CountedPairs=0;
 for(int Id=1;Id<=FieldPet::Count;++Id){
  for(int Pair=0;Pair<3;++Pair){
   int Last=0;
   for(int Bond=1;Bond<=12;++Bond){
    const int Code=Plan(Id,Pair,Bond);
    if(FieldPet::Spent(Code)!=Bond||(Bond<=6&&FieldPet::Canon(Code,Bond-1)!=Last))return false;
    if(Code!=FieldPet::Canon(Code,Bond)||Route(Code)!=(Bond==12?Pair:-1))return false;
    if(Bond==12&&Route(FieldPet::Refund(Code,12,5*Pair+4))!=-1)return false;
    Last=Code;++Plans;
    for(int Badges:{-1,0,1,7,8,19,20,47,48,99,100,MAX_int32}){
     auto Action=FieldPet::Prepare(Id,Code,{});
     const auto Old=Action;
     const int Used=Apply(Action,Id,Code,Badges);
     const auto& Perk=Gift(Id,Pair);
     const float Bonus=Bond==12?Perk.Step*Tier(Badges):0;
     if(Used!=(Bonus>0?Pair:-1)||!FMath::IsNearlyEqual(Action.Read(Perk.Effect),Old.Read(Perk.Effect)+Bonus))return false;
     if(Bonus>0&&(Description(Id,Pair,Tier(Badges)).IsEmpty()||Action.Period(Id)<3.2f))return false;
     if(Bonus>0&&Perk.Effect==FieldPet::EStat::Duration&&Action.Read(FieldPet::EStat::Mark)<=0)return false;
     ++Steps;
    }
   }
   ++CountedPairs;
  }
 }
 for(int Mode=0;Mode<3;++Mode){
  FieldPet::FBanks Bank;Bank.Mode=Mode;
  auto* P=FFluxContinuity::Load(Bank);
  if(!P||P->ReadOnly())return false;
  P->PetMedals={-5,200};Repair(*P);
  if(P->PetMedals.Num()!=FieldPet::Count||Medals(*P,1)!=0||Medals(*P,2)!=100||Medals(*P,3)!=0)return false;
  P->PetMedals.Reset();
  for(int Id=1;Id<=FieldPet::Count;Id++){
   P->PetSlot=Id;P->Wave=10+Id;
   if(Award(*P,Id,0)||Award(*P,FieldPet::Pick(Id,1),2))return false;
   if(!Award(*P,Id,1)||Medals(*P,Id)!=1)return false;
   P->EliteRewardWave=P->Wave;
   if(Award(*P,Id,1))return false;
   P->PetMedals[Id-1]=Goals[(Id-1)%UE_ARRAY_COUNT(Goals)];
   P->PetXP[Id-1]=FieldPet::MaxXP;P->PetTrees[Id-1]=Plan(Id,Id%3,12);
   if(!FFluxContinuity::Store(*P,Bank))return false;
   auto* Q=FFluxContinuity::Load(Bank);
   if(!Q||Q->ReadOnly()||Q->PetMedals!=P->PetMedals||Q->PetTrees!=P->PetTrees||Award(*Q,Id,3))return false;
   ++Stored;P=Q;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("Pet medals PASS pairs=%d plans=%d steps=%d reloads=%d"),CountedPairs,Plans,Steps,Stored);
 return true;
}
#endif
