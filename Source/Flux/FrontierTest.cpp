#include "Field.h"
#include "Hero.h"
#include "Finish.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Engine/Engine.h"
#include "Campaign.h"
#include "Camera/CameraComponent.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
void AField::FrontierTest(float Previous){
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto* PC=CastChecked<APlayerController>(Controller);
 auto Button=[&](float At,FKey K){
  if(Tap(At)||Tap(At+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* What){
  if(!OK){TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Frontier FAILED %s"),What);}
  else UE_LOG(LogTemp,Display,TEXT("Frontier OK %s"),What);
 };
 auto Shot=[&](FString Id){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Id+TEXT(".png")),false,false);
 };
 Ready=true;HP=P->MaxHP();Spawn=999;
 auto A=EKeys::Gamepad_FaceButton_Bottom,BKey=EKeys::Gamepad_FaceButton_Right;
 auto L3=EKeys::Gamepad_LeftThumbstick;
 if(Tap(.1f)){
  // Read only private, pre-expansion backups when present. Never save a campaign from tests.
  for(const TCHAR* Name:{TEXT("Flux_A.sav"),TEXT("Flux_B.sav")}){
   FString Path=FPaths::ProjectSavedDir()/TEXT("BeforeFrontiers")/Name;
   if(FPaths::FileExists(Path)){
    TArray<uint8> Original;
    FFileHelper::LoadFileToArray(Original,*Path);
    auto* Legacy=::Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Original));
    if(Legacy){
     TArray<uint8> RoundTrip;
     UGameplayStatics::SaveGameToMemory(Legacy,RoundTrip);
     auto* Copy=::Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(RoundTrip));
     bool All=Copy&&Legacy->Level==Copy->Level&&Legacy->Wave==Copy->Wave&&Legacy->Owned==Copy->Owned&&Legacy->GunXP==Copy->GunXP;
     Check(All,TEXT("read-only legacy profile"));
    }else Check(false,TEXT("legacy decode"));
   }
  }
  P->Level=60;P->Shards=8;P->GrantAlloy(500);
  Check(P->GunCount()==1120,TEXT("catalog"));
  Check(!Enamel::Owned(P,3)&&Enamel::Owned(P,2),TEXT("starter skins"));
  Contract=3;Counted=0;
  for(int K=0;K<7;K++)AdvanceContract(3);
  Check(P->Contracts==1&&P->Alloy==535&&Enamel::Owned(P,3),TEXT("contract paid once"));
  Sector();Spawn=100;AdvanceContract(3);
  Check(P->Contracts==1,TEXT("bounty retained"));
 }
 Button(.3f,EKeys::Gamepad_Special_Right);
 Button(.48f,L3);
 Button(.65f,A);
 if(Tap(.82f)){Check(ForgeRow==0&&P->Roll(0).ChipA==1&&P->Alloy==525,TEXT("install chip with gamepad"));Shot(TEXT("Forge"));}
 Button(.94f,EKeys::Gamepad_DPad_Down);
 Button(1.1f,A);
 if(Tap(1.26f))Check(ForgeRow==3&&P->Roll(0).ChipB==1,TEXT("second socket"));
 Button(1.36f,BKey);
 Button(1.54f,EKeys::Gamepad_LeftTrigger);
 Button(1.72f,EKeys::Gamepad_DPad_Right);
 Button(1.91f,A);
 if(Tap(2.12f)){
  Check(StyleView==1&&Enamel::Index(P,0)==1&&DisplayGun->GetNumSections()>0,TEXT("skin applied"));
  Shot(TEXT("Enamel"));
 }
 Button(2.24f,EKeys::Gamepad_DPad_Down);
 Button(2.41f,A);
 if(Tap(2.57f))Check(StyleView==5&&Enamel::Index(P,0)==1,TEXT("locked style preview"));
 Button(2.74f,BKey);
 Button(2.91f,EKeys::Gamepad_RightShoulder);
 Button(3.08f,L3);
 Button(3.25f,A);
 if(Tap(3.44f)){Check(Tree&&Node==15&&P->Rank(15)==1,TEXT("ascension controller"));Shot(TEXT("Ascension"));}
 Button(3.58f,BKey);
 Button(3.75f,BKey);
 if(Tap(3.9f))Check(!Menu&&StyleView<0&&ForgeRow<0,TEXT("return to combat"));
 for(int H=3;H<6;H++){
  const float T=4.f+(H-3)*1.3f;
  if(Tap(T)){
   P->Hero=H;Sector();Spawn=100;
   Bots[0].Pos=FVector(893,0,0);Bots[0].HP=Bots[0].Max=4500;
   for(int K=0;K<6;K++)Crew::Learn(P,K);
  }
  Button(T+.13f,EKeys::Gamepad_DPad_Left);
  if(Tap(T+.29f)){Check(HeroPage&&Badge->GetNumSections()>0,TEXT("crew insignia"));Shot(Crew::Name(H));}
  Button(T+.4f,BKey);
  Button(T+.54f,BKey);
  Button(T+.7f,EKeys::Gamepad_DPad_Down);
  if(Tap(T+.83f)){
   Check(HeroCD>0&&(H==3?Bots[0].Burn>0:H==4?Bots[0].Marked>0&&Evade>0:Shield>=8)&&
    (H==4||Bots[0].HP<4500),TEXT("operator combat power"));
   Shot(FString::Printf(TEXT("Power%d"),H));
  }
 }
 if(Tap(7.96f)){
  TArray<uint8> Bytes;
  UGameplayStatics::SaveGameToMemory(P,Bytes);
  auto* Copy=::Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  Check(Copy&&Copy->Hero==5&&Crew::Rank(Copy,3)==1&&Copy->Rank(15)==1&&Copy->Roll(0).ChipA==1&&Enamel::Index(Copy,0)==1&&Copy->BountyWave==1,TEXT("combined loadout retained"));
  P->StyleBits=4095;
  for(int I=0;I<P->GunCount();I++)P->Owned.AddUnique(I);
 }
 for(int K=0;K<8;K++){
  const float T=8.2f+K*1.35f;
  if(Tap(T)){
   P->Wave=K+1;Sector();Spawn=999;
   for(auto& Enemy:Bots)Enemy.Actor->Destroy();
   Bots.Reset();Left=9;BossPending=false;HasBoss=K>=6;
   AddBot(K+15);auto& Enemy=Bots[0];Enemy.Pos=FVector(K==1?1020:K<6?720:994,0,0);
   Enemy.Attack=K==2?.78f:10;Enemy.Lock=GetActorLocation();Enemy.HP=Enemy.Max=10000;
   PC->SetControlRotation(FRotator(K<6?1:6,0,0));
   int Model=13+K%5;
   int Id=P->Owned.IndexOfByPredicate([&](int G){return P->Gun(G).Model==Model;});
   Check(Id>=0,TEXT("new gun class"));
   if(Id>=0){
    P->Equip(P->Owned[Id]);P->Skins[P->Equipped]=(K+4)%12;Equip();
    Check(Weapon->GetNumSections()>0&&ReloadMag->GetNumSections()>0,TEXT("model and magazine"));
   }
  }
  if(Tap(T+.44f)){
   auto& Enemy=Bots[0];
   Check(Enemy.Core&&CastChecked<UProceduralMeshComponent>(Enemy.Core)->GetNumSections()>0&&Enemy.Boss()==(K>=6),TEXT("actor class and core"));
   Shot(FString::Printf(TEXT("Contact%d"),K+15));
   Enemy.Attack=10;EnemyAttack(Enemy);
   bool OK[]={Enemy.Guard>0,Enemy.Dash>0,Bolts.Num()>0,Zones.Num()>=3,Bind>0,Bolts.Num()>=3,Bolts.Num()>=6,Zones.Num()>=12};
   Check(OK[K],*FString::Printf(TEXT("attack %s"),FluxRun::Name(K+15)));
  }
  if(Tap(T+.69f)){
   int Old=Ammo;Shoot();
   Check(Ammo<Old&&Sparks.Num()>6,TEXT("firing particles"));
   Shot(FString::Printf(TEXT("Blast%d"),K+15));
  }
  if(Tap(T+.745f)){
   auto* Moving=::Cast<UProceduralMeshComponent>(GetDefaultSubobjectByName(TEXT("Action")));
   Check(Moving&&Moving->GetNumSections()>0&&Moving->GetRelativeLocation().X<0,TEXT("cycling action"));
  }
  if(Tap(T+.99f))Check(!FXPool.IsEmpty(),TEXT("pooled particles"));
 }
 // Drive both new pages using physical button equivalents.
 Button(19.f,EKeys::Gamepad_Special_Right);
 Button(19.18f,L3);
 Button(19.36f,EKeys::Gamepad_LeftShoulder);
 Button(19.54f,EKeys::Gamepad_DPad_Up);
 Button(19.72f,A);
 Button(19.9f,EKeys::Gamepad_DPad_Right);
 Button(20.08f,A);
 if(Tap(20.25f)){
  Check(ForgeRow==16&&P->Roll(P->Equipped).Favorite&&P->FocusGun==P->Equipped,TEXT("favorite and target"));
  Shot(TEXT("Calibration"));
 }
 Button(20.4f,BKey);
 Button(20.58f,EKeys::Gamepad_RightShoulder);
 if(Tap(20.7f))Node=15;
 Button(20.82f,L3);
 Button(21.f,A);
 if(Tap(21.15f)){
  Check(Tree&&Node==30&&P->Rank(30)==1,TEXT("doctrine selection"));Shot(TEXT("Doctrines"));
 }
 Button(21.32f,EKeys::Gamepad_DPad_Right);
 Button(21.5f,A);
 if(Tap(21.66f))Check(P->Rank(30)==0&&P->Rank(31)==1,TEXT("doctrine swap"));
 Button(21.8f,BKey);
 Button(21.98f,BKey);
 if(Tap(22.15f)){
  Check(!Menu&&ForgeRow<0,TEXT("resume after tuning"));
  Check(FMath::Abs(Bank)<.1f,TEXT("spring settles"));
 
  UE_LOG(LogTemp,Display,TEXT("Frontier complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
}
