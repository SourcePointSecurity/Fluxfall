#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "UnrealClient.h"

void FluxCapeFlightTrial(AField& F,APlayerController& PC,float Before)
{
 namespace A=FluxAttire;
 struct FState
 {
  float T=0,HP=0;
  int Step=0,Checks=0,Casts=0,N=0,Views=0,Blocked=0,Frames=0,Arts=0,Digits=0,Paid=0;
  bool Down=false,Captured=false,Done=false,Screened=false;
  TWeakObjectPtr<AActor> Wall;
  TWeakObjectPtr<AField> Owner;
  FVector Start;
 };
 static FState S;
 if(Before<=0||S.Owner.Get()!=&F){S=FState{};S.Owner=&F;}
 if(S.Done||F.Clock<.18f)return;
 const TCHAR* Args=FCommandLine::Get();
 const bool Photos=FParse::Param(Args,TEXT("FluxShots"));
 const bool Plain=FParse::Param(Args,TEXT("PlainCapeFlight"));
 auto& W=F.Ward.Kit.Weave;
 auto& Shop=F.Ward.Shop;
 auto Exit=[&](bool Good){
  if(S.Wall.IsValid())S.Wall->Destroy();
  F.TrialFail|=!Good;S.Done=true;
  UE_LOG(LogTemp,Display,TEXT("CapeFlight complete %s checks=%d capes=%d casts=%d primers=%d ring=%d blocked=%d cloth=%d shaded=%d views=%d saves=%d"),
   Good?TEXT("PASS"):TEXT("FAIL"),S.Checks,S.Arts,S.Casts,S.Paid,S.Digits,S.Blocked,S.Frames,!Plain,S.Views,F.P?int(F.P->SaveRevision()):-1);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Good,const TCHAR* Msg){
  ++S.Checks;
  if(!Good){
   UE_LOG(LogTemp,Error,TEXT("CapeFlight FAIL %s t=%.3f stage=%d item=%d held=%d procs=%d art=%d hits=%d age=%.2f ready=%.2f dash=%.3f plate=%d"),
    Msg,F.Clock,S.Step,S.N,W.Held,W.Casts,W.Color,W.Hits,F.Age,W.Rest,F.DashCD,Shop.Id());
   Exit(false);
  }
  return Good;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Story&&!F.Automation&&!F.Practice&&!F.Proof.Active&&!F.TrialFail&&!F.Dead&&
      F.P&&F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&F.Clock<39.f&&
      FParse::Param(Args,TEXT("FluxCapeFlight"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Param(Args,TEXT("NoGamepad")),
      TEXT("isolated potting bench")))return;
 auto& P=*F.P;auto& G=P.Attire;
 const float Elapsed=F.Clock-S.T;
 auto Next=[&](int Step){S.Step=Step;S.T=F.Clock;S.Captured=false;};
 auto Press=[&](FKey K,bool Down){
  S.Down=Down;
  PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Snap=[&](const TCHAR* Key,int N){
  if(!Photos)return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    FString::Printf(TEXT("CapeFlight%s%02d.png"),Key,N),false,false);++S.Views;
 };
 if(S.Step==0){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Wave=1;P.Level=50;P.Hero=0;P.Equipped=0;
  P.QuickEnabled=false;P.PetSlot=0;F.Sector();if(F.Bots.Num()==1)F.AddBot(0);
  F.Spawn=999;F.Anomaly=0;F.ToastTime=F.Aim=F.Swap=0;PC.SetControlRotation(FRotator::ZeroRotator);
  if(!Check(F.Bots.Num()>=2&&G.Count()==18,TEXT("safe opening")))return;
  G.Range();
  if(!Check(G.Count()==A::Count&&G.Set(23,255,8,15)&&G.At(23)==255&&G.Worn[23]<=144&&
     G.Set(19,255,6,15)&&G.At(23)==-1&&G.At(19)==255,TEXT("movable last ring")))return;
  TArray<int32> Record;G.Export(Record);
  if(!Check(G.Apply(Record)&&G.At(19)==255&&A::Unpack(Record[19])==255,TEXT("second volume preset restoration")))return;
  if(!Check(G.Set(23,319,8,15)&&G.At(23)==319&&G.At(19)==255&&G.Worn[23]==152,
     TEXT("third collection coexists with the last classic band")))return;
  G.Export(Record);
  if(!Check(G.Apply(Record)&&A::Unpack(Record[23])==319&&G.At(23)==319,TEXT("third volume preset restoration")))return;
  S.Digits=G.At(23);
  F.Menu=F.HeroPage=F.Ward.Active=true;F.Tune[6]=1;Shop.Open(F);
  Shop.Select(F,A::Cloak,0);Shop.View(F);Shop.Auto=false;
  S.Start=F.GetActorLocation();
  Next(1);return;
 }
 for(auto& B:F.Bots){B.Stun=999;B.Attack=999;}
 if(S.Step==1){
  if(Elapsed<.23f)return;
  if(!Check(Shop.Active&&Shop.Choice==0&&Shop.Slot==A::Cloak&&Shop.Yaw>140,TEXT("automated back view")))return;
  Press(EKeys::P,true);Next(2);return;
 }
 if(S.Step==2){
  if(Elapsed<.09f)return;
  if(S.Down){Press(EKeys::P,false);return;}
  if(!Check(Shop.Choice==8&&Shop.Id()==A::Item(12,8)&&G.At(12)<0,TEXT("switch volume without equipping")))return;
  Press(EKeys::P,true);Next(20);return;
 }
 if(S.Step==20){
  if(Elapsed<.09f)return;
  if(S.Down){Press(EKeys::P,false);return;}
  if(!Check(Shop.Choice==16&&Shop.Id()==A::Item(12,16)&&G.At(12)<0,TEXT("third page active before fitting")))return;
  Next(3);return;
 }
 if(S.Step==3){
  const int K=8+S.N;
  for(int I=0;I<14;I++)if(!Check(G.Set(I,A::Item(I,K),0,15),TEXT("put on all pieces")))return;
  Shop.Select(F,A::Cloak,K);Shop.Yaw=172.f;Shop.Pitch=2.f;Shop.View(F);
  Next(4);return;
 }
 if(S.Step==4){
  int32 Samples=0;float Travel=0;bool Shaded=false;
  if(!Check(Shop.Figure.Inspect(12,8+S.N)&&Shop.Figure.ClothProbe(Samples,Travel,Shaded)&&Shaded!=Plain,
     TEXT("correct loom material, anchored yoke and bounded skirt")))return;
  if(Elapsed<.38f)return;
  if(!Check(Samples>=6&&Travel>.4f,TEXT("live cloth integration")))return;
  S.Frames+=Samples;
  if(!S.Captured){Snap(TEXT("Tail"),S.N);S.Captured=true;return;}
  if(Elapsed<.48f)return;
  ++S.Arts;
  if(++S.N<A::Capes){Next(3);return;}
  S.N=0;
  Shop.Select(F,23,39);Shop.View(F);Next(5);return;
 }
 if(S.Step==5){
  if(!Check(Shop.Figure.Inspect(23,39)&&Shop.Id()==319,TEXT("all forty bands browsable")))return;
  if(Elapsed<.29f)return;
  if(!S.Captured){Snap(TEXT("Band"),39);S.Captured=true;return;}
  if(Elapsed<.46f)return;
  Shop.Leave(F,&PC);F.Ward.Active=F.HeroPage=F.Menu=false;F.BlockTrigger=false;
  if(!Check(!Shop.Figure.Active()&&!F.Weapon->bHiddenInGame,TEXT("close restores equipment")))return;
  G.Worn.Init(0,A::Places);G.Update();Next(6);return;
 }
 if(!Check(!F.Menu&&!F.Clear&&F.Bots.Num()>=2,TEXT("uninterrupted encounter")))return;
 constexpr int Tap=A::Capes,Block=A::Capes+1;
 const int K=S.N<A::Capes?S.N:S.N==Tap?0:2;
 // Check taps, holds and a cast against cover on the alternate Ctrl key too.
 const FKey Key=(S.N==3||S.N==6)?EKeys::LeftControl:
  (S.N==2||S.N==Tap||S.N==Block)?EKeys::RightControl:EKeys::Gamepad_FaceButton_Right;
 if(S.Step==6){
  if(Elapsed<.24f)return;
  F.GetCharacterMovement()->StopMovementImmediately();F.SetActorLocation(S.Start,false,nullptr,ETeleportType::TeleportPhysics);
  PC.SetControlRotation(FRotator::ZeroRotator);
  auto& Target=F.Bots[0];
  Target.Pos=Target.Prev=F.Nav.OnFloor(S.Start+FVector(623,0,0));
  Target.HP=Target.Max=500000;Target.Burn=Target.ChilledUntil=Target.SoakedUntil=Target.ArcUntil=0;
  F.Anim(Target,.016f,0);
  auto& Other=F.Bots[1];Other.Pos=Other.Prev=F.Nav.OnFloor(S.Start+FVector(-1450,330,0));Other.HP=Other.Max=500000;
  F.Anim(Other,.016f,0);
  if(!Check(G.Set(A::Cloak,A::Item(A::Cloak,8+K),0,15)&&G.Current.Worn==1,TEXT("solo cloak")))return;
  F.Ward.Kit.Clear();
  F.HP=P.MaxHP()*.84f;F.Shield=0;F.DashCD=F.Evade=F.Slide=0;F.Turbo=0;F.Pets.Cooldown=8;
  F.Magic.Mana=0;for(auto& Cool:F.Magic.Cooldown)Cool=9;
  F.HeroCD=9;F.Reload=F.Swap=0;F.Ammo=1;F.Mags.Add(P.Equipped,F.Ammo);
  Target.Disrupt=0;
  Press(Key,true);Next(7);return;
 }
 if(S.Step==7){
  if(S.N==8&&!S.Screened&&Elapsed>.13f){
   const FVector Here=F.GetActorLocation();
   F.Bolt(Here+FVector(0,315,0),Here,120,3);
   F.Bolt(Here-FVector(0,315,0),Here,120,3);
   F.Bolts.Last().BossStrike=true;
   S.Screened=true;
  }
  if(S.N==Block&&Elapsed>.032f&&!S.Wall.IsValid()){
   auto* Wall=F.GetWorld()->SpawnActor<AActor>();
   if(!Check(IsValid(Wall),TEXT("temporary cover")))return;
   auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);
   Box->SetBoxExtent(FVector(11,316,383));Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
   Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
   Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();
   S.Wall=Wall;
  }
  if(S.Wall.IsValid())S.Wall->SetActorLocation(F.Eye->GetComponentLocation()+FVector(84,0,0));
  if(S.Down&&Elapsed>(S.N==Tap?.08f:.42f))Press(Key,false);
  if(S.N<A::Capes&&Elapsed>.315f&&!S.Captured&&W.Casts==1&&W.Mesh.IsValid()){
   Snap(TEXT("Flight"),S.N);S.Captured=true;
  }
  if(Elapsed<.49f)return;
  if(!Check(F.DashCD>0&&W.Casts==(S.N==Tap?0:1)&&W.Held<0,TEXT("tap dodges, hold releases once")))return;
  if(S.N!=Tap){
   ++S.Casts;
   if(!Check(W.Color==K&&W.Rest>F.Age&&W.Mesh.IsValid()&&W.Mesh->IsVisible()&&
     W.Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("live art, no projectile obstruction")))return;
   const auto& B=F.Bots[0];
   const bool Effect[]={B.Burn>0,B.ChilledUntil>F.Age,B.ArcUntil>F.Age,B.SoakedUntil>F.Age,F.Shield>.14f*P.MaxHP(),
      F.Turbo>1.5f&&F.Pets.Cooldown<5,W.HookUntil>F.Age,F.Magic.Mana>=17&&F.Magic.Cooldown[P.SpellSlot(0)]<7.42f,
      W.Hits==1&&F.Ammo>1&&F.Bolts.ContainsByPredicate([](const FVolley& Bolt){return Bolt.BossStrike;}),
      F.Turbo>2.f&&F.HeroCD<7.f,F.HP>.89f*P.MaxHP()&&F.Shield>=.078f*P.MaxHP(),
      B.ArcUntil>F.Age&&B.Disrupt>0};
   static_assert(UE_ARRAY_COUNT(Effect)==A::Capes);
   if(S.N==Block){
    if(!Check(W.Hits==0&&!Effect[K],TEXT("visibility wall cancels arc")))return;
    ++S.Blocked;
    S.Wall->Destroy();S.Wall.Reset();
   }else{
    if(!Check(Effect[K],TEXT("paid elemental, defense or recovery")))return;
    if(!Check(S.Captured,TEXT("release frame available before swapping")))return;
   }
   const float End=W.Rest;
   F.Ward.Kit.Trigger(F,FAttireCombat::Dash);
   if(S.N==8)F.ClearHazards();
   if(!Check(W.Held<0&&G.Set(12,A::Item(12,8+(K+1)%A::Capes),0,15),TEXT("shared cooldown prevents recast")))return;
   W.OnDash(F);
   if(!Check(W.Held<0&&W.Rest==End&&!W.Mesh.IsValid(),TEXT("gear swap clears art and retains timer")))return;
  }
  if(++S.N<A::Capes+2)Next(6);else Next(8);
  return;
 }
 if(S.Step==8){
  if(Elapsed<.31f)return;
  G.Worn.Init(0,A::Places);G.Update();
  auto& B=F.Bots[0];
  for(int Rank=1;Rank<=2;++Rank){
   for(int I=0;I<5;++I){
    const int Set=I==4?14:I+8;
    auto& FX=F.Ward.Kit;FX.Clear();
    G.Worn.Init(0,A::Places);G.Update();
    for(int J=0;J<Rank*3;++J)if(!Check(G.Set(J,A::Item(J,Set),0,15),TEXT("tier for direct contact")))return;
    FX.Trigger(F,FAttireCombat::ETrigger(A::Triggers[Set]));
    if(!Check(W.Rank[I]==Rank,TEXT("earned primer")))return;
    float Amount=100;
    W.Touch(F,F.Bots[1],I==4);
    if(!Check(W.Mark(F,B,Amount)==0&&Amount==100,TEXT("cannot cross targets")))return;
    TGuardValue<bool> Direct(F.Blades.Applying,I==4);
    W.Touch(F,B,I==4);
    const uint8 Loan=W.Mark(F,B,Amount);
    if(!Check(Loan&&FMath::IsNearlyEqual(Amount,100.f+(I==4?18.f:12.f)*Rank,.002f),TEXT("set damage tier")))return;
    W.Settle(F,B,Loan,0.f);
    if(!Check(W.Rank[I]==Rank,TEXT("immune hit refunds primer")))return;
    const auto Prior=B.HP;
    W.Touch(F,B,I==4);
    F.Damage(0,40.f,false,I==4?-1:P.Equipped);
    if(!Check(B.HP<Prior&&!W.Rank[I]&&W.Spends==1,TEXT("damage settles once")))return;
    ++S.Paid;
   }
  }
  G.Worn.Init(0,A::Places);G.Update();
  Exit(true);
 }
}
#endif
