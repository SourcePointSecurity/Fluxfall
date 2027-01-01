#include "PetLaw.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "PetBond.h"
#include "PetLaurel.h"
#include "Progress.h"
#include "Continuity.h"
#include "TrainingMap.h"
#include "Misc/AutomationTest.h"

namespace PartnerAudit
{
 // Use the shipped checkpoint codec and recovery logic. Never touch a
 // player's platform storage, even if the real profile is corrupt or locked.
 struct FScratch final : FFluxStorage
 {
  int Mode=0,Profile=0,Writes=0;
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
   ++Writes;Slots[Id]=Bytes;return true;
  }
 };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPartnerProfiles,"Flux.Pets.PartnerProfiles",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPartnerProfiles::RunTest(const FString&)
{
 using namespace FieldPet;
 using Board=FluxTraining::EBoard;
 int Checks=0,Slots=0;
 for(int Prior:{int(Tock),int(Lux)})for(int Mode=0;Mode<FluxJourney::Count;++Mode)for(int Slot=0;Slot<FluxJourney::ProfilesPerMode;++Slot){
  ++Slots;
  auto Check=[&](bool Good,const TCHAR* What,int Pet=0){
   ++Checks;
   if(!Good)AddError(FString::Printf(TEXT("Partner migration %s journey=%d slot=%d pet=%d"),What,Mode,Slot,Pet));
   return Good;
  };
  PartnerAudit::FScratch Memory;Memory.Mode=Mode;Memory.Profile=Slot;
  auto* Old=FFluxContinuity::Load(Memory);
  if(!Check(Old&&!Old->ReadOnly()&&!Old->SaveRevision()&&!Memory.Writes,TEXT("fresh memory card")))return false;
  Old->CampaignSeed=7350+Mode*100+Slot;
  // Serialize the actual legacy array lengths through the tagged codec,
  // including a formerly invalid slot on the last profile of each journey.
  Old->PetSlot=Slot==FluxJourney::ProfilesPerMode-1?Prior+1:Slot%(Prior+1);
  Old->PetXP.SetNum(Prior);Old->PetTrees.SetNum(Prior);Old->PetMedals.SetNum(Prior);
  for(int Id=Faro;Id<=Prior;Id++){
   const int Bond=MaxBond-Id+1;
   Old->PetXP[Id-1]=Threshold(Bond);
   Old->PetTrees[Id-1]=PetLaurel::Plan(Id,(Id+Slot)%Trees,Bond);
   // Exercise serialized values from zero to the cap. The final slot
   // additionally carries a deliberately corrupt over-cap count.
   Old->PetMedals[Id-1]=Slot==FluxJourney::ProfilesPerMode-1&&Id==Prior?
    PetLaurel::Limit+1+Mode:Id==Prior?PetLaurel::Limit:Slot==0?0:Id*10+Mode;
  }
  if(!Check(FFluxContinuity::Store(*Old,Memory)&&Memory.Writes==1,TEXT("legacy checkpoint")))return false;
  auto* Up=FFluxContinuity::Load(Memory);
  if(!Check(Up&&!Up->ReadOnly()&&Up->SaveRevision()==1&&Up->PetXP.Num()==Count&&
      Up->PetTrees.Num()==Count&&Up->PetMedals.Num()==Count&&
      Up->PetSlot==(Old->PetSlot>Prior?Alone:Old->PetSlot)&&!Enroll(*Up),TEXT("stable starter")))return false;
  for(int Id=Faro;Id<=Prior;Id++)if(!Check(Up->PetXP[Id-1]==Old->PetXP[Id-1]&&
     Up->PetTrees[Id-1]==Old->PetTrees[Id-1]&&Up->PetMedals[Id-1]==FMath::Min(Old->PetMedals[Id-1],PetLaurel::Limit),TEXT("legacy progress"),Id))return false;
  for(int Id=Prior+1;Id<=Count;Id++)if(!Check(!XP(*Up,Id)&&!Code(*Up,Id)&&!PetLaurel::Medals(*Up,Id),
     TEXT("empty new record"),Id))return false;

  const int Id=Prior+1+Slot%(Count-Prior);
  Up->PetSlot=Id;Up->PetXP[Id-1]=Threshold(2)-8;
  Up->PetTrees[Id-1]=Upgrade(0,1,(Mode%Trees)*Rows);
  const FluxTraining::FGoal Goal{Board::Pet,Id,2};
  Up->TrainingGoal=FluxTraining::SaveKey(Goal);
  FTrainingMap Map;Map.Gather(*Up);
  if(!Check(Map.PinRow>=0&&Map.Find(Board::Pet,Id)==Map.PinRow&&Map.Rows[Map.PinRow].Reading.Active&&
      Map.Rows[Map.PinRow].Bar.Gap()==8&&!Map.Rows[Map.PinRow].Spendable(),TEXT("live pet milestone"),Id))return false;
  const auto Gain=Credit(*Up,false);
  Map.Gather(*Up);
  if(!Check(Gain.Promotion()&&Gain.Gain==8&&Gain.After==2&&Map.PinRow>=0&&
      Map.Rows[Map.PinRow].Bar.Ready()&&Map.Rows[Map.PinRow].Spendable(),TEXT("promotion"),Id))return false;
  Up->PetSlot=Faro;Map.Gather(*Up);
  if(!Check(Map.PinRow>=0&&!Map.Rows[Map.PinRow].Reading.Active&&Map.Find(Board::Pet,Faro)>=0&&
      Map.Rows[Map.PinRow].Bar.Ready()&&Memory.Writes==1,TEXT("pin follows the resting companion"),Id))return false;
  Up->PetSlot=Id;
  if(!Check(FFluxContinuity::Store(*Up,Memory)&&Memory.Writes==2,TEXT("new checkpoint"),Id))return false;
  auto* Back=FFluxContinuity::Load(Memory);
  if(!Check(Back&&!Back->ReadOnly()&&Back->PetSlot==Id&&Back->SaveRevision()==2&&
      Back->CampaignSeed==Old->CampaignSeed&&Back->JourneyId==Mode&&Back->ProfileSlot==Slot&&
      Back->PetXP==Up->PetXP&&Back->PetTrees==Up->PetTrees&&Back->PetMedals==Up->PetMedals&&
      Back->GunXP==Old->GunXP&&Back->ClassTraining==Old->ClassTraining&&Back->SpellTraining==Old->SpellTraining&&
      Back->WeaponTraining==Old->WeaponTraining&&FluxTraining::Goal(*Back).Exact(Goal)&&!Enroll(*Back),
      TEXT("reload and unrelated progression"),Id))return false;
 }
 UE_LOG(LogTemp,Display,TEXT("Partner profile migration PASS checks=%d profiles=%d platform writes=0"),Checks,Slots);
 return true;
}
#endif
