#include "Field.h"
#include "GuardianHeart.h"
#include "StormWarden.h"
#include "Kismet/GameplayStatics.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"

void FluxHeartTrial(AField& F,float Old)
{
 using namespace GuardianHeart;
 struct FTest
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Parked;
  TWeakObjectPtr<UProceduralMeshComponent> Prior;
  int Mode=0,N=0,Views=0,Inputs=0,Checks=0,Contacts=0;
  float Time=0;
  bool Complete=false;
 };
 static FTest T;
 if(T.Owner.Get()!=&F||Old<=0){T=FTest{};T.Owner=&F;T.Parked=F.P.Get();}
 if(T.Complete)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 const float Now=F.Clock;
 auto& Isle=F.IsleRun;
 auto& Desk=Isle.Reliquary;
 auto& Move=Isle.Heart;
 auto Expect=[&](bool OK,const TCHAR* Name){
  ++T.Checks;
  if(!OK){
   T.Complete=F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Hearts complete FAIL %s t=%.2f step=%d move=%d menu=%d/%d pick=%d heal=%d active=%d hits=%d use=%d age=%.2f clock=%.2f guards=%d fired=%d"),
    Name,Now,T.Mode,T.N,Isle.Open,Desk.Open,Desk.Pick,Desk.Mend,Move.Code,Move.Contacts,Move.Triggers,F.Age,Move.Clock,Move.Guards,Move.Next);
   FPlatformMisc::RequestExit(false);
  }
  return OK;
 };
 if(!Expect(F.Test&&F.TrialMode&&!F.Automation&&F.P&&T.Parked.Get()==F.P.Get()&&PC&&
   !F.Practice&&!F.Story&&!F.Proof.Active&&!F.Dead&&Now<39&&!F.P->SaveRevision()&&
   FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")),TEXT("private harness")))return;
 auto& P=*F.P;
 auto At=[&](float A){return Old<A&&Now>=A;};
 auto Tap=[&](float A,FKey Key){
  if(At(A)||At(A+.082f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,At(A)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float X,float Y){
  F.Pointer.Synthetic=F.Pointer.Inject=true;
  F.Pointer.Width=1720;F.Pointer.Height=720;F.Pointer.Px=X+220;F.Pointer.Py=Y;
 };
 auto Capture=[&](const FString& Label){
  ++T.Views;
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Heart")+Label+TEXT(".png")),false,false);
 };
 F.Spawn=999;
 if(!T.Mode){
  if(At(.12f)){
   F.Menu=false;F.Ready=true;P.JourneyId=1;P.Level=24;P.Wave=1;P.TrekPaid=P.TrekHall=0;
   P.Isles={};P.CampaignSeed=F.Seed=775;P.QuickEnabled=false;P.Edges.Layout=0;
   F.Sector();F.Spawn=999;
  }
  Tap(.45f,EKeys::I);Tap(.75f,EKeys::Gamepad_RightThumbstick);
  Tap(1.13f,EKeys::Gamepad_FaceButton_Bottom);
  if(At(1.34f)){
   if(!Expect(Desk.Open&&Isle.Open&&!Desk.Mend&&!P.Isles.Heart&&!P.Isles.Hall&&F.Trek.Pending,TEXT("locked cannot apply")))return;
   Capture(TEXT("Locked"));
  }
  if(At(1.47f)){
   for(int K=0;K<Beasts;++K)for(int N=0;N<6;++N)P.Isles.Tokens=Accrue(P.Isles.Tokens,K,3,true);
   ++T.Inputs;
  }
  Tap(1.57f,EKeys::Gamepad_DPad_Right);Tap(1.78f,EKeys::Gamepad_DPad_Down);
  if(At(1.99f)){
   if(!Expect(Desk.Open&&Desk.Pick==1&&Desk.Mend&&!P.Isles.Heart,TEXT("read only preview")))return;
   Capture(TEXT("Guard"));++T.Inputs;
  }
  Tap(2.22f,EKeys::Gamepad_FaceButton_Right);
  if(At(2.43f)){
   if(!Expect(!Desk.Open&&Isle.Open&&!P.Isles.Heart,TEXT("cancel")))return;
   Click(410,570);++T.Inputs;
  }
  if(At(2.78f))Click(971,157);
  if(At(2.96f))Click(148,510);
  if(At(3.17f)){
   if(!Expect(Desk.Open&&Desk.Pick==2&&Desk.Mend&&!P.Isles.Heart,TEXT("wide pointer preview")))return;
   Capture(TEXT("Storm"));Click(339,644);++T.Inputs;
  }
  if(At(3.47f)){
   if(!Expect(!Desk.Open&&Isle.Open&&P.Isles.Heart==6&&!P.TrekHall&&!Isle.Selected,TEXT("save independent from contract")))return;
   TArray<uint8> Data;
   if(!UGameplayStatics::SaveGameToMemory(&P,Data)){Expect(false,TEXT("serialize"));return;}
   auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
   if(!Expect(Copy&&Copy->Isles.Heart==6&&Copy->Isles.Tokens==P.Isles.Tokens,TEXT("equipped survives reload")))return;
   ++T.Inputs;
  }
  Tap(3.63f,EKeys::R);Tap(3.92f,EKeys::X);
  if(At(4.09f)){
   if(!Expect(!Desk.Open&&Isle.Open&&!P.Isles.Heart&&!Move.Code,TEXT("unequip")))return;
   ++T.Inputs;
  }
  Tap(4.24f,EKeys::R);
  if(At(4.53f)){Capture(TEXT("Crown"));if(!Expect(Desk.Open&&Desk.Pick==0,TEXT("unlocked")))return;}
  Tap(4.72f,EKeys::Enter);
  Tap(4.96f,EKeys::Enter);
  Tap(5.19f,EKeys::Gamepad_FaceButton_Bottom);
  if(At(5.46f)){
   if(!Expect(P.Isles.Heart==1&&BrassIsles::Booked(P)&&!F.Trek.Pending&&!Isle.Open&&Move.Code==1,TEXT("sign with power")))return;
   ++T.Inputs;
   T.Mode=1;T.N=1;
  }
  return;
 }
 if(T.Mode==1){
  P.Wave=2;P.Isles.Heart=T.N;
  F.Sector();
  if(!Expect(!T.Prior.IsValid()&&Move.Code==T.N&&Move.Tier==4&&Isle.Active(),TEXT("recreate on next district")))return;
  F.Spawn=999;F.Left=99;F.BossPending=false;F.HP=P.MaxHP()*.52f;F.Heal=F.Pulse=0;F.Magic.Mana=23;
  F.Anomaly=0;F.ToastTime=0;
  for(auto& Bot:F.Bots){StormWarden::Silence(Bot);if(IsValid(Bot.Actor))Bot.Actor->Destroy();}
  F.Bots.Reset();F.Bolts.Reset();
  F.SetActorLocation(FVector(0,0,98),false,nullptr,ETeleportType::TeleportPhysics);
  PC->SetControlRotation(FRotator(0,0,0));
  for(int I=0;I<5;++I){
   F.AddBot(0);
   auto& B=F.Bots.Last();
   B.Pos=FVector(535+110*I,108*(I%3-1),0);
   B.HP=B.Max=100000;B.Attack=999;B.Stun=44;
   F.Anim(B,0,0);
  }
  T.Time=Now;T.Mode=2;
  return;
 }
 if(T.Mode==2){
  F.Spawn=999;
  const float Sec=Now-T.Time;
  if(At(T.Time+.285f)){
   for(const auto& Part:Move.Parts)if(!Expect(Part.Mesh.IsValid()&&Part.Mesh->IsRegistered()&&Part.Mesh->GetNumSections()>0&&Part.Light.IsValid()&&
      Part.Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("mounted independent heart fitting")))return;
   T.Prior=Move.Parts[1].Mesh;
   Move.Use(F,!Healing(T.N));
   if(!Expect(Move.Triggers==0,TEXT("wrong ability does not prime")))return;
  }
  Tap(T.Time+.46f,Healing(T.N)?EKeys::Gamepad_LeftShoulder:EKeys::Gamepad_RightShoulder);
  if(At(T.Time+.65f)){
   if(!Expect(Move.Triggers==1,TEXT("manual bumper invokes one power")))return;
   if(T.N==4){
    FVolley Trial;Trial.BossStrike=true;
    if(!Expect(!Move.Catch(F,Trial,F.GetActorLocation()),TEXT("boss shot remains dangerous")))return;
    const FVector Here=F.GetActorLocation();
    F.Bolt(Here+FVector(340,0,0),Here,932,22);
   }
  }
  if(T.N==6)Tap(T.Time+.87f,EKeys::Gamepad_FaceButton_Right);
  if(At(T.Time+(T.N==3?.803f:T.N==4?1.07f:T.N==6?.94f:.565f)))Capture(FString::Printf(TEXT("Form%d"),T.N));
  if(Sec<1.37f)return;
  if(!Expect(Move.Triggers==1&&Move.Contacts>0&&Move.Contacts<=Limit(T.N,4)&&Move.Hit.Num()==Move.Contacts&&
    (T.N!=4||Move.Guards==1)&&(T.N!=3||Move.Next==3)&&(T.N!=6||Move.Clock<0)&&
    (T.N!=5||Move.Contacts>=3),TEXT("resolved strike, chain or intercept")))return;
  T.Contacts+=Move.Contacts;
  if(T.N<6){++T.N;T.Mode=1;return;}
  P.JourneyId=0;Move.Bind(F);Move.Use(F,false);
  if(!Expect(!Move.Code&&!Move.Triggers&&!T.Prior.IsValid()&&P.Isles.Heart==6,TEXT("no campaign leak")))return;
  T.Complete=true;
  UE_LOG(LogTemp,Display,TEXT("Hearts complete PASS hearts=3 moves=6 inputs=%d checks=%d contacts=%d views=%d writes=%d"),
   T.Inputs,T.Checks,T.Contacts,T.Views,int(P.SaveRevision()));
  FPlatformMisc::RequestExit(false);
 }
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxHeartsProof,"Flux.Expedition.GuardianHeart",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxHeartsProof::RunTest(const FString&)
{
 namespace Law=GuardianHeart;
 auto* P=NewObject<UFluxSave>();
 auto& Save=P->Isles;
 if(!TestTrue(TEXT("Old profiles have neither an active power nor a head start"),!Save.Tokens&&!Save.Heart&&
   !Law::Allowed(0,1)&&Law::Allowed(0,0)&&!Law::Allowed(1<<18,1)&&!Law::Allowed(-1,2)&&
   !Law::Allowed(36,MAX_int32)&&!Law::Allowed(36,MIN_int32)&&!Law::Allowed(37,1)))return false;
 int Total=0;
 for(int Id=0;Id<3;++Id){
  for(int N=0;N<=Law::Full;++N){
   const int Bits=(N<<(6*Id))|(13<<(6*((Id+1)%3)));
   const int Rank=static_cast<int>(N>=1)+int(N>=8)+int(N>=19)+int(N>=36);
   if(!TestTrue(TEXT("Single field changes eligibility only on thresholds"),Law::Level(N)==Rank&&
     Law::Marks(Bits,Id)==N&&Law::Allowed(Bits,Law::Form(Id,false))==(N>=1)&&
     Law::Allowed(Bits,Law::Form(Id,true))==(N>=8)&&!Law::Allowed(Bits,Law::Form((Id+2)%3,false))&&
     Law::Allowed(Bits,Law::Form((Id+1)%3,true))))return false;
   for(int J=-1;J<=4;++J)for(int Clean=0;Clean<2;++Clean){
    const int After=Law::Accrue(Bits,Id,J,Clean!=0);
    const int Expected=FMath::Min(36,N+2+FMath::Clamp(J,0,3)+Clean);
    if(!TestTrue(TEXT("Rewards cap without overwriting adjacent ledgers"),Law::Marks(After,Id)==Expected&&
      Law::Marks(After,(Id+1)%3)==13&&Law::Marks(After,(Id+2)%3)==0))return false;
    ++Total;
   }
  }
  for(int N=0;N<=Id+1;++N)Save.Tokens=Law::Accrue(Save.Tokens,Id,3,true);
 }
 if(!TestTrue(TEXT("Invalid ids have no action"),Law::Accrue(Save.Tokens,MIN_int32,MAX_int32,true)==Save.Tokens&&
    Law::Accrue(Save.Tokens,3,3,true)==Save.Tokens&&Law::Marks(Save.Tokens,MAX_int32)==0))return false;
 for(int Code=0;Code<=6;++Code){
  Save.Heart=Code;
  TArray<uint8> Bytes;
  if(!TestTrue(TEXT("Save equipped choice"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
  auto* Clone=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(!TestTrue(TEXT("One profile saves all ledgers independently"),Clone&&Clone!=P&&
   Clone->Isles.Heart==Code&&Clone->Isles.Tokens==Save.Tokens&&Law::Allowed(Clone->Isles.Tokens,Code)))return false;
  Clone->Isles={};
  if(!TestTrue(TEXT("No shared ledger across profiles"),Save.Tokens!=0&&Save.Heart==Code))return false;
 }
 return TestEqual(TEXT("All grant cases covered"),Total,1332);
}
#endif
