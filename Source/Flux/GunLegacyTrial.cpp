#include "GunLegacySwitch.h"
#if FLUX_GUN_LEGACY && !UE_BUILD_SHIPPING
#include "Field.h"
#include "GunLegacy.h"
#include "ShotCredit.h"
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

// -FluxTrial -FluxGunLegacy -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60
// Optional -NullRHI or -FluxShots. Only transient fixtures and memory archives.
namespace GunLegacyTrial
{
 namespace L=GunLegacy;
 struct FRun
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Parked;
  TWeakObjectPtr<AActor> Wall;
  TArray<uint8> Data;
  int Checks=0,Views=0,Controls=0,Forms=0,Schools=0,Mode=0,First=0,Denied=0;
  int BeatForms=0,BeatBlocks=0,PadBeats=0,BeatViews=0;
  int Weapon=0,Arts=0,Blade=0,Ammo=0,XP=0;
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
  for(auto* Item:Items)if(Item->ComponentHasTag(TEXT("GunLegacy"))&&Item->IsVisible()){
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
 static void Line(AField& F,int First)
 {
  for(int I=0;I<3;++I)Place(F,First+I,920.,I?I==1?-232.:232.:0.);
 }
 // Feed a single ordinary trigger through the real weapon credit,
 // hostility, loss, and placement handlers. Tests below also hold RT
 // in real play and use Shoot in both range contexts.
 static bool Strike(AField& F,int Who,bool Sight=false,float Damage=4.f)
 {
  if(!F.P||!F.Bots.IsValidIndex(Who))return false;
  const int Id=F.P->Equipped;
  const auto Shot=FFluxShotCredit::Capture(F);
  FFluxShotCredit Credit;
  const float Mult=Credit.Multiplier(F,F.Bots[Who],Id,false,Sight?1.f:0.f,920.f,
                                      F.Ammo,Shot.S,&Shot,false);
  if(Mult<=0||!Credit.LegacyUsed||!Shot.LegacySerial)return false;
  F.Damage(Who,Damage*Mult,false,Id);
  return true;
 }
 static bool Kit(AField& F,int Code)
 {
  auto& D=F.GunTrack;
  D.Tick(F,12.f);
  if(!F.P->SetLegacy(F.P->Equipped,Code)||!D.Sync(F))return false;
  return D.Chain.Charge()&&!D.Chain.Armed()&&!D.Burst.Active()&&D.Chain.Kit.Code==Code;
 }
 static bool Range(AField& F,APlayerController& PC,bool Loan)
 {
  if(!F.Proof.Active||!F.P||F.P==F.Story||F.Bots.IsEmpty()||F.P->Bench.Loan!=Loan)return false;
  auto& D=F.GunTrack;
  auto& Save=*F.P;
  const int Id=Save.Equipped;
  if(Id!=0||Save.LegacyMK(Id)!=(Loan?80:8)||Save.SetLegacy(Id,15)!=Loan)return false;
  const auto XP=Save.GunXP;
  if(!Kit(F,Loan?9:1))return false;
  F.Ammo=F.P->Magazine()-4;
  auto Fire=[&](float Zoom){
   F.Aim=Zoom;
   PC.SetControlRotation((Wildhunt::Body(F.Bots[0])-F.Eye->GetComponentLocation()).Rotation());
   F.Shoot();
  };
  Fire(0);
  if(!D.Chain.Armed()||D.Primes!=1||D.Starts||D.Payments)return false;
  Fire(1);
  return D.Starts==1&&D.Payments==1&&D.Chain.Braced>0&&D.Recoil(F)<1.f&&
    D.Beat.Timing()==Loan&&D.Beats==int(Loan)&&!D.Perfects&&
    Save.GunXP==XP&&F.Ammo==(Loan?Save.Magazine():Save.Magazine()-6)&&F.Proof.Current.Live();
 }
}

void FluxGunLegacyTrial(AField& F,APlayerController& PC,float Before)
{
 using namespace GunLegacyTrial;
 static FRun R;
 if(R.Owner.Get()!=&F||Before<=0){R=FRun{};R.Owner=&F;}
 if(R.Done)return;
 auto& D=F.GunTrack;auto& S=D.Desk;auto& Room=F.Proof;auto& M=F.Magic;
 const auto* Args=FCommandLine::Get();
 const bool Render=FApp::CanEverRender()&&!FParse::Param(Args,TEXT("NullRHI"));
 const bool Images=Render&&FParse::Param(Args,TEXT("FluxShots"));
 auto End=[&](bool OK){
  if(R.Wall.IsValid())R.Wall->Destroy();
  R.Done=true;F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("GunLegacy complete %s controls=%d forms=%d schools=%d denied=%d range=%d checks=%d views=%d"),
    F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.Controls,R.Forms,R.Schools,R.Denied,R.Mode,R.Checks,R.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* What){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("FinalBeat FAIL %s phase=%d reason=%d left=%.3f released=%d shots=%u ticket=%u offers=%d wins=%d returned=%d echo=%.2f builds=%d pad=%d"),
    What,int(D.Beat.Phase),int(D.Beat.Reason),D.Beat.Left,D.Beat.Released,D.Issued,D.Beat.Ticket,
    D.Beats,D.Perfects,D.Returned,D.EchoDamage,R.BeatForms,R.PadBeats);
   UE_LOG(LogTemp,Error,TEXT("GunLegacy FAIL %s t=%.3f node=%d desk=%d row=%d preview=%d draft=%d base=%d ask=%d ready=%d neutral=%d gun=%d code=%d issued=%u fence=%u armed=%d wait=%.2f cd=%.2f braces=%.2f primes=%d starts=%d contacts=%d hits=%d paid=%d denied=%d mesh=%d forms=%d schools=%d range=%d"),
    What,F.Clock,F.Node,S.Id,S.RowIndex,S.Preview(),S.Draft,S.Base,S.Ask,S.ReadyPad,S.Neutral,
    D.Gun,D.Chain.Kit.Code,D.Issued,D.Chain.Fence,D.Chain.Armed(),D.Chain.Wait,D.Chain.Rest,D.Chain.Braced,
    D.Primes,D.Starts,D.Contacts,D.Hits,D.Payments,D.Denied,D.Segments,R.Forms,R.Schools,R.Mode);
   End(false);
  }
  return OK;
 };
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Showcase&&!F.TrialFail&&!F.SaveFail&&!F.Dead&&F.P&&F.Eye&&
   F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->SaveRevision()&&F.Clock<31&&
   FParse::Param(Args,TEXT("FluxTrial"))&&FParse::Param(Args,TEXT("FluxGunLegacy"))&&
   FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
   (!F.Story||(Room.Active&&F.Story==R.Parked.Get()&&F.P!=F.Story))&&!FReel::Filming(),
   TEXT("isolated offscreen run")))return;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 auto Key=[&](FKey Button,float T,float Duration=.067f){
  if(At(T)||At(T+Duration))PC.InputKey(FInputKeyEventArgs(nullptr,Device,Button,
   At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Axis=[&](FKey Button,float Value){
  PC.InputKey(FInputKeyEventArgs(nullptr,Device,Button,Value,F.Clock-Before,1,FPlatformTime::Cycles64()));
 };
 auto Click=[&](const L::FBox2& Region,float T,bool Wide=false){
  if(!At(T))return;
  F.Pointer.Synthetic=true;F.Pointer.Inject=true;
  F.Pointer.Width=Wide?1920:1280;F.Pointer.Height=720;
  F.Pointer.Px=Region.X+Region.W*.5f+(Wide?320.f:0.f);F.Pointer.Py=Region.Y+Region.H*.5f;
 };
 auto Picture=[&](const TCHAR* Name){
  if(!Images)return;
  ++R.Views;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   (FString(TEXT("Legacy"))+Name+TEXT(".png")),false,false);
 };
 auto BeatPicture=[&](const TCHAR* Name){
  if(!Images)return;
  ++R.BeatViews;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
   (FString(TEXT("LegacyBeat"))+Name+TEXT(".png")),false,false);
 };
 auto Aim=[&](){PC.SetControlRotation((Wildhunt::Body(F.Bots[R.First])-F.Eye->GetComponentLocation()).Rotation());};
 if(At(.19f)){
  auto& Save=*F.P;
  F.Ready=true;Save.CampaignSeed=F.Seed=757;Save.Level=25;Save.Wave=1;Save.Equipped=0;
  Save.Hero=0;Save.Spec=0;Save.QuickEnabled=false;Save.PetSlot=FieldPet::Alone;
  Save.Edges.Layout=0;Save.GunXP[0]=L::FloorXP(80);
  Save.EquipSpell(0,0);Save.EquipSpell(1,1);
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Node=0;
  F.Tune[6]=1.f;F.OutputCab.Applied.Flash=100;
  F.Aim=F.Fire=F.Reload=F.Kick=F.Swap=0;
  R.First=F.Bots.Num();
  for(int Type:{0,7,15})F.AddBot(Type);
  if(!Check(F.Bots.Num()==R.First+3&&F.Bots[R.First].Type==0&&F.Bots[R.First+1].Type==7&&
    F.Bots[R.First+2].Type==15,TEXT("three campaign target types")))return;
  for(int I=0;I<R.First;++I)Place(F,I,1890.,1100.+I*128.);
  Line(F,R.First);Aim();
  R.Arts=Save.ArtPoints(0);R.Weapon=Save.Equipped;R.Blade=F.Blades.Serial;
  R.Ammo=F.Ammo=Save.Magazine();R.XP=Save.GunXP[0];
  const auto Shot=FFluxShotCredit::Capture(F);
  if(!Check(!Save.LegacyCode(0)&&!Shot.LegacySerial&&!D.Issued&&D.Recoil(F)==1.f&&D.ReloadStep(F)==1.f,
    TEXT("old gun carries no hidden effect")))return;
 }
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 const auto L3=EKeys::Gamepad_LeftThumbstick,RB=EKeys::Gamepad_RightShoulder;
 const auto Right=EKeys::Gamepad_DPad_Right,Down=EKeys::Gamepad_DPad_Down;
 Key(EKeys::Gamepad_DPad_Up,.43f);
 Key(L3,.64f);Key(L3,.84f);Key(L3,1.04f);
 if(At(1.20f)){
  if(!Check(F.Menu&&F.Tree&&F.Node==45&&!S.Open(),TEXT("Weapon Arts by controller")))return;
  ++R.Controls;Picture(TEXT("Arts"));
 }
 if(F.Clock<1.75f)Axis(EKeys::Gamepad_RightY,F.Clock>=1.29f&&F.Clock<1.48f?-.97f:0.f);
 if(At(1.60f)){
  if(!Check(S.Id==0&&S.MK==80&&S.Stageable()&&S.Preview()==1&&!S.Base&&!S.Draft&&
     !F.Reel.Active&&F.Node==45,TEXT("right stick opens preview only")))return;
  ++R.Controls;Picture(TEXT("Handling"));
 }
 Key(A,1.69f);
 if(At(1.86f)){
  if(!Check(S.Dirty()&&S.Draft==1&&!S.Base&&!F.P->LegacyCode(0)&&
     !FFluxShotCredit::Capture(F).LegacySerial,TEXT("staged preview keeps stock gun")))return;
  ++R.Controls;
 }
 Key(Y,1.94f);Key(RB,2.16f);Key(Down,2.36f);Key(Right,2.54f);Key(Down,2.72f);Key(Right,2.90f);
 if(At(3.05f)){
  if(!Check(S.Open()&&S.Preview()==14&&S.RowIndex==2&&S.Base==1&&S.Draft==1&&!S.Dirty()&&
    F.P->LegacyCode(0)==1,TEXT("apply then preview a different opener and finish")))return;
  ++R.Controls;Picture(TEXT("Impact"));
 }
 Key(A,3.14f);Key(B,3.34f);
 if(At(3.50f)){
  if(!Check(S.Ask&&S.Dirty()&&S.Draft==14&&F.P->LegacyCode(0)==1,TEXT("exit protects the staged draft")))return;
  Picture(TEXT("Discard"));
 }
 Key(B,3.56f);Key(B,3.78f);Key(A,3.98f);
 if(At(4.13f)){
  if(!Check(!S.Open()&&F.Menu&&F.Node==45&&F.P->LegacyCode(0)==1,TEXT("keep then discard preserves active path")))return;
  ++R.Controls;
 }
 Key(EKeys::L,4.21f);
 Click(L::PathCard(2),4.42f,true);Click(L::ChoiceCard(0,1),4.61f);Click(L::ChoiceCard(1,1),4.80f,true);
 Click(L::Select,4.99f);
 if(At(5.12f)){
  if(!Check(S.Base==1&&S.Draft==15&&S.Preview()==15&&S.Dirty()&&F.P->LegacyCode(0)==1,
   TEXT("pointer draft on 16:9 and letterboxed canvases")))return;
  ++R.Controls;Picture(TEXT("Magic"));
 }
 Click(L::Apply,5.18f,true);Key(X,5.34f);Key(Y,5.51f);
 if(At(5.65f)){
  if(!Check(!S.Dirty()&&!S.Base&&!F.P->LegacyCode(0),TEXT("stage and apply original gun")))return;
  ++R.Controls;
 }
 Click(L::Exit,5.72f);Click(L::Badge,5.92f,true);
 Key(EKeys::E,6.12f);Key(EKeys::Q,6.29f);Key(EKeys::Enter,6.46f);
 if(At(6.60f)){
  if(!Check(S.Open()&&S.Draft==1&&S.Dirty()&&!F.P->LegacyCode(0)&&S.Neutral,TEXT("keyboard and pointer reopen")))return;
  TGuardValue<bool> Lost(F.Rejoin.BlockPad,true);
  if(!Check(D.Input(F,PC,true)&&!S.ReadyPad&&S.Dirty()&&!F.P->LegacyCode(0),
    TEXT("controller interruption cannot apply a draft")))return;
  ++R.Controls;
 }
 Key(A,6.69f);Key(Y,6.69f);
 if(At(6.84f)&&!Check(S.Dirty()&&!F.P->LegacyCode(0),TEXT("simultaneous stage and apply suppressed")))return;
 Key(EKeys::F,6.92f);Key(EKeys::Escape,7.14f);Key(B,7.33f);Key(B,7.52f);
 if(At(7.70f)){
  if(!Check(!S.Open()&&!F.Menu&&!F.Tree&&F.P->LegacyCode(0)==1&&F.P->Equipped==R.Weapon&&
     F.P->GunXP[0]==R.XP&&F.P->ArtPoints(0)==R.Arts&&F.Ammo==R.Ammo&&F.Blades.Serial==R.Blade&&
     !M.Casts[0]&&!M.Casts[1]&&F.Heal<=0&&F.Pulse<=0&&!D.Starts&&!D.Issued,
     TEXT("no menu leak into gameplay or skill purchases")))return;
  ++R.Controls;Line(F,R.First);Aim();
 }
 if(F.Clock>=7.72f&&F.Clock<9.24f){
  Aim();
  const bool Early=F.Clock>7.91f&&F.Clock<8.09f;
  const bool Late=F.Clock>8.69f&&F.Clock<8.87f;
  Axis(EKeys::Gamepad_RightTriggerAxis,Early||Late?.91f:0.f);
  Axis(EKeys::Gamepad_LeftTriggerAxis,F.Clock>8.26f&&F.Clock<9.01f?.93f:0.f);
 }
 if(At(8.19f)){
  if(!Check(D.Chain.Armed()&&!D.Chain.Sight&&D.Primes==1&&!D.Starts&&!D.Payments&&F.Ammo<R.Ammo&&
    D.Mark.Actor.IsValid()&&(!Render||(D.Segments>0&&Pieces(F)==1)),TEXT("hip fire and a single visible stance marker")))return;
  Picture(TEXT("Mark"));
 }
 if(At(9.04f)){
  if(!Check(D.Starts==1&&D.Payments==1&&D.Chain.Braced>0&&D.Recoil(F)<.70f&&!D.Chain.Armed()&&D.Reloads==0,
    TEXT("ADS confirms handling with one recoil benefit")))return;
  ++R.Controls;Picture(TEXT("Brace"));
 }
 Key(X,9.19f);
 if(At(9.36f)){
  if(!Check(F.Reload>0&&D.Reloads==1&&D.Pace>1.50f&&D.ReloadStep(F)>1.50f&&D.Chain.Reload()==1.f,
    TEXT("one fast reload is paid to the original animation")))return;
 }
 if(At(10.23f)){
  if(!Check(F.Reload<=0&&D.Pace==1.f&&F.Ammo==F.P->Magazine()&&D.Reloads==1&&D.Chain.Braced>0,
    TEXT("reload, count and animation clock finish together")))return;
  ++R.Controls;
 }
 // Accelerate only the per-gun clocks between isolated combinations.
 // Contact, targeting, release, rewards and HUD use their normal methods.
 for(int I=0;I<12;++I){
  const float Time=10.48f+I*.50f;
  if(!At(Time))continue;
  const int Code=1+I%3+4*(I/3);
  Line(F,R.First);Aim();
  F.Ammo=F.P->Magazine()-12;F.Mags.Add(0,F.Ammo);
  F.Aim=F.Reload=F.Fire=F.Hit=F.Hurt=F.Shock=0;
  if(!Check(Kit(F,Code),TEXT("live gun retains the selected route")))return;
  const auto Rule=D.Chain.Kit;
  const bool Rain=Rule.Path()==L::EPath::Rainmaker,Handling=Rule.Path()==L::EPath::Switchback;
  const int Prior=D.Payments,Starts=D.Starts,Hits=D.Hits,Primes=D.Primes,Count=F.Ammo;
  const float Delivered=D.Delivered;
  const auto Origin=F.GetActorLocation();
  if(Rain){
   M.Cooldown[0]=0;M.Mana=M.MaxMana;
   const auto Old=M.Casts[0];
   if(Rule.Alt()&&!Check(Strike(F,R.First)&&D.Chain.Armed()&&!D.Chain.Sight,TEXT("gun-first spell window")))return;
   if(!Check(M.Cast(F,0)&&!M.Cast(F,0)&&M.Casts[0]==Old+1&&M.Cooldown[0]>1.15f,
    TEXT("exactly one paid spell cast")))return;
   if(!Rule.Alt()&&!Check(D.Chain.Armed()&&D.Chain.ElementId==0&&Strike(F,R.First),
    TEXT("spell-first weapon confirmation")))return;
   M.Mana=40.f;M.Cooldown[0]=5.f;
  }else{
   if(!Check(Strike(F,R.First)&&D.Chain.Armed()&&!D.Chain.Sight,TEXT("first weapon mark")))return;
   const auto Left=D.Chain.Left;
   D.Tick(F,0.f);
   {
    TGuardValue<bool> Pause(F.Menu,true);
    D.Tick(F,7.f);
   }
   if(!Check(D.Chain.Left==Left&&D.Chain.Armed()&&D.Starts==Starts,TEXT("zero motion and menus freeze the mark")))return;
   if(Handling){
    if(!Check(Strike(F,R.First)&&D.Starts==Starts,TEXT("no stance or distance change")))return;
    if(Rule.Alt())F.SetActorLocation(Origin+FVector(226.,0.,0.),false,nullptr,ETeleportType::TeleportPhysics);
    const bool Moved=Strike(F,R.First,!Rule.Alt());
    if(Rule.Alt())F.SetActorLocation(Origin,false,nullptr,ETeleportType::TeleportPhysics);
    if(!Check(Moved,TEXT("second stance or movement hit")))return;
   }else{
    const int Who=R.First+int(Rule.Alt());
    if(!Check(!D.Chain.Open()&&Strike(F,Who)&&D.Starts==Starts,TEXT("early hit does not pay or steal timing mark")))return;
    D.Tick(F,Rule.Delay()+.016f);
    if(!Check(D.Chain.Open()&&Strike(F,Who),TEXT("timed second shot using live target identity")))return;
   }
  }
  if(!Check(D.Primes==Primes+1&&D.Starts==Starts+1&&D.Burst.Active()&&
    D.Burst.Kit.Code==Code&&D.Chain.Rest>0&&!D.Chain.Armed(),TEXT("completed exactly one two-part action")))return;
  if(Handling){
   if(!Check(D.Payments==Prior+1&&D.Hits==Hits&&F.Ammo==Count+(Rule.Final()?Rule.Rounds():0)&&
     D.Chain.Braced>0&&D.Recoil(F)<1.f&&FMath::IsNearlyEqual(D.Chain.Reload(),Rule.Final()?1.f:.65f)&&D.Chain.Reload()==1.f,
      TEXT("one handling payment with the correct reload or magazine reward")))return;
  }else{
   D.Tick(F,Rule.FinishDelay()-.004f);
   if(!Check(D.Payments==Prior&&D.Hits==Hits&&!D.Burst.Resolved,TEXT("timed impact cannot arrive early")))return;
   D.Tick(F,.008f);
   if(!Check(D.Payments==Prior+1&&D.Hits==Hits+Rule.Targets()&&D.Burst.Resolved,
     TEXT("correct number of distinct enemies through native targeting")))return;
   if(Rain){
    if(!Check(D.Delivered==Delivered&&FMath::IsNearlyEqual(M.Mana,40.f+Rule.Mana())&&
     FMath::IsNearlyEqual(M.Cooldown[0],5.f-Rule.Cool())&&F.Bots[R.First].ArcUntil>F.Age,
     TEXT("one school status and one bounded refund")))return;
   }else if(!Check(D.Delivered>Delivered&&D.Delivered-Delivered<=
     D.Burst.Damage*Rule.Payload()*Rule.Targets()+.05f,TEXT("fault damage follows its DPS budget")))return;
  }
  const auto Rest=D.Chain.Rest;
  const int Awards=D.Payments,Losses=D.Hits,Contacts=D.Contacts;
  const auto Ammo=F.Ammo;
  const auto Mana=M.Mana,CD=M.Cooldown[0];
  if(!Check(Strike(F,R.First,true),TEXT("ordinary weapon still fires during recovery")))return;
  D.Cast(F,0);D.Tick(F,.075f);
  if(!Check(D.Payments==Awards&&D.Hits==Losses&&D.Contacts==Contacts&&D.Starts==Starts+1&&
     D.Chain.Rest<Rest&&M.Mana==Mana&&M.Cooldown[0]==CD&&F.Ammo==Ammo,TEXT("cooldown blocks repeated grants")))return;
  if(Code==14||Code==15){
   D.Post(F);
   if(!Check(!Render||(D.Segments>0&&Pieces(F)==1),TEXT("single visible area animation")))return;
   Picture(Code==14?TEXT("Fracture"):TEXT("Charge"));
  }
  // The paid finish survives all timing outcomes. Each combination also
  // gets one deliberately timed follow-up through the real credit pipeline.
  const int Target=R.First+int(!Handling&&!Rain&&Rule.Alt());
  if(!Check(D.Beat.Phase==L::EBeat::Lead&&D.Beat.Released&&
     (Handling||D.BeatMark.Actor.Get()==F.Bots[Target].Actor)&&(!Rain||D.Beat.Partner==1),
     TEXT("only the successful finish starts a fresh timed shot")))return;
  const auto Remaining=D.Beat.Left;
  D.Tick(F,0.f);
  {
   TGuardValue<bool> Pause(F.Menu,true);D.Tick(F,2.f);
  }
  if(!Check(D.Beat.Left==Remaining,TEXT("menus and zero time freeze the final beat")))return;
  D.Tick(F,float(Remaining)+.018f);
  if(!Check(D.Beat.Phase==L::EBeat::Open&&D.Progress()>.90f&&D.Progress()<=1.f&&
     !D.Cue(F).IsEmpty()&&D.Ink().Equals(FLinearColor(1.f,.68f,.21f),.001f),
     TEXT("the HUD shows the gold interval")))return;
  const int Wins=D.Perfects,Returned=D.Returned;
  const auto Echo=D.EchoDamage;
  const auto OldKick=D.Recoil(F);
  if(Handling)F.SetActorLocation(Origin+FVector(0.,135.,0.),false,nullptr,ETeleportType::TeleportPhysics);
  if(Rain)F.Bots[Target].Burn=0;
  F.Aim=!Handling&&!Rain?1.f:0.f;
  D.Trigger(F);
  if(!Check(D.Beat.Phase==L::EBeat::Flight&&D.Beat.Ticket==D.Issued+1&&
    Strike(F,Target,F.Aim>.5f),TEXT("the first release reserves exactly its own contact")))return;
  if(Handling)F.SetActorLocation(Origin,false,nullptr,ETeleportType::TeleportPhysics);
  if(!Handling){
   D.Tick(F,L::ImpactDelay-.012f);
   if(!Check(D.Perfects==Wins&&D.Beat.Phase==L::EBeat::Impact&&D.Burst.Reprise&&!D.Burst.Resolved,
      TEXT("no secondary damage inside the primary callback")))return;
   D.Tick(F,.025f);
  }
  if(!Check(D.Beat.Phase==L::EBeat::Won&&D.Perfects==Wins+1&&D.Payments==Awards&&
    D.Hits==Losses&&D.Contacts==Contacts&&D.Starts==Starts+1&&D.Chain.Rest>0&&
    D.Cue(F).Contains(TEXT("PERFECT")),TEXT("perfect has its own payout and cannot chain")))return;
  if(Handling){
   if(!Check(D.Recoil(F)<OldKick&&D.Returned==Returned+1&&F.Ammo==Ammo+1&&
     F.Ammo<=F.P->Magazine()&&F.Mags.FindRef(0)==F.Ammo,TEXT("step earns one round and steadies recoil")))return;
  }else if(Rain){
   if(!Check(D.EchoDamage==Echo&&F.Bots[Target].Burn>1.f&&F.Bots[Target].Burn<1.06f&&
     M.Mana==Mana&&M.Cooldown[0]==CD&&M.Casts[1]==0,TEXT("relay gives a half-duration status without a cast or refund")))return;
  }else if(!Check(D.EchoDamage>Echo&&D.EchoDamage-Echo<=D.Burst.Damage*.10f+.05f&&
       D.Hits==Losses,TEXT("single aftershock stays within its smaller budget")))return;
  ++R.BeatForms;
  ++R.Forms;
 }
 // Exercise all school payloads through the same priced-cast callback
 // as ArcCombat. The four Rainmaker opener/finish pairs above use Cast.
 for(int Id=0;Id<L::Schools;++Id){
  if(!At(16.61f+Id*.245f))continue;
  Line(F,R.First);Aim();
  F.P->EquipSpell(0,Id);F.P->EquipSpell(1,(Id+1)%8);
  if(!Check(Kit(F,3)&&F.P->SpellSlot(0)==Id,TEXT("school-specific Wellspring kit")))return;
  const int Prior=D.Payments,Visits=D.Hits,Starts=D.Starts;
  D.Cast(F,(Id+2)%8);D.Cast(F,-1);
  if(!Check(!D.Chain.Armed(),TEXT("unbound spells cannot start Rainmaker")))return;
  D.Cast(F,Id);
  if(!Check(D.Chain.ElementId==Id&&Strike(F,R.First),TEXT("equipped school reaches gun hit")))return;
  auto& B0=F.Bots[R.First];
  B0.ArcUntil=B0.ChilledUntil=B0.Burn=B0.Stun=0;M.Mana=37.f;
  const auto& Effect=L::Element(Id);
  D.Tick(F,.19f);D.Tick(F,.03f);
  const bool Status=(!Effect.Arc||B0.ArcUntil>F.Age)&&(!Effect.Chill||B0.ChilledUntil>F.Age)&&
     (!Effect.Burn||B0.Burn>0)&&(!Effect.Stun||B0.Stun>0);
  if(!Check(Status&&D.Burst.School==Id&&D.Starts==Starts+1&&D.Hits==Visits+1&&
    D.Payments==Prior+1&&FMath::IsNearlyEqual(M.Mana,47.f),TEXT("unique school status and single mana refund")))return;
  B0.Stun=60;B0.Burn=0;
  ++R.Schools;
 }
 if(At(18.77f)){
  F.P->EquipSpell(0,0);F.P->EquipSpell(1,1);
  Line(F,R.First);Aim();
  if(!Check(Kit(F,1),TEXT("direct release envelope")))return;
  const int Prior=D.Payments,Contacts=D.Contacts;
  if(!Check(Strike(F,R.First,false,0.f)&&D.Contacts==Contacts&&!D.Chain.Armed(),
    TEXT("zero HP loss never primes a stance")))return;
  F.Damage(R.First,4.f,false,0);
  if(!Check(!D.Chain.Armed()&&D.Contacts==Contacts,TEXT("unguarded passive hit has no trigger")))return;
  const auto Ticket=FFluxShotCredit::Capture(F);
  if(!Check(Ticket.LegacySerial!=0,TEXT("issued projectile stamp")))return;
  bool Used=false;
  D.Contact(F,F.Bots[R.First],Ticket,false,Used,1.f);
  if(!Check(!Used&&!D.Candidate.Sequence,TEXT("stowed gun cannot receive a delayed trigger")))return;
  D.Contact(F,F.Bots[R.First],Ticket,true,Used,1.f);
  F.Damage(R.First,4.f,false,0);
  D.Contact(F,F.Bots[R.First],Ticket,true,Used,0.f);
  F.Damage(R.First,4.f,false,0);
  if(!Check(Used&&D.Contacts==Contacts+1&&D.Chain.Armed()&&D.Chain.Sight&&D.Payments==Prior,
     TEXT("same release cannot cash itself on a second pellet")))return;
  const auto Launched=FFluxShotCredit::Capture(F);
  F.P->Equipped=1;D.Tick(F,.03f);F.P->Equipped=0;D.Tick(F,.03f);Used=false;
  D.Contact(F,F.Bots[R.First],Launched,true,Used,1.f);
  F.Damage(R.First,4.f,false,0);
  if(!Check(!Used&&!D.Chain.Armed()&&D.Contacts==Contacts+1&&Launched.LegacyEpoch!=D.Epoch,
      TEXT("old projectile cannot cross an away-and-back gun swap")))return;
  {
   TGuardValue<bool> Resolving(F.Calling.Resolving,true);
   const auto Child=FFluxShotCredit::Capture(F);
   if(!Check(!Child.LegacySerial,TEXT("passive class effect has no gun ticket")))return;
  }
  ++R.Denied;
 }
 if(At(19.14f)){
  Line(F,R.First);Aim();
  const int Prior=D.Payments,Touches=D.Hits,Lost=D.Denied;
  if(!Check(Kit(F,11),TEXT("weather front cover test")))return;
  D.Cast(F,0);
  if(!Check(Strike(F,R.First)&&D.Burst.Active(),TEXT("mark before cover placed")))return;
  auto* Wall=F.GetWorld()->SpawnActor<AActor>();
  if(!Check(IsValid(Wall),TEXT("spawn visibility blocker")))return;
  R.Wall=Wall;
  auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);
  Box->SetBoxExtent(FVector(20,900,600));Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();Wall->SetActorLocation(FVector(475,0,190));
  M.Cooldown[0]=5.f;M.Mana=40.f;
  D.Tick(F,0.f);
  if(!Check(D.Burst.Age==0&&!D.Burst.Resolved,TEXT("frozen encounter cannot release a delayed action")))return;
  D.Tick(F,.2f);D.Tick(F,.2f);D.Post(F);
   if(!Check(D.Burst.Resolved&&D.Denied==Lost+1&&D.Payments==Prior&&D.Hits==Touches&&!D.Beat.Active()&&
    M.Cooldown[0]==5.f&&M.Mana==40.f&&!D.Segments&&!Pieces(F),
    TEXT("cover after release stops a school mark and both refunds")))return;
  Wall->SetActorLocation(FVector(475,0,2000));
  if(!Check(Kit(F,11),TEXT("second weather front for the covered relay")))return;
  D.Cast(F,0);
  if(!Check(Strike(F,R.First),TEXT("clear primary target")))return;
  D.Tick(F,.2f);D.Tick(F,L::LeadTime(D.Chain.Kit)+.02f);
  const int Good=D.Perfects;
  const float OldCool=M.Cooldown[0];
  F.Bots[R.First].Burn=0;F.Aim=0;
  D.Trigger(F);
  if(!Check(D.Payments==Prior+1&&Strike(F,R.First)&&D.Beat.Phase==L::EBeat::Impact,
     TEXT("earned relay awaits a guarded impact")))return;
  Wall->SetActorLocation(FVector(475,0,190));
  D.Tick(F,.16f);D.Post(F);
  if(!Check(D.Perfects==Good&&D.Beat.Reason==L::ESlip::Cover&&D.Payments==Prior+1&&
     !D.Segments&&!Pieces(F)&&!F.Bots[R.First].Burn&&M.Cooldown[0]==OldCool,
     TEXT("a wall stops the relay without another refund")))return;
  ++R.BeatBlocks;
  Wall->Destroy();R.Wall.Reset();
  const auto Delay=D.Chain.Rest;
  if(!Check(F.P->SetLegacy(0,2)&&D.Sync(F)&&D.Chain.Rest==Delay&&!D.Burst.Active()&&
    !D.Chain.Charge(),TEXT("a quick respec does not reset the cooldown")))return;
  ++R.Denied;
 }
 if(At(19.54f)){
  const int Prior=D.Payments,Visits=D.Hits;
  Line(F,R.First);Aim();
  if(!Check(Kit(F,2)&&Strike(F,R.First),TEXT("respec safety mark")))return;
  D.Tick(F,1.f);
  if(!Check(Strike(F,R.First)&&D.Burst.Active()&&F.P->SetLegacy(0,0),
      TEXT("in-flight impact before a respec")))return;
  D.Tick(F,.4f);D.Post(F);
  if(!Check(!D.Burst.Active()&&D.Hits==Visits&&D.Payments==Prior&&!D.Chain.Kit.Ready()&&
    !D.Segments&&!Pieces(F),TEXT("respec consumes no pending damage or grant")))return;
  if(!Check(Kit(F,3),TEXT("death safety mark")))return;
  D.Cast(F,0);
  if(!Check(Strike(F,R.First)&&D.Burst.Active(),TEXT("in-flight school before death")))return;
  F.Dead=true;D.Tick(F,.3f);F.Dead=false;
  if(!Check(!D.Burst.Active()&&!D.Issued&&!D.Chain.Armed()&&!D.Chain.Braced&&
    D.Hits==Visits&&D.Payments==Prior&&!Pieces(F),TEXT("death invalidates all pending work")))return;
  ++R.Denied;
 }
 if(At(19.75f)){
  Line(F,R.First);Aim();
  const int Good=D.Perfects;
  F.Ammo=F.P->Magazine()-4;F.Reload=0;
  if(!Check(Kit(F,1)&&Strike(F,R.First)&&Strike(F,R.First,true),TEXT("early beat fixture")))return;
  D.Tick(F,.1f);D.Trigger(F);
  if(!Check(Strike(F,R.First)&&D.Beat.Reason==L::ESlip::Early&&D.Chain.Braced>0&&
    D.Cue(F).Contains(TEXT("Early")),TEXT("early shot keeps its normal brace and receives feedback")))return;
  ++R.BeatBlocks;
  for(int Attempt=0;Attempt<2;++Attempt){
   if(!Check(Kit(F,2)&&Strike(F,R.First),TEXT("aftershock denial fixture")))return;
   D.Tick(F,D.Chain.Kit.Delay()+.015f);
   if(!Check(Strike(F,R.First),TEXT("marked survivor for aftershock")))return;
   D.Tick(F,.22f);D.Tick(F,L::LeadTime(D.Chain.Kit)+.035f);
   F.Aim=1.f;
   if(!Attempt){
    D.Trigger(F);
    if(!Check(Strike(F,R.First+1,true)&&D.Beat.Reason==L::ESlip::Mark,
       TEXT("a different enemy cannot take the marked aftershock")))return;
   }else{
    // A real missed Kestrel shot has no FFluxShotCredit::Capture call.
    // A later hit during that same gold interval must not inherit its ticket.
    PC.SetControlRotation(FRotator(75.,0.,0.));F.Shoot();Aim();
    D.Tick(F,.025f);
    if(!Check(D.Beat.Reason==L::ESlip::Miss&&Strike(F,R.First,true)&&D.Perfects==Good,
       TEXT("one missed trigger closes the opportunity")))return;
   }
   ++R.BeatBlocks;
  }
 }
 if(At(19.93f)){
  M.Reset(F);
  F.P->GunXP[0]=L::FloorXP(8);F.P->SetLegacy(0,0);
  R.Parked=F.P.Get();R.Data=Bytes(F.P.Get());
  if(!Check(!R.Data.IsEmpty(),TEXT("park disposable campaign")))return;
  Room.Enter(F,false);
  if(!Check(Room.Active&&Room.Console&&!Room.Loan&&F.P!=F.Story&&F.P->LegacyMK(0)==8&&
    !D.Issued&&!D.Burst.Active()&&!FFluxShotCredit::Capture(F).LegacySerial,
    TEXT("saved kit uses owned mastery and console blocks triggers")))return;
 }
 if(At(20.47f)){
  Room.Console=F.Menu=false;
  if(!Check(Range(F,PC,false)&&Bytes(F.Story.Get())==R.Data,TEXT("owned training kit does not inherit loan milestones")))return;
  ++R.Mode;
 }
 if(At(21.12f)){
  Room.Leave(F);
  if(!Check(!Room.Active&&F.P.Get()==R.Parked.Get()&&Bytes(F.P.Get())==R.Data&&
   !D.Burst.Active()&&!D.Issued&&!D.Chain.Braced&&!Pieces(F),TEXT("restore actual campaign and visual state")))return;
 }
 if(At(21.88f)){
  Room.Enter(F,true);
  if(!Check(Room.Active&&Room.Console&&Room.Loan&&F.P->Bench.Loan&&F.P!=F.Story&&F.P->GunLevel(0)<8&&
     F.P->LegacyMK(0)==80&&!F.P->LegacyCode(0)&&!D.Issued,TEXT("loan has a separate, virtual Legacy rank")))return;
 }
 if(At(22.40f)){
  Room.Console=F.Menu=false;
  if(!Check(Range(F,PC,true)&&Bytes(F.Story.Get())==R.Data,TEXT("loan-only late finish and zero profile writes")))return;
  ++R.Mode;
 }
 // The loan kit runs all three challenges on its real stationary plate.
 // Only menu choices and camera direction are fixtures. Movement, firing,
 // the spell chord and the three timed shots use the controller input path.
 if(F.Clock>=22.43f&&F.Clock<28.96f){
  if(!Check(Room.Active&&Room.Loan&&Room.Current.Live()&&F.Bots.IsValidIndex(0),
     TEXT("uninterrupted ten-second loan drill")))return;
  PC.SetControlRotation((Wildhunt::Body(F.Bots[0])-F.Eye->GetComponentLocation()).Rotation());
  const float Now=F.Clock;
  const bool Sight=(Now>=22.86f&&Now<23.53f)||(Now>=24.04f&&Now<26.37f)||(Now>=26.71f&&Now<27.62f);
  const bool Pull=(Now>=23.25f&&Now<23.31f)||(Now>=24.38f&&Now<24.44f)||
    (Now>=25.02f&&Now<25.08f)||(Now>=26.08f&&Now<26.14f)||
    (Now>=27.35f&&Now<27.41f)||(Now>=28.40f&&Now<28.46f);
  Axis(EKeys::Gamepad_LeftX,Now<22.98f?.96f:0.f);
  Axis(EKeys::Gamepad_LeftTriggerAxis,Sight?.92f:0.f);
  Axis(EKeys::Gamepad_RightTriggerAxis,Pull?.95f:0.f);
  Key(EKeys::Gamepad_LeftShoulder,26.97f);
 }
 if(At(23.17f)){
  if(!Check(D.Beat.Phase==L::EBeat::Open&&D.Beat.Released&&
    FVector::Dist2D(F.GetActorLocation(),D.BeatMark.Origin)>=L::StepCm(D.Chain.Kit)&&
    D.Cue(F).Contains(TEXT("FIRE")),TEXT("stick movement reaches the step before the timed pull")))return;
  BeatPicture(TEXT("Step"));
 }
 if(At(23.55f)){
  if(!Check(D.Perfects==1&&D.Returned==1&&D.Recoil(F)<.62f&&F.Mags.FindRef(0)==F.Ammo&&
     D.Cue(F).Contains(TEXT("PERFECT")),TEXT("timed RT steps into the handling reward")))return;
  ++R.PadBeats;BeatPicture(TEXT("Steady"));
 }
 if(At(23.94f)&&!Check(Kit(F,2),TEXT("loan Faultline choice")))return;
 if(At(25.99f)){
  if(!Check(D.Beat.Phase==L::EBeat::Open&&D.Beat.Released&&D.BeatMark.Actor.Get()==F.Bots[0].Actor&&
    F.Aim>.5f&&(!Render||(D.Segments>0&&Pieces(F)==1)),TEXT("gold diamond follows the training plate")))return;
  BeatPicture(TEXT("Sight"));
 }
 if(At(26.43f)){
  if(!Check(D.Perfects==2&&D.EchoDamage>0&&D.Returned==1&&D.Cue(F).Contains(TEXT("Aftershock")),
    TEXT("LT and timed RT apply one training aftershock")))return;
  ++R.PadBeats;BeatPicture(TEXT("Aftershock"));
 }
 if(At(26.62f)){
  F.P->EquipSpell(0,0);F.P->EquipSpell(1,1);
  M.Reset(F);M.Mana=M.MaxMana;
  if(!Check(Kit(F,3)&&F.P->SpellSlot(0)==0&&F.P->SpellSlot(1)==1,TEXT("loan Rainmaker and two schools")))return;
 }
 if(At(28.31f)){
  if(!Check(M.Casts[0]==1&&!M.Casts[1]&&D.Beat.Phase==L::EBeat::Open&&D.Beat.Released&&
    D.Beat.Partner==1&&F.Aim<.5f&&D.Cue(F).Contains(TEXT("Ignite")),
    TEXT("paid LT and LB choose the other school for a hip shot")))return;
  BeatPicture(TEXT("Relay"));
 }
 if(At(28.73f)){
  if(!Check(D.Perfects==3&&D.Payments==3&&D.Returned==1&&M.Casts[0]==1&&!M.Casts[1]&&
     D.Cue(F).Contains(TEXT("PERFECT"))&&Bytes(F.Story.Get())==R.Data,
     TEXT("a timed hip hit relays the off-school status with no second cast")))return;
  ++R.PadBeats;BeatPicture(TEXT("Ignite"));
 }
 if(At(29.13f)){
  // Every committed follow-up still hits the plate. None may close the
  // lead early or claim an open beat in place of a fresh trigger pull.
  int GuardedPairs=0;
  for(int TailFamily:{22,KilnFire::Trident,Brassline::Bobbin,AuroraBook::Tine}){
   int TailGun=0;
   while(TailGun<F.P->GunCount()&&F.P->Gun(TailGun).Model!=TailFamily)++TailGun;
   if(!Check(TailGun<F.P->GunCount()&&Room.Active&&Room.Loan&&F.P!=F.Story,
      TEXT("committed burst test uses a real loan gun")))return;
   TGuardValue<int32> EquippedForPair(F.P->Equipped,TailGun);
   TGuardValue<int32> LoadedForPair(F.Ammo,F.P->Magazine());
   TGuardValue<float> AimedForPair(F.Aim,1.f);
   if(!Check(Kit(F,2)&&Strike(F,0,true),TEXT("loan burst earns a mark")))return;
   D.Tick(F,D.Chain.Kit.Delay()+.02f);
   if(!Check(Strike(F,0,true),TEXT("loan burst follows up")))return;
   D.Tick(F,.20f);D.Tick(F,.10f);
   const int WonBeforePair=D.Perfects;
   if(!Check(D.Beat.Phase==L::EBeat::Lead&&D.Beat.Released,TEXT("burst trigger lifted")))return;
   {
    TGuardValue<int32> LineTail(F.LineOps.Burst,TailFamily==22?1:0);
    TGuardValue<int32> KilnTail(F.Kiln.Remaining,TailFamily==KilnFire::Trident?1:0);
    TGuardValue<bool> BrassTail(F.Brass.Action.Pending,TailFamily==Brassline::Bobbin);
    TGuardValue<bool> AuroraTail(F.Aurora.Pending,TailFamily==AuroraBook::Tine);
    D.Trigger(F);
    if(!Check(Strike(F,0,true)&&D.Beat.Phase==L::EBeat::Lead&&!D.Beat.Ticket,
       TEXT("committed round cannot burn the wait")))return;
    D.Tick(F,float(D.Beat.Left)+.02f);D.Trigger(F);
    if(!Check(Strike(F,0,true)&&D.Beat.Phase==L::EBeat::Open&&!D.Beat.Ticket,
       TEXT("committed round cannot score on gold")))return;
   }
   D.Trigger(F);
   if(!Check(Strike(F,0,true)&&D.Beat.Phase==L::EBeat::Impact,TEXT("next independent release counts")))return;
   D.Tick(F,L::ImpactDelay+.02f);
   if(!Check(D.Perfects==WonBeforePair+1&&D.Beat.Phase==L::EBeat::Won,
      TEXT("a burst weapon earns one guarded aftershock")))return;
   ++GuardedPairs;
  }
  if(!Check(GuardedPairs==4,TEXT("all committed burst mechanisms checked")))return;
  UE_LOG(LogTemp,Display,TEXT("FinalBeatBurst PASS families=%d early=%d gold=%d fresh=%d"),
    GuardedPairs,GuardedPairs,GuardedPairs,GuardedPairs);
  Room.Leave(F);
  if(!Check(!Room.Active&&!F.Practice&&F.P.Get()==R.Parked.Get()&&Bytes(F.P.Get())==R.Data&&
    !D.Burst.Active()&&!D.Issued&&!D.Chain.Braced&&!D.Beat.Active()&&!D.Beat.Steady&&
    !Pieces(F)&&F.P->LegacyMK(0)==8&&!F.P->LegacyCode(0),
    TEXT("no kit choice, ammo bonus, visual or fabricated XP leaks")))return;
  if(!Check(R.BeatForms==12&&R.BeatBlocks==4&&R.PadBeats==3&&R.BeatViews==(Images?6:0),
    TEXT("all final beat cases reached")))return;
  UE_LOG(LogTemp,Display,TEXT("FinalBeat PASS builds=%d blocked=%d pad=%d profile=unchanged views=%d"),
     R.BeatForms,R.BeatBlocks,R.PadBeats,R.BeatViews);
  End(R.Forms==12&&R.Schools==8&&R.Controls==11&&R.Denied==3&&R.Mode==2&&R.Views==(Images?9:0));
 }
}
#endif
