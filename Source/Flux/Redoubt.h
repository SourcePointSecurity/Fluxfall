#pragma once
#include "CoreMinimal.h"
#include "RedoubtBank.h"
#include "RedoubtWave.h"
#include "WatchPace.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UFluxSave;
struct FHostile;
struct FRedoubtSite;
struct FRedoubt
{
 RedoubtBank::FPass Ticket;
 RedoubtBank::FPrize Receipt;
 RedoubtWave::FLine Plan;
 RedoubtWave::FUnit Arrival;
 TSharedPtr<FRedoubtSite> Stand;
 bool Board=false,Shop=false,Travel=false,Briefing=false,Discard=false;
 bool Neutral=false,Centered=false,Closing=false,Cashed=false,Defeat=false;
 bool Runner=false,Slipped=false;
 int Focus=-1,Area=0,Length=6,Pick=0,Quick=0,Repeat=0;
 int Core=0,Issued=0,Downed=0,Threat=0,Stops=0;
 int PaceLevel=0;
 float Since=0,Delay=0,Quiet=0,Wait=0,RepeatAt=0,Alarm=0,Hint=0;
 FString Message;
 bool Active()const{return Travel&&Ticket.Site>=0;}
 int Venue()const{return Active()?Area:-1;}
 void Clear();
 void Browse(AField& F,APlayerController& PC);
 bool Input(AField& F,APlayerController& PC,float Dt);
 void Bind(AField& F);
 void Start(AField& F);
 void Place(AField& F,FHostile& B);
 void Down(AField& F,const FHostile& B);
 bool March(AField& F,FHostile& B,float Dt);
 void Step(AField& F,float Dt);
 void Pose(AField& F,float Dt);
 void Draw(AFluxHUD& H,const AField& F,UCanvas& C)const;
 void Guide(AFluxHUD& H,const AField& F,UCanvas& C)const;
 void Map(AFluxHUD& H,const AField& F,UCanvas& C)const;
 void Results(AFluxHUD& H,const AField& F,UCanvas& C)const;
 FString Progress()const;
 FString Direction(const AField& F)const;
 FString Task()const;
 FString Brief(const AField& F)const;
 FString Title()const;
 float Ratio()const{return Core*.01f;}
 void Say(const FString& Text,float Time=2.5f){Hint=Time;Message=Text;}
#if !UE_BUILD_SHIPPING
 int Fired=0,Frozen=0,Diverted=0,Smashed=0;
 bool ArtReady()const;
 bool DelayPostsForImpactTrial(const AField& F);
#endif
private:
 bool Valid(const AField& F)const;
 void Fence(AField& F,APlayerController& PC);
 void Leave(AField& F,APlayerController& PC);
 void Resume(AField& F,APlayerController& PC);
 void Launch(AField& F,APlayerController& PC);
 void Finish(AField& F);
 void Engine(AField& F,float Dt);
};
