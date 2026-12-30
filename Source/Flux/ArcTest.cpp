#include "Field.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Components/BoxComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// Only reached through -FluxTrial with a disposable profile. Drive the public
// input path for selection and casting. Set up targets independently of AI rolls.
void AField::ArcTest(float Previous){
#if !UE_BUILD_SHIPPING
 auto Tap=[&](float At){return Previous<At&&Clock>=At;};
 auto* PC=CastChecked<APlayerController>(Controller);
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Button=[&](float At,FKey Key){
  if(Tap(At)||Tap(At+.065f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Key,bool On){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,On?1.f:0.f,Clock-Previous,1,FPlatformTime::Cycles64()));};
 auto Check=[&](bool Ok,const TCHAR* What){
  if(!Ok){TrialFail=true;UE_LOG(LogTemp,Error,TEXT("FluxArc FAILED %s @ %.2f"),What,Clock);}
  else UE_LOG(LogTemp,Display,TEXT("FluxArc OK %s"),What);
 };
 auto Shot=[&](const TCHAR* Id){
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Id)+TEXT(".png")),false,false);
 };
 auto Lane=[&](int Count){
  for(auto& B:Bots)B.Actor->Destroy();
  Bots.Reset();Left=24;
  for(int I=0;I<Count;I++){
   AddBot(I%3);
   auto& Target=Bots.Last();
   Target.Pos=FVector(810+I*85,I==0?0:(I%2?1:-1)*(156+I*62),0);
   Target.Attack=99;Target.HP=Target.Max=100000;Target.Stun=30;Target.Variant=0;
   Target.Actor->SetActorLocation(Target.At(85));
  }
  PC->SetControlRotation(FRotator(-4,0,0));
 };
 Ready=true;Spawn=500;BossPending=false;
 const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left;
 const FKey Y=EKeys::Gamepad_FaceButton_Top,LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
 Axis(EKeys::Gamepad_LeftTriggerAxis,(Clock>.23f&&Clock<1.10f)||(Clock>1.68f&&Clock<2.04f)||(Clock>2.87f&&Clock<3.01f));
 Axis(EKeys::Gamepad_RightTriggerAxis,Clock>3.44f&&Clock<4.14f);
 if(Tap(.1f)){
  Lane(0);Check(P->SpellSlot(0)==0&&P->SpellSlot(1)==1&&P->SpellPoints(0)==1,TEXT("defaults on a new profile"));
  Check(!Magic.Cast(*this,0)&&!Magic.Cast(*this,UFluxSave::SchoolCount)&&Magic.Mana==100&&P->SpellProgress(0)==0,TEXT("invalid and no-target casts are free"));
  Magic.Mana=1;Check(!Magic.Cast(*this,1)&&Magic.ActiveFireballs()==0,TEXT("insufficient mana"));
  Magic.Mana=100;Lane(4);
  auto* Wall=NewObject<UBoxComponent>(GetWorld()->GetWorldSettings());
  Wall->SetBoxExtent(FVector(25,900,320));Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Wall->SetCollisionResponseToAllChannels(ECR_Ignore);Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Wall->SetWorldLocation(FVector(350,0,180));Wall->RegisterComponent();
  Check(!Magic.Cast(*this,0)&&Magic.Hits[0]==0,TEXT("solid cover blocks lightning"));
  Wall->DestroyComponent();
 }
 Button(.34f,LB);
 if(Tap(.405f)){
  Check(Magic.Casts[0]==1&&Magic.Hits[0]>=3&&Magic.Mana<80&&Heal<=0&&P->SpellProgress(0)==20,TEXT("LT plus LB chains across distinct targets"));
  Check(!Magic.Cast(*this,0)&&P->SpellProgress(0)==20,TEXT("cooldown rejects repeated casts without XP"));
  Shot(TEXT("ArcBolt"));
 }
 if(Tap(.8f))Check(Magic.Mana>81&&Magic.Mana<85,TEXT("mana regenerates at ten per second"));
 Button(.91f,RB);
 if(Tap(1.08f)){Check(Magic.ActiveFireballs()==1&&Pulse<=0,TEXT("LT plus RB launches fire without Nova"));Shot(TEXT("ArcFire"));}
 if(Tap(1.44f)){
  Check(Magic.ActiveFireballs()==0&&Magic.Hits[1]>=2&&Magic.DamageDone[1]>100,TEXT("fire impacts and damages nearby enemies"));
  Check(SpellNote.Contains(TEXT("PLASMA")),TEXT("fire on a charged target triggers Plasma"));
  const int Before=P->Kills;
  Lane(1);Bots[0].HP=1;Magic.Cooldown[0]=0;
  Check(Magic.Cast(*this,0)&&Magic.Kills[0]==1&&P->Kills==Before+1&&Magic.ActiveTomes()==1&&P->LastTomeGrade==1,TEXT("kill credited once with rare tome"));
  Check(P->SpellMK(0)==2&&P->SpellProgress(0)==0,TEXT("two casts earn MK 2"));
  for(int I=0;I<4*UFluxSave::SchoolCount;I++)P->RollTome(true);
  for(int I=0;I<UFluxSave::SchoolCount;I++){Check(P->TomeGrade(I)==3&&P->CatalystOwned(I,4),TEXT("legendary spell and gear"));P->AwardSpellXP(I,1540);}
 }
 Button(1.82f,EKeys::Gamepad_DPad_Up);
 if(Tap(1.95f)){Check(Menu&&Tree&&Node==60&&School==0,TEXT("LT and up opens spellbook"));TrialStep=P->Catalyst(0);}
 Button(2.14f,RB);Button(2.28f,A);
 if(Tap(2.39f))Check(P->Catalyst(0)!=TrialStep&&P->SpellRank(0,0)==1&&P->SpellPoints(0)==11,TEXT("equip catalyst and buy skill"));
 Button(2.45f,X);Button(2.60f,Y);Button(2.76f,Y);
 if(Tap(2.84f)){
  Check(P->SpellRank(0,0)==0&&School==2,TEXT("refund and school navigation"));
  for(int I:{0,1,2,3,4,5,3})P->SpellLearn(2,I);
 }
 Button(2.99f,EKeys::Gamepad_DPad_Up);Button(3.13f,A);
 if(Tap(3.25f)){
  Check(Node==66&&P->SpellSlot(0)==2&&P->Spell(2).Echo,TEXT("linked frost capstone and left binding"));
  Shot(TEXT("ArcBook"));
 }
 Button(3.34f,Y);
 if(Tap(3.63f)){
  Check(P->SpellSlot(1)==3&&P->SpellSlot(0)==2&&School==3,TEXT("independent trigger bindings"));
  for(int I:{0,1,2,3,4,5,4,7})P->SpellLearn(3,I);
  Check(P->Spell(3).Count==3&&P->Spell(3).Execute,TEXT("pack size and execute capstone"));Shot(TEXT("ArcPack"));
  TrialStep=Ammo;
 }
 Button(3.74f,B);Button(3.9f,B);
 if(Tap(4.05f))Check(!Menu&&Ammo==TrialStep,TEXT("holding bind trigger cannot fire on menu exit"));
 if(Tap(4.24f)){Lane(4);Magic.Mana=100;}
 Button(4.41f,EKeys::One);
 if(Tap(4.6f)){
  Check(Magic.StormTime>0&&Magic.ActiveShards()>0&&Magic.Hits[2]>0&&Shield>0,TEXT("storm pulses, visible shards and ice armor"));
  Shot(TEXT("ArcIce"));
 }
 // Read the equipped catalyst's cost at cast time. Gear and controller
 // navigation can change it, while bonus bites explicitly refund mana.
 static float BeforePack=0,PackCost=0;
 static int PackBites=0;
 if(Tap(4.83f)){BeforePack=Magic.Mana;PackCost=P->Spell(3).Cost;PackBites=Magic.ManaBites;}
 Button(4.83f,EKeys::Two);
 if(Tap(5.12f)){
  const float Expected=BeforePack-PackCost+(Clock-4.83f)*10.f+3.f*(Magic.ManaBites-PackBites);
  UE_LOG(LogTemp,Display,TEXT("FluxArc pack count=%d time=%.2f storm=%.2f mana=%.2f was=%.2f cost=%.2f expected=%.2f"),
   Magic.ActiveWolves(),Magic.WolfTime,Magic.StormTime,Magic.Mana,BeforePack,PackCost,Expected);
  Check(Magic.ActiveWolves()==3&&Magic.WolfTime>0&&Magic.StormTime>0&&Magic.ActiveShards()>0&&Magic.Casts[3]==1,
   TEXT("spirit pack coexists with active storm"));
  Check(PackCost>0&&FMath::Abs(Magic.Mana-Expected)<.55f,TEXT("summon cost and regeneration match the equipped gear"));
  Shot(TEXT("ArcWolf"));
 }
 if(Tap(6.68f)){
  Check(Magic.Hits[3]>0&&Magic.DamageDone[3]>0&&Magic.Hits[2]>4,TEXT("wolf pursuit and repeated storm strikes"));
  Check(Magic.ActiveTomes()==1,TEXT("menu pauses active tome"));
  Check(SpellNote.Contains(TEXT("ICEFANG")),TEXT("wolf and frost create Icefang"));
  UE_LOG(LogTemp,Display,TEXT("FluxArc hits %d %d %d %d damage %.0f %.0f %.0f %.0f"),Magic.Hits[0],Magic.Hits[1],Magic.Hits[2],Magic.Hits[3],Magic.DamageDone[0],Magic.DamageDone[1],Magic.DamageDone[2],Magic.DamageDone[3]);
  Magic.WolfTime=.04f;Magic.StormTime=.04f;
 }
 if(Tap(7.44f)){
  Check(Magic.ActiveWolves()==0&&Magic.ActiveShards()==0&&Magic.StormTime<=0,TEXT("creatures and ice expire"));
  Lane(0);Magic.Mana=100;
  for(int I=0;I<20;I++)Magic.Tick(*this,1.f/60);
  Check(Magic.ActiveTomes()==0,TEXT("tome presentation expires"));
  for(int I=0;I<4;I++)GrantTome(FVector(380,0,32),true);
  PC->SetControlRotation(FRotator(-11,0,0));
 }
 if(Tap(7.92f)){
  Check(DropGrade==3&&Magic.ActiveTomes()>=1,TEXT("guaranteed legendary notice"));Shot(TEXT("ArcTome"));
 }
 if(Tap(8.09f)){
  Magic.Cooldown[1]=0;Magic.Cast(*this,1);
  Sector();
  Check(Magic.ActiveTomes()+Magic.ActiveFireballs()+Magic.ActiveShards()+Magic.ActiveWolves()==0&&Magic.Mana==100&&Magic.Cooldown[1]==0,TEXT("new sector releases resources"));
  Check(P->Spell(2).Echo&&P->Spell(3).Execute&&P->SpellSlot(1)==3,TEXT("loadout survives sector reset"));
 }
 Button(8.35f,EKeys::Gamepad_DPad_Up);
 for(int I=0;I<4;I++)Button(8.51f+I*.17f,EKeys::Gamepad_LeftThumbstick);
 if(Tap(9.15f))Check(Menu&&Tree&&Node==60,TEXT("fifth page from skills"));
 Button(9.28f,LB);
 if(Tap(9.48f))Check(Rituals.Review.Active()&&Rituals.Review.Neutral&&School==2&&P->SpellRank(2,6)>0&&P->Spell(3).Execute,
   TEXT("school review leaves both capstones intact"));
 Button(9.55f,A);
 if(Tap(9.72f))Check(!Rituals.Review.Active()&&Node==60&&!P->SpellRank(2,6)&&P->Spell(3).Execute,
   TEXT("controller confirmation resets only the current school"));
 Button(9.81f,EKeys::Gamepad_LeftThumbstick);
 if(Tap(9.96f))Check(Node==0&&P->SpellRank(2,6)==0&&P->Spell(3).Execute,TEXT("reset one school and return to skills"));
 Button(10.14f,B);Button(10.32f,B);
 if(Tap(10.46f)){Check(!Tree&&!Menu,TEXT("back to combat"));HP=25;Lane(2);}
 Button(10.60f,LB);Button(10.79f,RB);
 if(Tap(10.99f)){
  Check(Heal>0&&Pulse>0&&HP>25,TEXT("unmodified heal and Nova"));
  UE_LOG(LogTemp,Display,TEXT("FluxArc complete %s"),TrialFail?TEXT("FAIL"):TEXT("PASS"));
  FPlatformMisc::RequestExit(false);
 }
#endif
}

