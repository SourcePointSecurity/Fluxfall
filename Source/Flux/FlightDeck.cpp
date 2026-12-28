#include "FlightDeck.h"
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
void PoseDeck(AField& F,APlayerController& PC,float Yaw,float Settle){
 int32 Width=0,Height=0;PC.GetViewportSize(Width,Height);
 // Compensate for horizontal FOV, including non-16:9 windows. Frame inside
 // the same safe 1280x720 design area that the HUD uses for its controls.
 const double Unit=(Width>0&&Height>0)?FMath::Min(Width/1280.,Height/720.)/Width:1./1280.;
 constexpr double Depth=25.;
 const double Step=Depth*2.*FMath::Tan(FMath::DegreesToRadians(28.))*Unit;
 const FVector Center(Depth,Step*276.,Step*(57.-Settle*9.));
 FRotator Rot=(-Center).Rotation();
 Rot.Pitch=0;Rot.Yaw+=Yaw+9.*Settle;
 const double Scale=Step*(3.4-.18*Settle);
 F.DisplayGun->SetRelativeScale3D(FVector(Scale));
 F.DisplayGun->SetRelativeLocationAndRotation(Center,Rot);
 F.Bench->SetRelativeLocation(FVector(9,Center.Y-14.,13.));
}
}


void FFlightDeck::Animate(AField& F,int32 Pilot)
{
 Portrait.Pose(F,Pilot);
 CastRig.Update(F,Pilot,Drive,Mechanism);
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
 if(Fitted!=Id){
  FluxLoadMesh(Cuirass.Get(),FString::Printf(TEXT("plate%d"),Id+1));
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
  FittingVelocity=FittingTilt=0;
  FittingYaw=-23;
  Refit=true;
  FluxSound(F.GetWorld(),13);
 }else if(Start||Mouse.Hit(22,650,400,54)||PC.WasInputKeyJustPressed(EKeys::RightMouseButton)||
      Hit(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||
      Hit(EKeys::Gamepad_LeftThumbstick,EKeys::O)||Hit(EKeys::Gamepad_Special_Right,EKeys::Tab)||
      Hit(EKeys::Gamepad_Special_Left,EKeys::BackSpace)){
  Hide(F,true);F.BlockTrigger=true;
  F.PadFeel.Exit(F,PC);
  return true;
 }else if(Hit(EKeys::Gamepad_FaceButton_Top,EKeys::C)||Mouse.Hit(902,628,366,58)){
  Dressed=!Dressed;Refit=true;FittingTilt=0;
  FluxSound(F.GetWorld(),13);
 }
 const int32 Id=F.Ward.Row;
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
 FittingVelocity=FMath::FInterpTo(FittingVelocity,145*Spin+Idle,Dt,13);
 FittingYaw=FRotator::NormalizeAxis(FittingYaw+Dt*FittingVelocity);
 const float Limit=Dressed?12.f:32.f;
 FittingTilt=FMath::Clamp(FittingTilt+Dt*Lift*66.f,-Limit,Limit);
 int32 Width=0,Height=0;PC.GetViewportSize(Width,Height);
 const double Unit=(Width>0&&Height>0)?FMath::Min(Width/1280.,Height/720.)/Width:1./1280.;
 constexpr double Depth=25.;
 const double Step=Depth*2.*FMath::Tan(FMath::DegreesToRadians(28.))*Unit;
 const FVector Center(Depth,Step*222.,Step*(Dressed?42.:16.));
 FRotator Rot=(-Center).Rotation();
 Rot.Pitch=FittingTilt;Rot.Yaw+=FittingYaw;
 // Compensate for the protruding badge when viewing the plate on its own.
 const double Scale=Step*(Dressed?3.6:6.10);
 const FVector P=Center-Rot.RotateVector(FVector(Dressed?0.:8.,0.,0.)*Scale);
 F.DisplayGun->SetRelativeScale3D(FVector(Scale));
 F.DisplayGun->SetRelativeLocationAndRotation(P,Rot);
 F.Bench->SetRelativeLocation(FVector(8,Center.Y-12.,11.));
 return true;
}

void FFlightDeck::Hide(AField& F,bool Reset)
{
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
 if(Reset){Selected=INDEX_NONE;Yaw=Velocity=Pushed=Hold=0;}
}
void FFlightDeck::Deploy(AField& F)
{
 const int32 Choice=Selected;
 Hide(F,true);
 if(!Crew::Valid(Choice)||F.P->Hero==Choice)return;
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
 if((F.Test||F.Automation)&&!FParse::Param(FCommandLine::Get(),TEXT("FluxPortraits"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxPadCheck"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxDeck"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxTailor"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxGuide"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxJourney"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxPilgrimage"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxTraverse"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxWelcome"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxHuntGuide"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxLaunchGate"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxPairings"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxPassageProof"))&&
    !FParse::Param(FCommandLine::Get(),TEXT("FluxSignal"))&&!FParse::Param(FCommandLine::Get(),TEXT("FluxEncore")))return;
#endif
 auto Hit=[&](FKey Button){return PC.WasInputKeyJustPressed(Button);};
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
 if(Next!=Prev){
  Selected=(Selected+(Next?1:-1)+Crew::Count)%Crew::Count;
  FluxSound(F.GetWorld(),13);
  Velocity=Yaw=Hold=0;
 }
 const float Ax=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightX);
 const float Dead=FMath::Clamp(F.Tune[3],.08f,.35f);
 const float Rx=FMath::Max(0.f,(FMath::Abs(Ax)-Dead)/(1.f-Dead))*FMath::Sign(Ax);
 const float Turn=FMath::Clamp(Rx+int(PC.IsInputKeyDown(EKeys::D))-int(PC.IsInputKeyDown(EKeys::A)),-1.f,1.f);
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
 if(FMath::Abs(Turn)>.01f)Hold=1;
 Velocity=FMath::FInterpTo(Velocity,Turn*118.f,Dt,13.f);
 Yaw=FRotator::NormalizeAxis(Yaw+Dt*Velocity);
 const bool Motion=F.Tune[6]>.5f;
 const float Idle=Motion&&Hold<.5f?FMath::Sin(F.Clock*.47f)*6.f:0.f;
 Animate(F,Selected);
 PoseDeck(F,PC,Yaw+Idle-13.f,Motion?Pushed*Pushed:0.f);
}
void FFlightDeck::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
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
 Box(559,-T,721+L,74+T,Panel);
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
 Label(TEXT("1.2"),496,90,16,Soft,true);
 const bool Trek=P->JourneyId==FluxJourney::Expedition,Swarm=P->JourneyId==FluxJourney::Swarm;
 Label(FString(FJourneyHub::Title(P->JourneyId)).ToUpper(),51,172,20,Trek?FLinearColor(.64f,.49f,1):Swarm?Gold:Ice);
 Box(52,205,452,1,Grid);
 const FString Heading=Trek?F.Trek.Title(F):Swarm?FString::Printf(TEXT("SURGE RUN    /    %02d"),P->Wave):FString(FluxRun::ChapterName(P->Wave)).ToUpper();
 Label(Heading,49,219,Heading.Len()>19?29.f:36.f,White);
 Label(F.District+TEXT("   /   ")+F.BiomeLabel,51,265,21,Soft);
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
 using TitleButton=FluxTitle::EAction;
 for(auto Item:{TitleButton::Modes,TitleButton::Guide,TitleButton::Practice,TitleButton::Range}){
  const auto R=FluxTitle::Bounds(Item);
  if(F.Pointer.Is(Item))Box(R.X,R.Y,R.W,R.H,Grid);
 }
 Label(TEXT("UP / M    Modes"),339,144,17,Ice);
 Label(TEXT("DOWN / L    Guide"),339,174,17,Gold);
 Label(FString::Printf(TEXT("LV  %d     %s"),P->Level,P->SpecName()),51,358,23,Gold);
 Label(FString::Printf(TEXT("%d / %d XP"),P->XP,P->NextXP()),408,361,18,White,true);
 Box(52,396,452,6,Grid);
 Box(52,396,452*FMath::Clamp(float(P->XP)/FMath::Max(1,P->NextXP()),0.f,1.f),6,Gold);
 const auto StartButton=FluxTitle::Bounds(TitleButton::Deploy);
 Box(StartButton.X,StartButton.Y,StartButton.W,StartButton.H,F.Pointer.Is(TitleButton::Deploy)?White:Ice);
 Label(TEXT("A  /  SPACE"),74,454,21,Ink);
 Label(TEXT("Deploy"),232,448,30,Ink);
 Stroke(468,458,480,467,Ink,3);Stroke(480,467,468,477,Ink,3);
 Label(TEXT("Y  /  G"),73,523,21,Gold);
 Label(TEXT("Warden Gauntlet"),232,521,23,White);
 Box(52,564,452,1,Grid);
 Label(TEXT("X  /  T"),73,583,21,Gold);
 Label(TEXT("Proofroom range"),232,581,23,White);
 if(F.SaveFail)Label(F.P->ReadOnly()?(F.P->SaveRevision()?TEXT("READ ONLY    B / ESC for help"):TEXT("NO SAVE LOADED    B / ESC for help")):TEXT("SAVE FAILED    B / ESC to retry"),51,408,16,FLinearColor(1,.33f,.19f));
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
  Box(548,659,490,48,F.Pointer.Over(548,659,490,48)?Grid:Panel);
  Label(TEXT("B  /  ESC     Back to slots"),793,671,19,White,true);
 }

 // Keep ticks outside the largest silhouette at all supported aspect ratios.
 Label(TEXT("SELECT OPERATOR"),597,24,21,White);
 if(!F.PadLink.Hidden){
  const bool Linked=F.PadLink.Status.Ready()&&!F.PadLink.Status.Suspect;
  Box(837,19,244,33,Ink);
  Box(837,19,3,33,Linked?Ice:Soft);
  Label(F.PadLink.Name(),959,25,16,Linked?Ice:Soft,true);
 }
 Label(FString::Printf(TEXT("%02d    /    %02d"),H+1,Crew::Count),1162,24,21,Tint,true);
 for(int J=0;J<Crew::Count;J++){
  constexpr float Pitch=639.f/Crew::Count;
  const float X=600+Pitch*J;
  Box(X,69,Pitch-7,5,J==H?Tint:Grid);
  if(J==H)Box(X+(Pitch-18)*.5f,75,11,4,Tint);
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
 int R[Crew::Nodes]={},C[Crew::Rows]={};
 for(int J=0;J<Crew::Nodes;J++){
  const int I=H*Crew::Nodes+J;
  if(P->HeroRanks.IsValidIndex(I))R[J]=P->HeroRanks[I];
 }
 for(int J=0;J<Crew::Rows;J++){
  const int I=H*Crew::Rows+J;
  if(P->HeroChoices.IsValidIndex(I))C[J]=P->HeroChoices[I];
 }
 const auto Build=Crew::Snapshot(H,R,C,P->Shards);
 Label(Crew::Name(H),596,545,39,Tint);
 Label(FString(Crew::Power(H))+FString::Printf(TEXT("    /    %.0fs"),Build.Cooldown),904,555,23,White);
 Label(Crew::Description(Build),598,601,18,White);
 if(H==Crew::Kora)Label(FString::Printf(TEXT("Face enemy fire. Parry within %.2fs to power up the slash."),Build.Mark),598,630,17,Tint);
 if(H==Crew::Juno)Label(TEXT("Shoot to power the return. Strafe to bend its path."),598,630,17,Tint);
 if(H==Crew::Suri)Label(TEXT("When Frostharp went dark, Suri lit a path for the last tram."),598,630,17,Tint);
 if(H==Crew::Kest)Label(TEXT("Kest flew back through the pass for Suri on one good engine."),598,630,17,Tint);
 if(H==Crew::Rill)Label(TEXT("Down / Z again to recall. Each redirected shot adds 8%."),598,630,17,Tint);
 if(H==Crew::Orris)Label(TEXT("Time hits to the ring. Aim through the final chime."),598,630,17,Tint);
 if(H==Crew::Cairn)Label(TEXT("Deploy on open ground. Fire into the blast zone."),598,630,17,Tint);
 if(H==Crew::Vale)Label(TEXT("Place across a chokepoint. Step through the link for a bonus."),598,630,17,Tint);
 Label(TEXT("LS or LB / RB    Select"),575,672,17,White);
 Label(TEXT("RS / A D    Rotate"),839,672,17,Soft);
}
