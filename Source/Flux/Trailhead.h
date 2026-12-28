#pragma once
#include "CoreMinimal.h"
#include "TrailheadRules.h"

struct FWayfinder;
class AField;
class AFluxHUD;
class APlayerController;
class UFluxSave;
class UCanvas;

struct FTrailhead
{
 struct FCard
 {
  FString Name,Activity,Task,Prize,Detail;
 };
 Departure::FGate Gate;
 Trailhead::FCursor Cursor;
 Trailhead::FList List;
 TArray<FCard> Details;
 TWeakObjectPtr<UFluxSave> Owner;
 int32 Seed=0,Sector=0;
 bool Open=false,Waiting=false,Return=true;
 FString Target,Quote,Options;

 static bool Available(const AField& F);
 static Trailhead::FList Inspect(const FWayfinder& Atlas,const UFluxSave& P,Trailhead::FStops& T);
 bool Restore(FWayfinder& Atlas,AField& F,APlayerController& PC);
 bool Input(FWayfinder& Atlas,AField& F,APlayerController& PC);
 void Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const;
private:
 bool Current(const AField& F)const;
 void Build(const FWayfinder& Atlas,const AField& F);
 void Close(FWayfinder& Atlas,AField& F,APlayerController& PC);
 void Visit(FWayfinder& Atlas,AField& F,APlayerController& PC);
};
