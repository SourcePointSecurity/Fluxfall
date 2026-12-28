#pragma once
#include "CoreMinimal.h"
#include "PassageBook.h"
#include "Arena.h"
#include "BreadcrumbPath.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;
struct FHostile;

struct FPassageTravel
{
 PassageBook::FTicket Ticket;
 PassageBook::FPrize Paid;
 bool Board=false,Travel=false,Neutral=false,Center=false,Choosing=false,Confirm=false;
 bool Passing=false,Found=false,Pin=false,Ready=false,Collected=false,Leaving=false,CastGate=false;
 int32 Area=0,Cut=-1,Focus=-1,Gun=-1,Done=0,Mask=0,SpawnKey=0,Sent=0,Dropped=0,Pulls=0;
 int32 TriggerCount=0,Thrown=0,Stops=0;
 float Notice=0,Clock=0,Hold=0,Grace=0,Marker=0,Rest=0,PathAge=0,Flash=0;
 FString Text;
 FVector Objective=FVector::ZeroVector;
 FBreadcrumbPath Path;

 static const TCHAR* Name(int32 Region);
 static const TCHAR* Guardian(int32 Region);
 static FString Part(int32 Id);
 static FString Timer(int32 Millis);
 static bool Pay(UFluxSave& P,const PassageBook::FTicket& Ticket,PassageBook::FPrize& Out);
 bool Active()const{return Ticket.Room>0;}
 bool Heroic()const{return Active()&&(Found||Ticket.Hero==1);}
 int32 Destination()const{return Active()?PassageBook::Kind(Ticket.Venue):-1;}
 int32 Venue()const{return Active()?Ticket.Venue:-1;}
 bool Signed(const AField& F)const;
 int32 Elapsed()const;
 float Ratio()const;
 void Browse(AField& F,APlayerController& PC);
 bool Input(AField& F,APlayerController& PC,float Dt);
 void Bind(AField& F);
 void Start(AField& F);
 void Place(AField& F,FHostile& B);
 void Step(AField& F,float Dt);
 void Down(AField& F,const FHostile& B);
 void Channel(AField& F);
 void Fail(AField& F);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Guide(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Map(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Results(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 FString Task(const AField& F)const;
 FString Progress()const;
 FString Direction(const AField& F)const;
 FString Brief(const AField& F)const;
private:
 void Note(const FString& Value,float Sec=2.f){Text=Value;Notice=Sec;}
 void Fence(AField& F,APlayerController& PC);
 void Leave(AField& F,APlayerController& PC);
 void Selection(const UFluxSave& P);
 void Abort(AField& F);
 void Begin(AField& F);
 void Set(AField& F);
 void Win(AField& F);
 void StageFoe(AField& F,int Kind,int Where);
 void Pulse(AField& F);
 void Announce(AField& F);
 void AimPoint(const AField& F);
};
