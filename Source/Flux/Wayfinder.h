#pragma once
#include "CoreMinimal.h"
#include "WayfinderRules.h"
#include "RouteNotes.h"
#include "Departures.h"
#include "Trailhead.h"
#include "CrestDesk.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;

struct FWayfinder
{
 bool Open=false;
 FRouteNotes Notes;
 FDepartures Hub;
 FTrailhead Finder;
 FCrestDesk Crests;
 RouteCompass::FCursor Focus;
 RouteCompass::FPick Tip;
 RouteCompass::FSurvey Survey;
 Rankbook::FParcel Parcel;
 int Offers[3]={-1,-1,-1};
 static RouteCompass::FSurvey Profile(const UFluxSave& P,int Find);
 bool Input(AField& F,APlayerController& PC);
 void Draw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;
private:
 friend struct FDepartures;
 friend struct FTrailhead;
 void Read(const AField& F);
 void Fence(AField& F,APlayerController& PC);
};
