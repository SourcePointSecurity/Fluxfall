#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

void FluxClassDeskTrial(AField& F,APlayerController& PC,float Before)
{
 namespace C=FluxClasses;
 struct FRun {TArray<uint8> BeforeRange;int Steps=0,Shots=0;float Fraction=0;bool Done=false;};
 static FRun R;
 if(R.Done)return;
 auto& D=F.Classes;
 auto& P=*F.P;
 const auto Args=FCommandLine::Get();
 const bool Film=FParse::Param(Args,TEXT("FluxReelTest"));
 if(F.Clock>=2.55f&&FParse::Param(Args,TEXT("FluxActionLibrary"))){
  extern void FluxPreviewLibrary(AField&,APlayerController&);
  FluxPreviewLibrary(F,PC);return;
 }
 const bool Branches=FParse::Param(Args,TEXT("FluxBranchDesk"));
 auto End=[&](bool Good){
  R.Done=true;F.TrialFail|=!Good;
  UE_LOG(LogTemp,Display,TEXT("ClassDesk complete %s checks=%d views=%d"),Good?TEXT("PASS"):TEXT("FAIL"),R.Steps,R.Shots);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Good,const TCHAR* Desc){
  ++R.Steps;
  if(!Good){
   UE_LOG(LogTemp,Error,TEXT("ClassDesk FAIL %s t=%.3f title=%d ready=%d menu=%d tree=%d active=%d editing=%d id=%d draft=%lld prompt=%d idx=%d calling=%d spec=%d training=%lld loan=%d console=%d"),
    Desc,F.Clock,F.GateEnabled,F.Ready,F.Menu,F.Tree,D.Active,D.Editing,D.Id,D.Draft,int(D.Prompt),D.Index,P.Calling(),P.Spec,P.CallingBuild(),P.Bench.Loan,F.Proof.Console);
   End(false);
  }
  return Good;
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.TrialFail||F.SaveFail||P.SaveRevision()||F.Clock>(Film?48.f:21.f)||
   !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))){End(false);return;}
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 auto Tap=[&](FKey K,float T){
  if(At(T)||At(T+.07f))PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
   At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float T,float X,float Y){if(At(T)){F.Pointer.Synthetic=true;F.Pointer.Px=X;F.Pointer.Py=Y;F.Pointer.Inject=true;}};
 auto Snapshot=[&](){TArray<uint8> Bytes;UGameplayStatics::SaveGameToMemory(&P,Bytes);return Bytes;};
 auto Shot=[&](const TCHAR* Name){
  ++R.Shots;
  if(FParse::Param(Args,TEXT("FluxShots")))FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
    (FString(TEXT("Class"))+Name+TEXT(".png")),false,false);
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 auto HoldFor=[&](FKey K,float Begin,float Finish){
  if(At(Begin)||At(Finish))PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
     At(Begin)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 const auto Right=EKeys::Gamepad_DPad_Right,Left=EKeys::Gamepad_DPad_Left,Up=EKeys::Gamepad_DPad_Up,Down=EKeys::Gamepad_DPad_Down;
 const auto Start=EKeys::Gamepad_Special_Right;
 if(At(.29f)&&!Check(F.GateEnabled&&!F.Ready&&!F.GatePage,TEXT("home")))return;
 Tap(A,.62f);Tap(Right,.88f);Tap(A,1.16f);
 if(At(1.65f)){
  if(!Check(!F.GateEnabled&&P.ProfileSlot==1&&!F.Ready&&P.Calling()==C::Gunner,TEXT("new slot")))return;
  Shot(TEXT("Operator"));
 }
 Tap(Start,1.86f);Tap(Left,2.16f);
 if(At(2.42f)){
  if(!Check(D.Active&&F.Menu&&D.Marks.IsValid()&&!D.Editing&&D.Id==C::Paladin&&!P.Calling(),TEXT("gallery preview")))return;
  Shot(TEXT("Gallery"));
 }
 Tap(A,2.65f);Tap(A,2.93f);Tap(Down,3.15f);Tap(A,3.38f);
 if(At(3.56f)){
  if(!Check(D.Editing&&D.Draft==1&&D.Index==3&&P.CallingBuild()==0,TEXT("draft budget")))return;
  Shot(TEXT("FirstSkill"));
 }
 Tap(EKeys::Gamepad_RightShoulder,3.63f);
 if(At(3.74f)&&!Check(!D.Pins&&!D.Notice.IsEmpty(),TEXT("no pin for locked skill")))return;
 Tap(B,3.78f);
 // Blur while deciding whether to discard the draft. A background A and
 // a delayed digital RT edge must be ignored, but a fresh B must work
 // immediately after returning, even with analog RT still down.
 if(At(3.84f)){F.Rejoin.Sim.Enabled=true;F.Rejoin.Sim.Pressure=.76f;F.Rejoin.Sim.Focus=false;}
 Tap(A,3.87f);
 if(At(3.95f)){
  if(!Check(!F.Rejoin.Foreground&&D.Prompt==FClassDesk::EPrompt::Discard&&D.Draft==1&&!P.CallingBuild(),TEXT("guard draft")))return;
  Shot(TEXT("Discard"));
 }
 if(At(3.98f))F.Rejoin.Sim.Focus=true;
 Tap(B,4.05f);Tap(EKeys::Gamepad_RightTrigger,4.13f);
 if(At(4.22f)){
  if(!Check(F.Rejoin.Foreground&&F.Rejoin.BlockPad&&F.Rejoin.Trigger==0&&D.Editing&&D.Dirty()&&
     D.Draft==1&&!P.CallingBuild()&&D.Prompt==FClassDesk::EPrompt::None&&D.FormPick<0,
     TEXT("cancel draft discard through held RT")))return;
  F.Rejoin.Sim.Pressure=0;
 }
 if(At(4.28f)){
  if(!Check(!F.Rejoin.BlockPad&&F.Rejoin.Sim.Interruptions==1,TEXT("class trigger neutral rearmed")))return;
  F.Rejoin.Sim={};
 }
 Tap(Start,4.3f);
 if(At(4.61f)){
  if(!Check(!D.Active&&!F.Menu&&!F.Ready&&P.Calling()==C::Paladin&&P.CallingBuild()==1&&P.Spec==C::Medic,TEXT("equip before launch")))return;
  Shot(TEXT("Ready"));
  R.BeforeRange=Snapshot();
 }
 Tap(X,4.86f);Tap(A,5.13f);
 if(At(5.5f)&&!Check(F.Proof.Active&&F.Proof.Console&&P.Bench.Loan&&P.ClassPoints()==20,TEXT("disposable range")))return;
 Tap(A,5.68f);Tap(Up,5.96f);Tap(Y,6.23f);
 if(At(6.44f)&&!Check(D.Active&&F.Tree&&F.Menu,TEXT("skills access")))return;
 Tap(Y,6.50f);Click(6.78f,311,312);
 if(At(6.89f)){
  if(!Check(D.Equipment&&D.Id==C::Necromancer,TEXT("gear matches")))return;
  Shot(TEXT("Gear"));
 }
 Click(6.92f,370,650);
 if(FParse::Param(Args,TEXT("FluxMasteryDesk"))&&F.Clock>=6.96f){
  using Prompt=FClassDesk::EPrompt;
  Tap(Right,7.07f);Tap(Y,7.29f);Click(7.55f,429,575);
  Tap(Down,7.78f);
  if(At(7.97f)){
   if(!Check(D.Index==19&&C::Apex(D.Draft)==1&&C::Used(D.Draft)==0&&D.Prompt==Prompt::None,TEXT("first mastery page")))return;
   Shot(TEXT("Seventh"));
  }
  Tap(A,8.1f);Click(8.37f,429,575);Tap(A,8.59f);
  if(At(8.74f)){
   if(!Check(D.Index==31&&D.Prompt==Prompt::Extend&&C::Depth(D.Draft,1)==1&&C::Depth(D.Proposal,1)==5,TEXT("linked extension preview")))return;
   Shot(TEXT("Extension"));
  }
  Tap(A,8.91f);Click(9.14f,429,337);Tap(EKeys::Gamepad_RightShoulder,9.35f);
  if(At(9.55f)){
   if(!Check(D.Index==22&&C::Echo(D.Draft,1)==1&&C::Used(D.Draft)==5&&!C::Used(P.CallingBuild()),TEXT("pin a lower extension")))return;
   Shot(TEXT("Encore"));
  }
  Tap(X,9.68f);Tap(Y,9.71f);
  if(At(9.99f)&&!Check(F.Reel.Active&&F.Reel.Playing==FReel::Path(C::Necromancer,1)&&
   D.Index==22&&C::Echo(D.Draft,1)==1&&C::Depth(D.Draft,1)==5&&D.Prompt==Prompt::None,
   TEXT("X before Y does not refund a learned skill")))return;
  Tap(B,10.11f);
  Tap(EKeys::Gamepad_LeftThumbstick,10.490f);
  if(At(10.830f)){
   if(!Check(F.Reel.Active&&F.Reel.Chosen==FReel::Echo(C::Necromancer,1,1),TEXT("watch extension")))return;
   if(FParse::Param(Args,TEXT("FluxVerifyEchoes"))&&
    !Check(F.Reel.Cue>=0&&F.Reel.Frame>0&&F.Reel.Playing==F.Reel.Chosen,TEXT("in-game cue")))return;
   Shot(TEXT("EncorePlay"));
  }
  Tap(B,11.040f);Tap(Down,11.310f);
  auto HoldCompare=[&](float T,bool Held){
   if(At(T))PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::RightShift,
      Held?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  };
  HoldCompare(11.580f,true);
  if(At(11.820f)&&!Check(D.Index==25&&D.SeenNode()==22&&D.Compare&&F.Reel.Playing==FReel::Echo(D.Id,1,1),
    TEXT("comparing pinned mastery")))return;
  Tap(EKeys::Gamepad_LeftThumbstick,11.880f);HoldCompare(12.090f,false);
  if(At(12.270f)&&!Check(F.Reel.Active&&F.Reel.ClipNode==22&&F.Reel.Chosen==FReel::Echo(D.Id,1,1)&&
   D.Index==25&&C::Echo(D.Draft,1)==1,TEXT("comparison expands the displayed skill")))return;
  Tap(B,12.340f);Click(12.680f,1130,237);
  if(At(12.960f)&&!Check(F.Reel.Active&&F.Reel.Chosen==FReel::Path(D.Id,1)&&D.Index==25,
   TEXT("See path click beside mastery thumbnail")))return;
  Tap(B,13.070f);Click(13.390f,980,210);
  if(At(13.700f)&&!Check(F.Reel.Active&&F.Reel.ClipNode==25&&F.Reel.Chosen==FReel::Echo(D.Id,1,2)&&
   C::Echo(D.Draft,1)==1,TEXT("thumbnail restores hovered mastery")))return;
  Tap(B,13.810f);Tap(Up,14.140f);
  Tap(X,14.570f);
  if(At(14.800f)){
   if(!Check(D.Prompt==Prompt::Refund&&C::Depth(D.Proposal,1)==1&&C::Echo(D.Proposal,1)==0,TEXT("cascade to last paid skill")))return;
   Shot(TEXT("EncoreLoss"));
  }
  Tap(B,15.050f);Tap(EKeys::Gamepad_Special_Left,15.270f);
  if(At(15.440f)&&!Check(D.Index==16&&C::Depth(D.Draft,1)==5,TEXT("back to apex")))return;
  Tap(X,15.630f);
  if(At(15.830f)&&!Check(D.Prompt==Prompt::Refund&&!C::Used(D.Proposal)&&C::Apex(D.Proposal)<0,TEXT("apex protects all extensions")))return;
  Tap(B,16.080f);Click(16.350f,417,620);Tap(Left,16.570f);
  if(At(16.750f)&&!Check(D.Index==18&&C::Chosen(D.Draft,1)==2,TEXT("parallel paths keep choice")))return;
  Tap(Right,16.940f);Tap(Start,17.200f);
  if(At(17.470f)&&!Check(!D.Active&&P.Calling()==C::Necromancer&&C::Used(P.CallingBuild())==5&&
      C::Echo(P.CallingBuild(),1)==1&&F.Arts.Slots[1].Extra==1,TEXT("applied to live combat")))return;
  Tap(B,17.710f);Tap(B,17.930f);Tap(EKeys::M,18.240f);
  if(At(18.520f)&&!Check(F.Proof.Console,TEXT("exit to lab")))return;
  Tap(EKeys::BackSpace,18.790f);
  if(At(19.440f)){
   if(!Check(!F.Practice&&!F.Story&&!F.Ready&&R.BeforeRange==Snapshot(),TEXT("mastery loan does not persist")))return;
   End(true);
  }
  return;
 }
 if(Branches&&F.Clock>=6.96f){
  const auto& Reel=F.Reel;
  using Prompt=FClassDesk::EPrompt;
  // The loan has twenty points. Visit a locked form from the top skill
  // and follow its map shortcut without silently buying five rows.
  Tap(Right,7.08f);Tap(EKeys::Gamepad_RightTrigger,7.31f);
  Tap(Up,7.56f);
  if(At(7.79f)){
   if(!Check(D.Id==C::Necromancer&&D.Index==1&&D.FormPick==2&&!D.Dirty()&&!P.CallingFocus(),TEXT("browse locked form")))return;
   Shot(TEXT("LockedForm"));
  }
  Tap(A,7.96f);
  if(At(8.12f)&&!Check(D.Index==13&&D.FormPick<0&&!D.Draft&&!D.Dirty(),TEXT("locked form finds link")))return;
  Tap(A,8.27f);
  if(At(8.48f)){
   if(!Check(D.Prompt==Prompt::Extend&&C::Spent(D.Proposal)==9&&!D.Draft,TEXT("linked purchase cost")))return;
   Shot(TEXT("Route"));
  }
  Tap(B,8.65f);
  if(At(8.88f)&&!Check(!D.Draft&&!D.Pins&&D.Prompt==Prompt::None&&D.Index==13,TEXT("cancel leaves ranks untouched")))return;
  Tap(A,9.09f);Click(9.34f,567,414);
  if(At(9.53f)){
   if(!Check(C::Rank(D.Draft,13)==1&&C::Spent(D.Draft)==9&&D.Prompt==Prompt::None,TEXT("confirm linked draft")))return;
   Shot(TEXT("TrainedLink"));
  }
  Tap(EKeys::Gamepad_RightShoulder,9.68f);
  Click(9.95f,1021,552);Click(10.16f,330,431);
  if(At(10.47f)){
   if(!Check(D.FormPick==2&&D.Pins==C::PutPin(0,1,4)&&P.CallingFocus()==0,TEXT("browse on mouse without applying")))return;
   if(FParse::Param(Args,TEXT("FluxVerifyForms"))&&
     !Check(Reel.Playing==FReel::Form(D.Id,1,2)&&Reel.Frame>0&&Reel.Cue>=0,TEXT("variant footage and cue")))return;
   Shot(TEXT("ChooseForm"));
  }
  Tap(EKeys::J,10.68f);
  if(At(10.95f)){
   if(!Check(Reel.Active&&Reel.Chosen==FReel::Form(C::Necromancer,1,2)&&D.FormPick==2,TEXT("view form during draft")))return;
   Shot(TEXT("SeeForm"));
  }
  // The full player lets us inspect another skill or form without
  // equipping anything or losing the form highlighted in the picker.
  Tap(Down,10.96f);
  if(At(11.035f)&&!Check(Reel.Active&&Reel.Chosen==FReel::Skill(D.Id,1)&&
   D.FormPick==2&&D.Index==13,TEXT("inspect first skill from form")))return;
  Tap(EKeys::Gamepad_RightThumbstick,11.045f);
  if(At(11.12f)&&!Check(Reel.Active&&Reel.Chosen==FReel::Form(D.Id,1,2)&&
   D.FormPick==2&&D.Pins==C::PutPin(0,1,4),TEXT("return to uncommitted form")))return;
  Tap(B,11.14f);Tap(A,11.36f);
  const int Choice=C::PutShape(C::PutPin(0,1,4),1,2);
  if(At(11.55f)){
   if(!Check(!Reel.Active&&D.FormPick<0&&D.Pins==Choice&&!P.CallingFocus(),TEXT("form and focus independent")))return;
   Shot(TEXT("Evolved"));
  }
  Tap(Down,11.74f);Click(11.93f,429,180);
  Tap(X,12.14f);Tap(X,12.39f);
  if(At(12.58f)){
   if(!Check(D.Prompt==Prompt::Refund&&D.Pins==Choice&&!C::CleanFocus(D.Proposal,D.Pins),TEXT("forecast lost form and focus")))return;
   Shot(TEXT("Loss"));
  }
  Tap(B,12.75f);Tap(EKeys::C,13.03f);Tap(Left,13.23f);Tap(B,13.42f);
  if(At(13.61f)&&!Check(D.Pins==Choice&&D.FormPick<0,TEXT("back preserves both")))return;
  Tap(Start,13.79f);
  if(At(14.07f)){
   if(!Check(!D.Active&&P.Calling()==C::Necromancer&&P.CallingFocus()==Choice&&F.Arts.Slots[1].Form()==FluxArts::EForm::Bombard,
      TEXT("apply changes combat form")))return;
  }
  Tap(B,14.26f);Tap(B,14.52f);Tap(EKeys::M,14.87f);
  if(At(15.13f)&&!Check(F.Proof.Console,TEXT("reopen loan console")))return;
  Tap(EKeys::BackSpace,15.27f);
  if(At(15.77f)){
   if(!Check(!F.Practice&&!F.Story&&!F.Ready&&R.BeforeRange==Snapshot(),TEXT("loan cannot edit a real build")))return;
   End(true);
  }
  return;
 }

 Tap(Right,7.07f);Tap(Y,7.29f);Click(7.55f,429,575);
 Tap(EKeys::Gamepad_RightShoulder,7.66f);
 if(At(7.81f)){
  if(!Check(D.Pins==C::PutPin(0,1,5)&&P.CallingFocus()==0&&D.Glyphs.IsValid()&&D.Actions.IsValid(),TEXT("pin draft with controller and icon atlas")))return;
  if(!Check(D.Id==C::Necromancer&&D.Editing&&D.Index==16&&D.Draft==C::Plan(1,20)&&C::Apex(D.Draft)==1,TEXT("apex route")))return;
  Shot(TEXT("Necromancer"));
 }
 Click(7.91f,429,180);Tap(X,8.15f);Tap(X,8.38f);
 if(At(8.59f)){
  if(!Check(D.Prompt==FClassDesk::EPrompt::Refund&&C::Spent(D.Proposal)<C::Spent(D.Draft)-1,TEXT("cascade")))return;
  Shot(TEXT("Refund"));
 }
 Tap(B,8.76f);Tap(EKeys::Gamepad_LeftShoulder,9.02f);Tap(A,9.28f);
 if(At(9.44f)&&!Check(D.Editing&&!D.Draft&&!D.Pins,TEXT("clear and drop old pins")))return;
 Click(9.57f,525,654);Click(9.68f,1041,510);Click(9.82f,956,654);
 if(At(10.05f)&&!Check(F.Menu&&F.Tree&&!D.Active&&P.Calling()==C::Necromancer&&P.CallingBuild()==C::Plan(1,20)&&P.CallingFocus()==C::PutPin(0,1,0),TEXT("range install with mouse pin")))return;
 Tap(B,10.25f);Tap(B,10.5f);Tap(EKeys::M,10.94f);
 if(At(11.12f)&&!Check(F.Proof.Console,TEXT("reopen range")))return;
 Tap(EKeys::BackSpace,11.32f);
 if(At(11.79f)&&!Check(!F.Practice&&!F.Story&&!F.Ready&&R.BeforeRange==Snapshot(),TEXT("byte exact")))return;
 Tap(A,12.02f);
 if(At(12.54f)){
  if(!Check(F.Ready&&!F.Menu&&P.Calling()==C::Paladin,TEXT("deploy")))return;
  for(auto& Bot:F.Bots)Bot.Stun=60;
  F.Spawn=90;F.HP=.61f*P.MaxHP();F.Heal=5;F.Pulse=6;F.Ammo=1;
 }
 Tap(Start,12.8f);Tap(EKeys::C,13.02f);
 if(At(13.26f)){
  if(!Check(D.Active&&F.Menu&&!F.Tree&&D.Id==C::Paladin,TEXT("armory shortcut")))return;
  R.Fraction=F.HP/P.MaxHP();
 }
 Tap(Down,13.39f);Tap(Right,13.61f);Tap(A,13.82f);Tap(Y,14.04f);Tap(EKeys::V,14.15f);Tap(EKeys::F,14.27f);
 if(At(14.49f)&&!Check(!D.Active&&F.Menu&&P.Calling()==C::Sorcerer&&P.CallingFocus()==1&&P.Spec==C::Arcanist&&P.Vocation.Code(C::Paladin)==1&&
   FMath::IsNearlyEqual(F.HP/P.MaxHP(),R.Fraction,.0001f)&&F.Ammo==1&&F.Heal>0&&F.Pulse>0,TEXT("live switch conserves resources")))return;
 Tap(B,14.72f);
 if(At(14.97f)){
  if(!Check(!F.Menu&&F.Ready&&!F.Dead&&P.Calling()==C::Sorcerer,TEXT("return to play")))return;
  Shot(TEXT("Live"));
 }
 if(!Film){if(At(15.46f))End(true);return;}
 auto& Reel=F.Reel;
 static int Frame=-1;
 static TArray<uint8> Original;
 Tap(Start,15.28f);Tap(EKeys::C,15.59f);
 if(At(15.99f)){
  if(!Check(D.Active&&Reel.Surface.IsValid()&&Reel.Playing==FReel::Signature(C::Sorcerer)&&
   Reel.Count()>10&&Reel.Decoded>5,TEXT("native playback in class gallery")))return;
  Frame=Reel.Frame;Original=Snapshot();Shot(TEXT("FilmStrip"));
 }
 Tap(EKeys::Gamepad_LeftThumbstick,16.26f);
 if(At(16.77f)){
  if(!Check(Reel.Active&&D.Active&&Reel.Frame>=0&&Reel.Chosen==FReel::Signature(C::Sorcerer),
   TEXT("expand without equipping")))return;
  Shot(TEXT("FilmPlayer"));
 }
 Tap(A,16.95f);
 if(At(17.11f)){if(!Check(Reel.Paused,TEXT("freeze")))return;Frame=Reel.Frame;}
 if(At(17.38f)&&!Check(Reel.Frame==Frame,TEXT("pause holds texture")))return;
 Tap(Right,17.52f);
 if(At(17.68f)&&!Check(Reel.Frame>Frame&&Reel.Paused,TEXT("step")))return;
 Tap(X,17.78f);
 if(At(18.f)&&!Check(Reel.Frame<9&&!Reel.Paused,TEXT("replay")))return;
 Tap(Y,18.12f);Tap(B,18.35f);
 if(At(18.51f)&&!Check(!Reel.Active&&Reel.Freeze&&D.Active&&Original==Snapshot(),TEXT("reduced motion no save")))return;
 Tap(Left,18.66f);
 if(At(18.85f))Frame=Reel.Frame;
 if(At(19.16f)&&!Check(Reel.Frame==Frame&&D.Id==C::Berserker,TEXT("still selection")))return;
 Click(19.33f,1028,245);Click(19.52f,695,655);
 if(At(19.78f)&&!Check(Reel.Active&&!Reel.Freeze&&!Reel.Paused,TEXT("mouse and autoplay")))return;
 Tap(EKeys::Five,19.79f);
 if(At(19.885f)&&!Check(Reel.Active&&Reel.Chosen==FReel::Path(D.Id,1)&&
   !D.Editing&&!D.Dirty()&&Original==Snapshot(),TEXT("watch path directly from roster")))return;
 Click(19.92f,1102,658);Tap(A,20.17f);Tap(EKeys::J,20.47f);
 if(At(20.82f)){
  if(!Check(Reel.Active&&Reel.Chosen==FReel::Skill(D.Id,0)&&D.Editing,TEXT("open unowned skill preview")))return;
  if(FParse::Param(Args,TEXT("FluxVerifySkillMedia"))){
   if(!Check(Reel.Playing==Reel.Chosen&&Reel.Frame>0&&Reel.Count()>20,TEXT("play actual selected effect")))return;
   if(!Check(Reel.Cue>=0&&Reel.Cue<Reel.Count(),TEXT("stored effect marker")))return;
   Shot(TEXT("SkillPlayer"));
  }
 }
 if(FParse::Param(Args,TEXT("FluxVerifySkillMedia"))){
  Tap(EKeys::Gamepad_RightShoulder,20.84f);
  if(At(20.976f)&&!Check(Reel.Paused&&Reel.Frame>=Reel.Cue&&Reel.Frame<=Reel.Cue+1,TEXT("seek cast effect")))return;
 }
 Tap(B,21.f);
 if(At(21.26f)&&!Check(!Reel.Active&&D.Editing&&Original==Snapshot()&&P.Calling()==C::Sorcerer,TEXT("no draft side effects")))return;
 Tap(EKeys::Gamepad_RightThumbstick,21.39f);
 if(At(21.79f)){
  if(!Check(Reel.Active&&D.Editing&&Reel.Chosen==FReel::Path(D.Id,0),TEXT("path shortcut")))return;
  if(FParse::Param(Args,TEXT("FluxVerifySkillMedia"))){
   if(!Check(Reel.Playing==Reel.Chosen&&Reel.Frame>0&&Reel.Count()>20&&Reel.Cue>=0,TEXT("full path footage")))return;
   Shot(TEXT("PathPlayer"));
  }
 }
 Tap(EKeys::Escape,21.94f);Click(22.17f,393,121);
 if(At(22.44f)&&!Check(Reel.Active&&Reel.Chosen==FReel::Path(D.Id,1)&&D.Index==0&&Original==Snapshot(),TEXT("click path preserves draft")))return;
 Tap(B,22.55f);
 for(int J=0;J<9;++J){
  const int Col=J%3;
  const float T=22.93f+.88f*J;
  if(J<6){
   // Y first and modifier second must choose the same film.
   Tap(Y,T+(J<3?0.f:.033f));
   Tap(Col==0?EKeys::Gamepad_LeftShoulder:Col==1?EKeys::Gamepad_FaceButton_Left:EKeys::Gamepad_RightShoulder,T+(J<3?.033f:0.f));
  }else Tap(Col==0?EKeys::Four:Col==1?EKeys::Five:EKeys::Six,T);
  if(At(T+.44f)){
   if(!Check(Reel.Active&&Reel.Chosen==FReel::Path(D.Id,Col)&&D.Index==0&&!D.WatchHeld&&
     D.Prompt==FClassDesk::EPrompt::None&&!D.Dirty()&&Original==Snapshot(),TEXT("cast buttons play without training or clearing")))return;
   if(FParse::Param(Args,TEXT("FluxVerifySkillMedia"))&&
     !Check(Reel.Playing==Reel.Chosen&&Reel.Frame>0&&Reel.Cue>=0,TEXT("controller and keyboard play action footage")))return;
   if(J==2)Shot(TEXT("WatchRight"));
  }
  Tap(B,T+.62f);
 }
 HoldFor(Y,30.680f,31.070f);
 if(At(31.020f)&&!Check(D.Editing&&D.WatchHeld&&!Reel.Active&&!D.Draft,TEXT("hold Y to inspect all three actions")))return;
 if(At(31.140f)&&!Check(!D.WatchHeld&&!D.Draft&&!D.Dirty()&&D.Prompt==FClassDesk::EPrompt::None&&
   D.Index==0&&Original==Snapshot(),TEXT("releasing an inspection hold leaves the empty draft alone")))return;
 Tap(EKeys::Four,31.165f);Click(31.300f,964,47);
 if(At(31.570f)&&!Check(Reel.Active&&Reel.Chosen==FReel::Path(D.Id,1)&&Reel.Frame>0,TEXT("click another action during playback")))return;
 Tap(EKeys::Gamepad_RightShoulder,31.750f);Tap(Y,31.780f);
 if(At(32.110f)&&!Check(Reel.Active&&!Reel.Freeze&&!Reel.Paused&&Reel.Chosen==FReel::Path(D.Id,2)&&
     !D.WatchHeld&&D.Index==0&&Original==Snapshot(),TEXT("switch with chord without cue pause")))return;
 Tap(EKeys::Four,32.190f);
 if(At(32.510f)&&!Check(Reel.Active&&Reel.Chosen==FReel::Path(D.Id,0)&&Reel.Playing==Reel.Chosen,TEXT("direct keyboard comparison")))return;
 // Compare the six first casts and five follow-ups without leaving the player.
 const int Last=(C::AllRows-1)*C::Cols;
 auto AtClip=[&](float T,FName Want,int N,const TCHAR* Description){
  return !At(T)||Check(Reel.Active&&Reel.Chosen==Want&&Reel.Playing==Want&&Reel.ClipNode==N&&Reel.Frame>=0&&
   D.Index==0&&D.Editing&&D.Prompt==FClassDesk::EPrompt::None&&!D.WatchHeld&&!D.Dirty()&&Original==Snapshot(),Description);
 };
 Tap(Down,32.660f);
 if(!AtClip(32.910f,FReel::Skill(D.Id,0),0,TEXT("first chip from action")))return;
 Click(32.960f,929,602);
 if(!AtClip(33.240f,FReel::Echo(D.Id,0,4),Last,TEXT("mouse to last mastery")))return;
 Tap(EKeys::V,33.330f);
 if(At(33.540f)){
  if(!Check(Reel.Paused&&Reel.Frame==FMath::Min(Reel.Count()-1,Reel.Cue+1),TEXT("seek mastery effect during comparison")))return;
  Shot(TEXT("AllSkills"));
  Reel.Stamp=F.Clock-1.2f;
 }
 if(At(33.600f)&&!Check(Reel.Paused&&Reel.Frame==FMath::Min(Reel.Count()-1,Reel.Cue+1),TEXT("paused frame survives a long gap")))return;
 Tap(Down,33.620f);
 if(!AtClip(33.870f,FReel::Skill(D.Id,0),0,TEXT("wrap down to first cast")))return;
 Tap(EKeys::Up,33.950f);
 if(!AtClip(34.200f,FReel::Echo(D.Id,0,4),Last,TEXT("wrap up to last mastery")))return;
 Tap(EKeys::Gamepad_RightThumbstick,34.260f);
 if(!AtClip(34.500f,FReel::Path(D.Id,0),0,TEXT("return to path by stick")))return;
 Tap(EKeys::Six,34.550f);Tap(Up,34.860f);
 if(!AtClip(35.090f,FReel::Echo(D.Id,2,4),Last+2,TEXT("up from another path")))return;
 Tap(EKeys::J,35.160f);
 if(!AtClip(35.410f,FReel::Skill(D.Id,0),0,TEXT("return to original tree selection")))return;
 Click(35.510f,1040,604);
 if(!AtClip(35.760f,FReel::Path(D.Id,0),0,TEXT("path action click")))return;
 Tap(Y,35.890f);
 if(At(36.150f)&&!Check(Reel.Freeze&&Reel.Paused&&!D.WatchHeld,TEXT("tap still toggles autoplay")))return;
 Tap(Up,36.220f);
 if(At(36.450f)&&!Check(Reel.Freeze&&Reel.Paused&&Reel.Frame>=Reel.Cue&&Reel.ClipNode==Last,TEXT("autoplay preference follows comparison")))return;
 Tap(B,36.550f);
 if(At(36.770f)&&!Check(!Reel.Active&&Reel.ClipNode==INDEX_NONE&&Reel.HintLines.IsEmpty()&&
   D.Editing&&D.Index==0&&!D.Dirty()&&Original==Snapshot(),TEXT("comparison leaves focus and build unchanged")))return;
 Click(36.860f,1130,242);
 if(!AtClip(37.150f,FReel::Path(D.Id,0),0,TEXT("See path beside skill thumbnail")))return;
 Tap(EKeys::Gamepad_Special_Left,37.210f);
 if(!AtClip(37.450f,FReel::Signature(D.Id),INDEX_NONE,TEXT("signature from path with View")))return;
 Tap(EKeys::Six,37.53f);
 if(!AtClip(37.780f,FReel::Path(D.Id,2),2,TEXT("right path from signature")))return;
 Click(37.86f,1080,508);
 if(!AtClip(38.110f,FReel::Signature(D.Id),INDEX_NONE,TEXT("signature button")))return;
 Tap(EKeys::Five,38.190f);
 if(!AtClip(38.410f,FReel::Path(D.Id,1),1,TEXT("center path from signature")))return;
 Tap(EKeys::Three,38.490f);
 if(!AtClip(38.720f,FReel::Signature(D.Id),INDEX_NONE,TEXT("signature keyboard")))return;
 // Compare exact motion with three different speed controls. The
 // recording and timing may change, the pending tree cannot.
 Tap(Start,38.810f);
 if(At(39.030f)&&!Check(Reel.Paused&&Reel.Freeze&&Reel.PlayRate()==.5f&&D.Active&&Original==Snapshot(),
    TEXT("Menu halves playback speed without starting or equipping")))return;
 Tap(EKeys::K,39.120f);Click(39.350f,529,561);
 if(At(39.600f)){
  if(!Check(Reel.Paused&&Reel.PlayRate()==.25f&&Reel.Frame==FMath::RoundToInt(422.f/845*(Reel.Count()-1)),
    TEXT("seek timeline without toggling paused quarter speed")))return;
  Frame=Reel.Frame;
 }
 Tap(Left,39.690f);
 if(At(39.860f)&&!Check(Reel.Paused&&Reel.Frame==Frame-1,TEXT("quarter speed D-pad steps one frame")))return;
 Tap(EKeys::Period,39.950f);
 if(At(40.120f)&&!Check(Reel.Frame==Frame,TEXT("period steps one frame forward")))return;
 Tap(EKeys::Comma,40.190f);
 if(At(40.370f)&&!Check(Reel.Frame==Frame-1,TEXT("comma steps one frame backward")))return;
 // While paused, engage the stick, then change clips without releasing.
 // No movement is allowed in the next one until the stick is centered.
 if(F.Clock>=40.42f&&F.Clock<42.70f){
  const float Axis=F.Clock<40.62f?.12f:F.Clock<41.50f?1.f:F.Clock<41.86f?0.f:F.Clock<42.30f?-1.f:0.f;
  PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_RightX,
    Axis,F.Clock-Before,1,FPlatformTime::Cycles64()));
 }
 if(At(40.580f)&&!Check(Reel.SeekReady&&Reel.Frame==Frame-1,TEXT("ignore right stick drift")))return;
 if(At(40.950f)&&!Check(Reel.Frame>=Frame+3&&Reel.Paused,TEXT("right stick seeks forward")))return;
 Tap(EKeys::Six,41.020f);
 if(At(41.400f)){
  if(!Check(Reel.Chosen==FReel::Path(D.Id,2)&&Reel.Paused&&Reel.PlayRate()==.25f&&!Reel.SeekReady&&
    Reel.Frame==FMath::Min(Reel.Cue+1,Reel.Count()-1),TEXT("held stick cannot skip a new preview")))return;
  Frame=Reel.Frame;Shot(TEXT("Precision"));
 }
 Click(41.610f,952,562);
 if(At(41.790f)&&!Check(Reel.SeekReady&&Reel.Frame==Reel.Count()-1,TEXT("neutral re-arms scrub on final frame")))return;
 if(At(42.230f)&&!Check(Reel.Paused&&Reel.Frame<Reel.Count()-4,TEXT("right stick seeks backward")))return;
 Click(42.420f,107,560);Tap(Left,42.610f);
 if(At(42.850f)&&!Check(Reel.Paused&&Reel.Frame==0,TEXT("first frame clamps")))return;
 Tap(A,42.920f);
 HoldFor(Y,43.020f,43.500f);
 if(At(43.400f)&&!Check(D.WatchHeld&&Reel.Active&&Reel.Freeze,TEXT("inspect player controls with Y held")))return;
 if(At(43.660f)&&!Check(!D.WatchHeld&&Reel.Freeze&&!Reel.Paused&&!D.Dirty(),
    TEXT("inspection release preserves autoplay preference and manual play")))return;
 if(At(43.740f)&&!Check(!Reel.Paused&&Reel.Frame>=2&&Reel.Frame<=4&&Reel.PlayRate()==.25f,
    TEXT("quarter speed playback advances at recording cadence")))return;
 Click(43.840f,815,126);
 if(At(44.070f)&&!Check(Reel.PlayRate()==1.f&&!Reel.Paused&&Reel.Frame>5&&D.Index==0&&
    D.Editing&&!D.Dirty()&&Original==Snapshot(),TEXT("speed button restores normal motion without changing build")))return;
 // Same clip throughout. Lose the controller with X pending, then attach
 // with both triggers up. A provisional zero arrives before a held stick.
 if(F.Clock>=43.81f){
  auto& Link=F.PadLink.Fixture;
  Link.Enabled=true;Link.Now=F.Clock;
  Link.Ready=F.Clock<44.50f||F.Clock>=44.80f;
  Link.Focused=F.Clock<45.80f||F.Clock>=46.06f;
  F.Rejoin.Sim.Enabled=true;F.Rejoin.Sim.Focus=Link.Focused;
  const bool Held=(F.Clock>=44.82f&&F.Clock<45.22f)||(F.Clock>=45.42f&&F.Clock<45.65f);
  const float Axis=Held?1.f:F.Clock>=45.87f&&F.Clock<46.32f?-1.f:0.f;
  const auto Device=FInputDeviceId::CreateFromInternalId(0);
  PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightX,Axis,F.Clock-Before,1,FPlatformTime::Cycles64()));
  HoldFor(X,44.34f,44.58f);
  // No stale Back press during an unplug or while another app has focus.
  Tap(B,44.56f);Tap(B,45.91f);
 }
 Click(44.14f,FMath::RoundToFloat(Reel.EffectX()),561);
 if(At(44.31f)&&!Check(Reel.Frame==Reel.EffectFrame()&&Reel.Paused,TEXT("gold mark click matches RB and V")))return;
 if(At(44.44f)){
  if(!Check(Reel.Active&&Reel.Paused&&Reel.SeekReady&&D.WatchButton==1&&F.PadLink.Status.Ready(),
    TEXT("pending X in a paused clip before unplug")))return;
  Frame=Reel.Frame;
 }
 if(At(44.70f)&&!Check(Reel.Active&&!F.PadLink.Status.Ready()&&F.PadLink.PreviewGuard&&D.WatchButton==INDEX_NONE&&
   Reel.Paused&&!Reel.SeekReady&&Reel.Frame==Frame,TEXT("detaching does not release X into replay")))return;
 if(At(45.12f)&&!Check(F.PadLink.Status.Ready()&&!F.PadLink.PreviewGuard&&!F.Rejoin.BlockPad&&
   PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX)>.8f&&!Reel.SeekReady&&Reel.Frame==Frame,
   TEXT("controller reconnected with stick held and triggers released")))return;
 if(At(45.35f)&&!Check(Reel.SeekReady&&Reel.Paused&&Reel.Frame==Frame,
   TEXT("fresh neutral after reconnect arms without seeking")))return;
 if(At(45.74f)){
  if(!Check(Reel.Frame>=Frame+2&&Reel.Paused,TEXT("fresh stick movement seeks after reconnection")))return;
  Frame=Reel.Frame;
 }
 if(At(46.22f)&&!Check(Reel.Active&&F.Rejoin.Foreground&&!Reel.SeekReady&&Reel.Frame==Frame&&
   PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX)<-.8f,TEXT("held seek across focus loss waits for center")))return;
 if(At(46.48f)){
  if(!Check(Reel.SeekReady&&Reel.Paused&&Reel.Frame==Frame&&Reel.Chosen==FReel::Path(D.Id,2)&&
    D.Active&&D.Editing&&!D.Dirty()&&D.Index==0&&Original==Snapshot(),TEXT("reconnect preserves clip and training")))return;
  UE_LOG(LogTemp,Display,TEXT("Class player reconnect PASS pending=cancelled held=ignored neutral=armed focus=restored"));
 }
 // Another overlay opens and closes in one tick with RT down. A must
 // not resume playback, but B returns directly to the unchanged draft.
 if(At(46.51f)){F.Rejoin.Sim.Pressure=.73f;F.Rejoin.Synthetic().Blur();}
 Tap(A,46.54f);
 if(At(46.65f)&&!Check(F.Rejoin.BlockPad&&Reel.Active&&Reel.Paused&&!Reel.SeekReady&&Reel.Frame==Frame,
   TEXT("held trigger protects paused clip")))return;
 Tap(B,46.68f);
 if(At(46.80f)){
  if(!Check(F.Rejoin.BlockPad&&F.Rejoin.Foreground&&!F.PadLink.PreviewGuard&&!Reel.Active&&D.Active&&
    D.Editing&&!D.Dirty()&&D.Index==0&&Original==Snapshot(),TEXT("back from clip through held RT")))return;
  F.Rejoin.Sim.Pressure=0;
 }
 Tap(B,46.90f);Tap(B,47.12f);Tap(B,47.41f);
 if(At(47.75f)){
  if(!Check(!F.Menu&&!Reel.Active&&!D.Active&&F.Ready,TEXT("resume game")))return;
  UE_LOG(LogTemp,Display,TEXT("Class player precision PASS speeds=3 drift=1 neutral=1 framekeys=2 ends=2 draft=unchanged"));
  End(true);
 }
}
#endif
