#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"
#include "Wildhunt.h"

void FluxPetMatchTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<AActor> Screen;
  float Health=0,Mana=0;
  int Checks=0,Views=0,Ammo=0,Hits=0,Kills=0;
  bool Finished=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& Team=F.Pets;
 auto ReleaseWall=[&](){if(S.Screen.IsValid())S.Screen->Destroy();S.Screen.Reset();};
 auto End=[&](bool Good){
  ReleaseWall();S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("PetMatch complete FAIL checks=%d t=%.2f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("PetMatch complete PASS checks=%d views=%d species=5 contact=%d cover=1 handoff=1"),S.Checks,S.Views,S.Hits);}
  FPlatformMisc::RequestExit(false);
 };
 const auto* Flags=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||!F.Eye||
    F.Dead||T>18||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxPetMatch"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool Good,const TCHAR* Label){
  ++S.Checks;
  if(!Good){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("PetMatch FAIL %s t=%.3f pet=%d bots=%d target=%d charge=%.2f cd=%.2f hits=%d assists=%d"),
    Label,T,Team.Id,F.Bots.Num(),Team.Pending.IsValid(),Team.Charge,Team.Cooldown,Team.Contacts,Team.Assists);
  }
  return Good;
 };
 auto Snap=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("PetMatch"))+Name+TEXT(".png")),false,false);
 };
 auto Start=[&](int Id,int N){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=8;P.Equipped=0;P.Spec=0;P.Wave=1;P.PetSlot=Id;
  P.PetXP.Init(0,5);P.PetTrees.Init(0,5);
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Aim=0;
  for(int J=1;J<N;J++)F.AddBot(1);
  if(!Check(F.Bots.Num()==N&&Team.Id==Id,TEXT("fresh partner and targets")))return false;
  for(int J=0;J<N;J++){
   auto& V=F.Bots[J];V.Stun=Id==1?0.f:88.f;V.Attack=99;
   V.Pos=V.Prev=F.Nav.OnFloor(FVector(920,J==0?0:J==1?320:-320,0));
   V.HP=V.Max=25000;V.Turn=180;F.Anim(V,.016f,0);
  }
  F.HP=P.MaxHP()*.46f;F.Shield=0;F.Magic.Mana=4;F.Ammo=6;
  S.Health=F.HP;S.Mana=F.Magic.Mana;S.Ammo=F.Ammo;
  Team.Cooldown=.17f;Team.Period=Team.Cooldown;
  return true;
 };
 for(int Id=1;Id<=5;Id++){
  const float StartTime=.22f+(Id-1)*1.30f;
  if(At(StartTime)&&!Start(Id,Id==5?3:1))return;
  if(At(StartTime+.36f)){
   if(!Check(Team.Charge>0&&Team.Pending.IsValid()&&!Team.Contacts,TEXT("visible lock before strike")))return;
  }
  if(At(StartTime+.62f)){
   if(!Check(Team.Assists==1&&Team.Contacts==(Id==5?3:1)&&Team.Cooldown>3&&Team.Flash>0,TEXT("strike and recovery")))return;
   if(!Check(F.Bots.Num()>0&&F.Bots[0].HP<F.Bots[0].Max,TEXT("actual combat damage")))return;
   S.Hits+=Team.Contacts;
   if(Id==FieldPet::Faro){
    Check(F.Shield>=.069f*P.MaxHP()&&F.Bots[0].Stun>.12f,TEXT("ram barrier and stagger"));
    Snap(TEXT("Faro"));
   }else if(Id==FieldPet::Gasket){
    Check(F.Ammo>S.Ammo&&F.Mags.FindRef(P.Equipped)==F.Ammo,TEXT("beetle restores current magazine"));
    Snap(TEXT("Gasket"));
   }else if(Id==FieldPet::Nori){
    Check(F.HP>=S.Health+P.MaxHP()*.069f&&F.Magic.Mana>=S.Mana+10.f,TEXT("axolotl health and mana"));
    Snap(TEXT("Nori"));
   }else if(Id==FieldPet::Cirrus){
    Check(Team.MarkTime>0&&Team.Marked.Get()==F.Bots[0].Actor,TEXT("patient mark"));
    const float Before=F.Bots[0].HP;
    F.Damage(0,100);
    Check(FMath::IsNearlyEqual(Before-F.Bots[0].HP,112.f,.02f),TEXT("mark bonus reaches live damage"));
    Snap(TEXT("Cirrus"));
   }else{
    Check(F.Bots[1].HP<25000&&F.Bots[2].HP<25000,TEXT("three-target chain"));
    Snap(TEXT("Tock"));
   }
  }
 }
 // A transient visibility-only wall cannot alter the physical play space.
 if(At(6.89f)){
  if(!Start(FieldPet::Cirrus,1))return;
  AActor* Wall=F.GetWorld()->SpawnActor<AActor>();
  if(!Check(IsValid(Wall),TEXT("cover actor")))return;
  S.Screen=Wall;
  auto* Block=NewObject<UBoxComponent>(Wall);
  Wall->SetRootComponent(Block);Block->SetBoxExtent({20,1100,600});
  Block->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Block->SetCollisionResponseToAllChannels(ECR_Ignore);
  Block->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Block->SetGenerateOverlapEvents(false);
  Block->RegisterComponent();Wall->SetActorLocation(FVector(400,0,160));
 }
 if(At(7.91f)){
  Check(!Team.Assists&&!Team.Charge&&Team.Pending.Get()==nullptr&&F.Bots.Num()==1&&F.Bots[0].HP==25000,TEXT("solid cover blocks lock"));
  ReleaseWall();
 }
 if(At(8.80f)){
  Check(Team.Assists==1&&Team.Contacts==1,TEXT("attack after line of sight returns"));
  const float Delay=Team.Cooldown;
  P.PetSlot=0;Team.Sync(F);P.PetSlot=2;Team.Sync(F);
  Check(!Team.Marked.IsValid()&&Team.Cooldown>=Delay,TEXT("swap cancels mark and carries recovery"));
 }
 if(At(9.14f)){
  if(!Start(FieldPet::Tock,2))return;
  P.PetXP[4]=FieldPet::Threshold(2)-8;
  S.Kills=P.Kills;
 }
 if(At(9.46f)){
  if(!Check(Team.Pending.Get()==F.Bots[0].Actor,TEXT("lead target selected")))return;
  F.Damage(0,1000000);
  if(!Check(F.Bots.Num()==1&&P.Kills==S.Kills+1&&Team.Toast>0&&FieldPet::Level(P.PetXP[4])==2&&P.PetXP[0]==1,
    TEXT("real kill, bond and resting XP")))return;
 }
 if(At(9.78f)){
  if(!Check(!Team.Contacts&&!Team.Charge&&F.Bots.Num()==1&&F.Bots[0].HP==25000,TEXT("no strike on swap-removed index")))return;
  Snap(TEXT("Level"));
 }
 if(At(10.65f)){
  Check(Team.Contacts==1,TEXT("deliberately reacquired"));
  if(!Start(FieldPet::Faro,1))return;
  P.PetXP[0]=FieldPet::Threshold(6);
  int R=0;for(int I:{0,0,1,1,3,4})R=FieldPet::Upgrade(R,6,I);
  P.PetTrees[0]=R;
 }
 if(At(11.32f)){
  Check(Team.Assists==1&&Team.Contacts==1&&Team.Follow>0,TEXT("finisher queued"));
  F.Menu=true;S.Mana=Team.Follow;
 }
 if(At(12.14f)){
  Check(Team.Follow==S.Mana&&Team.Contacts==1,TEXT("pause preserves follow-up time"));
  F.Menu=false;
 }
 if(At(12.92f)){
  Check(!Team.Follow&&Team.Assists==1&&Team.Contacts==2,TEXT("one echo, no duplicate assist"));
  End(S.Hits==7&&S.Views==6);
 }
}
#endif
