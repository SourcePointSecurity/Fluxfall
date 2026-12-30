#include "SpellEvolutionSwitch.h"
#if FLUX_SPELL_EVOLUTIONS && !UE_BUILD_SHIPPING
#include "Field.h"
#include "SpellEvolution.h"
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

// -FluxTrial -FluxSpellEvolution -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60
// Optional -NullRHI or -FluxShots. Does not read or save player profiles.
namespace SpellEvolutionTrial
{
 namespace E=SpellEvo;
 constexpr int Opening=E::Place(E::Place(E::Place(0,0,0,1),1,0,1),2,1,1);
 constexpr int Follow=E::Place(0,0,1,2);
 struct FRun
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Parked;
  TWeakObjectPtr<AActor> Wall;
  TArray<uint8> Data;
  int Checks=0,Views=0,Controls=0,Forms=0,Links=0,Mode=0,First=0,Schools=0,CourseXP=0;
  int FirstXP=0,SecondXP=0,Left=0,Right=0;
  int Weapon=0,Blade=0;
  bool Done=false;
 };
 static TArray<uint8> Bytes(UFluxSave* Save)
 {
  TArray<uint8> Image;
  if(Save)UGameplayStatics::SaveGameToMemory(Save,Image);
  return Image;
 }
 static int Pieces(AField& F)
 {
  TInlineComponentArray<UProceduralMeshComponent*> Items;
  F.GetComponents(Items);
  int Active=0;
  for(auto* Item:Items)if(Item->ComponentHasTag(TEXT("SpellEvolution"))&&Item->IsVisible()){
   if(Item->GetNumSections()!=1||!Item->GetMaterial(0)||Item->CastShadow||
      Item->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Item->GetGenerateOverlapEvents())return -1;
   ++Active;
  }
  return Active;
 }
 static void Place(AField& F,int I,double X,double Y)
 {
  auto& B=F.Bots[I];
  B.Pos=B.Prev=F.Nav.OnFloor(FVector(X,Y,0));B.Turn=180;
  B.Stun=60;B.Attack=91;B.HP=B.Max=25000;
  F.Anim(B,.016f,0);
 }
 static void Line(AField& F,int First,double Gap=125.)
 {
  for(int I=0;I<3;++I)Place(F,First+I,920.,I?I==1?-Gap:Gap:0.);
 }
 static bool TryRange(AField& F,APlayerController& PC)
 {
  if(!F.Proof.Active||!F.P||F.P==F.Story||F.Bots.IsEmpty())return false;
  auto& Save=*F.P;
  Save.EquipSpell(0,0);Save.EquipSpell(1,1);
  if(!Save.SetEvolution(0,Opening)||!Save.SetEvolution(1,0)||Save.EvolutionMK(0)<18)return false;
  F.Magic.Cooldown[0]=0;F.Magic.Mana=F.Magic.MaxMana;
  PC.SetControlRotation((Wildhunt::Body(F.Bots[0])-F.Eye->GetComponentLocation()).Rotation());
  const int XP=Save.SpellProgress(0),MK=Save.SpellMK(0);
  return F.Magic.Cast(F,0)&&F.Magic.Evolution.Fired==1&&F.Magic.Evolution.Link.Live()&&
    Save.SpellProgress(0)==XP&&Save.SpellMK(0)==MK;
 }
}

void FluxSpellEvolutionTrial(AField& F,APlayerController& PC,float Before)
{
 using namespace SpellEvolutionTrial;
 static FRun R;
 if(R.Owner.Get()!=&F||Before<=0){R=FRun{};R.Owner=&F;}
 if(R.Done)return;
 const auto* Args=FCommandLine::Get();
 auto& M=F.Magic;auto& D=M.Evolution;auto& S=D.Desk;auto& Room=F.Proof;
 const bool Render=FApp::CanEverRender()&&!FParse::Param(Args,TEXT("NullRHI"));
 const bool Images=Render&&FParse::Param(Args,TEXT("FluxShots"));
 auto End=[&](bool OK){
  if(R.Wall.IsValid())R.Wall->Destroy();
  R.Done=true;F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("SpellEvolution complete %s schools=%d forms=%d links=%d controls=%d range=%d checks=%d views=%d"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.Schools,R.Forms,R.Links,R.Controls,R.Mode,R.Checks,R.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* What){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("SpellEvolution FAIL %s t=%.3f node=%d school=%d desk=%d focus=%d code=%d base=%d leaving=%d ready=%d neutral=%d opened=%d fired=%d linked=%d hits=%d replies=%d blocked=%d payments=%d mesh=%d i=%d range=%d schools=%d"),
    What,F.Clock,F.Node,F.School,S.Id,S.Focus,S.Code,S.Base,S.Leaving,S.PadReady,S.Neutral,
    D.Started,D.Fired,D.Linked,D.Contacts,D.LinkHits,D.Blocked,D.Awards,D.Painted,R.Forms+R.Links,R.Mode,R.Schools);
   End(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Showcase&&!F.TrialFail&&!F.SaveFail&&!F.Dead&&F.P&&F.Eye&&
   F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&F.Clock<44&&
   FParse::Param(Args,TEXT("FluxTrial"))&&FParse::Param(Args,TEXT("FluxSpellEvolution"))&&
   FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
   (!F.Story||(Room.Active&&F.Story==R.Parked.Get()&&F.P!=F.Story))&&!FReel::Filming(),
   TEXT("isolated offscreen run")))return;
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
 auto Shot=[&](const TCHAR* Name){
  if(!Images)return;
  ++R.Views;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   (FString(TEXT("Evolution"))+Name+TEXT(".png")),false,false);
 };
 auto Aim=[&](){PC.SetControlRotation((Wildhunt::Body(F.Bots[R.First])-F.Eye->GetComponentLocation()).Rotation());};
 if(At(.19f)){
  auto& Save=*F.P;
  F.Ready=true;Save.CampaignSeed=F.Seed=757;Save.Level=25;Save.Wave=1;
  Save.Hero=0;Save.Spec=0;Save.QuickEnabled=false;Save.PetSlot=FieldPet::Alone;
  Save.Edges.Layout=0;
  Save.EquipSpell(0,0);Save.EquipSpell(1,1);
  for(int I=0;I<8;++I){
   Save.AwardSpellXP(I,E::MinXP(E::MaxMK));
   if(!Check(!Save.EvolutionCode(I)&&Save.EvolutionMK(I)>=18,TEXT("eight independent base spells")))return;
  }
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
  F.Tune[6]=1.f;F.OutputCab.Applied.Flash=100;
  F.Aim=F.Fire=F.Reload=F.Kick=F.Swap=0;
  R.First=F.Bots.Num();
  for(int Type:{0,7,15})F.AddBot(Type);
  if(!Check(F.Bots.Num()==R.First+3&&F.Bots[R.First].Type==0&&F.Bots[R.First+1].Type==7&&
    F.Bots[R.First+2].Type==15,TEXT("three campaign target types")))return;
  for(int I=0;I<R.First;++I)Place(F,I,1890.,1100.+I*128.);
  Line(F,R.First);Aim();
  R.Left=Save.SpellPoints(0);R.Right=Save.SpellPoints(1);
  R.Weapon=Save.Equipped;R.Blade=F.Blades.Serial;
  if(!Check(!D.Pay(F,0,12,FVector::ForwardVector).Ticket.Fresh(),TEXT("old profile has no hidden effect")))return;
 }
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 const auto LT=EKeys::Gamepad_LeftTrigger,LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
 const auto Down=EKeys::Gamepad_DPad_Down;
 Key(EKeys::G,.43f);
 if(At(.60f)){
  if(!Check(F.Menu&&F.Tree&&F.Node==60&&!S.Open()&&F.School==0,TEXT("open first equipped book")))return;
  Shot(TEXT("Book"));
 }
 if(F.Clock<1.10f)PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightY,
  F.Clock>=.71f&&F.Clock<.89f?-.97f:0.f,F.Clock-Before,1,FPlatformTime::Cycles64()));
 if(At(1.f)){
  if(!Check(S.Id==0&&S.Focus==0&&S.CanEdit()&&S.Left()==7&&!F.Reel.Active,TEXT("right stick down opens draft")))return;
  ++R.Controls;Shot(TEXT("Forms"));
 }
 Key(A,1.09f);Key(Down,1.26f);Key(A,1.43f);
 Key(Down,1.60f);Key(EKeys::Gamepad_DPad_Right,1.77f);Key(A,1.94f);
 if(At(2.08f)){
  if(!Check(S.Focus==5&&S.Code==Opening&&S.Left()==4&&S.Dirty()&&!F.P->EvolutionCode(0)&&
    !D.Pay(F,0,22,FVector::ForwardVector).Ticket.Fresh(),TEXT("three rows in a noncombat draft")))return;
  ++R.Controls;Shot(TEXT("Link"));
 }
 Key(Y,2.18f);Key(X,2.37f);
 if(At(2.51f)){
  if(!Check(S.Dirty()&&S.Code==E::Refund(Opening,5)&&S.Base==Opening&&F.P->EvolutionCode(0)==Opening&&
    F.P->SpellPoints(0)==R.Left,TEXT("apply then refund in draft only")))return;
  ++R.Controls;
 }
 Key(EKeys::Gamepad_LeftThumbstick,2.61f);Key(RB,2.80f);
 if(At(2.95f)){
  if(!Check(!S.Code&&S.Confirm()&&S.Leaving==1&&F.P->EvolutionCode(0)==Opening,
      TEXT("switch after L3 requires confirmation")))return;
  Shot(TEXT("Discard"));
 }
 Key(B,3.03f);
 if(At(3.18f)&&!Check(S.Open()&&!S.Confirm()&&S.Dirty()&&!S.Code,TEXT("cancel keeps editing")))return;
 Key(RB,3.26f);Key(A,3.46f);
 if(At(3.60f)){
  if(!Check(S.Id==1&&!S.Dirty()&&!S.Code&&F.P->EvolutionCode(0)==Opening,TEXT("discard keeps applied spell")))return;
  ++R.Controls;
 }
 Click(E::Learn,3.69f,true);Click(E::Learn,3.84f);Click(E::Tile(1),3.99f,true);
 if(At(4.10f)&&!Check(S.Code==2&&S.Focus==1&&!F.P->EvolutionCode(1),TEXT("selection previews alternate without spending")))return;
 Click(E::Learn,4.18f);Click(E::Apply,4.33f,true);
 if(At(4.46f)){
  if(!Check(S.Base==Follow&&S.Code==Follow&&F.P->EvolutionCode(1)==Follow&&F.P->SpellPoints(1)==R.Right&&
    F.P->SpellPoints(0)==R.Left,TEXT("wide click switches preserving rank without base tree changes")))return;
  ++R.Controls;
 }
 Click(E::Exit,4.55f);Click(E::Entry,4.72f,true);Click(E::Tab(7),4.91f);
 if(At(5.04f)){
  if(!Check(S.Id==7&&!S.Dirty()&&!S.Code&&F.Node==60,TEXT("mouse reopen and school tabs")))return;
  ++R.Controls;
 }
 Key(EKeys::Escape,5.13f);Key(EKeys::L,5.32f);Key(EKeys::Right,5.51f);Key(EKeys::Enter,5.70f);
 if(At(5.84f)){
  if(!Check(S.Id==7&&S.Dirty()&&S.Code==4&&!F.P->EvolutionCode(7),TEXT("keyboard draft")))return;
  ++R.Controls;
 }
 Key(EKeys::R,5.92f);Key(EKeys::E,6.11f);Key(EKeys::Escape,6.30f);
 if(At(6.44f)&&!Check(!S.Open()&&F.Tree&&F.School==0&&!F.P->EvolutionCode(7),TEXT("keyboard refund wrap and exit")))return;
 Key(EKeys::G,6.52f);
 if(At(6.69f)){
  if(!Check(!F.Menu&&!F.Tree&&!S.Open()&&F.P->Equipped==R.Weapon&&F.Blades.Serial==R.Blade&&
    F.Heal<=0&&F.Pulse<=0&&!M.Casts[0]&&!M.Casts[1]&&!D.Fired,TEXT("no combat input leaked")))return;
  ++R.Controls;
  R.FirstXP=F.P->SpellProgress(0);R.SecondXP=F.P->SpellProgress(1);
  M.Mana=M.MaxMana;Line(F,R.First);Aim();
 }
 Key(LT,6.84f,.39f);Key(LB,6.98f);
 if(At(7.44f)){
  if(!Check(M.Casts[0]==1&&M.Hits[0]>0&&!M.Casts[1]&&D.Started==1&&D.Fired==1&&
    D.Contacts>0&&D.Link.Live()&&!D.Linked&&!D.Cue(F).IsEmpty()&&F.P->SpellProgress(0)==R.FirstXP+20,
    TEXT("LT + LB, one paid lightning opens one ring")))return;
  const auto Left=D.Link.Left;
  F.Menu=true;D.Tick(F,6.f);F.Menu=false;
  if(!Check(D.Link.Left==Left&&!M.Cast(F,0),TEXT("menu freezes ring and cooldown rejects duplicate")))return;
  ++R.Controls;Aim();
 }
 if(At(7.61f)){
  if(Render&&!Check(D.Painted>0&&Pieces(F)==1,TEXT("one rendered noncolliding ring")))return;
  Shot(TEXT("Ring"));
 }
 Key(LT,7.76f,.39f);Key(RB,7.90f);
 if(At(8.51f)){
  if(!Check(M.Casts[1]==1&&M.Hits[1]>0&&D.Fired==2&&!D.Link.Live()&&D.Linked==1&&
   F.P->SpellProgress(1)==R.SecondXP+20&&F.P->Equipped==R.Weapon&&F.Blades.Serial==R.Blade&&
   F.Heal<=0&&F.Pulse<=0,TEXT("LT + RB, paid fireball answers exactly once")))return;
  ++R.Controls;Shot(TEXT("Reply"));
 }
 if(At(9.50f)){
  if(!Check(D.Started==2&&D.Linked==1&&D.LinkHits>0&&D.DamageDone>0&&!D.Pending()&&!D.Awards&&
    !Pieces(F)&&F.P->SpellProgress(0)==R.FirstXP+20&&F.P->SpellProgress(1)==R.SecondXP+20,
    TEXT("paid effects and delayed burns give no extra casts, links, XP or rewards")))return;
  D.Cancel();R.Schools=2;
 }
 // Exercise all 24 sweeps against real campaign actors with independent
 // attack tickets. The paid-cast path above verifies input and billing.
 for(int Kind=0;Kind<24;++Kind){
  const float T=9.69f+Kind*.315f;
  if(!At(T))continue;
  const bool Answer=Kind>=16;
  const int Id=Answer?Kind-16:Kind/2,Other=(Id+1)%8;
  F.P->EquipSpell(0,Id);F.P->EquipSpell(1,Other);
  D.Cancel();
  const int Path=Answer?Opening:E::Place(0,0,Kind%2,2);
  if(!Check(F.P->SetEvolution(Id,Path)&&F.P->SetEvolution(Other,0),TEXT("equip chosen pattern")))return;
  Line(F,R.First,Answer?229.:124.);Aim();
  const auto Center=Wildhunt::Body(F.Bots[R.First]);
  const TWeakObjectPtr<AActor> Source=F.Bots[R.First].Actor;
  const auto Prior=D.Fired,Count=D.Contacts,Last=D.Linked,Replies=D.LinkHits,Rewards=D.Awards;
  auto Earlier=D.Pay(F,Other,35,FVector::ForwardVector);
  auto Seed=D.Pay(F,Id,35,FVector::ForwardVector);
  D.Touch(F,Seed,Source,Center);D.Touch(F,Seed,Source,Center);
  D.Touch(F,Earlier,Source,Center);
  if(!Check(!Seed.Ticket.Fresh()&&D.Fired==Prior+1&&D.Link.Live()==Answer&&D.Linked==Last&&
    D.Pending()&&D.Passes[0].Action.Move.Form()==(Answer?Id*2:Kind),
    TEXT("single-use ticket, no reply by an in-flight spell")))return;
  if(Answer){
   auto Reply=D.Pay(F,Other,35,FVector::ForwardVector);
   D.Touch(F,Reply,Source,Center);
   if(!Check(!D.Link.Live()&&D.Linked==Last+1&&D.Passes.Num()==2&&
     D.Passes[1].Action.Move.Form()==Kind,TEXT("base spell can complete the matching linked move")))return;
   ++R.Links;
  }else ++R.Forms;
  D.Tick(F,1.35f);
  const auto After=D.Contacts;
  if(!Check(After>Count&&After-Count<=(Answer?7:4)&&!D.Pending()&&D.Awards==Rewards&&
     (Answer?D.LinkHits>Replies&&D.LinkHits-Replies<=3:D.LinkHits==Replies),
     TEXT("area hits unique live enemies once, including link-specific geometry")))return;
  D.Tick(F,5.f);
  if(!Check(After==D.Contacts&&D.Awards==Rewards,TEXT("retirement never repeats a hit")))return;
 }
 if(At(17.35f)){
  // A real visibility blocker placed after impact must stop the sweep
  // and prevent a conditional cooldown refund.
  F.P->EquipSpell(0,0);F.P->EquipSpell(1,1);
  D.Cancel();Line(F,R.First,81.);Aim();
  const auto Solo=E::Place(Opening,2,0,3);
  if(!Check(F.P->SetEvolution(0,Solo)&&F.P->SetEvolution(1,0),TEXT("equip ground loop")))return;
  const int Paid=D.Awards,Visits=D.Contacts,Blocked=D.Blocked;
  const auto Center=Wildhunt::Body(F.Bots[R.First]);
  const TWeakObjectPtr<AActor> Source=F.Bots[R.First].Actor;
  M.Cooldown[0]=5.f;
  auto Seed=D.Pay(F,0,40,FVector::ForwardVector);
  D.Touch(F,Seed,Source,Center);
  auto* Wall=F.GetWorld()->SpawnActor<AActor>();
  if(!Check(IsValid(Wall),TEXT("spawn real cover")))return;
  R.Wall=Wall;
  auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);
  Box->SetBoxExtent(FVector(20,900,600));Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();Wall->SetActorLocation(FVector(475,0,190));
  D.Tick(F,1.f);
  if(!Check(!D.Pending()&&D.Blocked>Blocked&&D.Contacts==Visits&&D.Awards==Paid&&M.Cooldown[0]==5.f,
    TEXT("post-impact cover denies damage and conditional refund")))return;
  Wall->Destroy();R.Wall.Reset();
 }
 if(At(17.66f)){
  const int Paid=D.Awards,Visits=D.Contacts;
  M.Cooldown[0]=5.f;
  auto Hit=[&](){
   auto Seed=D.Pay(F,0,40,FVector::ForwardVector);
   D.Touch(F,Seed,F.Bots[R.First].Actor,Wildhunt::Body(F.Bots[R.First]));
  };
  Hit();D.Tick(F,.83f);D.Tick(F,.83f);
  if(!Check(D.Awards==Paid+1&&D.Contacts>=Visits+2&&FMath::IsNearlyEqual(M.Cooldown[0],3.9f),
    TEXT("rank three Ground loop grants exactly 1.1 s once")))return;
  Hit();F.P->SetEvolution(0,1);D.Tick(F,.83f);
  if(!Check(D.Awards==Paid+1&&!D.Pending()&&!D.Issued,TEXT("respec cancels pending rewards")))return;
  F.P->SetEvolution(0,Opening);Hit();
  F.Dead=true;D.Tick(F,.5f);F.Dead=false;
  if(!Check(!D.Link.Live()&&!D.Pending()&&!D.Issued&&!Pieces(F),TEXT("death cancels all marks")))return;
 }
 // The other six schools use delayed primary hits. Exercise a real paid
 // cast for each, including a summon, a gun-launched disc and an ADS beam.
 // Reuse the same arena and three enemies. No repeated sector reloads.
 for(int Id=2;Id<8;++Id){
  const float T=18.f+(Id-2)*2.8f;
  if(F.Clock<T||Before>T+2.79f)continue;
  if(At(T)){
   M.Reset(F);F.ResetFX();
   F.Hit=F.Hurt=F.Cast=F.Kick=F.Shock=F.Roll=F.Aim=0;
   F.Fire=F.Swap=F.Reload=F.Energy=F.Heat=0;
   F.Ammo=F.P->Magazine();F.Mags.Add(F.P->Equipped,F.Ammo);
   M.Mana=M.MaxMana;
   F.P->EquipSpell(0,Id);F.P->EquipSpell(1,0);
   F.P->SpellReset(Id);
   R.CourseXP=F.P->SpellProgress(Id);
   if(!Check(F.P->SetEvolution(Id,Opening)&&F.P->SetEvolution(0,0)&&
      !D.Pending()&&!D.Link.Live()&&!D.Issued,TEXT("fresh school with no old tickets")))return;
   const double Front=Id==3?825.:Id==6?640.:Id==5?715.:860.;
   for(int J=0;J<3;++J)Place(F,R.First+J,Front,J?J==1?-147.:147.:0.);
  }
  if(F.Clock<T+2.5f){
   auto Spot=Wildhunt::Body(F.Bots[R.First]);
   if(Id==2||Id==4||Id==6)Spot.Z-=44.;
   PC.SetControlRotation((Spot-F.Eye->GetComponentLocation()).Rotation());
  }
  Key(EKeys::One,T+.18f);
  if(At(T+.44f)&&!Check(M.Casts[Id]==1&&F.P->SpellProgress(Id)==R.CourseXP+20&&M.Cooldown[Id]>0,
   TEXT("one paid invocation, one XP grant")))return;
  if(Id==5&&(At(T+.64f)||At(T+1.31f)))F.Shoot();
  if(Id==7){
   const bool Hold=F.Clock>T+.37f&&F.Clock<T+1.48f;
   PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftTriggerAxis,Hold?.86f:0.f,
    F.Clock-Before,1,FPlatformTime::Cycles64()));
  }
  if(Id==6&&At(T+1.04f))Shot(TEXT("Thorns"));
  if(Id==7&&At(T+1.93f))Shot(TEXT("Sun"));
  if(At(T+2.68f)){
   if(!Check(M.Hits[Id]>0&&M.Casts[Id]==1&&D.Started==1&&D.Fired==1&&D.Contacts>0&&
     !D.Linked&&D.Link.Live()&&D.Link.Plan.School==Id&&!D.Awards&&
     (Id!=7||M.Beams>0)&&F.P->SpellProgress(Id)==R.CourseXP+20,
     TEXT("every paid primary propagates a single opening through its own hit logic")))return;
   ++R.Schools;
  }
 }
 if(At(34.96f)){
  M.Reset(F);
  R.Parked=F.P.Get();R.Data=Bytes(F.P.Get());
  if(!Check(!R.Data.IsEmpty(),TEXT("park original campaign")))return;
  Room.Enter(F,true);
  if(!Check(Room.Active&&Room.Console&&!D.Fired&&!D.Pending()&&!D.Link.Live()&&
    !D.Pay(F,0,40,FVector::ForwardVector).Ticket.Fresh(),TEXT("range desk inactive without spending")))return;
 }
 if(At(35.40f)){
  Room.ToggleClassLab(F);Room.Console=F.Menu=false;
  if(!Check(Room.ClassLabActive()&&TryRange(F,PC)&&Room.Current.Live(),TEXT("Class Lab loan can cast trained spell")))return;
 }
 if(At(36.48f)){
  if(!Check(D.Contacts>0&&!D.Pending()&&D.Link.Live()&&Room.Current.Live()&&Bytes(F.Story.Get())==R.Data,
   TEXT("Class Lab spell hits without campaign writes")))return;
  ++R.Mode;F.Menu=Room.Console=true;Room.ToggleClassLab(F);
 }
 if(At(36.88f)){
  Room.ToggleGarden(F);Room.Console=F.Menu=false;
  if(!Check(Room.GardenActive()&&TryRange(F,PC)&&!Room.Current.Live(),TEXT("Garden loan can cast trained spell")))return;
 }
 if(At(38.06f)){
  if(!Check(D.Contacts>0&&D.Link.Live()&&!D.Pending()&&!Room.Current.Live()&&Bytes(F.Story.Get())==R.Data,
   TEXT("unscored garden spell hits without campaign writes")))return;
  ++R.Mode;Room.Leave(F);
  if(!Check(!Room.Active&&!F.Practice&&F.P.Get()==R.Parked.Get()&&Bytes(F.P.Get())==R.Data&&
   !D.Pending()&&!D.Link.Live()&&!D.Issued&&!Pieces(F),TEXT("restore profile, timers and all visuals")))return;
  End(R.Schools==8&&R.Forms==16&&R.Links==8&&R.Controls==10&&R.Mode==2&&R.Views==(Images?8:0));
 }
}
#endif
