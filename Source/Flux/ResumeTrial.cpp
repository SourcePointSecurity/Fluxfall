#include "Field.h"

#if !UE_BUILD_SHIPPING
#include "Continuity.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace FluxResume
{
// This mode has no production storage object. Even a partial request must
// select a disposable profile BEFORE BeginPlay consults campaign storage.
bool Requested()
{
 static const bool RequestedAtBoot=FCString::Stristr(FCommandLine::Get(),TEXT("-FluxResume"))!=nullptr;
 return RequestedAtBoot;
}

namespace
{
struct FTicket final : FFluxStorage
{
 FString Key, Stage, Root;
 bool Enabled=false, Armed=false, Finished=false, Failed=false;
 int32 Writes=0, Reads=0;
 float DiedAt=0.f;
 FString District;
 int32 Layout=0;

 bool Open()
 {
  const TCHAR* Cmd=FCommandLine::Get();
  if(!FParse::Param(Cmd,TEXT("FluxResume"))||!FParse::Param(Cmd,TEXT("FluxTrial"))||
     !FParse::Param(Cmd,TEXT("NullRHI"))||!FParse::Param(Cmd,TEXT("unattended"))||
     !FParse::Value(Cmd,TEXT("FluxResumeKey="),Key)||Key.Len()!=32||
     !FParse::Value(Cmd,TEXT("FluxResumeStage="),Stage)||
     (Stage!=TEXT("Writer")&&Stage!=TEXT("Reader")&&Stage!=TEXT("Repair")))return false;
  for(TCHAR C:Key)if(!((C>='0'&&C<='9')||(C>='A'&&C<='F')))return false;
  Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Saved/Verification")/(FString(TEXT("Resume-"))+Key));
  IFileManager& FS=IFileManager::Get();
  if(Stage==TEXT("Writer")){
   if(FS.DirectoryExists(*Root)||!FS.MakeDirectory(*Root,false))return false;
  }else if(!FS.DirectoryExists(*Root))return false;
  Enabled=true;
  return true;
 }
 FString Path(int32 I)const{return Root/(I==0?TEXT("even.bin"):TEXT("odd.bin"));}
 EFluxRead Read(int32 I,TArray<uint8>& Bytes)override
 {
  Bytes.Reset();
  if(!Enabled||(I!=0&&I!=1))return EFluxRead::Unreadable;
  Reads|=1<<I;
  const FString File=Path(I);
  if(!IFileManager::Get().FileExists(*File))return EFluxRead::Missing;
  const int64 N=IFileManager::Get().FileSize(*File);
  if(N<0||N>32*1024*1024)return EFluxRead::Unreadable;
  return FFileHelper::LoadFileToArray(Bytes,*File)?EFluxRead::Present:EFluxRead::Unreadable;
 }
 bool Write(int32 I,const TArray<uint8>& Bytes)override
 {
  if(!Enabled||!Armed||Bytes.IsEmpty()||Stage==TEXT("Reader"))return false;
  const bool New=Stage==TEXT("Writer");
  if(New?(Writes>=2||I!=1-Writes):(I!=0||Writes!=0))return false;
  const FString File=Path(I);
  if(!New&&IFileManager::Get().FileSize(*File)!=1)return false;
  if(!FFileHelper::SaveArrayToFile(Bytes,*File,&IFileManager::Get(),New?uint32(FILEWRITE_NoReplaceExisting):0u))return false;
  ++Writes;
  return true;
 }
 bool TearNewest()
 {
  if(!Enabled||Stage!=TEXT("Reader")||IFileManager::Get().FileSize(*Path(0))<2)return false;
  TArray<uint8> Partial;
  if(Read(0,Partial)!=EFluxRead::Present||Partial.Num()<2)return false;
  Partial.SetNum(1);
  return FFileHelper::SaveArrayToFile(Partial,*Path(0))&&IFileManager::Get().FileSize(*Path(0))==1;
 }
};
FTicket Ticket;

bool Witness(const UFluxSave& P,int64 Revision,int XP)
{
 return P.SaveRevision()==Revision&&!P.ReadOnly()&&P.Wave==3&&P.CampaignSeed==8817&&P.CacheWave==3&&
  P.CacheMask==(Revision==0?1:5)&&
  (Revision==0||((P.HonorClaims&1)!=0&&P.WornHonor==2&&P.Owned.Contains(P.FocusGun)&&P.Rarity(P.FocusGun)>=2))&&
  P.SkyvaultWave==3&&P.CisternWave==0&&P.Equipped==18&&P.Owned.Contains(18)&&
  P.GunXP.IsValidIndex(18)&&P.GunXP[18]==XP&&P.Kills==17&&P.XP==12;
}
void Stop(AField& F,const TCHAR* Reason)
{
 Ticket.Armed=false;Ticket.Finished=true;
 if(Reason){
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("ResumeTrial FAILED %s clock=%.3f writes=%d"),Reason,F.Clock,Ticket.Writes);
 }else{
  UE_LOG(LogTemp,Display,TEXT("ResumeTrial %s complete PASS key=%s pid=%u revision=%lld writes=%d district=%s layout=%d"),
    *Ticket.Stage,*Ticket.Key,FPlatformProcess::GetCurrentProcessId(),static_cast<long long>(F.P->SaveRevision()),Ticket.Writes,*F.District,F.LayoutSeed);
 }
 FPlatformMisc::RequestExit(false);
}
}

// Capture only an armed death save and explicit synthetic checkpoints.
// Never remove Test or invoke UFluxSave::Store.
void Store(AField& F)
{
 if(!Ticket.Armed||Ticket.Finished)return;
 Ticket.Armed=false;
 if(!F.Test||!F.TrialMode||F.Practice||F.Automation||F.Proof.Active||!F.P){Ticket.Failed=true;return;}
 Ticket.Armed=true;
 F.SaveFail=!FFluxContinuity::Store(*F.P,Ticket);
 Ticket.Armed=false;
 Ticket.Failed|=F.SaveFail;
}

void Step(AField& F,float Previous)
{
 if(Ticket.Finished)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!F.Test||!F.TrialMode||F.Practice||F.Automation||F.Proof.Active||!PC||F.Clock>6.f||Ticket.Failed||F.TrialFail){
  Stop(F,TEXT("guard, write or timeout"));return;
 }
 auto Tap=[&](float At){return Previous<At&&F.Clock>=At;};
 if(Tap(.1f)){
  if(!Ticket.Open()){Stop(F,TEXT("missing gate or invalid ticket"));return;}
  F.P=FFluxContinuity::Load(Ticket);
  if(!F.P||Ticket.Reads!=3||F.P->ReadOnly()){Stop(F,TEXT("dual read"));return;}
  UFluxSave& P=*F.P;
  if(Ticket.Stage==TEXT("Writer")){
   if(P.SaveRevision()!=0||P.Recovered()||P.Kills!=0||P.Wave!=1){Stop(F,TEXT("empty start"));return;}
   // Legacy 128-plan selector fixture with claimed caches and owned equipment.
   P.CampaignSeed=8817;P.Wave=P.CacheWave=3;P.CacheMask=1;
   P.HonorClaims=4;P.WornHonor=0;
   P.SkyvaultWave=P.RailheadWave=P.WhitecapWave=P.LongreachWave=P.UndertowWave=3;
   P.RelayfallWave=P.DriftWave=P.HighlineWave=P.DistrictWave=3;P.CisternWave=0;
   P.Owned={0,1,7,18};P.Equipped=18;P.GunXP.SetNumZeroed(P.GunCount());P.GunXP[18]=1200;
   P.XP=12;P.Kills=17;
  }
  const bool Latest=Ticket.Stage==TEXT("Reader");
  if(!Witness(P,Latest?2:Ticket.Stage==TEXT("Writer")?0:1,Latest?1211:1200)||P.Recovered()!=(Ticket.Stage==TEXT("Repair"))){
   Stop(F,TEXT("inventory, recovery, claims or revision"));return;
  }
  F.Seed=P.CampaignSeed;
  F.Sector();F.Spawn=30.f;
  Ticket.District=F.District;Ticket.Layout=F.LayoutSeed;
  if(F.Ready||F.District.IsEmpty()||F.District!=FluxDistrictName(F.LayoutSeed,false,false,false,false,false,false,false,3,false,true)){
   Stop(F,TEXT("pinned district or title state"));return;
  }
 }
 if(!Ticket.Enabled)return;
 if(Tap(.25f)||Tap(.36f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
   EKeys::Gamepad_FaceButton_Bottom,Tap(.25f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 if(Tap(.65f)){
  if(!F.Ready||F.Menu||F.Wait>0||F.Dead||F.HP<=0||F.Clear||F.Practice){Stop(F,TEXT("controller deployment"));return;}
  if(Ticket.Stage==TEXT("Writer")){
   // One historical claim and one actual campaign pickup. Exercise the production
   // reward, then remember the exact awarded gun and equip its unlocked medal.
   const int32 Cache=F.Supplies.IndexOfByPredicate([](const FSupply& S){return S.Type==4&&S.CacheBit==4;});
   if(Cache==INDEX_NONE||F.P->CacheMask!=1||(F.P->HonorClaims&1)){Stop(F,TEXT("cache before claim"));return;}
   const int32 Receipts=F.P->Findings.Count;
   F.Trigger(Cache);
   if(F.Trails.IsEmpty()||F.P->Findings.Count!=Receipts+1||!(F.P->HonorClaims&1)||F.P->CacheMask!=5){
    Stop(F,TEXT("one cache, one weapon receipt and one badge"));return;
   }
   F.P->FocusGun=F.Trails.Last().Id;F.P->WornHonor=2;
  }
  if(F.Supplies.ContainsByPredicate([](const FSupply& S){return S.Type==4&&(S.CacheBit&5)!=0;})||
     !F.P->Owned.Contains(F.P->FocusGun)||F.P->Rarity(F.P->FocusGun)<2||F.P->WornHonor!=2){
   Stop(F,TEXT("spent cache, gear or badge restored incorrectly"));return;
  }
  UE_LOG(LogTemp,Display,TEXT("ResumeTrial cache PASS gun=%d grade=%d honor=%d claims=%d"),
   F.P->FocusGun,F.P->Rarity(F.P->FocusGun),F.P->WornHonor,F.P->CacheMask);
  if(Ticket.Stage==TEXT("Reader")){
   if(!Witness(*F.P,2,1211)||Ticket.Writes!=0||!Ticket.TearNewest()){Stop(F,TEXT("resume or interrupted-write simulation"));return;}
   Stop(F,nullptr);return;
  }
  if(Ticket.Stage==TEXT("Repair")){
   Ticket.Armed=true;F.Store();
   if(Ticket.Failed||Ticket.Writes!=1||!Witness(*F.P,2,1200)){Stop(F,TEXT("repair write"));return;}
   Ticket.Reads=0;
   UFluxSave* Reloaded=FFluxContinuity::Load(Ticket);
   if(!Reloaded||Ticket.Reads!=3||Reloaded->Recovered()||!Witness(*Reloaded,2,1200)){Stop(F,TEXT("repair readback"));return;}
   Stop(F,nullptr);return;
  }
  F.SinceHit=1.f;F.Evade=0.f;F.SavePending=false;Ticket.Armed=true;
  F.TakeHit(100000.f);
  if(F.HP>0){Stop(F,TEXT("lethal hit"));return;}
 }
 if(F.Dead&&Ticket.DiedAt==0.f){
  Ticket.DiedAt=F.Clock;
  if(F.Wait<=0||F.Clear||Ticket.Writes!=1||!Witness(*F.P,1,1200)){Stop(F,TEXT("missing death autosave"));return;}
 }
 if(Ticket.DiedAt>0.f&&!F.Dead){
  const float Elapsed=F.Clock-Ticket.DiedAt;
  if(Elapsed<2.48f||Elapsed>2.75f||F.Wait>0||!F.Ready||F.HP<=0||F.Clear||Ticket.District!=F.District||
     Ticket.Layout!=F.LayoutSeed||!Witness(*F.P,1,1200)){Stop(F,TEXT("death restart or duplicate award"));return;}
  if(F.Supplies.ContainsByPredicate([](const FSupply& S){return S.Type==4&&(S.CacheBit&5)!=0;})){
   Stop(F,TEXT("claimed indoor loot reappeared after death"));return;
  }
  UE_LOG(LogTemp,Display,TEXT("ResumeTrial death restart PASS elapsed=%.3f hp=%.1f kills=%d claims=%d"),Elapsed,F.HP,F.P->Kills,F.P->CacheMask);
  F.P->GunXP[18]+=11;
  Ticket.Armed=true;F.Store();
  if(Ticket.Failed||Ticket.Writes!=2||!Witness(*F.P,2,1211)){Stop(F,TEXT("second checkpoint"));return;}
  Stop(F,nullptr);
 }
}
}
#endif
