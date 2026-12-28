#pragma once
#include "CoreMinimal.h"
#include "EstuaryBook.h"
#include "Arena.h"
#include "BreadcrumbPath.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UFluxSave;
struct FHostile;

struct FEstuaryTravel
{
 EstuaryBook::FTicket Ticket;
 EstuaryBook::FAward Last;
 bool Visiting=false,Boosted=false,Request=false,Board=false,Neutral=false,Centered=false;
 bool Guardian=false,Chest=false,Returning=false,Cargo=false,Hit=false;
 int32 Select=0,Area=-1,Offer[3]={-1,-1,-1},Done=0,Slot=0,Count=0,Defeated=0,Signal=0;
 float Charge=0,Notice=0,Pressure=0,Gust=0,Combo=0,Quiet=0,Rest=0;
 FString NoticeText,TargetText;
 FBreadcrumbPath Path;
 FVector Destination=FVector::ZeroVector;
 void Route(const AField& F);
 bool Active()const{return Visiting;}
 bool Hard()const{return Visiting&&Boosted;}
 bool Legal(const AField& F)const;
 void Browse(AField& F,APlayerController& PC);
 bool Input(AField& F,APlayerController& PC,float Dt);
 void Bind(AField& F);
 void Start(AField& F);
 void Place(AField& F,FHostile& B);
 void Down(AField& F,const FHostile& B);
 void Step(AField& F,float Dt);
 void Channel(AField& F);
 void Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Guide(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Map(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 void Results(AFluxHUD& HUD,const AField& F,UCanvas& C)const;
 FString Task()const;
 FString Progress()const;
 FString Direction(const AField& F)const;
 int Track(const AField& F)const;
 static bool Pay(UFluxSave& P,const EstuaryBook::FTicket& Attempt,EstuaryBook::FAward& Out);
private:
 void Note(const FString& Text,float Sec=2.f){NoticeText=Text;Notice=Sec;}
 void Fence(AField& F,APlayerController& PC);
 void Leave(AField& F,APlayerController& PC);
 void Empty(AField& F);
 void SignalWorld(AField& F);
 void Escort(AField& F);
 void Escalate(AField& F);
 void Complete(AField& F);
 void Tip(AField& F);
 void Offers(const UFluxSave& P);
};
