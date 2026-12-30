#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "VocationAspects.h"
#include "VocationShapes.h"
#include "VocationPages.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

// -FluxTrial -FluxClasses96 -NoGamepad -RenderOffscreen -UseFixedTimeStep -FPS=60
// -NullRHI for logic, or -FluxShots for the class sheets and live rehearsal.
void FluxExpansionTrial(AField& F,APlayerController& PC,float Previous)
{
 namespace C=FluxClasses;
 namespace X=FluxAspects;
 using W=FluxTalents::EWhen;
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<AActor> Wall;
  int Checks=0,Views=0,Roles=0,Hits=0,Previews=0,Plans=0,Offset=0;
  bool Finished=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 const auto* Args=FCommandLine::Get();
 auto& D=F.Calling;
 auto& Sheet=F.Classes;
 auto& Reel=F.Reel;
 auto End=[&](bool Good){
  if(S.Wall.IsValid())S.Wall->Destroy();
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Classes96 complete FAIL checks=%d t=%.2f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("Classes96 complete PASS checks=%d views=%d roles=%d plans=%d previews=%d hits=%d blocked=1 writes=0"),
   S.Checks,S.Views,S.Roles,S.Plans,S.Previews,S.Hits);}
  FPlatformMisc::RequestExit(false);
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Story||F.Showcase||F.Proof.Active||F.TrialFail||
    F.Dead||T>19||!F.P||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||
    F.SaveFail||!FParse::Param(Args,TEXT("FluxClasses96"))||!FParse::Param(Args,TEXT("NoGamepad"))||
    !FParse::Param(Args,TEXT("RenderOffscreen"))){End(false);return;}
 auto& Save=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool Good,const TCHAR* What){
  ++S.Checks;
  if(!Good){
   UE_LOG(LogTemp,Error,TEXT("Classes96 FAIL %s t=%.2f desk=%d equipped=%d starts=%d step=%d hit=%d queue=%d"),
    What,T,Sheet.Id,Save.Calling(),D.Starts,D.Sequence.Stage,D.AspectHits,D.Work.Num());
   End(false);
  }
  return Good;
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Stamp,FKey K,float Hold=.075f){
  if(At(Stamp)||At(Stamp+Hold))PC.InputKey(FInputKeyEventArgs(nullptr,Device,K,
    At(Stamp)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float Stamp,float XPos,float YPos){
  if(!At(Stamp))return;
  F.Pointer.Synthetic=F.Pointer.Inject=true;F.Pointer.Width=1920;F.Pointer.Height=720;
  F.Pointer.Px=XPos+320;F.Pointer.Py=YPos;
 };
 auto Shot=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Args,TEXT("FluxShots"))&&FApp::CanEverRender())
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Classes96"))+Name+TEXT(".png")),false,false);
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,Y=EKeys::Gamepad_FaceButton_Top;
 const auto LT=EKeys::Gamepad_LeftTrigger,RT=EKeys::Gamepad_RightTrigger,LB=EKeys::Gamepad_LeftShoulder;
 const bool Render=FApp::CanEverRender()&&!FParse::Param(Args,TEXT("NullRHI"));
 if(At(.19f)){
  if(!Check(!F.Ready&&Save.Calling()==C::Gunner,TEXT("fresh deployment")))return;
  F.Ready=true;Save.CampaignSeed=F.Seed=757;Save.Wave=1;Save.Level=1;Save.QuickEnabled=false;
  F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;
  for(auto& Bot:F.Bots){Bot.Stun=60;Bot.Attack=90;Bot.HP=Bot.Max=25000;}
 }
 if(At(.43f))Sheet.Open(F);
 if(At(.64f)){
  if(!Check(Sheet.Active&&F.Menu&&!Sheet.Editing&&Sheet.Id==C::Gunner&&
    (!Render||(Sheet.Marks.IsValid()&&Sheet.Glyphs.IsValid()&&Sheet.Actions.IsValid())),TEXT("origin roster and atlases")))return;
  Shot(TEXT("Origins"));
 }
 Key(.78f,RT,.12f);
 if(At(1.01f)){
  if(!Check(Sheet.Id==C::Hydromancer,TEXT("RT to elements")))return;
  Shot(TEXT("Water"));
 }
 Key(1.16f,EKeys::PageDown);
 if(At(1.38f)&&!Check(Sheet.Id==C::Sharpshooter,TEXT("page down to weapons")))return;
 Click(1.54f,723,95);
 if(At(1.74f)&&!Check(Sheet.Id==C::Falconer,TEXT("pointer to allies")))return;
 Click(1.88f,710,570);
 if(At(2.09f)){
  if(!Check(Sheet.Id==C::Shipwright&&!Sheet.Editing&&Save.Calling()==C::Gunner,TEXT("last card without equipping")))return;
  Shot(TEXT("Craft"));
 }
 Key(2.24f,EKeys::Gamepad_LeftThumbstick);
 if(At(2.69f)){
  if(!Check(Reel.Active&&Reel.Chosen==FReel::Signature(C::Shipwright)&&Reel.Count()==84&&Reel.Cue==44&&Reel.W==1280&&Reel.H==720&&
   (!Render||(Reel.Surface.IsValid()&&Reel.Frame>=0)),TEXT("live signature player")))return;
  Shot(TEXT("Rehearsal"));
 }
 Key(2.86f,B);Key(3.08f,A);Key(3.35f,A);
 if(At(3.58f)){
  if(!Check(!Reel.Active&&Sheet.Editing&&Sheet.Id==C::Shipwright&&C::Rank(Sheet.Draft,0)==1&&
    Save.ClassPoints(Sheet.Id)==1&&!Save.Vocation.Code(Sheet.Id),TEXT("level one draft")))return;
  Shot(TEXT("Tree"));
 }
 Key(3.72f,EKeys::Gamepad_Special_Right);
 if(At(3.96f)&&!Check(!F.Menu&&!Sheet.Active&&Save.Calling()==C::Shipwright&&C::Rank(Save.CallingBuild(),0)==1&&
     !Save.Vocation.Code(C::Gunner)&&D.Valid(F),TEXT("apply once and preserve gunner")))return;
 Key(4.12f,LT,.52f);Key(4.31f,Y,.14f);
 if(At(4.78f)){
  if(!Check(D.Id()==C::Shipwright&&D.Active()&&D.Starts==1&&D.Sequence.Stage==0,TEXT("starter signature via LT + Y")))return;
  D.Signal(F,W::Reload);D.Signal(F,W::Melee);
  if(!Check(D.Sequence.Released()&&D.Transformations==1,TEXT("shipwright sentry")))return;
 }
 Key(4.98f,Y,.51f);Key(5.15f,LB,.12f);
 if(At(5.57f)){
  if(!Check(F.Arts.Slots[0].Starts==1&&D.Starts==1&&!F.Arts.Grip.Armed,TEXT("starter branch via Y + LB")))return;
  D.Reset(F);F.Arts.Reset();
  S.Offset=F.Bots.Num();
  for(int N=0;N<3;++N)F.AddBot(0);
  if(!Check(F.Bots.Num()==S.Offset+3,TEXT("live collision recipients")))return;
  for(int I=0;I<S.Offset;++I){
   auto& Bot=F.Bots[I];
   Bot.Pos=Bot.Prev=F.Nav.OnFloor(FVector(2950,1300+I*100,0));Bot.Stun=60;Bot.Attack=90;
   F.Anim(Bot,.016f,0);
  }
 }
 auto Place=[&](){
  for(int N=0;N<3;++N){
   auto& Bot=F.Bots[S.Offset+N];
   Bot.Pos=Bot.Prev=F.Nav.OnFloor(FVector(560+N*300,N==1?128:N?-113:0,0));
   Bot.Turn=180;Bot.Attack=98;Bot.HP=Bot.Max=25000;Bot.Stun=60;
   Bot.Variant=0;Bot.Armor=Bot.Guard=Bot.Wind=Bot.Burn=Bot.ChilledUntil=Bot.SoakedUntil=Bot.ArcUntil=Bot.Disrupt=0;
   F.Anim(Bot,.016f,0);
  }
  F.Aim=F.Fire=F.Reload=F.Kick=F.Swap=0;
  PC.SetControlRotation((Wildhunt::Body(F.Bots[S.Offset])-F.Eye->GetComponentLocation()).Rotation());
 };
 if(At(5.82f)){
  if(!Check(F.Bots.Num()==S.Offset+3&&Save.ChooseCalling(C::Hydromancer,0,0),TEXT("water test")))return;
  Place();D.Reset(F);D.Bind(F);
  auto* Wall=F.GetWorld()->SpawnActor<AActor>();
  if(!Check(IsValid(Wall),TEXT("transient panel")))return;
  S.Wall=Wall;
  auto* Box=NewObject<UBoxComponent>(Wall);
  Wall->SetRootComponent(Box);Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
  Box->SetGenerateOverlapEvents(false);Box->RegisterComponent();Box->SetBoxExtent(FVector(20,900,600));
  Wall->SetActorLocation(FVector(475,0,190));
  D.BeginAspect(F);
  const auto& Lead=F.Bots[S.Offset];
  if(!Check(D.Work.Num()==1&&D.Work[0].Target.Get()==Lead.Actor,TEXT("selected visible target")))return;
  Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  D.Flush(F);
  if(!Check(D.Misses==1&&Lead.HP==Lead.Max&&Lead.SoakedUntil==0,TEXT("second trace blocks late cover")))return;
  if(!Check(D.Launch(F),TEXT("blocked cast")))return;
  D.Signal(F,W::Cast,0);D.Signal(F,W::Shot);D.TickAspect(F,1.36f);D.Flush(F);
  if(!Check(D.Sequence.Finished()&&D.AspectHits==0&&Lead.HP==Lead.Max&&Lead.SoakedUntil==0,TEXT("wave respects cover")))return;
  Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);D.Reset(F);
  Save.Level=225;
 }
 constexpr int Added=C::Count-C::Original;
 if(S.Roles<Added&&T>=6.10f+.11f*S.Roles){
  const int Id=C::Original+S.Roles;
  const auto& R=X::Rule(Id);
  if(!Check(F.Bots.Num()==S.Offset+3&&Save.ChooseCalling(Id,0,0),TEXT("isolated role")))return;
  Place();D.Reset(F);F.Arts.Reset();D.Bind(F);
  if(!Check(D.Launch(F)&&D.Id()==Id&&D.Starts==1&&D.Drive()==R.Drive&&D.Sequence.Role==Id&&
    D.Sequence.Stage==0&&D.Active()&&D.CD>0,TEXT("fresh paid signature")))return;
  D.Signal(F,R.First,0);
  if(!Check(D.Sequence.Stage==1&&!D.Transformations,TEXT("first action primes")))return;
  D.Signal(F,R.Then,0);D.Signal(F,R.Then,0);
  if(!Check(D.Sequence.Released()&&D.Transformations==1,TEXT("only one transformation")))return;
  D.TickAspect(F,1.36f);
  if(!Check(D.Sequence.Finished()&&D.AspectHits>0&&D.AspectHits<=X::Pattern(R.Shape).MaxHits&&D.Work.Num()<=48,
   TEXT("bounded live impact")))return;
  D.Flush(F);
  if(!Check(D.Assaults>0&&D.Delivered>0&&D.Work.IsEmpty(),TEXT("live damage")))return;
  S.Hits+=D.AspectHits;
  const auto& Lead=F.Bots[S.Offset];
  if(Id==C::Hydromancer&&!Check(Lead.SoakedUntil>F.Age,TEXT("water contact")))return;
  if(Id==C::Volcanist&&!Check(Lead.Burn>0,TEXT("fire contact")))return;
  if(Id==C::Galvanist&&!Check(Lead.ArcUntil>F.Age,TEXT("lightning contact")))return;
  D.Reset(F);F.Arts.Reset();
  Save.Vocation.Gain(Id,FluxMastery::Full);
  if(!Check(Save.ClassRank(Id)==FluxMastery::MaxRank&&Save.ClassPoints(Id)==C::Budget,TEXT("class mastery")))return;
  FReel Inspection;
  auto Preview=[&](FName KeyName){
   ++S.Previews;
   return Check(Inspection.Load(KeyName)&&Inspection.Count()==84&&Inspection.Rate==18&&Inspection.W==640&&
     Inspection.H==360&&Inspection.EffectFrame()==45&&Inspection.Data.IsEmpty(),TEXT("rehearsal metadata"));
  };
  if(!Preview(FReel::Signature(Id)))return;
  for(int Col=0;Col<3;++Col){
   const auto Route=C::CompletePath(Col,C::Budget,C::MaxEcho);
   for(int Mode=0;Mode<3;++Mode){
    if(!Check(Save.ChooseCalling(Id,Route,C::PutShape(0,Col,Mode)),TEXT("learn and choose form")))return;
    F.Arts.Bind(F);
    const auto& Slot=F.Arts.Slots[Col];
    const auto& Art=FluxEvolution::Read(Id,Col,Mode);
    if(!Check(Slot.Plan.CanCast()&&Slot.Plan.Icon==Id*3+Col&&Slot.Plan.Main.Any()&&Slot.Plan.Focus.Any()&&
     Slot.Form()==Art.Form&&Slot.Tone()==Art.Tone&&Slot.Period==Art.CD&&C::Shape(Save.CallingFocus(),Col)==Mode,
     TEXT("runtime cast matches installed route")))return;
    ++S.Plans;
    if(!Preview(Mode?FReel::Form(Id,Col,Mode):FReel::Path(Id,Col)))return;
   }
   for(int Step=0;Step<C::Steps;++Step)if(!Preview(FReel::Echo(Id,Col,Step)))return;
  }
  for(int Node=0;Node<C::Nodes;++Node)if(!Preview(FReel::Skill(Id,Node)))return;
  ++S.Roles;
  if(S.Roles==Added){
   if(!Check(S.Plans==9*Added&&S.Previews==43*Added&&S.Hits>=Added&&S.Views==5&&!F.SaveFail&&
    !Save.SaveRevision()&&!Save.Vocation.Code(C::Gunner),TEXT("all routes on a transient profile")))return;
   End(true);
  }
 }
}
#endif
