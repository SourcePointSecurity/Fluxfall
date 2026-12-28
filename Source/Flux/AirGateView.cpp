#include "AirGate.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

UTexture2D* FAirGate::Portrait()
{
 static TStrongObjectPtr<UTexture2D> Art;
 static bool Tried=false;
 if(!Tried){
  Tried=true;
  const auto Path=FPaths::ProjectContentDir()/TEXT("Portraits/Moonsail.png");
  if(FPaths::FileExists(Path))Art.Reset(FImageUtils::ImportFileAsTexture2D(Path));
 }
 return Art.Get();
}

void FAirGate::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 if(!F.P||U<=0)return;
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.008f,.017f),Paper(.008f,.021f,.041f),Slate(.017f,.044f,.078f),
  Rim(.055f,.11f,.15f),White(.96f,.99f,1),Pale(.58f,.74f,.83f),Gold(1,.62f,.21f),Ice(.20f,.95f,.91f);
 const bool Won=View==EView::Prize,Retry=View==EView::Retry;
 const float Time=F.Tune[6]<.5f?0:F.Clock-Opened;
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD.DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Line=[&](float X,float Y,float A,float B,float W,FLinearColor C){
  HUD.DrawLine(X0+X*U,Y0+Y*U,X0+A*U,Y0+B*U,C,W*U);
 };
 auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Center);
 };
 auto Orbit=[&](float X,float Y,float R,int N,float Phase,float Length,float Width,FLinearColor C){
  for(int I=0;I<N;I++){
   const float A=I*(UE_PI*2.f/N)+Phase,B=A+Length*UE_PI*2.f/N;
   Line(X+R*FMath::Cos(A),Y+R*FMath::Sin(A),X+R*FMath::Cos(B),Y+R*FMath::Sin(B),Width,C);
  }
 };
 HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(45,28,1190,664,Paper);
 Box(45,28,1190,3,Rim);Box(45,28,262,3,Gold);
 Label(FString::Printf(TEXT("EXPEDITION    /    WAVE %02d"),Wave),74,51,17,Gold);
 Label(TEXT("MOON COURT"),327,51,17,Pale,true);
 Label(Won?TEXT("FLIGHT COMPLETE"):TEXT("OPTIONAL BOSS"),644,51,17,Ice);
 Box(74,83,1132,1,Rim);
 // Artwork and joint markers share the same local coordinates, including at ultrawide.
 constexpr float X=58,Y=45,Size=548;
 Orbit(331,313,209,80,.018f*Time,.94f,1,Rim);
 Orbit(331,313,195,40,-.020f*Time,.45f,2,Rim);
 Orbit(331,313,214,96,.01f*Time,.18f,2,Rim);
 if(auto* Pic=Portrait())HUD.DrawTexture(Pic,X0+X*U,Y0+Y*U,Size*U,Size*U,0,0,1,1);
 if(!Won){
  auto Target=[&](float A,float B,int Hits,float EndX,float EndY){
   const float TX=X+A*Size,TY=Y+B*Size;
   const float Radius=Hits==2?40.f:30.f;
   const FLinearColor Tint=Hits==2?Gold:Ice;
   Orbit(TX,TY,Radius,32,Time*.2f,.96f,5,Ink);
   Orbit(TX,TY,Radius,32,Time*.2f,.82f,2,Tint);
   const FVector2D D=FVector2D(EndX-TX,EndY-TY).GetSafeNormal();
   Line(TX+D.X*Radius,TY+D.Y*Radius,EndX,EndY,5,Ink);
   Line(TX+D.X*Radius,TY+D.Y*Radius,EndX,EndY,2,Tint);
   Box(EndX-50,EndY-16,100,32,Tint);
   Label(Hits==2?TEXT("2 HITS"):TEXT("1 HIT"),EndX,EndY-11,16,Ink,true);
  };
  Target(.3746f,.5814f,1,140,450);
  Target(.7505f,.6035f,1,541,460);
  Target(.558f,.5859f,2,331,532);
 }
 Box(611,107,1,457,Rim);
 Label(Won?(Gift.Bonus?TEXT("Suncrest earned"):TEXT("Moonsail down")):TEXT("Moonsail"),644,98,49,White);
 if(Won){
  Label(FString::Printf(TEXT("%.1f s    /    %d breaks    /    %s"),Gift.Seconds,Gift.Breaks,
     Gift.Bonus?TEXT("Bonus secured"):TEXT("Court cleared")),647,168,20,Ice);
  Box(644,216,563,138,Slate);
  Box(644,216,4,138,Gold);
  Label(Gift.Fresh?TEXT("NEW WEAPON"):TEXT("WEAPON ROLL"),664,231,15,Gold);
  Label(UFluxSave::Gun(Gift.Weapon).Name,664,259,28,White);
  Label(FString::Printf(TEXT("%s    /    Armory > Vault > Recent"),UFluxSave::GradeText(Gift.Grade)),
   664,307,18,Gold);
  Label(FString::Printf(TEXT("+%d XP     +%d mastery     +%d alloy     +%d sparks"),
   Gift.XP,Gift.Mastery,Gift.Alloy,Gift.Sparks),647,384,19,White);
  FString Details=FString::Printf(TEXT("%s    /    Level %d"),Gift.Promotion?TEXT("LEVEL UP"):TEXT("Operator"),F.P->Level);
  if(Gift.Bond)Details+=FString::Printf(TEXT("    /    +%d pet XP"),Gift.Bond);
  Label(Details,647,424,18,Ice);
  Label(F.SaveFail?TEXT("Save failed. Try saving again in the Armory."):TEXT("The warden and its rewards are still ahead."),647,510,19,Gold);
 }else{
  Label(Retry?TEXT("Flight ended    /    Retry with full health"):TEXT("Interrupt the windup to expose the core."),646,167,21,Ice);
  Label(TEXT("Shoot the marked wing once or the chest twice."),646,218,19,White);
  Label(TEXT("Dodge the fan, leave the storm and jump the ring."),646,251,19,Pale);
  Box(644,311,563,171,Slate);
  Box(644,311,4,171,Gold);
  Label(TEXT("VICTORY"),665,326,15,Ice);
  Label(TEXT("Epic or better     /     75 alloy     /     60 XP"),665,350,19,White);
  Label(TEXT("BONUS     /     WIN IN 25s OR BREAK 4 ATTACKS"),665,397,15,Gold);
  Label(TEXT("Legendary or better     /     125 alloy     /     100 XP"),665,424,19,White);
  Label(TEXT("Either choice keeps your warden and route."),646,511,18,Pale);
 }
 auto Button=[&](float Left,float Width,const TCHAR* S,bool Featured){
  const bool Hot=F.Pointer.Over(Left,598,Width,63);
  const auto Fill=Hot?White:Featured?Ice:Slate;
  Box(Left,598,Width,63,Fill);
  Label(S,Left+Width*.5f,616,19,(Hot||Featured)?Ink:White,true);
 };
 if(Won)Button(73,1134,TEXT("A / ENTER     Face the warden"),true);
 else{
  Button(73,553,Retry?TEXT("X / R     Retry Moonsail"):TEXT("X / R     Challenge Moonsail"),true);
  Button(654,553,TEXT("A / ENTER     Go straight to the warden"),false);
 }
}
