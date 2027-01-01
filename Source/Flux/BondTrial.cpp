#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

void FluxBondTrial(AField& F,float Previous)
{
 struct FCase
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<AActor> Wall;
  int Checks=0,Images=0,Pets=0;
  float Injured=0;
  bool Done=false;
 };
 static FCase Case;
 if(Case.Owner.Get()!=&F||Previous<=0){Case={};Case.Owner=&F;}
 if(Case.Done)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 const auto* Flags=FCommandLine::Get();
 auto End=[&](bool Success){
  Case.Done=true;
  if(Case.Wall.IsValid())Case.Wall->Destroy();
  F.TrialFail|=!Success;
  UE_LOG(LogTemp,Display,TEXT("BondArts complete %s checks=%d pets=%d views=%d"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Case.Checks,Case.Pets,Case.Images);
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||!F.P||!PC||!F.Eye||
    F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||F.Dead||
    F.TrialFail||F.Clock>6.f+3.48f*FieldPet::Count||!FParse::Param(Flags,TEXT("FluxBondArts"))||
    !FParse::Param(Flags,TEXT("NoGamepad"))||!FParse::Param(Flags,TEXT("RenderOffscreen")))
 {End(false);return;}
 auto& P=*F.P;
 auto& Team=F.Pets;
 auto& Art=Team.Art;
 auto At=[&](float T){return Previous<T&&F.Clock>=T;};
 auto Check=[&](bool OK,const TCHAR* Why){
  ++Case.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("BondArts FAIL %s t=%.2f pet=%d points=%d act=%.2f paid=%d releases=%d hits=%d beats=%d cooldown=%.2f"),
      Why,F.Clock,Team.Id,Art.Meter.Points,Art.Time,Art.Paid,Art.Releases,Art.Hits,Art.Beats,Art.Meter.Recovery);
   End(false);
  }
  return OK;
 };
 auto Snap=[&](const TCHAR* Name){
  ++Case.Images;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
     (FString(TEXT("BondArt"))+Name+TEXT(".png")),false,false);
 };
 auto Marks=[&](){
  int Count=0;
  TInlineComponentArray<UProceduralMeshComponent*> Pieces;
  F.GetComponents(Pieces);
  for(auto* Piece:Pieces)if(Piece->ComponentHasTag(TEXT("PartnerSign"))&&Piece->IsVisible()&&
      Piece->GetNumSections()&&Piece->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!Piece->CastShadow)
    ++Count;
  return Count;
 };
 auto Place=[&](int I,int X,int Y){
  auto& V=F.Bots[I];
  V.Stun=88.f;V.Attack=99;V.Pos=V.Prev=F.Nav.OnFloor(FVector(X,Y,0));
  V.HP=V.Max=25000;V.Turn=180;F.Anim(V,.016f,0);
 };
 auto Begin=[&](int Id,bool Full){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=9;P.Wave=1;P.Hero=0;P.Spec=0;
  P.PetSlot=Id;P.QuickEnabled=false;
  FieldPet::Repair(P);
  if(Full)
  {
   P.PetXP[Id-1]=FieldPet::MaxXP;
   auto& Code=P.PetTrees[Id-1];Code=0;
   for(int I:{0,0,1,5,5,6,10,10,11})Code=FieldPet::Upgrade(Code,12,I);
  }
  P.Bench.Range();
  if(!Check(P.Bench.Fit(P,P.Equipped,BenchRules::Set(0,BenchRules::Ammunition,6)),TEXT("install Ion rounds")))return false;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Aim=F.Fire=F.Swap=F.Reload=F.Kick=0;
  PC->SetControlRotation(FRotator::ZeroRotator);
  if(!Check(F.Bots.Num()>=1&&Team.Id==Id&&!Art.Active()&&!Art.Meter.Points&&!Art.Releases,TEXT("clean sector")))return false;
  if(Id==FieldPet::Tock||Id==FieldPet::Rime||Id==FieldPet::Fin||
     Id==FieldPet::Ora||Id==FieldPet::Flit||Id==FieldPet::Silt)
  {
   for(int J=F.Bots.Num();J<4;++J)F.AddBot(0);
   if(!Check(F.Bots.Num()>=4,TEXT("target cluster")))return false;
  }
  for(int I=0;I<F.Bots.Num();++I)Place(I,Full?920:184,I?I%2?I*128:-I*102:0);
  Team.Cooldown=Team.Period=90;
  F.HP=Case.Injured=P.MaxHP()*.41f;
  F.Shield=0;F.Ammo=Full?4:15;F.Magic.Mana=2;
  return true;
 };
 if(At(.17f))
 {
  if(!Begin(FieldPet::Faro,false))return;
  Team.Strike(F);
  if(!Check(!Art.Meter.Points,TEXT("starter locked")))return;
  for(int I=0;I<6;++I)Team.Credit(F,false);
  if(!Check(FieldPet::Level(FieldPet::XP(P,Team.Id))==2,TEXT("unlocked after six regular kills")))return;
 }
 if(At(.49f)||At(.57f))
  PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_RightThumbstick,
   At(.49f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 if(At(1.03f))
 {
  if(!Check(F.Blades.Hits==1&&Art.Meter.Points==1,TEXT("R3 successful swipe")))return;
  Place(0,830,0);
  F.Shoot();
  if(!Check(Art.Meter.Points==1,TEXT("shot cannot double dip")))return;
 }
 if(At(2.42f))
 {
  PC->SetControlRotation((F.Bots[0].At(116)-F.Eye->GetComponentLocation()).Rotation());
  F.Shoot();
  if(!Check(Art.Meter.Points==2&&F.BenchFX.Links>0,TEXT("elemental shot after shared gate")))return;
  Team.Cooldown=.02f;
 }
 if(At(3.14f)&&!Check(Team.Assists==1&&Art.Meter.Points==3,TEXT("landed assist contributes once")))return;
 if(At(4.07f))
 {
  F.Shoot();
  if(!Check(Art.Meter.Ready(),TEXT("full pool")))return;
 }
 if(At(4.22f))
 {
  if(!Check(Art.Winding(),TEXT("windup")))return;
  AActor* Wall=F.GetWorld()->SpawnActor<AActor>();
  if(!Check(IsValid(Wall),TEXT("opaque cover")))return;
  Case.Wall=Wall;
  auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);
  Box->SetBoxExtent(FVector(20,900,600));
  Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
  Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Box->SetGenerateOverlapEvents(false);
  Box->RegisterComponent();Wall->SetActorLocation(FVector(475,0,190));
 }
 if(At(4.64f))
 {
  if(!Check(!Art.Active()&&!Art.Releases&&Art.Meter.Ready(),TEXT("occlusion cancels before payment")))return;
  if(Case.Wall.IsValid())Case.Wall->Destroy();
  Case.Wall.Reset();
 }
 using namespace FieldPet;
 for(int I=Faro;I<=Count;++I)
 {
  const float Start=4.85f+(I-1)*3.48f;
  if(At(Start)&&!Begin(I,true))return;
  if(At(Start+.52f))Art.Meter.Points=Arts::Capacity;
  if(At(Start+.78f))
  {
   if(!Check(Art.Winding()&&!Art.Paid&&Art.Meter.Ready(),TEXT("preparatory pose")))return;
   const double Window=Art.Time;
   F.Menu=true;Team.Tick(F,18.f);F.Menu=false;
   if(!Check(Art.Time==Window&&Art.Meter.Ready(),TEXT("menu freezes windup")))return;
   if(I==Faro)
   {
    auto Bolt=[&](bool Away,bool Reserved){
     const FVector StartAt=F.GetActorLocation()+FVector(330,0,0);
     F.Bolt(StartAt,StartAt+FVector(Away?1:-1,0,0),44.f,0.f);
     F.Bolts.Last().StitchProtected=Reserved;
    };
    Bolt(false,false);Bolt(false,true);Bolt(true,false);
   }
  }
  if(At(Start+1.21f))
  {
   if(!Check(Art.Paid&&Art.Releases==1&&!Art.Meter.Points&&Art.Meter.Recovery>14.,
      TEXT("pay once with bond 8 recovery")))return;
   if(!Check(Art.Plan.Gift(0)&&Art.Plan.Gift(1)&&Art.Plan.Gift(2),TEXT("three branch bonuses")))return;
   if(I==Cirrus&&!Check(Art.Aiming()&&!Art.Hits,TEXT("hawk waits for confirmation")))return;
   if(I==Faro&&!Check(Team.Stops==1&&F.Shield>0&&F.Bolts.Num()==2,TEXT("reserve and outgoing bolts ignored")))return;
   if(I==Faro)
   {
    for(auto& Remaining:F.Bolts)F.Recycle(Remaining.Orb);
    F.Bolts.Reset();
   }
   if(I==Gasket||I==Cirrus||I==Tock||(Newcomer(I)&&I!=Lux))
    if(!Check(Marks()==1,TEXT("single target emblem with no collision")))return;
   Snap(ANSI_TO_TCHAR(Arts::Card(I).Name));
  }
  if(I==Cirrus&&At(Start+1.33f))
  {
   PC->SetControlRotation((F.Bots[0].At(116)-F.Eye->GetComponentLocation()).Rotation());
   F.Shoot();
   if(!Check(Art.Confirmed>=0&&!Art.Hits,TEXT("defer talon reaction outside shot pipeline")))return;
  }
  if(At(Start+3.14f))
  {
   const int Expected=I==Tock||I==Fin||I==Silt||I==Coil?4:I==Cirrus?1:
     I==Mica||I==Rasp||I==Chit?2:3;
   if(!Check(Art.Beats==Expected&&Art.Releases==1&&!Art.Active()&&!Marks(),TEXT("settled and hidden")))return;
   if(I==Gasket&&!Check(Art.Hits==3&&F.Ammo>4&&F.Ammo<=P.Magazine(),TEXT("three timed charges restore magazine")))return;
   if(I==Nori&&!Check(F.HP>=Case.Injured+P.MaxHP()*.102f&&F.Magic.Mana>=23,TEXT("three heals and mana")))return;
   if(I==Cirrus&&!Check(Art.Hits==1,TEXT("single confirmed dive")))return;
   if(I==Tock&&!Check(Art.Hits==4,TEXT("four separate lightning targets")))return;
   if(Newcomer(I)&&!Check(Art.Hits==Expected,TEXT("every mechanical pulse connects")))return;
   if(I==Rime&&!Check(Team.FrostHits==3,TEXT("three separate chilled targets")))return;
   if(I==Brim&&!Check(Team.Scorched>0&&F.Shield>0,TEXT("fire lane and shield")))return;
   if(I==Fin&&!Check(Team.SoakedHits==4&&F.Magic.Mana>=18,TEXT("four separate soaked targets")))return;
   if(I==Mica&&!Check(Team.MarkScale>=.199f&&Team.MarkTime>0&&F.Shield>0,TEXT("drill mark and shield")))return;
   if(I==Lux&&!Check(Team.Siphoned>P.MaxHP()*.089f&&Team.Blinded>=3,TEXT("three bright drains")))return;
   if(I==Nacre&&!Check(F.Shield>0,TEXT("pearl guard")))return;
   if(I==Ora&&!Check(Team.SoakedHits==3&&Team.Blinded>=3,TEXT("soak and blind on three bounces")))return;
   if(I==Skip&&!Check(Team.FrostHits==3&&F.Ammo>4&&F.Ammo<=P.Magazine(),TEXT("three frost dives replenish magazine")))return;
   if(I==Rasp&&!Check(Team.Siphoned>P.MaxHP()*.059f&&Team.MarkTime>0,TEXT("two bites feed and expose")))return;
   if(I==Flit&&!Check(Team.MarkTime>0&&Team.MarkScale>=.149f,TEXT("flight marks")))return;
   if(I==Pogo&&!Check(Team.MarkTime>0,TEXT("three pressure punches mark")))return;
   if(I==Coil&&!Check(Team.Siphoned>P.MaxHP()*.079f&&Team.Blinded>=4&&F.Magic.Mana>=18,TEXT("four siphon pulses")))return;
   if(I==Burr&&!Check(Team.Scorched>0,TEXT("solar fire lane")))return;
   if(I==Silt&&!Check(Team.SoakedHits==4&&F.Shield>0,TEXT("four arcs and guard")))return;
   ++Case.Pets;
   const double Recovery=Art.Meter.Recovery;
   P.PetSlot=0;Team.Sync(F);
   P.PetSlot=I;Team.Sync(F);
   if(!Check(!Art.Meter.Points&&Recovery>0&&Art.Meter.Recovery==Recovery,TEXT("swap keeps recovery")))return;
  }
 }
 constexpr float Last=4.85f+Count*3.48f;
 if(At(Last+.13f))
 {
  F.Menu=F.Tree=true;F.Node=0;F.PetDesk.Open(F,*PC);
  if(!Check(F.PetDesk.Active&&F.PetDesk.Pet==Count,TEXT("talent preview")))return;
  Snap(TEXT("Skills"));
 }
 if(At(Last+.4f))
 {
  F.PetDesk={};F.Menu=F.Tree=false;
  F.ReturnHome();
  if(!Check(!F.Ready&&!Art.Active()&&!Art.Meter.Points&&!Marks(),TEXT("return to title cleanup")))return;
  End(Case.Pets==Count&&Case.Images==Count+1);
 }
}
#endif
