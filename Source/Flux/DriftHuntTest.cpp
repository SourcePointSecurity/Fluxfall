#include "Field.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDriftTrailTest,"Flux.Drift.Hunts",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FDriftTrailTest::RunTest(const FString& Parameters)
{
 using namespace DriftTrail;
 TestEqual(TEXT("First sector"),Route(1,32049),0);
 TestEqual(TEXT("8 m excluded"),Tags(800,false,false,false,false),0);
 TestEqual(TEXT("14 m included"),Tags(1400,false,false,false,false),int32(Distant));
 for(int32 Seed:{1,757,MAX_int32}){
  int32 All=0;
  for(int32 W=2;W<=9;W++){
   const int32 Idx=Route(W,Seed),Mask=Routes[Idx];
   All|=1<<Idx;
   TestTrue(TEXT("No distance conflict"),!(Mask&Close)||!(Mask&Distant));
   TestTrue(TEXT("Every route supports three methods"),FPlatformMath::CountBits64(uint64(Mask))==3);
   FRun Run;
   Run.Credit(0);TestEqual(TEXT("Basic kill"),Run.Tier(),1);
   Run.Credit(Mask);TestEqual(TEXT("Overlaps count once"),Run.Tier(),2);
   Run.Credit(0);TestEqual(TEXT("Three kills need two finishes"),Run.Tier(),2);
   Run.Credit(Mask&-Mask);TestEqual(TEXT("Second kill can finish another method"),Run.Tier(),3);
  }
  TestEqual(TEXT("Full rotation"),All,255);
 }
 FRun R;R.Credit(Close);R.Credit(Close);R.Credit(Close);
 TestTrue(TEXT("Repeated method never counts twice"),R.Tier()==2&&R.Finishes()==1);
 R.Credit(Critical);TestEqual(TEXT("Extra marks can finish"),R.Tier(),3);
 auto* P=NewObject<UFluxSave>();
 P->CampaignSeed=757;P->Wave=81;P->Level=300;P->Contracts=22;P->BountyWave=81;
 for(int32 W=0;W<P->GunCount();++W)P->Owned.Add(W);
 P->Normalize();
 TestTrue(TEXT("Legacy profile and side contracts"),P->TrailPaid()==0&&P->Contracts==22&&P->BountyWave==81);
 int32 Id=0,Amount=0;
 TestFalse(TEXT("Not in a sector"),P->PayTrail(81,1,0,false,Id,Amount));
 P->BeginTempest(false);
 TestFalse(TEXT("Practice rejected"),P->PayTrail(81,1,0,true,Id,Amount));
 TestFalse(TEXT("Stale sector rejected"),P->PayTrail(80,1,0,false,Id,Amount));
 TestFalse(TEXT("Tier skip rejected"),P->PayTrail(81,2,0,false,Id,Amount));
 const int32 AlloyBefore=P->Alloy;
 TestTrue(TEXT("Bronze alloy"),P->PayTrail(81,1,1,false,Id,Amount)&&Amount==8&&P->Alloy==AlloyBefore+8);
 TestFalse(TEXT("No repeat bronze"),P->PayTrail(81,1,0,false,Id,Amount));
 P->Equipped=1;
 TestTrue(TEXT("Delayed weapon XP"),P->PayTrail(81,2,152,false,Id,Amount)&&Id==152&&Amount==60&&
    P->Equipped==1&&P->GunXP[1]==0&&P->GunXP[152]==60);
 auto SaveCopy=[](UFluxSave* In)->UFluxSave*{
  TArray<uint8> Data;
  if(!UGameplayStatics::SaveGameToMemory(In,Data))return nullptr;
  return Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
 };
 auto* Q=SaveCopy(P);
 if(!TestNotNull(TEXT("Silver checkpoint"),Q))return false;
 Q->Normalize();Q->BeginTempest(false);
 TestFalse(TEXT("No reload farm"),Q->PayTrail(81,2,-1,false,Id,Amount));
 const int32 Before=Q->LootSerial;
 TestTrue(TEXT("Gold full collection"),Q->PayTrail(81,3,-1,false,Id,Amount)&&Amount==1&&
   Q->TempestDraft().Sparks>=1&&Id>=0&&Q->Owned.Num()==Q->GunCount()&&Q->LootSerial==Before+1);
 auto* U=SaveCopy(Q);
 if(!TestNotNull(TEXT("Gold checkpoint"),U))return false;
 U->Normalize();U->BeginTempest(false);
 TestTrue(TEXT("Gold stays claimed"),U->TrailPaid()==3&&!U->PayTrail(81,3,-1,false,Id,Amount)&&U->LootSerial==Before+1);
 U->Wave++;U->BeginTempest(true);
 TestFalse(TEXT("Practice state independent of flag"),U->PayTrail(82,1,0,false,Id,Amount));
 U->BeginTempest(false);U->Alloy=MAX_int32;U->Sparks=Tempest::SparkLimit;
 TestTrue(TEXT("Full alloy and next sector"),U->PayTrail(82,1,-1,false,Id,Amount)&&Amount==0);
 TestTrue(TEXT("No weapon routes to equipped"),U->PayTrail(82,2,INDEX_NONE,false,Id,Amount)&&Id==1&&Amount==60);
 TestTrue(TEXT("Full sparks still get elite roll"),U->PayTrail(82,3,0,false,Id,Amount)&&Amount==0&&Id>=0&&U->Sparks==Tempest::SparkLimit);
 U->TrailWave=83;U->TrailTier=7;U->Normalize();
 TestTrue(TEXT("Future stamp repaired"),!U->TrailWave&&!U->TrailPaid());
 U->TrailWave=82;U->TrailTier=203;U->Normalize();
 TestEqual(TEXT("Corrupt high stamp cannot rearm rewards"),U->TrailPaid(),3);
 return true;
}
#endif

void AField::DriftHuntTest(float Previous)
{
#if !UE_BUILD_SHIPPING
 auto* PC=CastChecked<APlayerController>(Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](float T){return Previous<T&&Clock>=T;};
 auto Button=[&](float T,FKey Key){
  if(Tap(T)||Tap(T+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* What){
  if(OK){UE_LOG(LogTemp,Display,TEXT("DriftHunt OK %s"),What);}
  else{TrialFail=true;UE_LOG(LogTemp,Error,TEXT("DriftHunt FAILED %s at %.3f tier=%d"),What,Clock,P->TrailPaid());}
 };
 auto Shot=[&](const TCHAR* Name){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
 };
 auto MarkIndex=[&](){return Bots.IndexOfByPredicate([&](const FHostile& B){return B.Actor==TrailHunt.Target.Get();});};
 auto Defeat=[&](bool Crit,int32 Source,float Distance){
  const int32 At=MarkIndex();
  if(At<0){Check(false,TEXT("live hunt target"));return;}
  auto& B=Bots[At];
  B.Pos=GetActorLocation()+FVector(Distance,0,0);B.Stun=0;
  Damage(At,1000000.f,Crit,Source);
 };
 Ready=true;Spawn=999;HP=P->MaxHP();BossPending=false;
 if(Tap(.1f)){
  Check(TrailHunt.Enabled&&TrailHunt.Route==0&&P->TrailPaid()==0,TEXT("automatic onboarding"));
  while(Bots.Num()<5)AddBot(0);
  for(int32 I=0;I<Bots.Num();I++){
   auto& B=Bots[I];B.Variant=0;B.Stun=20;B.Attack=50;
   B.Pos=B.Prev=FVector(1000+I*115,I==0?0:(I%2?1:-1)*(110+90*I),0);
   B.Actor->SetActorLocation(B.At(85));
  }
  Left=12;
  PC->SetControlRotation(FRotator(-2,-7,0));
  Check(MarkIndex()==0,TEXT("existing target stable on new spawn"));
 }
 if(Tap(.37f))Shot(TEXT("TrailMark"));
 Button(.53f,EKeys::Gamepad_DPad_Right);
 if(Tap(.72f)){Check(Menu&&Chart&&!TrailHunt.Details,TEXT("map defaults to navigation"));Shot(TEXT("TrailMap"));}
 Button(.88f,EKeys::Gamepad_RightShoulder);
 if(Tap(1.06f)){Check(Menu&&Chart&&TrailHunt.Details&&!Tree,TEXT("RB opens optional hunt"));Shot(TEXT("TrailBrief"));}
 Button(1.24f,EKeys::Gamepad_FaceButton_Bottom);
 if(Tap(1.38f))Check(TrailHunt.Quiet&&Chart,TEXT("quiet HUD does not start a relay"));
 Button(1.51f,EKeys::Gamepad_FaceButton_Bottom);
 Button(1.71f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(1.85f))Check(!TrailHunt.Quiet&&!TrailHunt.Details&&Chart,TEXT("B goes to map"));
 Button(2.f,EKeys::Gamepad_FaceButton_Right);
 if(Tap(2.2f)){
  Check(!Menu&&!Chart,TEXT("B returns to combat"));
  if(Bots.Num()>1)Damage(Bots.Num()-1,1000000.f,true);
  Check(TrailHunt.Run.Kills==0&&P->TrailPaid()==0,TEXT("unmarked kills ignored"));
  Defeat(false,INDEX_NONE,650);
  Check(P->TrailPaid()==1&&TrailHunt.Run.Finishes()==1&&MarkIndex()>=0,TEXT("close finish and replacement"));
 }
 if(Tap(2.53f)){
  const int32 Before=P->GunXP[2];
  Defeat(true,2,1100);
  Check(P->TrailPaid()==2&&P->GunXP[2]>=Before+80&&P->Equipped!=2&&TrailHunt.Run.Finishes()==2,TEXT("critical finish pays source"));
 }
 if(Tap(2.88f)){
  const int32 Before=P->TempestDraft().LastRoll;
  Defeat(false,INDEX_NONE,1100);
  Check(P->TrailPaid()==3&&!TrailHunt.Target.IsValid()&&P->TempestDraft().LastRoll>Before&&P->TempestDraft().Sparks>0,TEXT("gold closes hunt with elite drop"));
 }
 if(Tap(3.12f))Shot(TEXT("TrailGold"));
 if(Tap(3.39f)){
  TrailHunt.Reset(*this);TrailHunt.Track(*this);
  Check(!TrailHunt.Target.IsValid()&&P->TrailPaid()==3&&Left==12,TEXT("retry does not rearm or change required enemies"));
  UE_LOG(LogTemp,Display,TEXT("DriftHunt complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}
