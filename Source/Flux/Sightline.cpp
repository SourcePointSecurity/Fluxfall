#include "Sightline.h"
#include "FocusRules.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/ConfigCacheIni.h"

void FSightline::Options(bool Save,const FString& Ini)
{
 // Called only from AField::Options after the test and Proofroom guards.
 static const TCHAR* Keys[]={TEXT("Radial"),TEXT("MoveInner"),TEXT("MoveFull"),TEXT("LookInner"),
  TEXT("LookFull"),TEXT("LookCurve"),TEXT("ADS"),TEXT("AssistGain"),TEXT("InvertX"),TEXT("ToggleSprint")};
 static_assert(UE_ARRAY_COUNT(Keys)==FluxPad::Count);
 if(Save)GConfig->SetBool(TEXT("Flux.Controller"),TEXT("SlipAssist"),Config.SlipAssist,Ini);
 else GConfig->GetBool(TEXT("Flux.Controller"),TEXT("SlipAssist"),Config.SlipAssist,Ini);
 if(Save)GConfig->SetBool(TEXT("Flux.Controller"),TEXT("Focus"),Config.Focus,Ini);
 else GConfig->GetBool(TEXT("Flux.Controller"),TEXT("Focus"),Config.Focus,Ini);
 if(Save)Config.Clamp();
 for(int32 I=0;I<FluxPad::Count;++I){
  if(Save)GConfig->SetFloat(TEXT("Flux.Controller"),Keys[I],Config.V[I],Ini);
  else GConfig->GetFloat(TEXT("Flux.Controller"),Keys[I],Config.V[I],Ini);
 }
 Config.Clamp();
}

void FSightline::Read(AField& F,APlayerController& PC,FVector2D LegacyMove,FVector2D LegacyLook)
{
 auto Raw=[&](FKey Key)->double{
  // Both response modes now start from a single raw input sample.
  return PC.PlayerInput?FluxPad::Signed(PC.PlayerInput->GetRawKeyValue(Key)):0.;
 };
 MoveRaw={Raw(EKeys::Gamepad_LeftX),Raw(EKeys::Gamepad_LeftY)};
 LookRaw={Raw(EKeys::Gamepad_RightX),Raw(EKeys::Gamepad_RightY)};
 const auto StandardMove=PC.PlayerInput?FluxPad::ClassicPair(MoveRaw,F.Tune[3],false):FluxPad::FPair{LegacyMove.X,LegacyMove.Y};
 const auto StandardLook=PC.PlayerInput?FluxPad::ClassicPair(LookRaw,F.Tune[3],true):FluxPad::FPair{LegacyLook.X,LegacyLook.Y};
 Move=FluxPad::Map(Config,false,MoveRaw,StandardMove);
 Look=FluxPad::Map(Config,true,LookRaw,StandardLook);
 Assisted=false;
 const bool LT=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>=.15f||PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
 const bool RT=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>=.15f||PC.IsInputKeyDown(EKeys::Gamepad_RightTrigger);
 // Armory pin/page flicks and book slot chords still use the old axes.
 // Re-arm on release only for controls already down on a modal's last frame.
 if(Config.Radial()&&!F.Menu){
  BlockLeft|=MenuLeft;BlockRight|=MenuRight;BlockLook|=MenuLook;
 }
 MenuLeft=F.Menu&&LT;MenuRight=F.Menu&&RT;
 MenuLook=F.Menu&&Look.Radius()>0;
 if(!LT)BlockLeft=false;
 if(!RT)BlockRight=false;
 if(!PC.IsInputKeyDown(EKeys::Gamepad_LeftThumbstick))BlockClick=false;
 if(F.Menu||!F.Ready||F.Wait>0){
  Sprinting=false;
  F.Stick=FVector2D::ZeroVector;
  Track.Reset();Brake=0.;PadZoom=false;
  if(PC.IsInputKeyDown(EKeys::Gamepad_LeftThumbstick))BlockClick=true;
 }
 // A small amount of drift may rest just above zero. Clear the menu
 // latch on return to the center band without waiting for a perfect sample.
 if(Move.Radius()==0||MoveRaw.Radius()<=.16)BlockMove=false;
 if((Look.Radius()==0&&LegacyLook.IsNearlyZero())||LookRaw.Radius()<=.16)BlockLook=false;
 // The lab always shows a live sample. In combat a held diagnostic
 // stick cannot leak into movement or aim until it visits center.
 if(!F.Settings){
  if(BlockMove)Move={};
  if(BlockLook)Look={};
 }
}

void FSightline::Exit(AField& F,APlayerController& PC)
{
 Page=ConfirmReset=false;Sprinting=false;Repeat=0;Calibration={};
 F.Stick=FVector2D::ZeroVector;
 BlockLeft=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>=.15f||PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
 BlockRight=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>=.15f||PC.IsInputKeyDown(EKeys::Gamepad_RightTrigger);
 BlockMove=Move.Radius()>0;BlockLook=Look.Radius()>0;
 F.Vector.PinReady=false;F.Vector.PageHeld=0;
}

bool FSightline::Calibrate(AField& F,APlayerController& PC,bool Accept)
{
 if(!Page)return false;
 const bool Review=Calibration.Stage==FluxPad::EStage::Review;
 const bool Problem=Calibration.Stage==FluxPad::EStage::Disconnected||Calibration.Stage==FluxPad::EStage::Unsteady;
 const bool Retry=(Review&&F.Pointer.Hit(570,427,132,49))||(Problem&&F.Pointer.Hit(442,427,195,49));
 const bool Cancel=Calibration.Open()&&F.Pointer.Hit(Review?703:Problem?637:535,427,211,49);
 Accept|=Review&&F.Pointer.Hit(370,427,199,49);
 const bool Start=Retry||(!Calibration.Open()&&F.Pointer.Hit(60,578,258,41))||
  PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick)||PC.WasInputKeyJustPressed(EKeys::C);
 if(!Calibration.Open()&&!Start)return false;
 Repeat=0;ConfirmReset=false;
 if(Cancel||PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)||PC.WasInputKeyJustPressed(EKeys::Escape)||
    PC.WasInputKeyJustPressed(EKeys::Gamepad_Special_Left)||PC.WasInputKeyJustPressed(EKeys::O)){
  Calibration={};return true;
 }
 if(Start)Calibration.Start(F.Clock);
 const bool WasReview=Calibration.Stage==FluxPad::EStage::Review;
 Calibration.Step(F.Clock,F.PadLink.Status.Ready()&&!F.PadLink.Status.Suspect,MoveRaw.Radius(),LookRaw.Radius());
 if(WasReview&&Accept&&Calibration.Commit(Config)){
  Row=FluxPad::Mode;Track.Reset();F.Stick=FVector2D::ZeroVector;
 }
 return true;
}

bool FSightline::Navigate(AField& F,APlayerController& PC,bool Accept)
{
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 if((Page?F.Pointer.Hit(805,31,434,52):F.Pointer.Hit(683,111,290,33))||
    Press(EKeys::Gamepad_LeftShoulder,EKeys::Q)||Press(EKeys::Gamepad_RightShoulder,EKeys::E)){
  Page=!Page;ConfirmReset=false;Repeat=0;return true;
 }
 if(!Page)return false;
 if(F.Pointer.Hit(455,32,256,52)||Press(EKeys::Gamepad_RightThumbstick,EKeys::H)){
  Config.Focus=!Config.Focus;ConfirmReset=false;Repeat=0;Track.Reset();return true;
 }
 if(F.Pointer.Hit(648,629,220,37)||Press(EKeys::Gamepad_FaceButton_Top,EKeys::G)){
  Config.SlipAssist=!Config.SlipAssist;ConfirmReset=false;Repeat=0;return true;
 }
 const bool Up=Press(EKeys::Gamepad_DPad_Up,EKeys::Up),Down=Press(EKeys::Gamepad_DPad_Down,EKeys::Down);
 bool Left=Press(EKeys::Gamepad_DPad_Left,EKeys::Left),Right=Press(EKeys::Gamepad_DPad_Right,EKeys::Right);
 if(F.Pointer.Hit(56,98,554,430)){
  Row=FMath::Clamp(int32((F.Pointer.Y-98)/43),0,int32(FluxPad::Count)-1);
  ConfirmReset=false;Repeat=0;
  if(F.Pointer.X<382&&!FluxPad::Switch(Row))return true;
  Left=F.Pointer.X<498;Right=!Left;
 }
 if(Up||Down){
  Row=(Row+int32(Down)-int32(Up)+FluxPad::Count)%FluxPad::Count;
  ConfirmReset=false;Repeat=0;return true;
 }
 if(F.Pointer.Hit(450,629,194,37)||Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)){
  if(ConfirmReset){Config=FluxPad::FConfig{};Row=0;}
  ConfirmReset=!ConfirmReset;Repeat=0;return true;
 }
 if(Left||Right||Accept||PC.WasInputKeyJustPressed(EKeys::Enter)){
  ConfirmReset=false;Repeat=0;
  if(!Config.Radial()&&FluxPad::NeedsRadial(Row)){
   // A disabled row takes you to the switch. No silent mode changes.
   Row=FluxPad::Mode;return true;
  }
  const int32 Dir=Left||Right?int32(Right)-int32(Left):1;
  Config.Change(Row,Dir);
  if((Left||Right)&&!FluxPad::Switch(Row)&&Row!=FluxPad::Curve){Repeat=Dir;NextStep=F.Clock+.38f;}
 }else if(Repeat){
  const bool HoldLeft=PC.IsInputKeyDown(EKeys::Gamepad_DPad_Left)||PC.IsInputKeyDown(EKeys::Left);
  const bool HoldRight=PC.IsInputKeyDown(EKeys::Gamepad_DPad_Right)||PC.IsInputKeyDown(EKeys::Right);
  if(int32(HoldRight)-int32(HoldLeft)!=Repeat)Repeat=0;
  else if(F.Clock>=NextStep){Config.Change(Row,Repeat);NextStep=F.Clock+.06f;}
 }
 return true;
}

bool FSightline::Sprint(APlayerController& PC,bool Aiming,bool Switching)
{
 return FluxPad::Sprint(Sprinting,Config.V[FluxPad::ToggleSprint]>.5f,
     PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick),PC.IsInputKeyDown(EKeys::Gamepad_LeftThumbstick),
     BlockClick,Aiming,Switching);
}

FVector2D FSightline::Step(FVector2D& Stick,float Dt)const
{
 if(Config.Radial()&&int(Config.V[FluxPad::Curve])==FluxPad::Quick){
  // Quick is a direct response. The configured inner radius still rejects
  // drift and release stops this frame without a tail from the prior turn.
  Stick=FVector2D(Look.X,Look.Y);
  return Stick;
 }
 const auto Sample=FocusPad::Turn({Stick.X,Stick.Y},Look,Dt,Config.Radial());
 Stick=FVector2D(Sample.End.X,Sample.End.Y);
 return FVector2D(Sample.Mean.X,Sample.Mean.Y);
}

void FSightline::Assist(AField& F,FRotator& Rotation,float Dt,bool Held,FVector2D Manual)
{
 const TWeakObjectPtr<AActor> Prior=Track;
 Track.Reset();Brake=0.;Assisted=false;
 const float Gain=Config.V[FluxPad::AssistGain];
 if(!Held||BlockLeft||F.Tune[5]<=0||Gain<=0||F.Aim<=.4f||F.Menu||F.Dead||!F.Ready)return;
 if(!FluxPad::Deliberate(Config,BlockMove?FluxPad::FPair{}:MoveRaw,BlockLook?FluxPad::FPair{}:LookRaw))return;
 if(Config.Focus&&Move.Radius()==0.&&Look.Radius()==0.)return;
 const FVector Origin=F.Eye->GetComponentLocation();
 FRotator BestAim=Rotation;
 double Best=5.;
 double GapChosen=0.;
 for(const auto& B:F.Bots){
  if(B.HP<=0||B.Cloaked||!IsValid(B.Actor)||B.Actor->IsHidden())continue;
  if(B.Type==Rootwake::Type&&(!B.Bloom||!B.Bloom->Alive))continue;
  auto Consider=[&](FVector Point){
   const FVector D=Point-Origin;
   if(D.IsNearlyZero()||(B.Bloom&&!Rootwake::GuideRange(D.SizeSquared())))return;
   const FRotator Target=D.Rotation();
   const auto Error=(Target-Rotation).GetNormalized();
   const double Gap=FMath::Abs(Error.Yaw)+FMath::Abs(Error.Pitch);
   const double Score=FocusPad::Score(Gap,Config.Focus&&Prior.Get()==B.Actor);
   if(Score>=Best||F.GetWorld()->LineTraceTestByChannel(Origin,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return;
   if(F.Squad.PanelHit(Origin,D.GetSafeNormal(),float(D.Size()))>=0)return;
   Best=Score;GapChosen=Gap;BestAim=Target;Assisted=true;
   if(Config.Focus)Track=B.Actor;
  };
  // Respect the player's chosen endpoint. No second cone or extra gain.
  if(B.Maneuver.Custom()){
   // Reject distant angles before touching articulated sockets and cover.
   const auto Forward=Rotation.Vector();
   if(((Wildhunt::Aim(B)-Origin).GetSafeNormal()|Forward)>.995||
      ((Wildhunt::Body(B)-Origin).GetSafeNormal()|Forward)>.995)
    Consider(FluxWeakspot::Guide(F,B,Origin));
  }else if(B.Patrol.Kind&&B.Patrol.Telling&&B.Wind>0){
   const FVector Lens=Wildhunt::Sample(B,3).Center;
   if(FVector::DistSquared(Origin,Lens)<2100.*2100.)Consider(Lens);
   Consider(Wildhunt::Aim(B));
  }else if(B.Pursuit.Kind){
   Consider(Wildhunt::Aim(B));
   if(B.Pursuit.Tell>0)Consider(Wildhunt::Sample(B,0).Center);
  }else if(B.Moon.Active){
   // Same deliberate aim input, visible-target test and angular limit.
   Consider(Wildhunt::Aim(B));
   if(B.Moon.Target>0)Consider(Wildhunt::Sample(B,0).Center);
  }else if(Maelstrom::Active(B)){
   for(int J=0;J<3;++J)if(B.Surge.Marked(J)){
    const FVector P=Maelstrom::Sample(B,Maelstrom::BodyIndex(B.Type,J)).Center;
    if(FVector::DistSquared(Origin,P)<2500.*2500.)Consider(P);
   }
   Consider(Wildhunt::Aim(B));
  }else if(TitanBeam::Active(B)){
   const FVector Lamp=TitanBeam::Lens(B,TitanBeam::Side(B.Pattern));
   if(TitanBeam::Reachable(FVector::DistSquared(Origin,Lamp)))Consider(Lamp);
   Consider(TitanBeam::Face(B));
  }else if(Rootwake::Active(B)){
   for(int I=0;I<Rootwake::Petals;++I)if(B.Bloom->Buds.Target(I))Consider(Rootwake::Bud(B,I));
  }else Consider(Wildhunt::Aim(B));
 }
 if(!Assisted)return;
 const auto Error=(BestAim-Rotation).GetNormalized();
 double Pull=FluxPad::AssistAlpha(Gain,Dt);
 if(Config.Focus){
  const double Travel=Manual.Size();
  const double Length=FMath::Sqrt(Error.Yaw*Error.Yaw+Error.Pitch*Error.Pitch);
  const double Along=Travel*Length>1.e-8?(Manual.X*Error.Yaw+Manual.Y*Error.Pitch)/(Travel*Length):0.;
  const auto Guide=FocusPad::Adjust(GapChosen,Along,Travel,Look.Radius(),Gain,Dt);
  Brake=Guide.Brake;Pull=Guide.Pull;
  if(Brake==0.&&Pull==0.){Assisted=false;Track.Reset();return;}
 }
 Rotation.Yaw=FRotator::NormalizeAxis(Rotation.Yaw+Error.Yaw*Pull-Manual.X*Brake);
 Rotation.Pitch=FMath::Clamp(Rotation.Pitch+Error.Pitch*Pull-Manual.Y*Brake,-83.,83.);
}
