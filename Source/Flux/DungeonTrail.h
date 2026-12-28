#pragma once
#include "CoreMinimal.h"
#include "DungeonRoute.h"

class AField;
class APlayerController;
class AFluxHUD;
class UFluxSave;
class UCanvas;
struct FHostile;
struct FDungeonRecord;

struct FDungeonTrail
{
 using FVisit=AuroraRoute::FVisit;
 static int Wins(const UFluxSave& P,int Zone);
 static const FDungeonRecord* Checkpoint(const UFluxSave& P,int Zone);
 static void Repair(UFluxSave& P);
 static bool Available(const UFluxSave& P,int Zone);
 static bool Book(UFluxSave& P,int Zone,int Risk,FVisit& Out);
 static int Claim(UFluxSave& P,const FVisit& Ticket);
 static bool Reroute(UFluxSave& P,int Zone);
 void Bind(AField& F);
 bool Active()const{return Visit.Run>0;}
 int Venue()const{return Active()?Visit.Zone*3+Visit.Room:-1;}
 bool Final()const{return Active()&&Visit.Room==2;}
 void Start(AField& F);
 void Place(AField& F,FHostile& B)const;
 void Down(AField& F,const FHostile& B);
 void Damage(AField& F,float& Amount,bool Crit)const;
 void Die(AField& F);
 void Tick(AField& F,float Dt);
 void Pause(AField& F);
 void Browse(AField& F,APlayerController& PC,int Site);
 bool Input(AField& F,APlayerController& PC,float Dt);
 FString Title()const;
 FString Aim(const AField& F)const;
 FString Hint(const AField& F)const;
 FString Brief(const AField& F)const;
 float Progress(const AField& F)const;
 void Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const;
 void Results(AFluxHUD& Hud,const AField& F,UCanvas& C)const;
 void Guide(AFluxHUD& Hud,const AField& F,UCanvas& C)const;
 void Map(AFluxHUD& Hud,const AField& F,UCanvas& C,float A,float M,float K,float Scale)const;

 FVisit Visit;
 bool Open=false,Paid=false,Honours=false;
 bool Sight=false;
 int Row=0,Risk=0;
 AuroraRoute::FHold Hold;
 AuroraRoute::FThreshold Exit;
private:
 bool Neutral=false,Centered=false,Exited=false,Announced=false;
 int NextZone=-1,Tag=-1,Confirm=-1,Shown=-1;
 int Medal=0,NextMark=-1,Metal=0,Mastery=0,NewTrait=0;
 float Warning=0,Surge=0,Glow=0;
 FString Notice,Result;
 void Fence(AField& F,APlayerController& PC);
 bool Valid(const AField& F)const;
 bool Live(const AField& F)const;
 void Publish(AField& F);
 void Shock(AField& F);
 void Take(AField& F,FVector At);
 void Cross(AField& F);
 void Tell(const FString& Line);
};
