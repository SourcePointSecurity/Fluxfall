#include "Sightline.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/HUD.h"

void FSightline::Draw(AHUD* HUD,const AField& F,UCanvas* Canvas)const
{
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float L=(Canvas->SizeX-1280*U)*.5f,T=(Canvas->SizeY-720*U)*.5f;
 const FLinearColor Ink(.004f,.012f,.027f),Card(.011f,.03f,.056f),Tile(.016f,.047f,.079f),Grid(.058f,.139f,.182f);
 const FLinearColor White(.92f,.98f,1),Cool(.48f,.68f,.8f),Mint(.10f,.93f,.75),Gold(1,.65f,.20f),Muted(.38f,.52f,.63f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD->DrawRect(C,L+X*U,T+Y*U,W*U,H*U);};
 auto Line=[&](float X,float Y,float A,float B,FLinearColor C,float Size=1.5f){HUD->DrawLine(L+X*U,T+Y*U,L+A*U,T+B*U,C,Size*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Mid=false){FluxText(Canvas,S,L+X*U,T+Y*U,Size*U,C,Mid);};
 auto Pct=[](double Value){return FString::Printf(TEXT("%d%%"),FMath::RoundToInt(float(100*Value)));};
 const bool Radial=Config.Radial();
 HUD->DrawRect(FLinearColor(.001f,.004f,.01f,.9f),0,0,Canvas->SizeX,Canvas->SizeY);
 Box(24,20,1232,680,Ink);Box(24,20,1232,3,Mint);
 Text(TEXT("Controller lab"),52,38,38,White);
 Text(TEXT("02 / 02"),317,52,19,Mint);
 Text(TEXT("LB  /  RB      Q  /  E       General settings"),824,48,21,Cool);
 Text(Config.Focus?TEXT("R3 / H     Focus on"):TEXT("R3 / H     Focus off"),472,50,21,Config.Focus?Mint:Cool);
 Box(52,94,562,438,Card);
 static const TCHAR* Keys[]={TEXT("Stick response"),TEXT("Move   /   inner dead zone"),TEXT("Move   /   full speed at"),
  TEXT("Look    /   inner dead zone"),TEXT("Look    /   full turn at"),TEXT("Look    /   curve"),
  TEXT("Aiming speed"),TEXT("Aim assist strength"),TEXT("Invert horizontal look"),TEXT("Sprint   /   L3")};
 static const TCHAR* Curves[]={TEXT("Balanced"),TEXT("Linear"),TEXT("Precision"),TEXT("Quick")};
 static const TCHAR* Tips[]={
  TEXT("Radial tunes each stick separately. Classic uses one dead zone per axis."),
  TEXT("Rest the left stick. Raise the inner zone until movement stops."),
  TEXT("Reduce this if pushing the left stick to its edge feels difficult."),
  TEXT("Rest the right stick. Raise the inner zone just above any drift."),
  TEXT("Lower this to reach full turning speed with less travel."),
  TEXT("Quick turns immediately without smoothing. Precision slows fine aim. Linear follows travel."),
  TEXT("Turning rate with sights raised, as a percentage of hip-fire speed. Controller only."),
  TEXT("Adjusts the pull toward visible targets when you hold LT. Zero disables help."),
  TEXT("Reverse left and right. For vertical inversion, use General settings."),
  TEXT("Toggle runs until a second click, aiming, a weapon change or a menu. Shift stays hold.")};
 static_assert(UE_ARRAY_COUNT(Keys)==FluxPad::Count&&UE_ARRAY_COUNT(Tips)==FluxPad::Count);
 for(int32 I=0;I<FluxPad::Count;++I){
  const bool Focus=I==Row,Locked=!Radial&&FluxPad::NeedsRadial(I);
  const float Y=98+43*I;
  if(Focus)Box(56,Y,554,41,Mint);
  else if(I%2)Box(56,Y,554,41,Tile);
  FString Value=Pct(Config.V[I]);
  if(Locked)Value=TEXT("Radial only");
  else if(I==FluxPad::Mode)Value=Radial?TEXT("Radial"):TEXT("Classic");
  else if(I==FluxPad::Curve)Value=Curves[int32(Config.V[I])];
  else if(I==FluxPad::InvertX)Value=Config.V[I]>.5f?TEXT("On"):TEXT("Off");
  else if(I==FluxPad::ToggleSprint)Value=Config.V[I]>.5f?TEXT("Toggle"):TEXT("Hold");
  else if(I==FluxPad::AssistGain&&F.Tune[5]<=0)Value+=TEXT("  (off)");
  Text(Keys[I],73,Y+9,21,Focus?Ink:Locked?Muted:White);
  Text(Value,505,Y+9,21,Focus?Ink:Locked?Muted:Mint,true);
  if(Focus){
   Text(TEXT("<"),414,Y+8,21,Ink,true);Text(TEXT(">"),592,Y+8,21,Ink,true);
  }
 }
 Box(635,94,593,438,Card);
 auto Plot=[&](float X,bool Right){
  const FluxPad::FPair Raw=Right?LookRaw:MoveRaw;
  FluxPad::FPair Mapped=Right?Look:Move;
  const double Input=Raw.Radius(),Output=Mapped.Radius();
  if(Right)Mapped.Y*=F.Tune[4];
  const float Y=240,R=90;
  Text(Right?(F.Tune[4]<0.f?TEXT("RIGHT   /   INVERT Y ON"):TEXT("RIGHT   /   LOOK")):TEXT("LEFT   /   MOVE"),X,107,18,White,true);
  auto Circle=[&](float Radius,FLinearColor C){
   for(int32 I=0;I<64;++I){
    const float A=2*PI*I/64,B=2*PI*(I+1)/64;
    Line(X+Radius*FMath::Cos(A),Y+Radius*FMath::Sin(A),X+Radius*FMath::Cos(B),Y+Radius*FMath::Sin(B),C);
   }
  };
  Line(X-R,Y,X+R,Y,Grid);Line(X,Y-R,X,Y+R,Grid);
  Circle(R,Grid);Circle(R*.5f,Grid);
  if(Radial){
   Circle(R*Config.V[Right?FluxPad::LookCenter:FluxPad::MoveCenter],Gold);
   Circle(R*Config.V[Right?FluxPad::LookFull:FluxPad::MoveFull],Mint);
  }
  const float A=X+float(Mapped.X)*R,B=Y-float(Mapped.Y)*R;
  Line(X,Y,A,B,Mint,3);
  Box(X+float(Raw.X)*R-5,Y-float(Raw.Y)*R-5,10,10,White);
  Line(A-9,B,A,B-9,Mint,3);Line(A,B-9,A+9,B,Mint,3);Line(A+9,B,A,B+9,Mint,3);Line(A,B+9,A-9,B,Mint,3);
  Text(FString(TEXT("Raw   "))+Pct(Input),X-66,347,18,White,true);
  Text(FString(TEXT("Out   "))+Pct(Output),X+64,347,18,Mint,true);
 };
 Plot(786,false);Plot(1077,true);
 Line(931,106,931,377,Grid);Line(655,380,1208,380,Grid);
 if(Radial){
  Text(TEXT("Look response"),658,400,22,White);
  Text(TEXT("Inner zone"),658,443,18,Gold);Text(TEXT("Full turn"),658,471,18,Mint);
  const float Left=862,Top=402,W=334,H=100;
  Box(Left,Top,W,H,Ink);
  for(int I=1;I<4;++I){Line(Left+W*I/4,Top,Left+W*I/4,Top+H,Grid);Line(Left,Top+H*I/4,Left+W,Top+H*I/4,Grid);}
  auto Height=[&](double M){return float(FluxPad::Radial({M,0},Config.V[FluxPad::LookCenter],Config.V[FluxPad::LookFull],int(Config.V[FluxPad::Curve])).X);};
  Line(Left,Top+H,Left+W*Config.V[FluxPad::LookCenter],Top+H,Gold,4);
  for(int I=1;I<=100;++I){
   const float A=(I-1)*.01f,B=I*.01f;
   Line(Left+W*A,Top+H*(1-Height(A)),Left+W*B,Top+H*(1-Height(B)),Mint,2);
  }
  const float X=FMath::Min(float(LookRaw.Radius()),1.f);
  Box(Left+W*X-5,Top+H*(1-Height(X))-5,10,10,White);
 }else{
  Text(FString(TEXT("Classic    /    Stick dead zone    "))+Pct(F.Tune[3]),658,393,21,White);
  Text(Config.Focus?TEXT("Focus releases targets when both sticks rest."):TEXT("Assist can follow a target while the sticks rest."),658,431,19,Cool);
  Text(TEXT("Choose Radial on row 1 for drift control and curves."),658,470,19,Mint);
 }
 Box(52,541,1176,84,Tile);Box(52,541,4,84,Gold);
 const TCHAR* Tip=Tips[Row];
 if(!Radial&&FluxPad::NeedsRadial(Row))Tip=TEXT("Radial only. Press A / Enter to return to row 1, then choose Radial.");
 if(Row==FluxPad::AssistGain&&F.Tune[5]<=0)Tip=TEXT("Aim assist is off in General settings. Turn it on there to use this strength.");
 if(ConfirmReset)Tip=TEXT("Press X / R again to restore this page to Classic defaults. Move to cancel.");
 Text(Tip,74,551,20,ConfirmReset?Gold:White);
 Text(TEXT("L3 / C    Calibrate sticks"),74,587,18,Gold);
 Text(TEXT("R3 / H    Focus scales turns to scope zoom. Push away to release aim assist."),338,587,18,Cool);
 Text(TEXT("D-pad / Arrows    Select and adjust"),54,641,19,White);
 if(!F.PadLink.Hidden)Text(F.PadLink.Lab(F),54,671,17,F.PadLink.Status.Ready()?Mint:White);
 Text(TEXT("X / R    Reset page"),470,641,19,Cool);
 Text(Config.SlipAssist?TEXT("Y / G    Ring assist on"):TEXT("Y / G    Ring assist off"),660,641,18,Config.SlipAssist?Mint:Cool);
 Text(F.Proof.Active?TEXT("B / Esc    Close for this session"):TEXT("B / Esc    Save and close"),888,641,19,Mint);
 if(Calibration.Open()){
  using Stage=FluxPad::EStage;
  const auto Phase=Calibration.Stage;
  const bool Review=Phase==Stage::Review;
  const bool Problem=Phase==Stage::Disconnected||Phase==Stage::Unsteady;
  const auto Tone=Problem?Gold:Mint;
  HUD->DrawRect(FLinearColor(.001f,.004f,.01f,.77f),0,0,Canvas->SizeX,Canvas->SizeY);
  Box(305,194,670,332,Ink);Box(305,194,670,4,Tone);
  Text(TEXT("STICK CALIBRATION"),640,217,17,Tone,true);
  Text(Problem?(Phase==Stage::Disconnected?TEXT("Connect a controller"):TEXT("Too much movement")):
   Review?TEXT("Use these radial dead zones?"):TEXT("Let both sticks rest"),640,253,29,White,true);
  if(Problem){
   Text(Phase==Stage::Disconnected?TEXT("Wait for PAD READY before trying again."):
    TEXT("Center both sticks and avoid touching them during the test."),640,334,19,Cool,true);
  }else{
   for(int32 I=0;I<2;++I){
    const float X=I?792.f:488.f;
    const double Peak=I?Calibration.PeakLook:Calibration.PeakMove;
    Box(X-137,309,274,89,Card);
    Text(I?TEXT("RIGHT    /    LOOK"):TEXT("LEFT    /    MOVE"),X,320,16,Cool,true);
    Text(Review?Pct(FluxPad::FCalibration::Suggest(Peak)):FString(TEXT("Drift    "))+Pct(Peak),X,349,26,Mint,true);
   }
   Box(351,413,578,4,Grid);
   Box(351,413,578*FMath::Clamp(float((F.Clock-Calibration.Begin)/1.65),0.f,1.f),4,Mint);
  }
  Text(Review?TEXT("A / ENTER    Apply      L3 / C    Retry      B / ESC    Cancel"):
   Problem?TEXT("L3 / C    Retry              B / ESC    Cancel"):TEXT("B / ESC    Cancel"),640,442,18,Tone,true);
  Text(Review?TEXT("Your look curve, sensitivities and inversion stay the same."):
   TEXT("No settings change until you accept."),640,483,16,Cool,true);
 }
}
