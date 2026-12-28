#pragma once
#include "CoreMinimal.h"
#include "SignalRiddle.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UFluxSave;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
struct FHostile;

// At a junction, LB in Route Atlas opens the signal. No expedition room or
// district receipt is spent. Returning home keeps the current completed floor.
struct FLightkeeper
{
 BeaconBook::FTicket Ticket;
 BeaconBook::FReceipt Reward;
 SignalRiddle::FReceiver Puzzle;
 bool Arrived=false;
 bool Reading=false,Neutral=false,Centered=false,Travel=false,Won=false,Unbound=false;
 int32 Selection=0,Grade=0,Confirm=0;
 int32 Launched=0,Sent=0,Secured=0,FloorHits=0,LastSound=-1;
 float Delay=0,Notice=0,Pause=0,Trace=0,Hint=0;
 float Rest[3]{};
 FString Message;
 TWeakObjectPtr<UProceduralMeshComponent> Targets[3];
 TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[3];

 bool Active()const{return Ticket.Frame>=0;}
 bool Hard()const{return Ticket.Risk!=0;}
 bool Signed(const AField& F)const;
 void Browse(AField& F,APlayerController& PC);
 bool Input(AField& F,APlayerController& PC,float Dt);
 void Bind(AField& F);
 void Start(AField& F);
 void Place(AField& F,FHostile& B);
 void Down(AField& F,const FHostile& B);
 void Channel(AField& F);
 void Step(AField& F,float Dt);
 void Clock(float Dt);
 void Technique(AField& F,int32 Gun,const FVector& Point);
 void Clear();
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Guide(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Map(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Results(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 FString Task()const;
 FString Progress()const;
 FString Direction(const AField& F)const;
 static bool Pay(UFluxSave& P,const BeaconBook::FTicket& Attempt,BeaconBook::FReceipt& Out);

private:
 bool Scribe(AField& F);
 void MessageFor(const FString& Text,float Sec=2.f){Message=Text;Notice=Sec;}
 void Fence(AField& F,APlayerController& PC);
 void Leave(AField& F,APlayerController& PC);
 void Set(AField& F,bool Reload);
 void Show(AField& F,float Dt);
 void Error(AField& F);
};
