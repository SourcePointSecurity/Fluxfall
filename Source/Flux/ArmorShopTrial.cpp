#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "FieldSuitLens.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Scripted inputs are fed to an isolated operator. Inventory seeding in
// the second half exercises the entire art bank without mutating a slot.
void FluxArmorShopTrial(AField& F,float Before)
{
 namespace A=FluxAttire;
 using Prompt=FArmorShop::EPrompt;
 struct FTest{
  bool Done=false;
  int Checks=0,Views=0,Models=0,Heroes=0,Effects=0;
  float Turn=0,Pitch=0,Motion=0;
  FTransform Early=FTransform::Identity,Open=FTransform::Identity;
  FTransform Last=FTransform::Identity,Still=FTransform::Identity;
  int32 Copies=0,Pilots=0;
  TArray<int32> Original;
 };
 static FTest S;
 if(S.Done)return;
 const auto Args=FCommandLine::Get();
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& Shop=F.Ward.Shop;
 const float Time=F.Clock;
 auto Exit=[&](bool Good){
  F.TrialFail|=!Good;S.Done=true;
  UE_LOG(LogTemp,Display,TEXT("ArmorShop complete %s checks=%d pilots=%d models=%d sets=%d views=%d"),
    Good?TEXT("PASS"):TEXT("FAIL"),S.Checks,S.Heroes,S.Models,S.Effects,S.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Expect=[&](bool OK,const TCHAR* What){
  ++S.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("ArmorShop FAIL %s timing=%.3f menu=%d rack=%d shop=%d focus=%d choice=%d training=%d driver=%d draft=%d yaw=%.1f pitch=%.1f notice=%s"),
     What,Time,F.Menu,F.Ward.Active,Shop.Active,Shop.Slot,Shop.Choice,Shop.Training,int(Shop.Prompt),Shop.Draft,Shop.Yaw,Shop.Pitch,*Shop.Notice);
   Exit(false);
  }
  return OK;
 };
 if(!Expect(F.Test&&F.TrialMode&&!F.Automation&&PC&&F.P&&!F.Dead&&!F.TrialFail&&!F.Practice&&!F.Story&&Time<29&&
   !F.SaveFail&&!F.P->SaveRevision()&&FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad")),
   TEXT("isolated rehearsal")))return;
 auto& P=*F.P;auto& G=P.Attire;
 const bool Images=FParse::Param(Args,TEXT("FluxShots"));
 const bool Lens=SuitLoupe::FAssembly::Supported();
 auto Live=[&](int32 Slot,FTransform& Piece,FTransform& Slide){
  return Lens?Shop.Figure.InspectLoupe(Slot,Piece,Slide):!Shop.Figure.HasLoupe();
 };
 FTransform ItemPose=FTransform::Identity,Jaw=FTransform::Identity;
 // The native inspector visits one attachment per rendered frame.
 constexpr float MorePieces=1.34f,MorePilots=.36f;
 auto At=[&](float T){
  const float Due=T+(T>=15.78f?MorePieces:0.f)+(T>=17.04f?MorePilots:0.f);
  return Before<Due&&Time>=Due;
 };
 auto Shot=[&](const TCHAR* Label){
  if(!Images)return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
     (FString(TEXT("Suit"))+Label+TEXT(".png")),false,false);++S.Views;
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Button=[&](FKey Key,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 auto Tap=[&](float T,FKey K){if(At(T)||At(T+.082f))Button(K,At(T));};
 auto Axis=[&](FKey Key,float Value){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,Time-Before,1,FPlatformTime::Cycles64()));};
 auto Click=[&](float T,int X,int Y){if(At(T)){
  auto& M=F.Pointer;M.Synthetic=M.Inject=true;M.Width=1280;M.Height=720;M.Px=X;M.Py=Y;
 }};
 const auto Ok=EKeys::Gamepad_FaceButton_Bottom,Back=EKeys::Gamepad_FaceButton_Right;
 const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Right=EKeys::Gamepad_DPad_Right,Left=EKeys::Gamepad_DPad_Left,Down=EKeys::Gamepad_DPad_Down;
 if(At(.18f)){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Wave=1;P.Level=60;P.Equipped=0;P.Hero=0;
  P.Alloy=880;P.PetSlot=0;F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.HP=P.MaxHP();
  for(auto& Unit:F.Bots)Unit.Stun=88;
  G.Repair(P.Kills);G.Earned[0]=2700;G.Export(S.Original);
 }
 Tap(.42f,EKeys::Gamepad_DPad_Left);Tap(.65f,EKeys::Gamepad_LeftThumbstick);
 if(At(.85f)){
  if(!Expect(F.Menu&&F.HeroPage&&F.Ward.Active&&!Shop.Active&&G.Count()==18,TEXT("entry from crew")))return;
  Shot(TEXT("Rack"));
 }
 Tap(.98f,EKeys::Gamepad_RightTrigger);
 if(At(1.28f)){
  if(!Expect(Shop.Figure.InspectOperator(P.Hero),TEXT("first face and animated chest badge")))return;
  if(!Expect(Shop.Active&&Shop.Id()==0&&Shop.Figure.Active()&&Shop.Figure.Inspect(0,0)&&G.At(0)<0&&
    F.Weapon->bHiddenInGame&&F.Eye->FieldOfView==56,TEXT("full-body try on with no purchase")))return;
  Shot(TEXT("First"));S.Turn=Shop.Yaw;
 }
 if(Time>=1.42f&&Time<1.92f){
  Axis(EKeys::Gamepad_RightX,Time<1.79f?.84f:0.f);
  Axis(EKeys::Gamepad_RightY,Time<1.75f?-.7f:0.f);
 }
 if(At(2.f)){
  if(!Expect(Shop.Yaw>S.Turn+8&&Shop.Pitch< -3&&!Shop.Auto,TEXT("rotation and tilt from right stick")))return;
  S.Turn=Shop.Yaw;S.Pitch=Shop.Pitch;Shot(TEXT("Turned"));
 }
 if(At(2.06f))Button(EKeys::LeftMouseButton,true);
 Click(2.12f,500,276);
 if(Time>2.12f&&Time<2.49f){F.Pointer.Px=500-(Time-2.12f)*342;F.Pointer.Py=276+(Time-2.12f)*179;}
 if(At(2.49f))Button(EKeys::LeftMouseButton,false);
 if(At(2.64f)&&!Expect(Shop.Yaw<S.Turn-13&&Shop.Pitch>S.Pitch+4&&!Shop.Drag,TEXT("drag on stage only")))return;
 Tap(2.77f,EKeys::Home);Tap(2.97f,Right);
 if(At(3.16f)&&!Expect(Shop.Id()==1&&G.Tier(1)<0&&G.Current.Worn==0,TEXT("preview locked gear")))return;
 Tap(3.28f,Ok);Tap(3.46f,X);
 if(At(3.63f)){
  if(!Expect(Shop.Prompt==Prompt::Purchase&&P.Alloy==880&&G.At(0)<0,TEXT("purchase confirmation")))return;
  Shot(TEXT("Confirm"));
 }
 Tap(3.77f,Back);Tap(3.96f,X);Click(4.17f,525,435);
 if(At(4.35f)&&!Expect(G.Tier(1)==0&&P.Alloy==840&&G.At(0)<0,TEXT("paid once, kept unequipped")))return;
 Click(4.52f,370,669);Tap(4.7f,Ok);
 if(At(4.89f)&&!Expect(G.Tier(1)==1&&P.Alloy==782,TEXT("second tier quote")))return;
 Tap(5.04f,Left);Tap(5.26f,Y);Tap(5.43f,Ok);Tap(5.62f,Ok);Tap(5.79f,Ok);
 Tap(5.99f,Right);Tap(6.19f,Ok);Tap(6.39f,X);Tap(6.57f,Right);Tap(6.76f,Ok);
 if(At(6.92f)){
  if(!Expect(Shop.Training&&Shop.Track==2&&Shop.Draft==19&&G.Code(0)==0,TEXT("two paths and refunded rank in preview")))return;
  Shot(TEXT("Training"));
 }
 Tap(7.12f,Y);Click(7.30f,971,561);Tap(7.51f,EKeys::U);
 if(At(7.68f)&&!Expect(Shop.Compare&&Shop.Dye==3&&G.Paint(0)==0&&Shop.Figure.Inspect(0,-1),TEXT("comparison leaves dye and suit unmodified")))return;
 Tap(7.87f,EKeys::U);Click(8.07f,1055,661);
 if(At(8.29f)&&!Expect(G.At(0)==0&&G.Paint(0)==3&&G.Code(0)==19&&G.Current.Get(A::Power)>0&&
   G.Current.Get(A::Guard)>0&&G.Current.Get(A::Health)>0&&FMath::IsNearlyEqual(F.HP,P.MaxHP(),.1f),TEXT("apply item skills and dye with fixed health fraction")))return;
 Tap(8.45f,EKeys::Gamepad_RightShoulder);Tap(8.64f,Ok);Tap(8.85f,Down);Tap(9.06f,Left);Tap(9.27f,Ok);
 if(At(9.46f)&&!Expect(Shop.Prompt==Prompt::Move&&G.At(14)==A::FirstRing&&G.At(15)<0,TEXT("move a ring with confirmation")))return;
 Tap(9.62f,Ok);Tap(9.8f,EKeys::Gamepad_RightThumbstick);
 if(At(9.91f)&&!Expect(Live(15,S.Early,S.Open),TEXT("loupe follows the fitted ring")))return;
 if(At(10.27f)){
  if(!Expect(Shop.Zoom&&Shop.Yaw==0&&Shop.Pitch==0&&!Shop.Auto&&G.At(14)<0&&G.At(15)==A::FirstRing&&G.Current.Worn==2&&Shop.Figure.Inspect(15,0),TEXT("exactly one band and close view")))return;
  if(!Expect(Live(15,ItemPose,Jaw)&&(!Lens||F.Tune[6]<=.5f||
     (!ItemPose.Equals(S.Early,.001)&&!Jaw.Equals(S.Open,.001))),TEXT("kinetic mount and band reveal")))return;
  Shot(TEXT("Ring"));
 }
 Tap(10.46f,EKeys::Delete);
 if(At(10.67f)&&!Expect(G.At(15)<0&&G.Tier(A::FirstRing)>=0&&G.Current.Worn==1&&!Shop.Figure.HasLoupe(),TEXT("take off without selling and clear loupe")))return;
 if(At(10.82f)){
  G.Range();
  for(int I=0;I<A::Places;++I){
   const int Cut=I<A::Body?I%8:I-A::Body;
   if(!Expect(G.Set(I,A::Item(I,Cut),0,15),TEXT("dress all slots")))return;
  }
  Shop.Select(F,0);Shop.Zoom=false;Shop.Auto=false;Shop.Yaw=0;Shop.Pitch=0;Shop.View(F);
 }
 if(At(11.32f)){
  if(!Expect(G.Current.Worn==24&&G.Current.Get(A::Power)>0&&G.Current.Get(A::Spell)>0,TEXT("complete rig modifiers")))return;
  Shot(TEXT("Complete"));
 }
 // Cycle every id via the real fitting renderer, including all 10 fingers.
 if(Time>11.46f&&S.Models<A::Count){
  const int N=S.Models++;
  const int Slot=A::Ring(N)?A::Body+A::CutOf(N)%A::Fingers:A::SlotOf(N);
  Shop.Zoom=true;Shop.Select(F,Slot,A::CutOf(N));Shop.View(F);
  if(!Expect(Shop.Figure.Inspect(Slot,A::CutOf(N)),TEXT("live attachment geometry")))return;
  if(!Expect(Live(Slot,ItemPose,Jaw),TEXT("same relief UVs, enamel, ranks, lamp and geometry")))return;
  if(Lens)++S.Copies;
 }
 if(At(15.78f)){
  // Reduced flashes are independent of the character motion setting.
  TGuardValue<int32> Gentle(F.OutputCab.Applied.Flash,25);
  Shop.Select(F,A::Cloak,11);Shop.Zoom=true;Shop.Yaw=0;Shop.View(F);
  if(!Expect(Live(A::Cloak,ItemPose,Jaw),TEXT("fixed key and cool fill during a low-flash reveal")))return;
 }
 if(At(16.105f)){
  if(!Expect(Live(A::Cloak,ItemPose,Jaw)&&(!Lens||Shop.Figure.InspectWeave(F.Tune[6]>.5f)),
     TEXT("pinned cloth, moving hem and synchronized relief normals")))return;
  Shot(TEXT("CapeLoupe"));
 }
 if(At(16.16f)){
  TGuardValue<float> Reduced(F.Tune[6],0.f);
  Shop.View(F);
  if(!Expect(Live(A::Cloak,ItemPose,Jaw)&&(!Lens||Shop.Figure.InspectWeave(false)),
     TEXT("restore exact rest surface on both capes")))return;
 }
 if(Time>16.2f+MorePieces&&S.Heroes<Crew::Count){
  const int N=S.Heroes++;
  if(!N)Shop.Select(F,5,5);
  P.Hero=N;Shop.Yaw=-34+N*4;Shop.View(F);
  if(!Expect(Shop.Figure.InspectOperator(N),TEXT("operator face, chest badge and signal lamp")))return;
  if(!Expect(Shop.Figure.Active()&&Shop.Figure.Inspect(5,5),TEXT("rig with different pilots")))return;
  if(!Expect(Live(5,ItemPose,Jaw)&&(!Lens||!N||!ItemPose.Equals(S.Last,.0001)),
       TEXT("cuirass tracks manual turn on each pilot")))return;
  S.Last=ItemPose;if(Lens)++S.Pilots;
 }
 if(At(17.04f)){
  S.Motion=F.Tune[6];F.Tune[6]=0.f;
  Shop.Select(F,23,31);Shop.Dye=3;Shop.Draft=27;Shop.Yaw=21;Shop.Pitch=-7;Shop.View(F);
  if(!Expect(Live(23,S.Last,S.Still),TEXT("right hand, second collection and preview paint")))return;
 }
 if(At(17.19f)){
  if(!Expect(Shop.Figure.Inspect(23,31)&&Live(23,ItemPose,Jaw)&&ItemPose.Equals(S.Last,.0001)&&Jaw.Equals(S.Still,.0001),
       TEXT("reduced motion freezes the loupe and index jaws")))return;
  Shot(TEXT("RightBand"));
 }
 if(At(17.25f)){
  F.Tune[6]=S.Motion;
  Shop.Zoom=false;Shop.Select(F,5,5);Shop.Yaw=138;Shop.View(F);
  if(!Expect(!Shop.Figure.HasLoupe(),TEXT("no loupe at full length")))return;
 }
 if(At(17.62f))Shot(TEXT("Rear"));
 if(At(17.8f)){Shop.Zoom=true;Shop.Yaw=-30;Shop.View(F);}
 if(At(18.42f)){
  if(!Expect(Live(5,ItemPose,Jaw),TEXT("reopening the brass mount")))return;
  Shot(TEXT("Chest"));
 }
 Tap(18.61f,Back);
 if(At(18.89f)){
  if(!Expect(!Shop.Active&&!Shop.Figure.Active()&&!Shop.Figure.HasLoupe()&&F.Ward.Active&&!F.Weapon->bHiddenInGame,TEXT("restore weapon and camera")))return;
 }
 Click(19.04f,741,58);
 if(At(19.34f)&&!Expect(Shop.Active&&Shop.Figure.Active(),TEXT("pointer opens fitting")))return;
 Tap(19.53f,Back);Tap(19.74f,Back);Tap(19.96f,Back);Tap(20.17f,Back);
 if(At(20.63f)){
  if(!Expect(!F.Menu&&!Shop.Active&&S.Heroes==Crew::Count&&S.Models==A::Count&&P.SaveRevision()==0,TEXT("all visuals complete")))return;
  if(Lens){
   if(!Expect(S.Copies==A::Count&&S.Pilots==Crew::Count,TEXT("complete lens coverage")))return;
   UE_LOG(LogTemp,Display,TEXT("ArmorShop loupe PASS copies=%d pilots=%d woven=1 reduced=1 fixedlights=1"),S.Copies,S.Pilots);
  }
  if(!Expect(G.Apply(S.Original),TEXT("remove bank")))return;
  const float Gun=P.Damage(),Spell=P.Spell(0).Damage,CD=P.Spell(0).Cooldown,HP=P.MaxHP();
  auto& FX=F.Ward.Kit;
  for(int I=0;I<A::Cuts;++I){
   FX.Clear();
   G.Apply(S.Original);
   for(int J=0;J<6;++J)if(!Expect(G.Set(J,A::Item(J,I),0,15),TEXT("six-piece kit")))return;
   F.HP=P.MaxHP()*.47f;F.Shield=0;F.Magic.Mana=0;F.Ammo=0;F.DashCD=F.HeroCD=4;F.Reload=F.Swap=0;
   for(auto& Clock:F.Magic.Cooldown)Clock=5.f;
   F.Pets.Cooldown=6;F.Turbo=0;
   const auto Event=FAttireCombat::ETrigger(A::Triggers[I]);
   FX.Trigger(F,Event);FX.Trigger(F,Event);
   const bool Worked[]={F.Shield>0,F.HP>P.MaxHP()*.47f,F.Magic.Mana>0,F.Ammo>0,F.DashCD<4,
    F.Magic.Cooldown[P.SpellSlot(0)]<5,F.Magic.Mana>0,F.HeroCD<4,
    FX.Weave.Rank[0]==2,FX.Weave.Rank[1]==2,FX.Weave.Rank[2]==2,FX.Weave.Rank[3]==2,
    F.Shield>0,F.Pets.Cooldown<4,FX.Weave.Rank[4]==2,F.Magic.Cooldown[P.SpellSlot(0)]<5,
    F.Ammo>0,F.Turbo>=2.5f,F.HP>P.MaxHP()*.49f,F.DashCD<=3.f};
   static_assert(UE_ARRAY_COUNT(Worked)==A::Cuts);
   if(!Expect(Worked[I]&&FX.Last==I&&FX.Procs==1&&F.Ward.Intercept(F,20,false)<20,TEXT("active set effect with independent lockout")))return;
   if(!Expect((I!=A::Power||P.Damage()>Gun)&&(I!=A::Spell||P.Spell(0).Damage>Spell)&&
     (I!=A::Haste||P.Spell(0).Cooldown<CD)&&(I!=A::Health||P.MaxHP()>HP),TEXT("actual damage health and spell calculations")))return;
   ++S.Effects;
  }
  Exit(true);
 }
}
#endif
