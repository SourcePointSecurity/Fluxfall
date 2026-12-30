#include "BenchShowroom.h"
#include "BenchDesk.h"
#include "Field.h"
#include "Finish.h"
#include "TideplateStudio.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

void FBenchShowroom::Reset()
{
 Yaw=-82.f;Roll=-12.f;Turn=Lift=Zoom=0;
 Dragging=Close=false;
}
void FBenchShowroom::Pause(AField& F)
{
 Stage.End(F,true);
 Stage=FBenchStudio{};
 Gun=Coat=INDEX_NONE;
 Dragging=false;Turn=Lift=0;Latch=true;
}

void FBenchShowroom::Sync(AField& F)
{
 const auto& D=F.BenchDesk;
 if(Failed||!D.Active||!F.Ready||!F.P||!F.DisplayGun||!F.Weapon||!F.Eye||!F.Bench||!D.Trial.IsValid()||
    D.Studio.Active||D.Ideas||D.Plans||D.Card.Active||F.KitBag.Active||!F.P->Owned.Contains(D.Gun))return;
 const int Installed=Enamel::Index(F.P,D.Gun);
 if(!Palette||!Enamel::Listed(F.P,Pick))Pick=Installed;
 const int Finish=Palette&&!Compare?Pick:Installed;
 const int64 Code=Palette&&Compare?F.P->Bench.Get(D.Gun):D.Proposal;
 if(!Stage.Active||Gun!=D.Gun||Coat!=Finish){
  const bool Swap=Gun!=D.Gun;
  if(Swap)Stage.Pendulum.Close();
  const int Model=F.P->Gun(D.Gun).Model;
  F.VectorView.Preview(F,Model,Finish,D.Gun);
  if(!F.DisplayGun->GetNumSections()){Pause(F);Failed=true;Palette=false;return;}
  if(!Stage.Active)Stage.Mount(F,true);
  if(Swap)F.Hardware.Inspect(F,D.Gun);
  F.DisplayGun->SetVisibility(true);
  // The new finish has an intact set of original iron sights. Apply the
  // selected optic cut once and rebuild the projection bounds against it.
  Stage.Showing=INDEX_NONE;
  Gun=D.Gun;Coat=Finish;
 }
 Stage.Fit(F,Code,Gun);
 if(!Stage.Limits.IsValid){Pause(F);Failed=true;Palette=false;return;}
 Pose(F,0);
}

FTransform BenchLayout::Frame(const FBox& Bounds,const FRotator& Rotation,int Width,int Height,bool Palette,float Zoom)
{
 const auto& Pane=Palette?BenchLayout::Full:BenchLayout::Front;
 const double Unit=Width>0&&Height>0?FMath::Min(Width/1280.,Height/720.)/Width:1./1280.;
 const double Step=2.*FMath::Tan(FMath::DegreesToRadians(40.))*Unit;
 const double Depth=25.4,CX=(Pane.Center()-640.)*Step,CZ=(360.-Pane.Y-Pane.H*.5)*Step;
 const double HalfW=(Pane.W*.5-14.)*Step,HalfH=(Pane.H*.5-(Palette?46.:17.))*Step;
 const auto Origin=Bounds.GetCenter(),Extent=Bounds.GetExtent();
 double Fit=1.e4,Near=1.e4;
 // Perspective fit an off-centre display window. Subtract the pivot's
 // projected depth contribution, so the whole receiver stays in frame when
 // turning it toward the player. Use the actual combined attachment bounds.
 for(int I=0;I<8;++I){
  const auto V=Rotation.RotateVector(Extent*FVector(I&1?1.:-1.,I&2?1.:-1.,I&4?1.:-1.));
  Fit=FMath::Min3(Fit,Depth*HalfW/FMath::Max(.001,FMath::Abs(V.Y-CX*V.X)-HalfW*V.X),
     Depth*HalfH/FMath::Max(.001,FMath::Abs(V.Z-CZ*V.X)-HalfH*V.X));
  Near=FMath::Min(Near,(Depth-11.)/FMath::Max(.001,-V.X));
 }
 // Keep the far end in front of StudioWall (x=40.8 cm), including zoom.
 const double Scale=FMath::Min(Near,Fit*(1.+1.01*Zoom));
 return FTransform(Rotation,FVector(Depth,Depth*CX,Depth*CZ)-Rotation.RotateVector(Origin*Scale),FVector(Scale));
}

void FBenchShowroom::Pose(AField& F,float Dt)
{
 if(!Stage.Active||!Stage.Limits.IsValid||!F.DisplayGun||Gun<0)return;
 const bool Motion=F.Tune[6]>.5f;
 Zoom=Motion?FMath::FInterpTo(Zoom,Close?1.f:0.f,Dt,14.f):Close?1.f:0.f;
 int32 Width=0,Height=0;
 if(auto* PC=Cast<APlayerController>(F.GetController()))PC->GetViewportSize(Width,Height);
 const FTransform Framed=BenchLayout::Frame(Stage.Limits,FRotator(0,Yaw,Roll),Width,Height,Palette,Zoom);
 if(!F.DisplayGun->GetRelativeTransform().Equals(Framed,.000001))F.DisplayGun->SetRelativeTransform(Framed);
 const int Charm=BenchRules::Read(Stage.Showing,BenchRules::Charm);
 Stage.Pendulum.Tick(F,Motion?Dt:0.f,F.P->Gun(Gun).Model,Charm,F.DisplayGun.Get(),false);
}

void FBenchShowroom::Paint(AField& F)
{
 auto& D=F.BenchDesk;
 auto& P=*F.P;
 if(Compare){Compare=false;Sync(F);D.Notice=TEXT("Preview restored. Press Apply to use this finish.");return;}
 if(!Palette||!Stage.Active||Gun!=D.Gun||!P.Owned.Contains(Gun)||!Enamel::Owned(&P,Pick)){
  D.Notice=TEXT("Preview only. Complete the unlock shown for this finish.");
  FluxSoundAtGain(F.GetWorld(),1139,.38f);return;
 }
 if(Enamel::Index(&P,Gun)==Pick){D.Notice=TEXT("This finish is already on this weapon.");return;}
 // Preserve the exact pending attachment draft. Changing a finish must
 // not install it, refill a magazine, reset fire recovery or mutate a kit.
 const int Target=Gun;
 const bool Live=Target==P.Equipped;
 if(Live)Pause(F);
 P.Skins.SetNumZeroed(P.GunCount());P.Skins[Target]=Pick;
 if(Live)F.RefreshSkin();
 F.Store();Sync(F);
 D.Notice=F.SaveFail?TEXT("Finish applied. Save failed. Keep this slot open and retry."):
   F.Proof.Active?TEXT("Finish applied to this range weapon only."):
   TEXT("Finish applied to this weapon. Your attachment draft is unchanged.");
 FluxSoundAtGain(F.GetWorld(),1140,.44f);
}

bool FBenchShowroom::Input(AField& F,APlayerController& PC,bool Accept)
{
 using FluxTitle::FRect;
 namespace L=BenchLayout;
 auto& D=F.BenchDesk;
 if(!Stage.Active)Sync(F);
 if(!Stage.Active)return false;
 const auto& Pointer=F.Pointer;
 auto Hit=[&](const FRect& R){return Pointer.Pressed&&R.Has(Pointer.X,Pointer.Y);};
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Click=[&](){FluxSoundAtGain(F.GetWorld(),959,.25f);};
 const bool Left=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.45f||PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
 const bool Shift=PC.WasInputKeyJustPressed(EKeys::U)||Hit(L::Finish)||
    (!Latch&&!F.PadFeel.BlockLeft&&!F.Rejoin.BlockPad&&(Left||PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftTrigger)));
 Latch=Left;
 const bool Exit=Palette&&(Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||PC.WasInputKeyJustPressed(EKeys::Tab)||
    PC.WasInputKeyJustPressed(EKeys::RightMouseButton)||Press(EKeys::Gamepad_Special_Right,EKeys::I)||Hit(L::Back));
 if(Shift||Exit){
  Palette=!Palette;Compare=false;Dragging=Close=false;Zoom=0;
  D.Notice.Reset();Pick=Enamel::Index(F.P,D.Gun);
  Sync(F);Click();return true;
 }
 if(Palette&&(Hit(Tideplate::BenchShift)||PC.WasInputKeyJustPressed(EKeys::V)||
    (!F.Rejoin.BlockPad&&PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick)))){
  Pick=Tideplate::Switch(Pick,Enamel::Index(F.P,Gun));
  Compare=Dragging=false;D.Notice.Reset();Sync(F);Click();return true;
 }
 const float Dt=FMath::Clamp(F.GetWorld()->GetDeltaSeconds(),.00025f,.0667f);
 const bool Motion=F.Tune[6]>.5f;
 auto Axis=[&](FKey Pad,FKey Hi,FKey Lo){
  const float Dead=FMath::Clamp(F.Tune[3],.08f,.36f);
  const float Value=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(Pad);
  const float Filter=FMath::Sign(Value)*FMath::Max(0.f,(FMath::Abs(Value)-Dead)/(1.f-Dead));
  return FMath::Clamp(Filter+int(PC.IsInputKeyDown(Hi))-int(PC.IsInputKeyDown(Lo)),-1.f,1.f);
 };
 const auto& Pane=Palette?L::Full:L::Front;
 const bool Over=Pane.Has(Pointer.X,Pointer.Y);
 const bool Center=Palette?(Hit(L::Center)||Press(EKeys::Gamepad_RightThumbstick,EKeys::R)):
    (Hit(L::Reset)||PC.WasInputKeyJustPressed(EKeys::Home));
 if(Center){Reset();Pose(F,0);Click();return true;}
 if(Hit(Pane)&&(Palette||!Hit(L::Track))){Dragging=true;LastX=Pointer.X;LastY=Pointer.Y;}
 else if(!Pointer.Over(0,0,1280,720)||!PC.IsInputKeyDown(EKeys::LeftMouseButton))Dragging=false;
 if(Dragging){
  Yaw=FRotator::NormalizeAxis(Yaw+(Pointer.X-LastX)*.49f);
  Roll=FRotator::NormalizeAxis(Roll+(LastY-Pointer.Y)*.42f);
  LastX=Pointer.X;LastY=Pointer.Y;Turn=Lift=0;
 }else{
  const float X=Axis(EKeys::Gamepad_RightX,EKeys::D,EKeys::A);
  const float Y=Axis(EKeys::Gamepad_RightY,EKeys::W,EKeys::S);
  Turn=Motion?FMath::FInterpTo(Turn,X,Dt,16.f):X;
  Lift=Motion?FMath::FInterpTo(Lift,Y,Dt,16.f):Y;
  Yaw=FRotator::NormalizeAxis(Yaw+Dt*Turn*129.f);
  Roll=FRotator::NormalizeAxis(Roll+Dt*Lift*112.f);
 }
 const int Wheel=int(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))-int(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
 const bool ToggleZoom=Palette?(Press(EKeys::Gamepad_FaceButton_Left,EKeys::Z)||Hit(L::CloseUp)):PC.WasInputKeyJustPressed(EKeys::Z);
 if(ToggleZoom)Close=!Close;
 if(Over&&Wheel)Close=Wheel<0;
 Pose(F,Dt);
 if(ToggleZoom||(Over&&Wheel))return true;
 if(!Palette)return false;
 const bool Isles=Tideplate::Printed(Pick);
 const int Count=Isles?Tideplate::Count:Enamel::Styles(F.P);
 int Next=Pick;
 const int DX=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const int DY=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
 const int Unlocked=int(Press(EKeys::Gamepad_RightShoulder,EKeys::E)||Hit(L::Next))
                 -int(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q)||Hit(L::Previous));
 if(Unlocked&&Isles)Next=Tideplate::OwnedStep(VictoryMantles::Ledger(*F.P),Pick,Unlocked);
 else if(Unlocked){
  for(int I=0;I<Count;++I){
   Next=(Next+Count+Unlocked)%Count;
   if(Enamel::Owned(F.P,Next))break;
  }
 }else if(DX||DY||Wheel)Next=Isles?Tideplate::Browse(Pick,DY?DY:DX?DX:Wheel):(Next+Count+(DY?DY:DX?DX:Wheel))%Count;
 else for(int I=0;I<Count;++I)if(Hit(L::Skin(I,Count))){Next=I+(Isles?Tideplate::First:0);break;}
 if(Next!=Pick){
  Pick=Next;Compare=false;D.Notice.Reset();Sync(F);Click();
 }else if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::C)||Hit(L::Compare)){
  Compare=!Compare;D.Notice.Reset();Sync(F);Click();
 }else if((Accept&&!Pointer.Pressed)||Hit(L::Apply))Paint(F);
 return true;
}
