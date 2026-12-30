#include "Crownfall.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace Crownfall
{
FLinearColor Tint(unsigned RGB){
 return FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
}
FString Preview(const UFluxSave& P,int Route){
 const int Z=Offer(P,Route);
 if(!Valid(Z))return {};
 return FString::Printf(TEXT("%s   /   %s   /   %d of 5"),
  ANSI_TO_TCHAR(Names[Z]),ANSI_TO_TCHAR(Lords[Kind(Z)]),Rank(P.Astral.Stars,Z));
}
FString FRun::Hint(const AField& F)const
{
 if(!Active()||Defeated||F.Dead||F.Clear||!F.P)return {};
 const int G=Score.Selected();
 const auto RingName=[&](int Pick){
  return FString(ANSI_TO_TCHAR(FluxAttire::BandNames[Ring(Zone,Pick)-FluxAttire::FirstRing]));
 };
 if(F.Chart){
  if(Gate(G))return FString::Printf(TEXT("%s   /   %s ring   /   %d of 5"),ANSI_TO_TCHAR(Names[Zone]),*RingName(G),Grade);
  return FString::Printf(TEXT("%s   /   %s   /   %d of 5"),ANSI_TO_TCHAR(Names[Zone]),ANSI_TO_TCHAR(Lords[Kind(Zone)]),Grade);
 }
 if(Score.Open()){
  int Closest=-1;
  double Best=440.*440.;
  for(int I=0;I<Stations;++I){
   const auto Gap=FVector::DistSquared2D(Site[I],F.GetActorLocation());
   if(Gap<Best){Best=Gap;Closest=I;}
  }
  if(Gate(Closest))return FString::Printf(TEXT("%s  /  %s ring"),ANSI_TO_TCHAR(StationsByName[Closest]),*RingName(Closest));
  if(F.Age<ViewUntil)return Score.Act==1?TEXT("Gate open   /   Switch freely"):TEXT("Ring gates   /   RIGHT or M");
 }
 if(Score.Live)return FString::Printf(TEXT("%s    /    %d of 2"),ANSI_TO_TCHAR(Lords[Kind(Zone)]),Score.Act+1);
 if(F.Age<ViewUntil&&Gate(G)){
  if(G==Salvo)return FString::Printf(TEXT("Ammo  /  +%d%% crit damage"),8+Grade);
  if(G==Arc)return TEXT("Mana  /  Cast for class CD");
  return FString::Printf(TEXT("Heal  /  +%d%% melee"),16+2*Grade);
 }
 return {};
}
FString FRun::Danger(bool Electric)const
{
 const TCHAR* Element=Electric?TEXT("THUNDER"):TEXT("FIRE");
 if(!Active()||!Score.Live||!EscapeReady)return Element;
 return FString::Printf(TEXT("%s   %s"),Element,ANSI_TO_TCHAR(Attacks[Zone][Score.Act]));
}
const TCHAR* FRun::Direction(const AField& F,const TCHAR* Fallback)const
{
 // The lane is chosen only after a standing capsule sweep. Once the
 // player leaves the center rely on the real circles and SAFE indicator.
 if(!EscapeReady||!Score.Live||FVector::DistSquared2D(F.GetActorLocation(),Origin)>78.*78.)return Fallback;
 const double Delta=FMath::FindDeltaAngleDegrees(F.GetControlRotation().Yaw,Escape.Rotation().Yaw);
 constexpr const TCHAR* Compass[]={TEXT("FORWARD"),TEXT("FRONT RIGHT"),TEXT("RIGHT"),TEXT("BACK RIGHT"),
   TEXT("BACK"),TEXT("BACK LEFT"),TEXT("LEFT"),TEXT("FRONT LEFT")};
 const int I=FMath::RoundToInt(Delta/45.);
 return FMath::Abs(Delta-I*45.)>13.?Fallback:Compass[(I+8)%8];
}
void FRun::Legend(AFluxHUD& Hud,const AField& F,UCanvas& Canvas,float X,float Y,float Zoom)const
{
 if(!Active()||!F.Chart||F.Dead||Defeated||F.Anomaly||Zoom<=0.f)return;
 auto Box=[&](float L,float T,float W,float H,FLinearColor C){Hud.DrawRect(C,L*Zoom,T*Zoom,W*Zoom,H*Zoom);};
 const FLinearColor Ink(.006f,.013f,.027f),Pale(.77f,.86f,.94f),Dim(.46f,.61f,.67f);
 const FString Label=Score.Open()?TEXT("Stand for 0.3s"):Score.Act<2?TEXT("Next on break"):TEXT("Ring locked");
 FluxText(&Canvas,Label,(X-514)*Zoom,(Y-49)*Zoom,15*Zoom,Pale);
 const float K=548.f/(FluxWorldHalf*2.f);
 constexpr const TCHAR* Key[Stations]={TEXT("S"),TEXT("A"),TEXT("L")};
 for(int G=0;G<Stations;++G){
  const float MX=X+220+float(Site[G].Y)*K,MY=Y-float(Site[G].X)*K;
  const bool Set=Score.Selected()==G;
  const auto Ink1=Set||Score.Open()?Tint(Beacon[G]):Dim;
  const FString Name=FString::Printf(TEXT("%s  %s"),Key[G],ANSI_TO_TCHAR(StationsByName[G]));
  FluxText(&Canvas,Name,(X-377+98.f*G)*Zoom,(Y-49)*Zoom,15*Zoom,Ink1);
  Box(MX-9,MY-9,18,18,Ink);
  Box(MX-8,MY-8,16,16,Ink1);
  if(!Set)Box(MX-6,MY-6,12,12,Ink);
  FluxText(&Canvas,FString(Key[G]),MX*Zoom,(MY-8)*Zoom,14*Zoom,Set?Ink:Ink1,true);
 }
}
}
