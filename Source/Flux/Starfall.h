#pragma once
#include "CoreMinimal.h"
#include "CrewRules.h"

class AField;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;
class AFluxHUD;
class UCanvas;

namespace FluxStar
{
 // Return the earliest segment parameter inside a sphere. A chord through
 // the complete volume in one frame must still intercept the projectile.
 inline double Entry(FVector Start,FVector End,FVector Center,double Radius)
 {
  if(!(Radius>0))return -1.;
  const auto Offset=Start-Center,Delta=End-Start;
  const double C=Offset.SizeSquared()-Radius*Radius;
  if(C<=0.)return 0.;
  const double A=Delta.SizeSquared(),B=Offset|Delta,D=B*B-A*C;
  if(A<1.e-12||B>=0.||D<0.)return -1.;
  const double U=C/(-B+FMath::Sqrt(D));
  return U>=0.&&U<=1.?U:-1.;
 }
 struct FGlass
 {
  TWeakObjectPtr<UStaticMeshComponent> Shell;
  TWeakObjectPtr<UMaterialInstanceDynamic> Surface;
  void Spawn(AField& F,bool Flat,FVector Origin);
  void Pose(FVector Point,float Radius,float Clock,float Hit,float Stored);
  void Clear();
 };
 struct FMark
 {
  FGlass Compass;
  TWeakObjectPtr<AActor> Actor;
  int32 Delivered=0;
  float Due=0;
  bool Hidden=false;
 };
}

struct FConstellation
{
 Crew::FCast Kit;
 FluxStar::FGlass Veil;
 TArray<FluxStar::FMark> Marks;
 TWeakObjectPtr<UProceduralMeshComponent> Body,Orbit;
 FVector Anchor=FVector::ZeroVector,Link=FVector::ZeroVector;
 float Elapsed=0,NextSound=0,Light=0;
 int32 Charges=0,Used=0,Hits=0,Missed=0,Pulses=0,Level=0;
 bool Returning=false,Chained=false;
 bool Active()const{return Kit.Hero==Crew::Lyra||Kit.Hero==Crew::Beryl;}
 bool Painting()const{return Kit.Hero==Crew::Lyra;}
 void Clear(AField& F,bool ResetCounts=true);
 bool CanPlace(AField& F);
 void Begin(AField& F);
 void Paint(AField& F,const FHostile& Bot);
 void Update(AField& F,float Dt);
 void Release(AField& F);
 bool Catch(AField& F,FVector Start,FVector End,bool Terminates);
 FString Status()const;
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const;
private:
 void Cull(const AField& F);
 void Volley(AField& F,float Dt);
 void Barricade(AField& F);
};
#if !UE_BUILD_SHIPPING
void FluxStarfallTest(AField& F,float Prior);
#endif

