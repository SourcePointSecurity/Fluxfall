#pragma once
#include "CoreMinimal.h"
#include "SigilRules.h"
class AField;
class APlayerController;
class AActor;
struct FHostile;

struct FInsignia
{
 VanguardInk::Primer Prime;
 TWeakObjectPtr<AActor> First;
 bool Open=false;
 int Row=0,School=0,Notice=0,Result=0;
 float Wait=0,Flash=0;
 FString Status,Receipt;
 void Reset();
 void Changed();
 void Credit(AField& F,int Kind,int Breaks);
 void Step(AField& F,float Dt);
 VanguardInk::Cast Paid(AField& F,int SchoolId);
 void Land(AField& F,VanguardInk::Cast& Ticket);
 VanguardInk::Mark Release(AField& F)const;
 void Contact(AField& F,FHostile& Bot,VanguardInk::Mark Fired,bool Crit,float Range,bool InHands,bool& Used);
 bool Input(AField& F,APlayerController& PC,bool Accept);
 FString Prompt(const AField& F)const;
 static const TCHAR* Role(int Kind);
};
