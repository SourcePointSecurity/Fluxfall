#pragma once
#include "CoreMinimal.h"
#include "Salvage.generated.h"

class UFluxSave;
class AField;
class APlayerController;
class AHUD;
class UCanvas;

USTRUCT()
struct FSalvageBook
{
 GENERATED_BODY()

 // The saved object holds a choice of destination, never an extra unclaimed
 // reward. A successful roll writes the item and receipt together.
 UPROPERTY(SaveGame) TArray<int32> Cards;
 UPROPERTY(SaveGame) int32 Sector=0;
 UPROPERTY(SaveGame) int32 Pending=INDEX_NONE;
 UPROPERTY(SaveGame) int32 Paid=0;
 UPROPERTY(SaveGame) int32 Received=INDEX_NONE;

 bool Enabled=false,JustFilled=false;
 void Repair(const UFluxSave& P);
 void Begin(const UFluxSave& P,bool Practice);
 bool Select(const UFluxSave& P,int32 Row);
 bool OpenFor(const UFluxSave& P)const;
 void Route(const UFluxSave& P,int32 PoolSize,int32 Guaranteed,int32& Pick,bool& NewItem);
 FString Reason(const UFluxSave& P,int32 Id)const;
};

struct FSalvageScreen
{
 struct FCard
 {
  int32 Id=INDEX_NONE,Mag=0,Rank=0;
  float DPS=0,Round=0,Reload=0;
  FString FamilyName,Status,Grade,Gate,Signature;
 };
 bool Active=false,ConfirmReady=false;
 int32 Row=0;
 FCard Choices[3];
 FString Notice;
 void Open(AField& F);
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AHUD* HUD,AField& F,UCanvas* Canvas)const;
};
