#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Continuity.h"
#include "JourneyRules.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

namespace FluxUpgrade
{
 // The backend cannot write to the file system, including in the optional
 // rehearsal that reads manually staged copies of previous checkpoints.
 struct FUpgradeStorage final : FFluxStorage
 {
  int32 Mode=0;
  TArray<uint8> Slot[2];
  int32 Journey()const override{return Mode;}
  EFluxRead Read(int32 Index,TArray<uint8>& Out)override{
   Out=Slot[Index];
   return Out.IsEmpty()?EFluxRead::Missing:EFluxRead::Present;
  }
  bool Write(int32 Index,const TArray<uint8>& In)override{Slot[Index]=In;return true;}
 };
 static bool Matches(const UFluxSave* A,const UFluxSave* B,int32& Compared)
 {
  if(!A||!B)return false;
  for(TFieldIterator<FProperty> It(UFluxSave::StaticClass());It;++It){
   if(!It->HasAnyPropertyFlags(CPF_SaveGame)||It->GetFName()==TEXT("Revision")||It->GetFName()==TEXT("CheckpointFormat"))continue;
   ++Compared;
   if(!It->Identical_InContainer(A,B)){
    UE_LOG(LogTemp,Error,TEXT("FluxUpgrade FAIL field %s"),*It->GetName());return false;
   }
  }
  return true;
 }
}

void FluxUpgradeTrial(AField& F,float Previous)
{
 using namespace FluxUpgrade;
 if(Previous>0.f)return;
 const TCHAR* Cmd=FCommandLine::Get();
 const bool Copies=FParse::Param(Cmd,TEXT("FluxCopies"));
 FString PrivateRoot;
 if(!F.Test||!F.TrialMode||!FParse::Param(Cmd,TEXT("NullRHI"))||!FParse::Param(Cmd,TEXT("NoGamepad"))||
   (Copies&&(!FParse::Value(Cmd,TEXT("UserDir="),PrivateRoot)||PrivateRoot.IsEmpty()))){
  UE_LOG(LogTemp,Error,TEXT("FluxUpgrade FAIL isolated test profile required"));
  F.TrialFail=true;FPlatformMisc::RequestExit(false);return;
 }
 int32 Total=0,Compared=0,Recoveries=0,Modes=0;
 auto Check=[&](bool Ok,const TCHAR* What){
  if(!Ok){F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("FluxUpgrade FAIL %s"),What);}
 };
 for(int32 Mode=0;Mode<FluxJourney::Count;++Mode){
  FUpgradeStorage Source;
  Source.Mode=Mode;
  if(Copies){
   for(int32 I=0;I<2;++I){
    const FString File=FPaths::ProjectSavedDir()/TEXT("Compatibility")/FString::Printf(TEXT("mode%d_%d.dat"),Mode,I);
    if(FPaths::FileExists(File))
     Check(FFileHelper::LoadFileToArray(Source.Slot[I],*File)&&!Source.Slot[I].IsEmpty(),TEXT("cannot read copy"));
   }
   if(Source.Slot[0].IsEmpty()&&Source.Slot[1].IsEmpty())continue;
  }else{
   auto* Seed=FFluxContinuity::Load(Source);
   Seed->CampaignSeed=851+Mode;Seed->Wave=Mode+2;Seed->XP=31;
   Check(FFluxContinuity::Store(*Seed,Source),TEXT("first checkpoint"));
   Seed->XP=55;
   Check(FFluxContinuity::Store(*Seed,Source),TEXT("second checkpoint"));
  }
  ++Modes;
  int64 Newest=0;
  for(int32 I=0;I<2;++I){
   if(Source.Slot[I].IsEmpty())continue;
   ++Total;
   FUpgradeStorage Single=Source;Single.Slot[1-I].Reset();
   auto* One=FFluxContinuity::Load(Single);
   Check(One&&!One->ReadOnly()&&One->SaveRevision()>0&&One->JourneyId==Mode&&
    (One->SaveRevision()&1)==I,TEXT("individual slot decode"));
   if(!One)continue;
   Newest=FMath::Max(Newest,One->SaveRevision());
   FUpgradeStorage Expected=Single;
   auto* Prior=FFluxContinuity::Load(Expected);
   Check(FFluxContinuity::Store(*One,Single),TEXT("in-memory 1.1 write"));
   auto* Copy=FFluxContinuity::Load(Single);
   Check(Copy&&!Copy->ReadOnly()&&Copy->SaveRevision()==Prior->SaveRevision()+1&&
    Matches(Prior,Copy,Compared),TEXT("single-slot field comparison"));
  }
  auto* Latest=FFluxContinuity::Load(Source);
  Check(Latest&&!Latest->ReadOnly()&&Latest->SaveRevision()==Newest,TEXT("newest revision selected"));
  if(!Latest||Latest->ReadOnly()||Newest<=0)continue;
  FUpgradeStorage Torn=Source;
  Check(FFluxContinuity::Store(*Latest,Torn)==false,TEXT("different storage cannot claim a session"));
  auto* Attempt=FFluxContinuity::Load(Torn);
  Check(FFluxContinuity::Store(*Attempt,Torn),TEXT("paired in-memory save"));
  auto& Last=Torn.Slot[(Newest+1)&1];
  Last.SetNum(Last.Num()/2);
  auto* Backup=FFluxContinuity::Load(Torn);
  if(Backup&&Backup->Recovered()&&!Backup->ReadOnly()&&Backup->SaveRevision()==Newest&&
    Matches(Latest,Backup,Compared))++Recoveries;
  else Check(false,TEXT("interrupted 1.1 write recovers previous snapshot"));
 }
 Check(Modes>0&&Recoveries==Modes&&Compared>0,TEXT("complete rehearsal"));
 UE_LOG(LogTemp,Display,TEXT("FluxUpgrade complete %s copies=%d modes=%d slots=%d propertyComparisons=%d recoveries=%d"),
  F.TrialFail?TEXT("FAIL"):TEXT("PASS"),int(Copies),Modes,Total,Compared,Recoveries);
 FPlatformMisc::RequestExit(false);
}
#endif
