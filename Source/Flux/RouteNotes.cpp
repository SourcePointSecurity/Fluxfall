#include "RouteNotes.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"

namespace Tandem::Display { UTexture2D* Plate(int Role); }
namespace RoutePrints
{
 struct FCard
 {
  const TCHAR* Name;
  const TCHAR* Class;
  const TCHAR* Where;
  const TCHAR* Term[3];
  const TCHAR* Guide[3][2];
  const TCHAR* Hint;
 };
 static const FCard Atlas[]={
  {TEXT("Sky Tithe"),TEXT("CARGO CARRIER"),TEXT("Standard keeps from district 3"),
   {TEXT("TETHER"),TEXT("GO FOR SPEED"),TEXT("CHALLENGE THE GUNS")},
   {{TEXT("Shoot the pearl from under 29 m."),TEXT("Release fire as the box drops.")},
    {TEXT("Shoot the blue fork. Cross two"),TEXT("gates with 6.8s for each gate.")},
    {TEXT("Shoot the guns, then both vents"),TEXT("as they glow. Dodge the pulse.")}},
   TEXT("Walk to the box or wait 10s for 12 Alloy. Win 28 for a race or 34 for a duel.")},
  {TEXT("Vesper"),TEXT("DUELIST"),TEXT("Patrols from sector 13"),
   {TEXT("TELL"),TEXT("EVADE"),TEXT("INTERRUPT")},
   {{TEXT("Both forks rise to form a narrow"),TEXT("gate in front of the mask.")},
    {TEXT("Go around the fence or jump it."),TEXT("It lasts just over 3 seconds.")},
    {TEXT("Land a crit or stun as it winds up."),TEXT("Strike when the guard drops.")}},
   TEXT("Vesper belongs to Loom. If the fence cannot fit, take cover from the bolts.")},
  {TEXT("Piledriver"),TEXT("SIEGE UNIT"),TEXT("Patrols from sector 13"),
   {TEXT("TELL"),TEXT("EVADE"),TEXT("INTERRUPT")},
   {{TEXT("Watch the heavy counterweights"),TEXT("rise above the shoulders.")},
    {TEXT("Strafe out of the wide path"),TEXT("before the pistons hit the floor.")},
    {TEXT("Aim between the anvils. A crit"),TEXT("or stun stops the windup.")}},
   TEXT("Piledriver belongs to Kilnback. Jump over the wave or sidestep its path.")},
  {TEXT("Harrier"),TEXT("INTERCEPTOR"),TEXT("Patrols from sector 13"),
   {TEXT("TELL"),TEXT("EVADE"),TEXT("INTERRUPT")},
   {{TEXT("The wings spread and the talons"),TEXT("open as it lines up its dive.")},
    {TEXT("Wait for the line to settle, then"),TEXT("move across it to the side.")},
    {TEXT("Crit or stun before it dives."),TEXT("Aim at the eye during windup.")}},
   TEXT("Harrier belongs to Zenith. A blocked dive can turn into a volley. Seek cover.")},
  {TEXT("Finch"),TEXT("SCOUT ALLY"),TEXT("Tandem at a cleared Summit"),
   {TEXT("BACKUP"),TEXT("SALT CATHEDRAL"),TEXT("CELESTIAL LOOM")},
   {{TEXT("Stuns one nearby foe for 1.1s."),TEXT("7.2s cooldown. Skips bosses.")},
    {TEXT("Stand on the marked station."),TEXT("Hold LT or RMB at the chime.")},
    {TEXT("Stand on gold. Look at both"),TEXT("allies in the order shown.")}},
   TEXT("Open Summit with X or R at the junction. Select a cleared site, then L3 or T.")},
  {TEXT("Cradle"),TEXT("ENGINEER ALLY"),TEXT("Tandem at a cleared Summit"),
   {TEXT("BACKUP"),TEXT("HOLLOW DYNAMO"),TEXT("TEAM FINISH")},
   {{TEXT("Stay within 4.7 m for shields."),TEXT("10s cooldown. Cap at 20% HP.")},
    {TEXT("Pause at blue for the cable."),TEXT("Stop on gold to dock the core.")},
    {TEXT("Make all three gold links on"),TEXT("Apex for the perfected trophy.")}},
   TEXT("Finish at your own pace after gold expires. Six team wins here guarantee Aurora.")}
 };
 static_assert(UE_ARRAY_COUNT(Atlas)==FRouteNotes::Pages);
 static UTexture2D* Image(int I)
 {
  if(I<0||I>=FRouteNotes::Pages)return nullptr;
  if(I>=4)return Tandem::Display::Plate(I-4);
  static const TCHAR* const Labels[]={TEXT("SkyTithe"),TEXT("Aether1"),TEXT("Aether2"),TEXT("Aether3")};
  static TStrongObjectPtr<UTexture2D> Portraits[4];
  static bool Loaded[4]{};
  if(!Loaded[I]){
   Loaded[I]=true;
   const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/(FString(Labels[I])+TEXT(".png"));
   if(FPaths::FileExists(Path))Portraits[I].Reset(FImageUtils::ImportFileAsTexture2D(Path));
  }
  return Portraits[I].Get();
 }
}

bool FRouteNotes::PortraitReady()const
{
 const auto* Plate=RoutePrints::Image(Page);
 return Plate&&Plate->GetSizeX()==(Page<4?512:1200)&&Plate->GetSizeY()==(Page<4?512:768);
}

void FRouteNotes::Draw(AFluxHUD& HUD,UCanvas& Canvas)const
{
 if(!Open())return;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float L=(Canvas.SizeX-1280*U)*.5f,T=(Canvas.SizeY-720*U)*.5f;
 using Color=FLinearColor;
 const Color Ink(.004f,.009f,.017f),Panel(.011f,.027f,.046f),Plate(.016f,.043f,.069f),Grid(.044f,.093f,.124f),
  Hint(.53f,.70f,.80f),White(.96f,.99f,1),Gold(1,.65f,.19f),Mint(.13f,.95f,.77f);
 const Color Tonal[]={Color(.26f,.78f,1),Color(.43f,.98f,.84f),Color(1,.50f,.155f),
    Color(.78f,.59f,1),Mint,Gold};
 const auto Hue=Tonal[Page];
 auto Box=[&](float X,float Y,float W,float H,Color K){HUD.DrawRect(K,L+X*U,T+Y*U,W*U,H*U);};
 auto Line=[&](float A,float B,float X,float Y,Color K){
  HUD.DrawLine(L+A*U,T+B*U,L+X*U,T+Y*U,K,FMath::Max(1.f,1.3f*U));
 };
 auto Label=[&](const FString& S,float X,float Y,float Size,Color K,bool Centered=false){
  FluxText(&Canvas,S,L+X*U,T+Y*U,Size*U,K,Centered);
 };
 auto Print=[&](int32 I,float X,float Y,float Width){
  if(auto* Tex=RoutePrints::Image(I)){
   const float H=Width*Tex->GetSizeY()/FMath::Max(1,Tex->GetSizeX());
   HUD.DrawTexture(Tex,L+(X-Width*.5f)*U,T+(Y-H*.5f)*U,Width*U,H*U,0,0,1,1,Color::White);
  }else Label(TEXT("?"),X,Y-14,26,Hint,true);
 };
 const auto& Card=RoutePrints::Atlas[Page];
 HUD.DrawRect(Ink,0,0,float(Canvas.SizeX),float(Canvas.SizeY));
 Label(TEXT("PVE EXPEDITION     /     ROUTE ATLAS"),44,18,16,Mint);
 Label(TEXT("Field notes"),42,38,39,White);
 Label(FString::Printf(TEXT("ENTRY    %02d    /    %02d"),Page+1,Pages),1238-98,44,18,Hue,true);
 for(int I=0;I<Pages;++I)
 {
  const bool Select=Page==I;
  const float Y=101+86.f*I;
  const auto& Other=RoutePrints::Atlas[I];
  Box(42,Y,310,80,Select?Plate:Panel);
  Box(42,Y,Select?5:1,80,Select?Hue:Grid);
  Print(I,94,Y+40,I>=4?78.f:68.f);
  Label(Other.Name,145,Y+13,23,Select?Hue:White);
  Label(Other.Class,146,Y+46,15,Hint);
 }
 Box(370,101,868,510,Panel);
 Box(370,101,868,4,Hue);
 Box(388,122,386,391,Ink);
 for(int I=0;I<10;++I)
 {
  Box(401+40.f*I,122,1,391,Panel);
  Box(388,137+40.f*I,386,1,Panel);
 }
 for(int I=0;I<40;++I)
 {
  const float Angle=.15707963f*I;
  const float A=FMath::Cos(Angle),B=FMath::Sin(Angle),D=I%10?163.f:149.f;
  Line(581+170*A,318+170*B,581+D*A,318+D*B,I%10?Grid:Hue);
 }
 Print(Page,581,318,Page>=4?376.f:354.f);
 Label(Card.Class,804,126,16,Hue);
 Label(Card.Name,802,148,35,White);
 Label(Card.Where,804,191,19,Hint);
 for(int I=0;I<3;++I)
 {
  const float Y=230+98.f*I;
  Box(804,Y,401,1,Grid);
  Label(Card.Term[I],804,Y+9,16,Hue);
  Label(Card.Guide[I][0],804,Y+33,20,White);
  Label(Card.Guide[I][1],804,Y+58,20,White);
 }
 Box(388,531,831,61,Plate);Box(388,531,3,61,Hue);
 Label(Card.Hint,408,550,19,White);
 Box(42,630,1196,1,Grid);
 Label(TEXT("Left stick / D-pad / Arrows    Browse"),44,657,19,Hint);
 Label(TEXT("RB / E    Route atlas"),620,657,19,Hue,true);
 Label(TEXT("B / Esc    Back"),1140,657,19,White,true);
}
