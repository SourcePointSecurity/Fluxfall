#pragma once
#include "CoreMinimal.h"
#include "DepartRules.h"
#include "CompassDesk.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
struct FWayfinder;

struct FDepartureCard
{
 FString Name,State,Title,Action,Advice,Prize,Detail,Button;
 bool Locked=false,Ready=false;
};
struct FDepartures
{
 Departure::FGate Trigger;
 Departure::FCursor Nav;
 FDepartureCard Cards[Departure::Count];
 int Pick=0,PickOption=0;
 CompassDesk::FGear Gear;
 FString PartsLine,DefenseLine;
 bool Suggested(int I)const{
  return I>=0&&I<Departure::Count&&CompassDesk::FMap{Pick,PickOption}.PointsTo(I,Nav.Slot[I],Cards[I].Locked);
 }
 bool Dressing=false,Release=false;

 bool Request(const AField& F,APlayerController& PC,bool Allowed);
 void Open(FWayfinder& Atlas,AField& F,APlayerController& PC);
 void Read(const FWayfinder& Atlas,const AField& F);
 void Input(FWayfinder& Atlas,AField& F,APlayerController& PC);
 bool Wardrobe(FWayfinder& Atlas,AField& F,APlayerController& PC);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
};
