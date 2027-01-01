#include "Field.h"
#include "Hero.h"
#include "VocationShapes.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

// One actor-free save plus the normal loan range. All input passes through
// the same action arbitration as a physical pad. Tests never bind a disk slot.
void FluxPathTrial(AField& F,APlayerController& PC,float Before)
{
 namespace C=FluxClasses;
 namespace VA=FluxArts;
 using Form=VA::EForm;
 struct FProbe{
  TWeakObjectPtr<UFluxSave> Original;
  TArray<uint8> BeforeLoan;
  FVector Home=FVector::ZeroVector;
  FRotator Sight=FRotator::ZeroRotator;
  int Index=-1,Casts=0,Closed=0,Primaries=0,Focus=0,Shots=0,Contacts=0,Checks=0,Hits=0,Counters=0,Missed=0;
  int Start=0,Total=0,Serial=0,Gun=0,Size=0,Keys=0,Chains=0;
  int64 Variants=0,Actions=0;
  bool ClosedOut=false,Started=false;
  float Base=0,Limit=0;
 };
 static FProbe Run;
 if(Run.ClosedOut)return;
 const auto Args=FCommandLine::Get();
 const bool Extras=FParse::Param(Args,TEXT("FluxEchoes"));
 const bool Forms=!Extras&&FParse::Param(Args,TEXT("FluxForms"));
 const bool Full=!Extras&&!Forms&&FParse::Param(Args,TEXT("FluxAllPins")),Film=FReel::Filming();
 const bool Native=FParse::Param(Args,TEXT("FluxLongPaths"));
 const bool Shots=FParse::Param(Args,TEXT("FluxShots"))&&!Film;
 const bool Keys=FParse::Param(Args,TEXT("FluxPathKeys"));
 auto& Room=F.Proof;
 auto& Bank=F.Arts;
 auto Save=[](UFluxSave* P){TArray<uint8> Data;UGameplayStatics::SaveGameToMemory(P,Data);return Data;};
 auto Stop=[&](bool OK){
  Run.ClosedOut=true;F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("PathCasts complete %s casts=%d natural=%d main=%d focus=%d impacts=%d contacts=%d counter=%d missed=%d keys=%d views=%d checks=%d all=%d chains=%d"),
   OK?TEXT("PASS"):TEXT("FAIL"),Run.Casts,Run.Closed,Run.Primaries,Run.Focus,Run.Hits,Run.Contacts,Run.Counters,Run.Missed,Run.Keys,Run.Shots,Run.Checks,int(Full),Run.Chains);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool Good,const TCHAR* Label){
  ++Run.Checks;
  if(!Good){
   UE_LOG(LogTemp,Error,TEXT("PathCasts FAIL %s time=%.3f step=%d class=%d build=%lld pins=%d valid=%d menu=%d starts=%d,%d,%d hp=%.1f ammo=%d shot=%d heel=%.1f nova=%.1f edge=%d gun=%d pending=%d"),
    Label,F.Clock,Run.Index,Bank.Id,Bank.Build,Bank.Pins,F.Calling.Valid(F),F.Menu,Bank.Slots[0].Starts,Bank.Slots[1].Starts,
    Bank.Slots[2].Starts,F.HP,F.Ammo,F.Magic.Casts[0],F.Heal,F.Pulse,F.Blades.Serial,F.P->Equipped,Room.Pending);
   Stop(false);
  }
  return Good;
 };
 if(!F.Test||!F.TrialMode||F.Automation||F.TrialFail||F.SaveFail||F.P->SaveRevision()!=0||
    F.Clock>8.f+(Extras?C::Steps*VA::Count:Full?C::Count*C::Nodes:Forms?VA::Count*2:VA::Count)*11.f||!FParse::Param(Args,TEXT("NoGamepad"))||
    !FParse::Param(Args,TEXT("RenderOffscreen"))){Stop(false);return;}
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 if(At(.24f)){
  if(!Check(!F.Ready&&!F.Story&&!F.Practice&&F.P->GetOuter()==GetTransientPackage(),TEXT("transient title")))return;
  Run.Original=F.P.Get();Run.BeforeLoan=Save(F.P.Get());
  Room.Enter(F,true);
 }
 if(At(.52f)){
  if(!Check(Room.Active&&Room.Console&&Room.Loan&&F.P!=F.Story,TEXT("range loan")))return;
  Room.Setup={3,0};Room.Restart(F);F.Menu=Room.Console=false;
  const int All=Extras?C::Steps*VA::Count:Full?C::Count*C::Nodes:Forms?VA::Count*2:VA::Count;
  int Start=0;
  FParse::Value(Args,TEXT("FluxFirst="),Start);
  Run.Start=FMath::Clamp(Start,0,All-1);
  // Default filming covers only the disk-backed library. Ordinary trials
  // and explicitly selected extended ranges still cover all classes.
  const int Recorded=C::Original*(All/C::Count);
  int Length=(Film&&Run.Start<Recorded?Recorded:All)-Run.Start;
  FParse::Value(Args,TEXT("FluxTake="),Length);
  Run.Total=FMath::Clamp(Length,1,All-Run.Start);
 }
 if(F.Clock<.96f)return;
 if(!Run.Started){
  if(!Check(Room.Active&&F.Ready&&!F.Menu&&F.Bots.Num()==3,TEXT("three live targets")))return;
  Run.Home=F.GetActorLocation();Run.Started=true;
  Run.Sight=(F.Bots[1].At(98)-F.Eye->GetComponentLocation()).Rotation();
 }
 if(Run.Index<0||F.Clock>=Run.Base+Run.Limit){
  ++Run.Index;
  if(Run.Index>=Run.Total){
   if(!Check(Run.Casts==Run.Total&&Run.Closed==Run.Total&&Run.Primaries==Run.Total&&Run.Focus==Run.Total,
     TEXT("activation and effect accounting")))return;
   const int PerClass=Extras?3*C::Steps:Full?C::Nodes:Forms?6:3;
   const int Chained=Run.Start+Run.Total-FMath::Max(Run.Start,FluxSeas::First*PerClass);
   if(!Film&&!Check(Run.Chains==FMath::Max(Chained,0),TEXT("all High Seas chains spent once")))return;
   if(Run.Total>=(Forms?2:1)*VA::Count&&!Full&&!Extras&&!Check(Run.Variants==((1LL<<int(Form::Count))-1),TEXT("all cast forms")))return;
   if(Run.Total==C::Count*C::Nodes&&
      !Check(Run.Actions==((1LL<<int(VA::EAction::Count))-2),TEXT("every follow-up action")))return;
   Room.Leave(F);
   if(!Check(!Room.Active&&!F.Practice&&!F.Story&&F.P.Get()==Run.Original.Get()&&Save(F.P.Get())==Run.BeforeLoan,TEXT("byte exact save")))return;
   Stop(true);return;
  }
  Run.Base=F.Clock;
 }
 const int Number=Run.Start+Run.Index;
 const int Step=(Number/3)%C::Steps;
 const int Mode=Forms?1+Number%2:Extras&&!Film?Step%3:0;
 const int Id=Extras?Number/(3*C::Steps):Full?Number/C::Nodes:Forms?Number/6:Number/3;
 const int Col=Forms?(Number/2)%3:Number%3;
 const int Node=Extras?Col+3*Step:Full?Number%C::Nodes:Forms?C::Root(Col,Mode):Col+(Film?0:(Id%6)*3);
 const auto& D=FluxEvolution::Read(Id,Col,Mode);
 const bool ChainedPath=!Film&&FluxSeas::Active(Id);
 auto& Slot=Bank.Slots[Col];
 auto& P=*F.P;
 const float Now=F.Clock-Run.Base;
 const bool Keyboard=Extras?(Keys||Number%2==1):Keys||(Full&&Node>=3&&Node%2==0)||(Mode==2);
 const bool Close=D.Form==Form::Evade||D.Form==Form::Blade||D.Form==Form::Ward;
 const bool Ground=D.Form==Form::Mines||D.Form==Form::Ward||D.Form==Form::Trap||D.Form==Form::Field;
 if(Now==0){
  if(!Check(!F.Dead&&!F.Clear&&F.Ready&&F.Bots.Num()==3&&Room.Active&&!F.Menu,TEXT("live field")))return;
  Run.Limit=Native||(Film&&!Extras)?D.Span+1.24f:Extras?Film?3.12f:1.87f:1.66f;
  Bank.Reset();F.Calling.Reset(F);
  const auto Route=C::Plan(Col,C::Budget);
  const auto Code=Extras?C::Grow(Route,C::Nodes+3*Step+Col,C::MaxEcho,true):Route;
  if(!Check(P.ChooseCalling(Id,Code,C::PutShape(C::PutPin(0,Col,Node/3),Col,Mode)),TEXT("trained choice")))return;
  P.Edges.Layout=(Id+(Node/3))%3;P.Hero=Id%Crew::Count;
  F.Calling.Bind(F);Bank.Bind(F);
  if(!Check(Slot.Plan.FocusN==Node&&Slot.Plan.CanCast()&&Slot.Plan.Main.Any()&&Slot.Plan.Focus.Any()&&
    Slot.Plan.Icon==Id*3+Col&&Slot.Form()==D.Form&&D.Tone==Slot.Tone()&&Slot.Period==D.CD&&
    C::Shape(P.CallingFocus(),Col)==Mode,TEXT("plan matches learned effect")))return;
  F.GetCharacterMovement()->StopMovementImmediately();
  const FVector NewSpot=Close?Run.Home+Run.Sight.Vector().GetSafeNormal2D()*264.:Run.Home;
  F.SetActorLocation(NewSpot,false,nullptr,ETeleportType::TeleportPhysics);
  PC.SetControlRotation((F.Bots[1].At(99)-F.Eye->GetComponentLocation()).Rotation());
  F.HP=P.MaxHP()*.62f;F.Shield=0;F.Magic.Mana=F.Magic.MaxMana*.48f;
  Run.Gun=P.Equipped;Run.Serial=F.Blades.Serial;
  F.Ammo=P.Magazine()-2;F.Mags.Add(P.Equipped,F.Ammo);
  F.Evade=F.Fire=F.Swap=F.Reload=F.Slide=F.Heal=F.Pulse=F.HeroCD=F.Shock=F.Kick=0;
  F.DashCD=4;F.Pets.Cooldown=4;
  for(float& Timer:F.Magic.Cooldown)Timer=3;
  Room.Current={};Room.Current.Limit=Run.Limit+2;Room.Pending=false;F.ProofPending=nullptr;
  for(auto& B:F.Bots)B.Burn=B.ChilledUntil=B.ArcUntil=B.Stun=0;
 }
 auto Hit=[&](float T){return At(Run.Base+T);};
 auto Input=[&](FKey Key,float Press,float End){
  if(Hit(Press)||Hit(End))PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
    Key,Hit(Press)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 if(Now<.44f)PC.SetControlRotation((F.Bots[1].At(99)-F.Eye->GetComponentLocation()).Rotation());
 constexpr float Launch=.38f;
 if(Keyboard)Input(Col==0?EKeys::Four:Col==1?EKeys::Five:EKeys::Six,Launch,.49f);
 else{
  const bool Chord=!Film&&Node%2==1;
  Input(EKeys::Gamepad_FaceButton_Top,Chord?Launch:.052f,.584f);
  Input(Col==0?EKeys::Gamepad_LeftShoulder:Col==1?EKeys::Gamepad_FaceButton_Left:EKeys::Gamepad_RightShoulder,Launch,.47f);
 }
 if(Hit(.54f)){
  if(!Check(Slot.Up&&Slot.CD>0&&Slot.Starts==1&&F.Calling.Starts==0&&Room.Current.Live()&&
      (Bank.Slots[0].Starts+Bank.Slots[1].Starts+Bank.Slots[2].Starts)==1,TEXT("exclusive button")))return;
  ++Run.Casts;Run.Keys+=int(Keyboard);
  if(!Check(F.Blades.Serial==Run.Serial&&F.Heal<=0&&F.Pulse<=0&&F.HeroCD<=0&&F.Reload<=0&&
    P.Equipped==Run.Gun,TEXT("no melee reload heal nova hero or swap")))return;
  if(D.Form==Form::Retaliate){
   const float After=F.Calling.Guard(F,42);
   if(!Check(After<42&&Slot.Blocks==1&&Slot.Deflect==1,TEXT("manual counter")))return;
   ++Run.Counters;
  }
  if(D.Form==Form::Ward&&!Check(F.Calling.Guard(F,23)<23,TEXT("ward protects within boundary")))return;
 }
 if(Hit(.776f)){
  if(!Check(P.Equipped==Run.Gun&&F.Reload<=0&&!Bank.Grip.Open()&&F.Blades.Serial==Run.Serial&&Slot.Up,TEXT("clean chord release")))return;
  if(!Check(!FApp::CanEverRender()||Slot.Plate.Visible()||D.Form==Form::Orbit,TEXT("rendered plate")))return;
  if(!Extras&&ChainedPath){
   if(!Check(Slot.FollowReady()&&Slot.Sea.Done==0&&Bank.Launch(F,Col)&&Slot.Sea.Done==1&&
      !Bank.Launch(F,Col)&&Slot.Starts==1&&!Slot.Recasts,TEXT("one reply, no repeat before the finisher window")))return;
  }
  else if(!Extras&&!Film&&D.Form!=Form::Recall&&!Check(!Bank.Launch(F,Col)&&Slot.Starts==1,TEXT("no repeat before cooldown")))return;
  if(!Extras&&!Film&&D.Form==Form::Recall){
   if(!Check(!Bank.Launch(F,Col)&&!Slot.Dismiss,TEXT("reject same-position return")))return;
   F.SetActorLocation(Run.Home-Run.Sight.Vector().GetSafeNormal2D()*132.,false,nullptr,ETeleportType::TeleportPhysics);
   if(!Check(Bank.Launch(F,Col),TEXT("second press recalls")))return;
  }
 }
 if(Extras){
  if(Hit(.795f)){
   if(!Check(Slot.Armed()&&Slot.Extra==Step&&!Slot.Recasts,TEXT("extension armed, equipped and waiting")))return;
   if(D.Form==Form::Recall&&!Film){
    if(!Check(!Bank.Launch(F,Col)&&!Slot.SpentExtra,TEXT("stationary recall keeps follow-up")))return;
    F.SetActorLocation(Run.Home-Run.Sight.Vector().GetSafeNormal2D()*132.,false,nullptr,ETeleportType::TeleportPhysics);
   }
  }
  if(Keyboard)Input(Col==0?EKeys::Four:Col==1?EKeys::Five:EKeys::Six,.975f,1.083f);
  else{
   Input(EKeys::Gamepad_FaceButton_Top,.829f,1.141f);
   Input(Col==0?EKeys::Gamepad_LeftShoulder:Col==1?EKeys::Gamepad_FaceButton_Left:EKeys::Gamepad_RightShoulder,.975f,1.069f);
  }
  if(Hit(1.211f)&&!Check(Slot.Recasts==1&&!Slot.Armed()&&Slot.SpentExtra&&Slot.Starts==1&&
     Slot.CD<Slot.Period-.4f&&P.Equipped==Run.Gun&&F.Reload<=0&&!Bank.Grip.Open()&&
     F.Blades.Serial==Run.Serial&&(Film||!Bank.Launch(F,Col)),TEXT("second press consumed once without cooldown reset")))return;
 }
 // The second press is a legal High Seas reply, never a fresh primary.
 // Require its finisher on every available path, pin, echo and alternate form.
 // The echo test feeds an input through the controller. Wait for the
 // input frame and for the .28 second seal after the reply. Validate
 // any learned cooldown refund independently of the launch code.
 if(ChainedPath&&Hit(Extras?1.408f:1.112f)){
  if(!Check(Slot.Sea.Done==1&&Slot.FollowReady(),TEXT("one reply reached its finisher window")))return;
  const float Remaining=Slot.CD;
  auto Expected=F.Calling.Tree;
  const auto Reward=Expected.Signal(FluxTalents::EWhen::Finisher,F.Calling.Active());
  if(!Check(Bank.Launch(F,Col)&&Slot.Sea.Done==2&&!Slot.FollowReady()&&
     !Bank.Launch(F,Col)&&Slot.Starts==1&&Slot.Recasts==int(Extras),TEXT("one finisher and no fourth press")))return;
  if(!Check(Remaining>0&&FMath::IsNearlyEqual(Slot.CD,FMath::Max(0.f,Remaining-Reward.Art),.0001f),
     TEXT("one primary timer minus the learned finisher refund")))return;
  ++Run.Chains;
 }
 auto Shot=[&](FString Prefix){
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Prefix+FString::Printf(TEXT("%03d.png"),Number)),false,false);
  ++Run.Shots;
 };
 if(!Extras&&!Film&&D.Form==Form::Recall&&Hit(1.04f)){
  if(!Check(Slot.Stride>0&&!Slot.Dismiss&&FVector::Dist2D(F.GetActorLocation(),Slot.Origin)<12.&&
      !Bank.Launch(F,Col),TEXT("single return to the anchor")))return;
 }
 if(Shots&&Hit(.348f)&&Run.Index==0)Shot(TEXT("Hold"));
 if(Shots&&Hit(.938f)&&(!Full||Number%18==0))Shot(TEXT("Path"));
 if(Shots&&Extras&&Hit(1.15f)&&Run.Index<8)Shot(TEXT("Echo"));
 if(!Native&&(!Film||Extras)&&Hit(Extras?(Film?2.7f:ChainedPath?1.46f:1.31f):1.14f)&&Slot.Up)Slot.Elapsed=D.Span-.08f;
 if(Film){
  // Show the actual opening and the selected follow-up, splicing time
  // between the two only when the effect occurs near the end of a long cast.
  const float T=Now-Launch;
  const auto Event=Slot.Plan.Focus.At;
  const float Beat=Event==VA::EBeat::End?D.Span:Event==VA::EBeat::Half?D.Span*.5f:.45f;
  // The charge runs past the test line. Pan back in the actual game camera
  // so the trail, knockback and finishing hit remain in the recording.
  if(D.Form==Form::Evade&&T>.22f){
   const FVector To=F.Bots[1].At(94)-F.Eye->GetComponentLocation();
   const auto End=To.Rotation();
   const float Alpha=FMath::SmoothStep(.22f,.82f,T);
   const float Yaw=Run.Sight.Yaw+float(FMath::FindDeltaAngleDegrees(Run.Sight.Yaw,End.Yaw))*Alpha;
   const float Pitch=FMath::Lerp(float(Run.Sight.Pitch),float(End.Pitch),Alpha)-14.f*FMath::Sin(PI*Alpha);
   PC.SetControlRotation(FRotator(Pitch,Yaw,0));
  }
  if(D.Form==Form::Recall){
   if(T>.05f&&T<(Extras?.44f:.89f))F.AddMovementInput(-Run.Sight.Vector().GetSafeNormal2D(),1);
   if(!Extras)Input(Col==0?EKeys::Four:Col==1?EKeys::Five:EKeys::Six,Launch+1.18f,Launch+1.29f);
   if(Hit(Launch+1.56f)&&!Check(Slot.Stride>0,TEXT("filmed return")))return;
  }
  const int Rate=Full||Extras?16:18;
  const int Frames=Full||Extras?38:FMath::Min(138,FMath::RoundToInt(D.Span*18.f)+10);
  float Time=T+.16f;
  if(Full&&Beat>1.78f&&Time>1.13f)Time=FMath::Max(1.13f,T-Beat+1.74f);
  const auto Key=Extras?FReel::Echo(Id,Col,Step):Full?FReel::Skill(Id,Node):Forms?FReel::Form(Id,Col,Mode):FReel::Path(Id,Col);
  if(Full&&!Slot.Echoes)Time=FMath::Min(Time,1.85f);
  FReel::Capture(F,Key,Time,Frames,Rate,Extras?Slot.SpentExtra:Slot.Echoes>0);
  if(T>0&&D.Form!=Form::Evade){
   const bool Ally=D.Form==Form::Turret||D.Form==Form::Summon;
   const float Tilt=Ground?-22.f:Ally?-12.f:D.Form==Form::Recall?-14.f:-6.f;
   const float Sweep=Ally?float(FMath::Sin(T*2.4f+2.7f))*7.f:D.Form==Form::Orbit?float(FMath::Sin(T*3.f))*13.f:0.f;
   const float Ease=FMath::SmoothStep(.05f,.72f,T);
   PC.SetControlRotation(FRotator(FMath::Lerp(float(Run.Sight.Pitch),Tilt,Ease),Run.Sight.Yaw+Sweep*Ease,0));
  }
 }
 if(Hit(Run.Limit-.15f)){
  if(!Check(!Slot.Up&&Slot.Exits==1&&Slot.Stamps==15&&Slot.Applied==3&&Slot.Fired==D.Count&&
    Slot.Direct==1&&Slot.Echoes==1&&Slot.Recasts==int(Extras)&&F.Calling.Work.IsEmpty(),TEXT("every action exactly once and clean end")))return;
  if(!Check(!Slot.Plate.Visible()&&!Slot.Body.Visible()&&F.HP>0&&F.HP<=P.MaxHP()+.01f&&
    F.Ammo<=P.Magazine()&&F.Magic.Mana<=F.Magic.MaxMana+.01f&&Slot.CD>0,TEXT("bounded resources and cleanup")))return;
  if(!Slot.Hits){
   ++Run.Missed;UE_LOG(LogTemp,Display,TEXT("PathCasts no primary contact icon=%d node=%d"),Slot.Plan.Icon,Node);
  }
  Run.Contacts+=Slot.Hits;Run.Hits+=int(Slot.Hits>0);
  Run.Variants|=1LL<<int(D.Form);Run.Actions|=1LL<<int(Slot.Plan.Focus.Action);
  ++Run.Closed;Run.Primaries+=Slot.Direct;Run.Focus+=Slot.Echoes;
  const float Fraction=Slot.CD/Slot.Period;
  P.ChooseCalling((Id+1)%C::Count,C::Plan(Col,20));Bank.Bind(F);
  if(!Check(FMath::Abs(Slot.CD/Slot.Period-Fraction)<.001f&&!Bank.Launch(F,Col),TEXT("switch preserves cooldown")))return;
 }
}
#endif
