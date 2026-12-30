#include "SpellVerse.h"
#if FLUX_SPELL_VERSES && !UE_BUILD_SHIPPING
#include "Field.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// -FluxTrial -FluxSpellVerses -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60
// Optional -NullRHI or -FluxShots. Only a transient test profile may enter.
namespace SpellVerseTrial
{
 namespace V=FluxVerses;
 namespace E=SpellEvo;
 constexpr int Opening=E::Place(E::Place(E::Place(0,0,0,1),1,0,1),2,1,1);
 struct FRun {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Parked;
  TWeakObjectPtr<AActor> Wall;
  TArray<uint8> Data;
  int Checks=0,Views=0,Controls=0,Forms=0,Deny=0,Range=0,First=0,StartXP=0,SecondXP=0,Extra=0;
  int Blade=0,Gun=0,Left=0,Right=0;
  bool Done=false;
 };
 static TArray<uint8> Bytes(UFluxSave* Save){
  TArray<uint8> Result;
  if(Save)UGameplayStatics::SaveGameToMemory(Save,Result);
  return Result;
 }
 static int Pieces(AField& F){
  TInlineComponentArray<UProceduralMeshComponent*> Items;
  F.GetComponents(Items);
  int Active=0;
  for(auto* Part:Items)if(Part->ComponentHasTag(TEXT("SpellVerse"))&&Part->IsVisible()){
   if(Part->GetNumSections()!=1||!Part->GetMaterial(0)||Part->CastShadow||
      Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Part->GetGenerateOverlapEvents())return -1;
   ++Active;
  }
  return Active;
 }
 static void Place(AField& F,int I,double X,double Y){
  auto& B=F.Bots[I];
  B.Pos=B.Prev=F.Nav.OnFloor(FVector(X,Y,0));B.Turn=180;
  B.Wind=B.Dash=0;B.Attack=91;B.Stun=60;B.HP=B.Max=25000;
  F.Anim(B,.016f,0);
 }
 static void Line(AField& F,int First,double X=920.,double Spread=122.){
  for(int I=0;I<3;++I)Place(F,First+I,X,I?I==1?-Spread:Spread:0.);
 }
 static bool Loan(AField& F,APlayerController& PC){
  if(!F.Proof.Active||!F.P||F.P==F.Story||F.Bots.IsEmpty())return false;
  auto& P=*F.P;
  P.EquipSpell(0,0);P.EquipSpell(1,1);
  if(P.VerseMK(0)<24||!P.SetVerse(0,2)||!P.SetEvolution(0,1))return false;
  F.Magic.Cooldown[0]=0;F.Magic.Mana=F.Magic.MaxMana;
  PC.SetControlRotation((Wildhunt::Body(F.Bots[0])-F.Eye->GetComponentLocation()).Rotation());
  const int XP=P.SpellCareerXP(0);
  if(!F.Magic.Cast(F,0))return false;
  F.Magic.Verses.Tick(F,.304f);
  return F.Magic.Casts[0]==1&&F.Magic.Hits[0]&&F.Magic.Verses.Contacts>0&&F.Magic.Verses.Launches==1&&
    F.Magic.Evolution.Started==1&&P.SpellCareerXP(0)==XP;
 }
}

void FluxSpellVerseTrial(AField& F,APlayerController& PC,float Before)
{
 using namespace SpellVerseTrial;
 static FRun R;
 if(R.Owner.Get()!=&F||Before<=0){R=FRun{};R.Owner=&F;}
 if(R.Done)return;
 const auto* Args=FCommandLine::Get();
 auto& M=F.Magic;auto& Art=M.Verses;auto& Desk=Art.Desk;auto& Draft=M.Evolution.Desk;
 auto& Room=F.Proof;
 const bool Render=FApp::CanEverRender()&&!FParse::Param(Args,TEXT("NullRHI"));
 const bool Images=Render&&FParse::Param(Args,TEXT("FluxShots"));
 auto End=[&](bool OK){
  if(R.Wall.IsValid())R.Wall->Destroy();
  R.Done=true;F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("SpellVerses complete %s controls=%d forms=%d denied=%d range=%d extra=%d checks=%d views=%d"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.Controls,R.Forms,R.Deny,R.Range,R.Extra,R.Checks,R.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* What){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("SpellVerses FAIL %s t=%.3f menu=%d node=%d school=%d draft=%d open=%d look=%d base=%d mk=%d armed=%d neutral=%d launches=%d pulses=%d hits=%d awards=%d misses=%d stops=%d meshes=%d branch=%d range=%d"),
    What,F.Clock,F.Menu,F.Node,F.School,Draft.Code,Desk.Id,Desk.Look,Desk.Base,Desk.MK,Desk.PadReady,Desk.Neutral,
    Art.Launches,Art.Pulses,Art.Contacts,Art.Awards,Art.Misses,Art.Stops,Art.Painted,R.Forms,R.Range);
   End(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Showcase&&!F.TrialFail&&!F.SaveFail&&!F.Dead&&F.P&&F.Eye&&
   F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&F.Clock<36&&
   FParse::Param(Args,TEXT("FluxTrial"))&&FParse::Param(Args,TEXT("FluxSpellVerses"))&&
   FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
   (!F.Story||(Room.Active&&F.Story==R.Parked.Get()&&F.P!=F.Story))&&!FReel::Filming(),
   TEXT("isolated offscreen profile")))return;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 auto Key=[&](FKey Button,float T,float Duration=.067f){
  if(At(T)||At(T+Duration))PC.InputKey(FInputKeyEventArgs(nullptr,Device,Button,
   At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](const E::FRect& Region,float T,bool Wide=false){
  if(!At(T))return;
  F.Pointer.Synthetic=true;F.Pointer.Inject=true;
  F.Pointer.Width=Wide?1920:1280;F.Pointer.Height=720;
  F.Pointer.Px=Region.X+Region.W*.5f+(Wide?320.f:0.f);
  F.Pointer.Py=Region.Y+Region.H*.5f;
 };
 auto Shot=[&](const FString& Label){
  if(!Images)return;
  ++R.Views;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Verse"))+Label+TEXT(".png")),false,false);
 };
 auto Aim=[&](){PC.SetControlRotation((Wildhunt::Body(F.Bots[R.First])-F.Eye->GetComponentLocation()).Rotation());};
 if(At(.19f)){
  auto& P=*F.P;
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=25;P.Wave=1;
  P.Hero=0;P.Spec=0;P.QuickEnabled=false;P.PetSlot=FieldPet::Alone;P.Edges.Layout=0;
  P.EquipSpell(0,0);P.EquipSpell(1,1);
  for(int I=0;I<8;++I){
   const int MK=I==0?16:I==2?3:24;
   P.AwardSpellXP(I,V::XP(MK));
   if(!Check(!P.VerseChoice(I)&&!P.EvolutionCode(I)&&P.SpellMK(I)==MK,
         TEXT("eight original books before opting in")))return;
  }
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
  F.Tune[6]=1.f;F.OutputCab.Applied.Flash=100;
  F.Aim=F.Fire=F.Reload=F.Kick=F.Swap=0;
  R.First=F.Bots.Num();
  for(int Type:{0,7,15})F.AddBot(Type);
  if(!Check(F.Bots.Num()==R.First+3&&F.Bots[R.First].Type==0&&F.Bots[R.First+1].Type==7&&
    F.Bots[R.First+2].Type==15,TEXT("three live campaign species")))return;
  for(int I=0;I<R.First;++I)Place(F,I,1890.,1100.+I*128.);
  Line(F,R.First);Aim();
  R.Left=P.SpellPoints(0);R.Right=P.SpellPoints(1);R.Gun=P.Equipped;R.Blade=F.Blades.Serial;
 }
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 const auto LT=EKeys::Gamepad_LeftTrigger,LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
 Key(EKeys::G,.43f);Key(EKeys::L,.64f);Key(A,.82f);
 if(At(.97f)){
  if(!Check(F.Menu&&F.Tree&&F.Node==60&&Draft.Id==0&&Draft.Dirty()&&Draft.Code==1&&
   !Desk.Open()&&!F.P->EvolutionCode(0)&&!F.P->VerseChoice(0),TEXT("learn one unapplied evolution rank")))return;
  ++R.Controls;Shot(TEXT("Entry"));
 }
 Key(EKeys::Gamepad_Special_Left,1.05f);
 if(At(1.20f)){
  if(!Check(Desk.Id==0&&Desk.Look==1&&!Desk.Base&&Desk.MK==16&&Desk.CanApply()&&
    Draft.Dirty()&&!F.Reel.Active,TEXT("View opens a separate primary cast selector")))return;
  ++R.Controls;Shot(TEXT("Guide"));
 }
 Key(X,1.31f);Key(A,1.49f);
 if(At(1.62f)){
  if(!Check(Desk.Projected()&&!Desk.CanApply()&&!F.P->VerseChoice(0)&&F.P->SpellMK(0)==16&&
     Draft.Code==1,TEXT("cannot equip a projected MK 24 pattern")))return;
  ++R.Controls;Shot(TEXT("Mastery"));
 }
 Key(X,1.73f);Key(EKeys::Gamepad_DPad_Down,1.92f);
 if(At(2.02f)){
  TGuardValue<bool> Loss(F.Rejoin.BlockPad,true);
  if(!Check(Desk.Look==2&&Art.Input(F,PC,true,false)&&!Desk.PadReady&&!Desk.Base&&!F.P->VerseChoice(0),
    TEXT("a stale controller acceptance cannot equip the highlighted verse")))return;
 }
 Key(A,2.11f);
 if(At(2.24f)){
  if(!Check(Desk.Base==2&&F.P->VerseChoice(0)==2&&F.P->SpellPoints(0)==R.Left&&
    !F.P->EvolutionCode(0)&&Draft.Dirty(),TEXT("fresh A equips only the verse")))return;
  ++R.Controls;
 }
 Key(B,2.31f);
 if(At(2.45f)){
  if(!Check(!Desk.Open()&&Draft.Dirty()&&Draft.Code==1&&Draft.Focus==0&&F.School==0&&F.Tree&&F.Menu,
     TEXT("back restores the exact underlying evolution draft")))return;
  ++R.Controls;
 }
 Key(Y,2.54f);Key(RB,2.72f);
 Click(V::Entry,2.91f,true);Click(V::Row(2),3.09f,true);
 if(At(3.19f)){
  if(!Check(Desk.Id==1&&Desk.Look==2&&!F.P->VerseChoice(1)&&F.P->VerseChoice(0)==2&&
    F.P->EvolutionCode(0)==1,TEXT("wide pointer previews after a separate evolution apply")))return;
  ++R.Controls;
 }
 Click(V::Row(1),3.28f);Click(V::Apply,3.46f,true);Click(V::Row(0),3.63f);
 if(At(3.74f)){
  if(!Check(Desk.Id==1&&!Desk.Look&&Desk.Base==1&&F.P->VerseChoice(1)==1&&!F.Reel.Active,
     TEXT("original film stays inside comparison")))return;
  ++R.Controls;Shot(TEXT("Original"));
 }
 Click(V::Apply,3.83f);Click(V::Close,4.04f,true);
 Key(EKeys::E,4.24f);Key(EKeys::J,4.43f);Key(EKeys::Enter,4.64f);
 if(At(4.81f)){
  if(!Check(Desk.Id==2&&Desk.Future()&&!Desk.CanApply()&&!F.P->VerseChoice(2)&&
    !F.P->VerseChoice(1)&&!F.Reel.Active,TEXT("locked cast preview cannot redirect J or consume Enter twice")))return;
  ++R.Controls;Shot(TEXT("Locked"));
 }
 Key(EKeys::Escape,4.98f);Key(EKeys::Q,5.18f);Key(EKeys::J,5.38f);
 Key(EKeys::Down,5.57f);Key(EKeys::Enter,5.76f);
 if(At(5.88f)){
  if(!Check(Desk.Id==1&&Desk.Base==2&&F.P->VerseChoice(1)==2&&F.P->SpellPoints(1)==R.Right&&
     !F.P->EvolutionCode(1),TEXT("keyboard applies the other school independently")))return;
  ++R.Controls;
 }
 Key(EKeys::Escape,5.95f);Key(EKeys::Q,6.16f);Key(EKeys::Escape,6.38f);
 if(At(6.51f)){
  if(!Check(!Desk.Open()&&!Draft.Open()&&F.Menu&&F.Tree&&F.School==0,TEXT("return to school page")))return;
  Shot(TEXT("Book"));
 }
 Key(EKeys::G,6.64f);
 if(At(6.82f)){
  if(!Check(!F.Menu&&!F.Tree&&!F.Reel.Active&&!Art.Pending()&&F.P->Equipped==R.Gun&&F.Blades.Serial==R.Blade&&
    F.Heal<=0&&F.Pulse<=0&&!M.Casts[0]&&!M.Casts[1],TEXT("no menu inputs leaked to combat")))return;
  ++R.Controls;
  if(!Check(F.P->SetEvolution(0,Opening)&&F.P->SetEvolution(1,E::Place(0,0,1,2)),TEXT("equip a two-school link")))return;
  R.StartXP=F.P->SpellCareerXP(0);R.SecondXP=F.P->SpellCareerXP(1);
  M.Mana=M.MaxMana;Line(F,R.First);Aim();
 }
 Key(LT,7.03f,.42f);Key(LB,7.19f);
 if(At(7.58f)){
  if(!Check(M.Casts[0]==1&&Art.Launches==1&&Art.Contacts>0&&M.Evolution.Started==1&&
    M.Evolution.Link.Live()&&F.P->SpellCareerXP(0)==R.StartXP+20&&M.Recasts[0].Offer.Open(),
    TEXT("LT and LB create one payment, one evolution, one recast offer")))return;
  ++R.Controls;
  const double Age=Art.Voices[0].Track.Age;
  F.Menu=true;Art.Tick(F,5.f);F.Menu=false;
  if(!Check(Age==Art.Voices[0].Track.Age&&!M.Cast(F,0)&&Art.Launches==1,TEXT("pause and cooldown guards")))return;
  ++R.Deny;Aim();
 }
 Key(LT,7.74f,.40f);Key(LB,7.89f);
 if(At(8.23f)){
  if(!Check(M.Recasts[0].Releases==1&&M.Casts[0]==1&&Art.Launches==1&&
     F.P->SpellCareerXP(0)==R.StartXP+20&&M.Evolution.Started==1,
     TEXT("recast still spends only its own mana and cannot pay another primary")))return;
  ++R.Controls;Aim();
 }
 Key(LT,8.34f,.37f);Key(RB,8.47f);
 if(At(8.98f)){
  if(!Check(M.Casts[1]==1&&Art.Launches==2&&Art.Voices[0].Active()&&Art.Voices[1].Active()&&
    M.Evolution.Started==2&&M.Evolution.Linked==1&&F.P->SpellCareerXP(1)==R.SecondXP+20&&
    F.Blades.Serial==R.Blade&&F.P->Equipped==R.Gun&&F.Heal<=0&&F.Pulse<=0,
    TEXT("LT and RB join the earlier spell without an extra payment or melee attack")))return;
  if(Render&&!Check(Art.Painted>0&&Pieces(F)==1,TEXT("two simultaneous voices share one collision-free section")))return;
  ++R.Controls;Shot(TEXT("Together"));
 }
 auto Reset=[&](int Id,int Pattern){
  M.Reset(F);F.ResetFX();
  F.Hit=F.Hurt=F.Cast=F.Kick=F.Shock=F.Roll=F.Aim=0;
  F.Fire=F.Swap=F.Reload=F.Energy=F.Heat=0;
  F.Ammo=F.P->Magazine();F.Mags.Add(F.P->Equipped,F.Ammo);M.Mana=M.MaxMana;
  F.P->EquipSpell(0,Id);F.P->EquipSpell(1,(Id+1)%8);
  F.P->AwardSpellXP(Id,V::XP(24)-F.P->SpellCareerXP(Id));
  F.P->SpellReset(Id);
  R.StartXP=F.P->SpellCareerXP(Id);
  if(!F.Bots.IsValidIndex(R.First+2))return false;
  Line(F,R.First,880.,95.);Aim();
  return F.P->SetVerse(Id,Pattern)&&F.P->SetEvolution(Id,1)&&!Art.Pending()&&!Art.Launches&&
    !M.Evolution.Issued&&!M.Evolution.Pending()&&!Pieces(F);
 };
 // All 16 combinations pay through FArcCombat::Cast. Use one world,
 // a few live frames, and a deliberate long update to finish the sweep.
 for(int Kind=0;Kind<16;++Kind){
  const float Time=9.80f+.68f*Kind;
  const int School=Kind/2,Pattern=Kind%2+1;
  if(At(Time)){
   if(!Check(Reset(School,Pattern),TEXT("isolated equipped spell")))return;
   const auto Stats=F.P->Spell(School);
   const float Balance=M.Mana;
   if(!Check(M.Cast(F,School)&&FMath::IsNearlyEqual(M.Mana,Balance-Stats.Cost)&&
      M.Cooldown[School]==Stats.Cooldown&&Art.Voices[School].Active()&&Art.Launches==1&&
      F.P->SpellCareerXP(School)==R.StartXP+20&&M.Casts[School]==1&&!M.Cast(F,School),
      TEXT("one native payment, school XP and cooldown for a primary verse")))return;
   if(!Check(!M.ActiveFireballs()&&!M.ActiveShards()&&!M.ActiveWolves()&&!M.StormTime&&
      !M.TideTime()&&!M.GateTime()&&!M.ActiveRoots()&&!M.SunSeconds(),
      TEXT("alternate does not launch the original effect as well")))return;
  }
  if(At(Time+.34f)){
   if(Render&&!Check(Art.Painted>0&&Pieces(F)==1,TEXT("visible verse mesh has no collision or shadow")))return;
   if(Pattern==1)Shot(FString::Printf(TEXT("Cast%02d"),School));
  }
  if(At(Time+.56f)){
   const auto Rule=Art.Voices[School].Track.Plan;
   Art.Tick(F,6.f);Art.Post(F);
   const int Valid=Art.Contacts;
   const double Spent=Art.Raw;
   if(!Check(!Art.Pending()&&Art.Retired==1&&Art.Pulses==Rule.Count()&&Valid>0&&
     Valid<=Rule.Count()*V::PerBeat&&Spent>0.&&Spent<=Rule.Total()*Rule.Cast.Power+.001&&
     M.Evolution.Started==1&&M.Evolution.Fired==1&&!M.Evolution.Linked&&M.Hits[School]>=Valid&&
     M.DamageDone[School]>0&&M.Casts[School]==1&&F.P->SpellCareerXP(School)==R.StartXP+20&&
     !Pieces(F),TEXT("all pulses confirmed, capped, linked only once and retired")))return;
   Art.Tick(F,6.f);
   if(!Check(Valid==Art.Contacts&&Spent==Art.Raw&&Art.Retired==1,
     TEXT("retirement is idempotent under a second hitch")))return;
   ++R.Forms;
  }
 }
 if(At(20.81f)){
  if(!Check(Reset(5,1)&&M.Cast(F,5),TEXT("start Moonfall behind a clear sightline")))return;
  auto* Wall=F.GetWorld()->SpawnActor<AActor>();
  if(!Check(IsValid(Wall),TEXT("spawn test cover")))return;
  R.Wall=Wall;
  auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);
  Box->SetBoxExtent(FVector(20,2900,1100));Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();Wall->SetActorLocation(FVector(475,0,190));
  Art.Tick(F,4.f);
  if(!Check(!Art.Pending()&&Art.Stops>0&&!Art.Contacts&&!Art.Raw&&!Art.Awards&&!M.Evolution.Started&&
    !M.Hits[5]&&F.P->SpellCareerXP(5)==R.StartXP+20,
    TEXT("post-cast cover denies damage, wards and evolution rewards")))return;
  ++R.Deny;
  if(!Check(Reset(5,2)&&!M.Cast(F,5)&&!M.Cooldown[5]&&!M.Casts[5]&&!Art.Launches&&
     M.Mana==M.MaxMana&&F.P->SpellCareerXP(5)==R.StartXP,
     TEXT("cover before targeting denies the cast without charging")))return;
  ++R.Deny;
  Wall->Destroy();R.Wall.Reset();
 }
 if(At(21.21f)){
  if(!Check(Reset(5,1),TEXT("prepare a moving victim")))return;
  Line(F,R.First,880.,1160.);Aim();
  if(!Check(M.Cast(F,5),TEXT("mark one visible enemy")))return;
  Art.Tick(F,.63f);
  if(!Check(Art.Voices[5].Track.Locked&&!Art.Pulses,TEXT("last warning locks before impact")))return;
  Place(F,R.First,880.,980.);
  Art.Tick(F,4.f);
  if(!Check(!Art.Pending()&&!Art.Contacts&&!Art.Awards&&!M.Hits[5]&&!M.Evolution.Started,
    TEXT("escaping the frozen warning circle avoids every hit")))return;
  ++R.Deny;
 }
 if(At(21.56f)){
  if(!Check(Reset(0,1)&&M.Cast(F,0),TEXT("start a tracked spell")))return;
  F.P->EquipSpell(0,3);
  Art.Tick(F,2.f);
  if(!Check(!Art.Pending()&&!Art.Pulses&&!Art.Raw&&Art.Retired==1,TEXT("a rebound hand cancels prior casts")))return;
  ++R.Deny;
  if(!Check(Reset(6,1)&&M.Cast(F,6),TEXT("start a new spore host")))return;
  F.Dead=true;Art.Tick(F,2.f);F.Dead=false;
  if(!Check(!Art.Pending()&&!Art.Pulses&&!Art.Raw&&Art.Retired==1,TEXT("death clears the pending bloom")))return;
  ++R.Deny;
  if(!Check(Reset(1,1),TEXT("prepare low-mana case")))return;
  M.Mana=0;
  if(!Check(!M.Cast(F,1)&&!Art.Pending()&&!M.Casts[1]&&!M.Evolution.Issued&&
     F.P->SpellCareerXP(1)==R.StartXP,TEXT("no hidden cast on insufficient mana")))return;
  ++R.Deny;
 }
 if(At(21.98f)){
  if(!Check(Reset(3,1),TEXT("prepare a windup counter")))return;
  F.Bots[R.First].Stun=0;F.Bots[R.First].Wind=.8f;F.Shield=0;
  if(!Check(M.Cast(F,3),TEXT("guard can watch a live attacker")))return;
  const auto Shield=F.Shield;
  Art.Tick(F,.34f);
  if(!Check(Art.Awards==1&&Art.Voices[3].Track.Book.Reward&&
    FMath::IsNearlyEqual(F.Shield,Shield+.05f*F.P->MaxHP(),.001f)&&F.Bots[R.First].Wind==0,
    TEXT("an actual windup hit grants one 5 percent ward")))return;
  F.Bots[R.First].Stun=0;F.Bots[R.First].Wind=.8f;
  Art.Tick(F,3.f);
  if(!Check(Art.Awards==1&&FMath::IsNearlyEqual(F.Shield,Shield+.05f*F.P->MaxHP(),.001f),
     TEXT("later windups cannot stack another reward")))return;
  ++R.Extra;
 }
 if(At(22.36f)){
  if(!Check(Reset(4,1)&&M.Cast(F,4),TEXT("cast a tether through the lane")))return;
  Place(F,R.First,676.,24.);
  const auto XStart=F.Bots[R.First].Pos.X;
  Art.Tick(F,.185f);
  if(!Check(Art.Contacts>0&&F.Bots[R.First].Pos.X>XStart+10&&F.Bots[R.First].Pos.X<XStart+75,
     TEXT("a confirmed current pulls an ordinary foe toward the fixed buoy")))return;
  ++R.Extra;
 }
 if(At(22.78f)){
  if(!Check(Reset(0,0)&&M.Cast(F,0)&&M.Hits[0]>0&&!Art.Launches&&!Art.Pending()&&
      M.Casts[0]==1&&F.P->SpellCareerXP(0)==R.StartXP+20,TEXT("restoring Original uses immediate chain lightning")))return;
  ++R.Extra;
 }
 if(At(23.12f)){
  M.Reset(F);R.Parked=F.P.Get();R.Data=Bytes(F.P.Get());
  if(!Check(!R.Data.IsEmpty(),TEXT("park campaign before training")))return;
  Room.Enter(F,true);
  if(!Check(Room.Active&&Room.Console&&!Art.Pending()&&!Pieces(F),TEXT("clear old verse visuals at the range")))return;
 }
 if(At(23.61f)){
  Room.ToggleClassLab(F);Room.Console=F.Menu=false;
  if(!Check(Room.ClassLabActive()&&Loan(F,PC)&&Room.Current.Live()&&Bytes(F.Story.Get())==R.Data,
    TEXT("loan MK 24 pattern hits moving class plates without campaign writes")))return;
  ++R.Range;
 }
 if(At(24.24f)){F.Menu=Room.Console=true;Room.ToggleClassLab(F);}
 if(At(24.63f)){
  Room.ToggleGarden(F);Room.Console=F.Menu=false;
  if(!Check(Room.GardenActive()&&Loan(F,PC)&&!Room.Current.Live()&&Bytes(F.Story.Get())==R.Data,
    TEXT("garden supports free practice without XP or scored records")))return;
  ++R.Range;
 }
 if(At(25.50f)){
  Room.Leave(F);
  if(!Check(!Room.Active&&!F.Practice&&F.P.Get()==R.Parked.Get()&&Bytes(F.P.Get())==R.Data&&
     !Art.Pending()&&!Art.Launches&&!Pieces(F)&&!Desk.Open(),TEXT("recover original save and clean transient mesh")))return;
  End(R.Controls==13&&R.Forms==16&&R.Deny==7&&R.Range==2&&R.Extra==3&&R.Views==(Images?15:0));
 }
}
#endif
