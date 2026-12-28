#pragma once
#include "CoreMinimal.h"
class AField;
class APlayerController;
class UFluxSave;

struct FCompanionMenu
{
 bool Open=false;
 int Row=0,Gift=0,Flash=0,Waiting=0;
 float Left=0;
 FString Notice;
 bool Input(AField& F,APlayerController& PC,bool Accept);
 void Credit(AField& F,int Enemy,bool FirstBoss,FVector Where);
 void Step(AField& F,float Dt);
 static const TCHAR* FormName(int Form);
 static const TCHAR* GiftName(int Form,int Gift);
 static FString Lock(const UFluxSave& P,int Form,int Gift);
};
