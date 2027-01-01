#pragma once
#include "CoreMinimal.h"
#include "SummitRules.h"
#include "TandemParty.h"

class AField;
class APlayerController;
class AFluxHUD;
class UCanvas;
class UFluxSave;

struct FSummit
{
 static int32 Zone(const AField& F);
 static int32 Threat(const AField& F);
 static bool Settle(UFluxSave& P,const SummitRules::FOrder& Attempt,int32 Marks,SummitRules::FPrize& Receipt,int32 TeamGold=-1,int32 Diadem=-1,bool Medal=false);
 void Bind(AField& F);
 void Start(AField& F);
 void Browse(AField& F,APlayerController& PC,int Site);
 static int Suggest(const UFluxSave& P,int Site);
 bool Input(AField& F,APlayerController& PC,float Dt);
 void Abandon(AField& F);
 void Tick(AField& F,float Dt);
 void Down(AField& F,int32 Type);
 void Finish(AField& F);
 void Spell(AField& F);
 void Contact(AField& F,float Aim,float Range);
 bool Active()const{return Order.At>0;}
 int32 Support()const{return 1+SummitRules::Adds(Order.Zone,Order.Threat);}
 float Health()const{return 1.f+.01f*SummitRules::Extra(Order.Zone,Order.Threat);}
 float Progress()const{return Pair.Active()?Pair.Run.Fraction():Seals.Site>=0?Seals.Fill():float(Seals.Count())/3.f;}
 void Draw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;
 FString Title()const;
 FString Aim(const AField& F)const;
 FString Brief(const AField& F)const;
 FString Hint(const AField& F)const;
 bool Feedback(const AField& F)const;
 FVector Site(int I)const;
 FString Outcome()const;
 FString Promise()const;
 bool Open=false,Defeated=false,Paid=false;
 int HighcourtDefeat=-1;
 bool HighcourtSkill=false;
 int32 Row=0,Risk=0,Pick=-1;
 // The optional fourth challenger uses Apex combat and reward tuning.
 // Only the signed Highcourt ticket persists the chosen challenger.
 bool Rival=false;
 int32 Face()const{return Risk==2&&Rival?3:Risk;}
 void CycleFace(int32 Step){
  const int32 NewFace=(Face()+(Step<0?3:1))%4;
  Rival=NewFace==3;Risk=Rival?2:NewFace;
 }
 SummitRules::FOrder Order;
 SummitRules::FSeals Seals;
 Tandem::FParty Pair;
private:
 SummitRules::FPrize Loot;
 TArray<int32> Offers;
 int32 Index=0,Repeat=0;
 bool Neutral=false,Centered=false;
 float Delay=0,Next=0,Window=-1,Notify=0,Warn=0;
 FString Help;
 void List(const UFluxSave& P);
 bool Live(const AField& F)const;
 void Fence(AField& F,APlayerController& PC);
 void Tell(const FString& S);
};
