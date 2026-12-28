#pragma once
#include "CoreMinimal.h"
#include "Playbill.h"
#include "Arena.h"
#include "BreadcrumbPath.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;
struct FHostile;

struct FOperaTravel
{
 Playbill::FPass Pass;
 Playbill::FPrize Paid;
 Playbill::FOffer Offer;
 int32 Pin=-1;
 bool Board=false,Travel=false,Neutral=false,Center=false,Confirm=false,ConfirmEase=false;
 bool Ready=false,Passing=false,Choosing=false,Collected=false,Leaving=false,CastGate=false;
 int32 Show=0,Risk=0,Pick=0,Wave=0,SpawnKey=0,Sent=0,Downed=0,Knots=0,Pulls=0,House=0;
 float Clock=0,Rest=0,Hold=0,Notice=0,Marker=0,Flash=0,Grace=0,PathAge=0,GateAge=0;
 FString Text;
 FVector Objective=FVector::ZeroVector;
 FBreadcrumbPath Path;

 static bool Unlocked(const UFluxSave& P);
 static int32 Checkpoint(const UFluxSave& P);
 static FString Reward(const UFluxSave& P);
 bool Active()const{return Pass.Show>=0;}
 bool Hard()const{return Active()&&Pass.Hard!=0;}
 int Venue()const{return Active()?Pass.Show:-1;}
 bool Signed(const AField& F)const;
 void Browse(AField& F,APlayerController& PC);
 bool Input(AField& F,APlayerController& PC,float Dt);
 void Bind(AField& F);
 void Start(AField& F);
 void Place(AField& F,FHostile& B);
 void Step(AField& F,float Dt);
 void Down(AField& F,const FHostile& B);
 void Channel(AField& F);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Guide(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Map(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Results(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 FString Task(const AField& F)const;
 FString Progress()const;
 FString Direction(const AField& F)const;
 static bool Pay(UFluxSave& P,const Playbill::FPass& Ticket,int Pick,Playbill::FPrize& Out);
private:
 void Note(const FString& Value,float Sec=2.f){Text=Value;Notice=Sec;}
 void Fence(AField& F,APlayerController& PC);
 void Leave(AField& F,APlayerController& PC);
 void Selection(const UFluxSave& P);
 void Abort(AField& F);
 void BeginAct(AField& F);
 void Set(AField& F);
 void WinAct(AField& F);
 void StageFoe(AField& F,int Kind,int Where);
 void Pulse(AField& F);
 void Announce(AField& F);
 void AimPoint(const AField& F);
};
