#include "FlightDeck.h"
#include "StudioProjection.h"
#include "DeploymentBrief.h"
#include "Deckhands.h"
#include "OperatorReels.h"
#include "PetBond.h"
#include "Engine/Texture2D.h"
#include "Field.h"
#include "Hero.h"
#include "Campaign.h"
#include "AudioFX.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace {
void Wall(AField& F,bool Enable){
 if(auto* Screen=Cast<UStaticMeshComponent>(F.GetDefaultSubobjectByName(TEXT("StudioWall")))){
  Screen->SetRelativeScale3D(Enable?FVector(.004,1.65,2.85):FVector(.004,1.3,1.1));
  Screen->SetVisibility(Enable);
 }
}
void PoseDeck(AField& F,APlayerController& PC,float Yaw,float Settle,float Zoom){
 constexpr double Depth=25.;
 const double Step=Depth*StudioProjection::Slope(F.Eye.Get(),&PC,56.);
 // Leave the reel and partner outside the torso. As the shoulder fills the
 // screen, move the pivot down so the operator's eye line stays in frame.
 const bool Figure=F.Deck.CastRig.Whole;
 const bool Soaring=F.Deck.Selected==Crew::Seya||F.Deck.Selected==Crew::Amra;
 double Raise=Figure?169.-177.*Zoom-(Soaring?66.:25.)*F.Deck.CastRig.Performance:57.-65.*Zoom;
 double Scale=Step*(Figure?2.03-.11*Settle+2.37*Zoom-(Soaring?.33:.24)*F.Deck.CastRig.Performance:3.37-.18*Settle+1.12*Zoom);
 double Across=316.;
 Raise-=Settle*9.;
 if(Figure&&Deckhands::Accept(F.Deck.Selected)){
  const auto Fit=Deckhands::Frame(F.Deck.Selected,Yaw,Settle,Zoom,F.Deck.CastRig.Performance);
  Across=Fit.Across;Raise=Fit.Lift;Scale=Step*Fit.Size;
 }
 const FVector Center(Depth,Step*Across,Step*Raise);
 FRotator Rot=(-Center).Rotation();
 Rot.Pitch=0;Rot.Yaw+=Yaw+9.*Settle;
 F.DisplayGun->SetRelativeTransform(F.Deck.CastRig.StageRoot*FTransform(Rot,Center,FVector(Scale)));
 F.Bench->SetRelativeLocation(FVector(9,Center.Y-14.,13.));
}
}


void FFlightDeck::Animate(AField& F,int32 Pilot)
{
 Portrait.Pose(F,Pilot);
 CastRig.Update(F,Pilot,Drive,Mechanism);
 Wardrobe.Show(F,Pilot);
 if(Afterimage::Available(Pilot))return;
 const bool Lyra=Pilot==Crew::Lyra;
 if(!Lyra&&Pilot!=Crew::Beryl){
  if(auto* C=Drive.Get())C->SetVisibility(false);
  return;
 }
 if(!Drive.IsValid()){
  auto* C=NewObject<UProceduralMeshComponent>(&F);
  C->SetupAttachment(F.DisplayGun);
  C->SetCanEverAffectNavigation(false);
  C->SetCastShadow(false);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->RegisterComponent();
  Drive=C;Mechanism=INDEX_NONE;
 }
 auto* C=Drive.Get();
 if(Mechanism!=Pilot){
  FluxLoadMesh(C,Lyra?TEXT("lyra_orrery"):TEXT("beryl_foundry"));
  C->SetRelativeLocation(Lyra?FVector(-28,0,21):FVector(10,-36,15));
  Mechanism=Pilot;
  C->SetVisibility(true);
 }
 if(!C->IsVisible())C->SetVisibility(true);
 const float Angle=F.Tune[6]>.5f?F.Clock*(Lyra?27.f:-48.f):0.f;
 const FVector Mount=Lyra?FVector(-28,0,21):FVector(10,Portrait.Active==Crew::Beryl?-43:-36,15);
 C->SetRelativeTransform(FTransform(FRotator(0,0,Angle),Mount)*(Lyra?Portrait.Helmet:Portrait.Shoulder));
}

void FFlightDeck::Suit(AField& F,int32 Id)
{
 if(!UndertowPlate::Valid(Id)){
  if(auto* Piece=Cuirass.Get())Piece->SetVisibility(false);
  return;
 }
 if(!Cuirass.IsValid()){
  auto* C=NewObject<UProceduralMeshComponent>(&F);
  C->SetupAttachment(F.DisplayGun);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  C->SetCastShadow(false);
  C->SetCanEverAffectNavigation(false);
  C->SetRelativeLocation(FVector(5.5,0,-26));
  C->RegisterComponent();
  Cuirass=C;Fitted=INDEX_NONE;
 }
 if(Fitted!=Id||Wardrobe.PlateCustom){
  FluxLoadMesh(Cuirass.Get(),FString::Printf(TEXT("plate%d"),Id+1));
  Wardrobe.PlateCustom=false;
  Fitted=Id;
 }
 Cuirass.Get()->SetVisibility(true);
}

bool FFlightDeck::Look(AField& F,APlayerController& PC,float Dt)
{
 auto Hit=[&](FKey Button,FKey Alt){
  return PC.WasInputKeyJustPressed(Button)||PC.WasInputKeyJustPressed(Alt);
 };
 const bool ReadOnly=F.P&&F.P->PlateRank(F.Ward.Row)==0&&!F.Proof.Active;
 const auto& Mouse=F.Pointer;
 const bool Preview=!Fitting&&(Mouse.Hit(40,96,F.Trek.Mode(F)?247:476,40)||Mouse.Hit(1045,111,190,190)||
   (ReadOnly&&(Mouse.Hit(40,650,342,46)||Hit(EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter)||PC.WasInputKeyJustPressed(EKeys::SpaceBar))));
 const bool Start=Preview||Hit(EKeys::Gamepad_RightThumbstick,EKeys::I);
 if(!Fitting){
  if(!Start||F.Ward.Offer.Open()||!F.Ward.Active||!F.P||!UndertowPlate::Valid(F.Ward.Row))return false;
  Fitting=Visible=true;Wall(F,true);
  F.Eye->SetFieldOfView(56);
  F.Weapon->SetHiddenInGame(true,true);
  F.FlashLight->SetIntensity(0);
  F.Bench->SetIntensity(136);
  F.BlockTrigger=true;
  Turned=Dressed=false;
  PlateMatch=PlateZoom=PlateDrag=false;PlateLatch=true;PlateFocus=0;
  Wardrobe.Preview=FluxWardrobe::Worn(F.P.Get());
  FittingVelocity=FittingTilt=0;
  FittingYaw=-23;
  Refit=true;
  FluxSound(F.GetWorld(),FluxAcoustic::Navigation);
 }else if(Start||Mouse.Hit(22,650,400,54)||PC.WasInputKeyJustPressed(EKeys::RightMouseButton)||
      Hit(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||
      Hit(EKeys::Gamepad_LeftThumbstick,EKeys::O)||Hit(EKeys::Gamepad_Special_Right,EKeys::Tab)||
      Hit(EKeys::Gamepad_Special_Left,EKeys::BackSpace)){
  Hide(F,true);F.BlockTrigger=true;
  F.PadFeel.Exit(F,PC);
  return true;
 }else{
  const bool Pad=!F.Rejoin.BlockPad&&!F.PadFeel.BlockLeft;
  const bool Trigger=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.45f||PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
  const bool Compare=(Pad&&!PlateLatch&&(Trigger||PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftTrigger)))||
    PC.WasInputKeyJustPressed(EKeys::U)||Mouse.Hit(889,20,211,44);
  PlateLatch=Trigger;
  auto Cue=[&](){FluxSound(F.GetWorld(),FluxAcoustic::Navigation);};
  if(Hit(EKeys::Gamepad_FaceButton_Top,EKeys::C)||Mouse.Hit(902,628,366,58)||(!Dressed&&Mouse.Hit(36,523,374,38))){
   Dressed=!Dressed;Refit=true;FittingTilt=0;PlateMatch=false;Cue();
  }else if(Hit(EKeys::Gamepad_FaceButton_Left,EKeys::Z)||Mouse.Hit(714,20,163,44)){
   PlateZoom=!PlateZoom;Cue();
  }else if(Dressed)Wardrobe.Input(F,PC);
  else if(Compare&&UndertowPlate::Valid(F.P->Plate)){
   PlateMatch=!PlateMatch;Refit=true;Cue();
  }else{
   const int32 Direction=int(Hit(EKeys::Gamepad_RightShoulder,EKeys::E)||PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))-
     int(Hit(EKeys::Gamepad_LeftShoulder,EKeys::Q)||PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
   int32 Choice=(F.Ward.Row+Direction+UndertowPlate::Count)%UndertowPlate::Count;
   for(int32 J=0;J<UndertowPlate::Count;++J)if(Mouse.Hit(488+J*39,635,38,46))Choice=J;
   if(Choice!=F.Ward.Row){
    F.Ward.Row=Choice;F.Ward.Style=Choice==F.P->Plate?F.P->Lining:0;
    F.Ward.Notice.Reset();PlateMatch=false;Refit=true;Cue();
   }
  }
 }
 const int32 Id=PlateMatch&&UndertowPlate::Valid(F.P->Plate)?F.P->Plate:F.Ward.Row;
 if(Refit){
  FString Name=Dressed?FString(TEXT("deck_"))+FString(Crew::Name(F.P->Hero)).ToLower():FString::Printf(TEXT("plate%d"),Id+1);
  Portrait.Load(F,Dressed?F.P->Hero:INDEX_NONE,Name);
  Suit(F,Dressed?Id:INDEX_NONE);
  F.DisplayGun->SetVisibility(true);
  Refit=false;
 }
 auto Axis=[&](FKey K,FKey Positive,FKey Negative,FKey AltPlus,FKey AltMinus){
  const float Value=PC.GetInputAnalogKeyState(K);
  const float Dead=FMath::Clamp(F.Tune[3],.08f,.35f);
  const float Stick=FMath::Max(0.f,(FMath::Abs(Value)-Dead)/(1.f-Dead))*FMath::Sign(Value);
  const int P=int(PC.IsInputKeyDown(Positive)||PC.IsInputKeyDown(AltPlus));
  const int M=int(PC.IsInputKeyDown(Negative)||PC.IsInputKeyDown(AltMinus));
  return FMath::Clamp(Stick+P-M,-1.f,1.f);
 };
 Animate(F,Dressed?F.P->Hero:INDEX_NONE);
 const float Spin=Axis(EKeys::Gamepad_RightX,EKeys::Right,EKeys::Left,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_DPad_Left);
 const float Lift=Axis(EKeys::Gamepad_RightY,EKeys::Up,EKeys::Down,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Down);
 Turned|=FMath::Abs(Spin)>.01f||FMath::Abs(Lift)>.01f;
 const float Idle=!Turned&&F.Tune[6]>.5f?13.f:0.f;
 FittingVelocity=F.Tune[6]>.5f?FMath::FInterpTo(FittingVelocity,145*Spin+Idle,Dt,13):145*Spin;
 FittingYaw=FRotator::NormalizeAxis(FittingYaw+Dt*FittingVelocity);
 const float Limit=Dressed?12.f:32.f;
 FittingTilt=FMath::Clamp(FittingTilt+Dt*Lift*66.f,-Limit,Limit);
 if(Mouse.Hit(451,84,828,531)){PlateDrag=Turned=true;PlateX=Mouse.X;PlateY=Mouse.Y;}
 if(!PC.IsInputKeyDown(EKeys::LeftMouseButton)||!Mouse.Over(451,84,828,531))PlateDrag=false;
 if(PlateDrag){
  FittingYaw=FRotator::NormalizeAxis(FittingYaw+(Mouse.X-PlateX)*.49f);
  FittingTilt=FMath::Clamp(FittingTilt+(PlateY-Mouse.Y)*.28f,-Limit,Limit);
  PlateX=Mouse.X;PlateY=Mouse.Y;FittingVelocity=0;
 }
 PlateFocus=F.Tune[6]>.5f?FMath::FInterpTo(PlateFocus,PlateZoom?1.f:0.f,Dt,13.f):PlateZoom?1.f:0.f;
 constexpr double Depth=25.;
 const double Step=Depth*StudioProjection::Slope(F.Eye.Get(),&PC,56.);
 const FVector Center(Depth,Step*222.,Step*(Dressed?42.:16.));
 FRotator Rot=(-Center).Rotation();
 Rot.Pitch=FittingTilt;Rot.Yaw+=FittingYaw;
 // Compensate for the protruding badge when viewing the plate on its own.
 const double Scale=Step*(Dressed?3.6:6.10)*(1.+PlateFocus*(Dressed?.47:.52));
 const FVector P=Center-Rot.RotateVector(FVector(Dressed?0.:8.,0.,0.)*Scale);
 F.DisplayGun->SetRelativeScale3D(FVector(Scale));
 F.DisplayGun->SetRelativeLocationAndRotation(P,Rot);
 F.Bench->SetRelativeLocation(FVector(8,Center.Y-12.,11.));
 return true;
}

void FFlightDeck::Hide(AField& F,bool Reset)
{
 Roster={};
 if(Visible){
  Animate(F,INDEX_NONE);
  Suit(F,INDEX_NONE);Fitting=Dressed=false;
  F.DisplayGun->SetVisibility(false);
  F.Weapon->SetHiddenInGame(false,true);
  F.Eye->SetFieldOfView(94);
  F.Bench->SetIntensity(0);
  F.Bench->SetRelativeLocation(FVector(12,-12,23));
  if(auto* L=Rim.Get())L->SetIntensity(0);
  Wall(F,false);
  Visible=false;
  Shown=INDEX_NONE;
 }
 BrowseArmed=false;BrowseDirection=0;BrowseRepeat=0;
 Study.Trigger.Armed=false;Study.Dragging=false;Study.Flick={};
 if(Reset)Study={};
 if(Reset){Selected=Partner=INDEX_NONE;Yaw=Velocity=Pushed=Hold=0;}
}
void FFlightDeck::Deploy(AField& F)
{
 const int32 Choice=Selected;
 const int32 Match=Partner;
 Hide(F,true);
 if(!Crew::Valid(Choice))return;
 const bool Changed=Match>=FieldPet::Alone&&Match<=FieldPet::Count&&F.P->PetSlot!=Match&&
  !F.P->ReadOnly()&&!F.Practice&&!F.Proof.Active&&!F.Story;
 if(Changed){
  F.P->PetSlot=Match;
  F.Pets.Sync(F);
 }
 if(F.P->Hero==Choice){
  if(Changed)F.Store();
  return;
 }
 const float Old= Crew::Cooldown(F.P.Get());
 F.P->Hero=Choice;
 F.ActiveCrew=Crew::FCast{};
 F.HeroCD=Crew::Retimed(F.HeroCD,Old,Crew::Cooldown(F.P.Get()));
 F.PowerTime=F.LastCast=0;
 F.Mobility.Reset(F);
 F.HP=F.P->MaxHP();
 F.BadgeSwap();
 F.Store();
}
void FFlightDeck::Inspect(AField& F,APlayerController& PC,float Dt)
{
 if(!Crew::Valid(Selected))Selected=F.P->Hero;
#if !UE_BUILD_SHIPPING
 if((F.Test||F.Automation)&&!FParse::Param(FCommandLine::Get(),TEXT("FluxClassDesk"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxOperators48"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxPortraits"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxPadCheck"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxDeck"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxTailor"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxGuide"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxJourney"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxPilgrimage"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxTraverse"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxWelcome"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxHuntGuide"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxLaunchGate"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxCompanions"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxPairings"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxPassageProof"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxSignal"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxEncore"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxHarborRun")))return;
#endif
 auto Hit=[&](FKey Button){return PC.WasInputKeyJustPressed(Button);};
 Study.SetPilot(Selected);
 if(OperatorCards::Watch(F,PC,Study.Trigger,Selected,true,Study.Node)){
  Study.Dragging=false;Study.Flick={};BrowseArmed=false;
  return;
 }
 if(F.GateClock>0&&!F.P->ReadOnly()&&!F.Proof.Active&&!F.Practice&&!F.Story){
  const bool PetBack=PC.IsInputKeyDown(EKeys::LeftShift)||PC.IsInputKeyDown(EKeys::RightShift);
  const bool PrevPet=F.Pointer.Hit(588,367,38,144)||(PetBack&&Hit(EKeys::P));
  const bool NextPet=F.Pointer.Hit(626,367,125,144)||(!PetBack&&Hit(EKeys::P))||
   (!F.Rejoin.BlockPad&&Hit(EKeys::Gamepad_LeftThumbstick));
  if(PrevPet!=NextPet){
   Partner=FieldPet::BrowsePartner(Partner>=0?Partner:F.P->PetSlot,PrevPet?-1:1);
   FluxSoundAtGain(F.GetWorld(),Partner?FPetTeam::Voice(Partner,0):820,.46f);
  }
 }
 // A held stick carried back from play must settle before it can select.
 const float BrowseAxis=float(F.PadFeel.MoveRaw.X);
 int32 Flick=0;
 if(FMath::Abs(BrowseAxis)<.36f){
  BrowseArmed=true;BrowseDirection=0;BrowseRepeat=0;
 }else if(BrowseArmed&&FMath::Abs(BrowseAxis)>.64f){
  const int32 Sign=BrowseAxis<0?-1:1;
  if(Sign!=BrowseDirection||F.Clock>=BrowseRepeat){
   Flick=Sign;BrowseRepeat=F.Clock+(Sign==BrowseDirection?.22f:.47f);
   BrowseDirection=Sign;
  }
 }
 const bool Prev=Flick<0||F.Pointer.Click(FluxTitle::EAction::Previous)||Hit(EKeys::Gamepad_LeftShoulder)||Hit(EKeys::Gamepad_DPad_Left)||Hit(EKeys::Left);
 const bool Next=Flick>0||F.Pointer.Click(FluxTitle::EAction::Next)||Hit(EKeys::Gamepad_RightShoulder)||Hit(EKeys::Gamepad_DPad_Right)||Hit(EKeys::Right);
 int Choice=Next!=Prev?(Selected+(Next?1:-1)+Crew::Count)%Crew::Count:Selected;
 if(F.Pointer.Pressed)for(int I=0;I<Crew::Count;++I){
  if(OperatorCards::Index(I).Has(F.Pointer.X,F.Pointer.Y)){Choice=I;break;}
 }
 if(Choice!=Selected){
  Selected=Choice;
  Study.SetPilot(Selected);
  FluxSound(F.GetWorld(),FluxAcoustic::Navigation);
  Velocity=Yaw=Hold=0;
 }
 const bool Sideways=FMath::Abs(BrowseAxis)>.47f;
 const int Vertical=Study.Flick.Move(float(F.PadFeel.MoveRaw.Y),F.Clock,
  Sideways||F.Rejoin.BlockPad||F.PadFeel.BlockMove);
 const auto SkillButton=[&](OperatorCards::FZone Area){
  return F.Pointer.Hit(Area.X,Area.Y,Area.W,Area.H);
 };
 const bool Earlier=Vertical<0||Hit(EKeys::Q)||SkillButton(OperatorCards::PrevSkill);
 const bool Later=Vertical>0||Hit(EKeys::E)||SkillButton(OperatorCards::NextSkill);
 if(Earlier!=Later){
  Study.StepBy(Earlier?-1:1);
  FluxSound(F.GetWorld(),FluxAcoustic::Navigation);
 }
 const float Dead=FMath::Clamp(F.Tune[3],.08f,.35f);
 auto InspectAxis=[&](FKey Stick,FKey Plus,FKey Minus){
  const float Ax=F.PadFeel.BlockLook||F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(Stick);
  const float Rx=FMath::Max(0.f,(FMath::Abs(Ax)-Dead)/(1.f-Dead))*FMath::Sign(Ax);
  return FMath::Clamp(Rx+int(PC.IsInputKeyDown(Plus))-int(PC.IsInputKeyDown(Minus)),-1.f,1.f);
 };
 const float Turn=InspectAxis(EKeys::Gamepad_RightX,EKeys::D,EKeys::A);
 const float Lift=InspectAxis(EKeys::Gamepad_RightY,EKeys::W,EKeys::S);
 const float Drag=Study.Drag(F.Pointer.X,PC.IsInputKeyDown(EKeys::LeftMouseButton),SkillButton(OperatorCards::Model));
 const int Wheel=int(Hit(EKeys::MouseScrollUp))-int(Hit(EKeys::MouseScrollDown));
 Study.Frame(Lift,Dt,Wheel);
 if(!Visible){
  Visible=true;Wall(F,true);
  F.Eye->SetFieldOfView(56);
  F.Weapon->SetHiddenInGame(true,true);
  F.FlashLight->SetIntensity(0);
  F.Bench->SetIntensity(121);
  if(!Rim.IsValid()){
   auto* L=NewObject<UPointLightComponent>(&F);
   L->SetupAttachment(F.Eye);
   L->SetRelativeLocation(FVector(33,16,7));
   L->SetCastShadows(false);L->SetAttenuationRadius(27);
   L->SetIntensity(0);L->RegisterComponent();Rim=L;
  }
 }
 if(Shown!=Selected){
  Shown=Selected;Pushed=1;
  const FString Name=FString(TEXT("deck_"))+FString(Crew::Name(Selected)).ToLower();
  Portrait.Load(F,Selected,Name);
  Suit(F,F.P->Plate);
  F.DisplayGun->SetVisibility(true);
  if(auto* L=Rim.Get()){
   L->SetRelativeLocation(FVector(33,16,7));
   L->SetLightColor(Crew::Color(Selected));
   L->SetIntensity(76);
  }
 }
 Pushed=FMath::FInterpConstantTo(Pushed,0.f,Dt,4.5f);
 // Preserve a deliberate inspection angle. Allow only slow idle motion until
 // a player first touches the controls, or none with camera shake disabled.
 if(FMath::Abs(Turn)>.01f||FMath::Abs(Drag)>.01f)Hold=1;
 Velocity=FMath::FInterpTo(Velocity,Turn*118.f,Dt,13.f);
 Yaw=FRotator::NormalizeAxis(Yaw+Dt*Velocity+Drag);
 const bool Motion=F.Tune[6]>.5f;
 const float Idle=Motion&&Hold<.5f?FMath::Sin(F.Clock*.47f)*6.f:0.f;
 Animate(F,Selected);
 PoseDeck(F,PC,Yaw+Idle-13.f,Motion?Pushed*Pushed:0.f,Study.Zoom);
}
void FFlightDeck::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
 if(Roster.Open){Roster.Draw(HUD,F,Canvas);return;}
 const auto* P=F.P.Get();
 const int32 H=Crew::Valid(Selected)?Selected:P->Hero;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.004f,.010f,.019f),Panel(.011f,.024f,.041f),
  Soft(.48f,.64f,.78f),White(.94f,.975f,1),Ice(.17f,.94f,.84f),Gold(1,.54f,.16f),
  Grid(.065f,.112f,.17f),Line(.18f,.26f,.35f),Tint=Crew::Color(H);
 auto Box=[&](float X,float Y,float W,float Height,FLinearColor C){
  HUD.DrawRect(C,X0+X*U,Y0+Y*U,W*U,Height*U);
 };
 auto Label=[&](const FString& Str,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(&Canvas,Str,X0+X*U,Y0+Y*U,Size*U,C,Center);
 };
 auto Stroke=[&](float X1,float Y1,float X2,float Y2,FLinearColor C,float Weight){
  HUD.DrawLine(X0+X1*U,Y0+Y1*U,X0+X2*U,Y0+Y2*U,C,FMath::Max(1.f,U*Weight));
 };
 const float L=X0/U,T=Y0/U;
 Box(-L,-T,557+L,720+2*T,Ink);
 Box(557,-T,2,720+2*T,Grid);
 Box(559,-T,721+L,94+T,Panel);
 Box(559,534,721+L,186+T,Panel);
 Box(-L,647,1280+2*L,73+T,Ink);
 Box(-L,646,1280+2*L,1,Grid);

 // Directional chevrons and a split F form the expedition insignia.
 for(int J=0;J<3;J++){
  const float Y=79+21*J;
  Stroke(61-6*J,Y,124-22*J,Y,J==2?Gold:Ice,11);
  Stroke(59-6*J,Y-3,54-6*J,Y+13,J==2?Gold:Ice,11);
 }
 Label(TEXT("FLUXFALL"),145,49,81,White);
 Label(TEXT("1.3.0"),496,90,16,Soft,true);
 // Fit real mission names rather than estimating width by character count.
 auto Fit=[&](const FString& Text,float Y,float Size,FLinearColor Color,float Limit=452.f){
  const float Measured=FluxTextWidth(Text,Size);
  Label(Text,51,Y,Measured>Limit?Size*(Limit/Measured):Size,Color);
 };
 const bool Trek=P->JourneyId==FluxJourney::Expedition,Swarm=P->JourneyId==FluxJourney::Swarm;
 const bool Rescue=P->JourneyId==FluxJourney::Lifeline,Coast=P->JourneyId==FluxJourney::Outlands;
 const auto Hue=Rescue?FLinearColor(1,.36f,.51f):Coast?FLinearColor(.78f,.92f,.30f):Trek?FLinearColor(.64f,.49f,1):Swarm?Gold:Ice;
 Label(FString(FJourneyHub::Title(P->JourneyId)).ToUpper(),51,172,20,Hue);
 if(Coast||Rescue){
  const auto Brief=DeploymentBrief::Card(*P,F.LayoutSeed,F.District);
  Fit(FString::Printf(TEXT("Slot %02d   /   %s"),P->ProfileSlot+1,*Brief.Status),143,17,Soft,271);
  Box(52,205,452,3,Grid);
  if(Brief.Fraction>0)Box(52,205,452*Brief.Fraction,3,Hue);
  Fit(Brief.Heading,219,36,White);
  Fit(Brief.Line,265,21,Soft);
  Fit(Brief.Goal,297,19,Hue);
  Fit(Brief.Hint,324,17,White);
 }else{
  Box(52,205,452,1,Grid);
  const FString Heading=Trek?F.Trek.Title(F):Swarm?FString::Printf(TEXT("SURGE RUN    /    %02d"),P->Wave):FString(FluxRun::ChapterName(P->Wave)).ToUpper();
  Fit(Heading,219,Heading.Len()>19?29.f:36.f,White);
  Fit(F.District+TEXT("   /   ")+F.BiomeLabel,265,21,Soft);
  if(Trek&&F.Summit.Active()){
   Label(TEXT("Resume your Summit fight."),51,297,19,Soft);
   Label(TEXT("After defeat, B / Esc returns to contracts."),51,324,17,White);
  }else if(Trek){
   const bool Signed=Driftbound::Signed(*P);
   const int Step=Driftbound::Step(P->Wave);
   Label(Signed?(Step==3?FString(TEXT("Resume your warden fight.")):
    FString::Printf(TEXT("Resume district %d of 3."),Step+1)):
    P->Wave==1?FString(F.Trek.Find>=0?TEXT("Try Discovery for a new gun."):TEXT("Try Mastery to train a gun.")):
    FString(TEXT("Choose a contract or take a side trip.")),51,297,19,Soft);
   Label(Signed?TEXT("Finish this keep to reopen the Atlas."):
    TEXT("After deploying, open Menu / M for the Atlas."),51,324,17,White);
  }else{
   Label(Swarm?FString(TEXT("Survive the surges. Hunt the boss.")):FString(FluxRun::Story(P->Wave)),51,297,19,Soft);
   if(P->Wave<=3)Label(TEXT("Clear the horde and boss. Keep every find."),51,324,17,White);
  }
  Label(FString::Printf(TEXT("Slot %02d    /    Sector %02d"),P->ProfileSlot+1,P->Wave),51,143,17,Soft);
 }
 using TitleButton=FluxTitle::EAction;
 for(auto Item:{TitleButton::Modes,TitleButton::Guide,TitleButton::Practice,TitleButton::Range}){
  const auto R=FluxTitle::Bounds(Item);
  if(F.Pointer.Is(Item))Box(R.X,R.Y,R.W,R.H,Grid);
 }
 Label(TEXT("UP / M    Modes"),339,144,17,Ice);
 Label(TEXT("DOWN / L    Guide"),339,174,17,Gold);
 {
  const auto R=OperatorCards::ClassButton;
  const bool Hot=F.Pointer.Over(R.X,R.Y,R.W,R.H);
  Box(R.X,R.Y,R.W,R.H,Hot?Grid:Ink);
  Box(R.X,R.Y,4,R.H,Ice);
  Label(TEXT("START / C    Classes"),65,362,17,Hot?White:Ice);
  Label(FString::Printf(TEXT("%s   R%d"),*P->CallingName(),P->ClassRank()),227,361,18,Gold);
  Label(FString::Printf(TEXT("LV %d"),P->Level),456,361,18,White,true);
  if(!F.SaveFail&&!P->Recovered()){
   const int Free=P->ClassPoints()-FluxClasses::Spent(P->CallingBuild());
   Label(Free>0?FString::Printf(TEXT("%d class point%s ready"),Free,Free==1?TEXT(""):TEXT("s")):FString(TEXT("Open Classes to train")),52,408,16,Free>0?Gold:Soft);
   Label(FString::Printf(TEXT("%d / %d XP"),P->XP,P->NextXP()),415,408,16,Soft,true);
  }
 }
 Box(52,396,452,6,Grid);
 Box(52,396,452*FMath::Clamp(float(P->XP)/FMath::Max(1,P->NextXP()),0.f,1.f),6,Gold);
 const auto StartButton=FluxTitle::Bounds(TitleButton::Deploy);
 Box(StartButton.X,StartButton.Y,StartButton.W,StartButton.H,F.Pointer.Is(TitleButton::Deploy)?White:Ice);
 Label(TEXT("A  /  SPACE"),74,454,21,Ink);
 Label(TEXT("Deploy"),232,448,30,Ink);
 Stroke(468,458,480,467,Ink,3);Stroke(480,467,468,477,Ink,3);
 Label(TEXT("Y  /  G"),73,523,21,Gold);
 Label(TEXT("Warden Gauntlet"),232,509,23,White);
 Label(TEXT("72 bosses   B, X, Y   /   Esc, R, C"),232,536,16,Soft);
 Box(52,564,452,1,Grid);
 Label(TEXT("X  /  T"),73,583,21,Gold);
 Label(TEXT("Practice Range"),232,570,23,White);
 Label(TEXT("Inside   START / C    Class Lab"),232,598,16,Soft);
 if(F.SaveFail){
  const TCHAR* Alert=P->ReadOnly()?(P->SaveRevision()?TEXT("READ ONLY    Checkpoint protected"):TEXT("NO SAVE LOADED    Files protected")):
   F.GateClock>0?TEXT("SAVE FAILED    B / Esc to retry and return to slots"):TEXT("SAVE FAILED    B / Esc for save options");
  Fit(Alert,408,16,FLinearColor(1,.33f,.19f));
 }
 else if(F.P->Recovered())Label(TEXT("Backup loaded"),51,408,16,Gold);

 const auto Footer=[&](TitleButton Id,const TCHAR* Key,const TCHAR* Action,FLinearColor Accent,float Split){
  const auto R=FluxTitle::Bounds(Id);
  const bool Hover=F.Pointer.Is(Id);
  Box(R.X,R.Y,R.W,R.H,Hover?Accent:Grid);
  if(!Hover)Box(R.X+1,R.Y+1,R.W-2,R.H-2,Panel);
  Box(R.X,R.Y,3,R.H,Accent);
  Label(Key,R.X+16,R.Y+15,15,Hover?Ink:Accent);
  Label(Action,R.X+Split,R.Y+12,19,Hover?Ink:White);
 };
 Footer(TitleButton::Settings,TEXT("VIEW / O"),TEXT("Settings"),Ice,104);
 Footer(TitleButton::Invert,TEXT("R3 / I"),F.Tune[4]<0.f?TEXT("Invert Y    ON"):TEXT("Invert Y    OFF"),F.Tune[4]<0.f?Gold:Ice,89);
 Footer(TitleButton::Exit,F.GateClock>0?TEXT("CLICK"):TEXT("B / ESC"),TEXT("Exit Game"),FLinearColor(1,.39f,.25f),86);
 if(F.GateClock>0){
  Box(548,659,184,48,F.Pointer.Over(548,659,184,48)?Grid:Panel);
  Label(TEXT("B / ESC    Slots"),640,672,18,White,true);
  Label(TEXT("LB / RB    Select        LS up/down    Skills"),888,662,15,White,true);
  Label(TEXT("RS / WASD    Rotate and zoom"),888,684,15,Soft,true);
 }

 // Keep ticks outside the largest silhouette at all supported aspect ratios.
 Label(TEXT("CREW"),585,20,19,White);
 {
  const auto R=FOperatorWall::Tab;
  const bool Hot=F.Pointer.Over(R.X,R.Y,R.W,R.H);
  Box(R.X,R.Y,R.W,R.H,Hot?Ice:Grid);
  Label(TEXT("LB+RB / V   Roster"),R.Center(),R.Y+7,16,Hot?Ink:Ice,true);
 }
 if(!F.PadLink.Hidden){
  const bool Linked=F.PadLink.Status.Ready()&&!F.PadLink.Status.Suspect;
  Box(837,19,244,33,Ink);
  Box(837,19,3,33,Linked?Ice:Soft);
  Label(F.PadLink.Name(),959,25,16,Linked?Ice:Soft,true);
 }
 int Hover=INDEX_NONE;
 for(int I=0;I<Crew::Count;++I)
  if(F.Pointer.Cursor&&OperatorCards::Index(I).Has(F.Pointer.X,F.Pointer.Y))Hover=I;
 const bool PreviewHover=Crew::Valid(Hover)&&Hover!=H;
 Label(PreviewHover?FString(TEXT("View  "))+Crew::Name(Hover):
  FString::Printf(TEXT("%02d    /    %02d"),H+1,Crew::Count),1162,21,PreviewHover?16:21,
  PreviewHover?Crew::Color(Hover):Tint,true);
 for(int J=0;J<Crew::Count;J++){
  const auto R=OperatorCards::Index(J);
  const bool Pick=J==H,Hot=J==Hover;
  Box(R.X,R.Y,R.W-1,R.H,Hot?Crew::Color(J):Pick?Tint:Ink);
  Label(FString::Printf(TEXT("%02d"),J+1),R.Center(),R.Y+1,14,Hot||Pick?Ink:Soft,true);
  if(Pick)Box(R.Center()-6,R.Y+R.H,12,3,Tint);
 }
 for(int Side:{-1,1}){
  const float X=916+Side*303;
  for(int J=-8;J<=8;J++){
   if(FMath::Abs(J)<=1)continue;
   const int Len=J==0?29:J%4==0?16:6;
   Stroke(X,306+21*J,X-Side*Len,306+21*J,J==0?Tint:Line,J==0?3:1);
  }
  const auto Pick=Side<0?TitleButton::Previous:TitleButton::Next;
  const auto Bounds=FluxTitle::Bounds(Pick);
  const bool Over=F.Pointer.Is(Pick);
  Box(Bounds.X,Bounds.Y,Bounds.W,Bounds.H,Over?Tint:Panel);
  const float Center=Bounds.Center();
  Stroke(Center-6*Side,295,Center+6*Side,308,Over?Ink:Tint,3);
  Stroke(Center+6*Side,308,Center-6*Side,321,Over?Ink:Tint,3);
  Stroke(X,106,X,124,Soft,2);Stroke(X,106,X-Side*18,106,Soft,2);
  Stroke(X,506,X,488,Soft,2);Stroke(X,506,X-Side*18,506,Soft,2);
 }
 if(Shown==H&&(!F.DisplayGun||F.DisplayGun->GetNumSections()==0))
  Label(TEXT("Operator preview unavailable"),916,295,24,Soft,true);
 OperatorCards::Preview(HUD,Canvas,F,H,true);
 if(Study.Zoom>.005f){
  Box(1103,100,94,29,Ink);
  Label(FString::Printf(TEXT("Zoom   %d%%"),FMath::RoundToInt(100.f+Study.Zoom*(CastRig.Whole?117.f:33.f))),1150,106,15,White,true);
 }
 if(F.GateClock>0){
  const int Id=Partner>=0?Partner:P->PetSlot;
  const bool Active=FieldPet::Valid(Id),Hot=F.Pointer.Over(588,367,163,144);
  const FLinearColor Key=Active?FPetTeam::Ink(Id):Soft;
  Box(588,367,163,144,Hot?Grid:Ink);
  Box(588,367,163,3,Key);
  Label(P->ReadOnly()?TEXT("PARTNER"):TEXT("L3 / P    Change pet"),669,376,15,Key,true);
  if(Active){
   if(auto* Pic=FPetDesk::Picture(Id))HUD.DrawTexture(Pic,X0+636*U,Y0+395*U,65*U,65*U,0,0,1,1);
   Label(FString::Printf(TEXT("%s   %d / %d"),ANSI_TO_TCHAR(FieldPet::Card(Id).Name),Id,FieldPet::Count),669,460,18,White,true);
   Label(ANSI_TO_TCHAR(FieldPet::Role(Id)),669,484,15,Key,true);
  }else{
   Label(TEXT("Solo"),669,423,23,White,true);
   Label(TEXT("Call a partner"),669,472,16,Key,true);
  }
  for(int S:{-1,1}){
   const float CX=669+S*61;
   Stroke(CX-S*4,423,CX+S*3,430,Key,2);Stroke(CX+S*3,430,CX-S*4,437,Key,2);
  }
 }
 const auto Build=Crew::Preview(*P,H);
 Label(Crew::Name(H),585,539,35,Tint);
 Label(OperatorCards::Role(H),735,551,18,Soft);
 Label(FString::Printf(TEXT("DOWN / Z    %s    /    %.0fs"),Crew::Power(H),Build.Cooldown),938,548,20,White);
 const bool OnModel=OperatorCards::Model.Has(F.Pointer.X,F.Pointer.Y);
 const FString AbilityHint=OnModel?OperatorCards::Tip(H):Crew::Description(Build);
 Label(AbilityHint,586,581,AbilityHint.Len()>77?14:AbilityHint.Len()>65?16:18,White);
 const int N=Study.Hero==H?Study.Node:OperatorCards::Note(H).Talent;
 const auto SkillArrow=[&](OperatorCards::FZone Zone,int Side){
  const bool Hot=Zone.Has(F.Pointer.X,F.Pointer.Y);
  Box(Zone.X,Zone.Y,Zone.W,Zone.H,Hot?Tint:Grid);
  const float Mid=Zone.Center(),Y=Zone.Middle();
  Stroke(Mid-Side*3,Y-6,Mid+Side*3,Y,Hot?Ink:Tint,2);
  Stroke(Mid+Side*3,Y,Mid-Side*3,Y+6,Hot?Ink:Tint,2);
 };
 SkillArrow(OperatorCards::PrevSkill,-1);SkillArrow(OperatorCards::NextSkill,1);
 Box(620,609,578,36,Ink);
 Label(FString::Printf(TEXT("Q / E     %d of 6"),N+1),631,618,15,Soft);
 Label(Crew::Talent(H,N),736,617,17,Tint);
 for(int I=0;I<2;++I)Box(865+I*12,624,9,6,Build.Rank(N)>I?Tint:Grid);
 const FString Effect=Crew::TrainingEffect(Build,N);
 Label(Effect,897,618,Effect.Len()>35?14:16,White);
 if(F.GateClock<=0){
  Label(TEXT("LB / RB    Select        LS up/down    Skills"),795,661,17,White,true);
  Label(TEXT("RS / WASD    Rotate and zoom"),795,684,16,Soft,true);
 }
}
