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
 bool Silver(const UFluxSave& P,int32 Id);
 bool OpenFor(const UFluxSave& P)const;
 void Route(const UFluxSave& P,int32 PoolSize,int32 Guaranteed,int32& Pick,bool& NewItem);
 FString Reason(const UFluxSave& P,int32 Id)const;
};

namespace FluxRequestUI
{
 const TCHAR* Family(int32 Model);
 FString Technique(int32 Id);
}

// The catalog is a transient view. A confirmed hunt uses the existing
// pending request, so there is only one roll, receipt and sector stamp.
struct FSalvageFinder
{
 enum ETab:int32 { Missing,Unseen,Affinity,Later,Gear,TabCount };
 static constexpr int32 Rows=8;
 struct FFamily {
  int32 Total=0,Have=0;
  TArray<int32> Items;
 };
 TArray<FFamily> Families;
 TArray<int32> List;
 TWeakObjectPtr<UFluxSave> Owner;
 int32 Totals[TabCount]{};
 int32 Tab=0,FamilyRow=0,ItemRow=0,Selection=INDEX_NONE,Proposed=INDEX_NONE,Prior=INDEX_NONE;
 int32 Sector=0,Represented=0;
 bool Open=false,Right=false,Neutral=false,Pad=false,StickReady=false;
 FString Gate;
 void Start(UFluxSave& P,int32 View=INDEX_NONE,int32 At=INDEX_NONE);
 void Step(const UFluxSave& P,int32 Amount,bool Page=false);
 void Refresh(const UFluxSave& P);
 int32 Family()const{return List.IsValidIndex(FamilyRow)?List[FamilyRow]:INDEX_NONE;}
 int32 Count()const{return Families.IsValidIndex(Family())?Families[Family()].Items.Num():0;}
 bool Ready(const UFluxSave& P)const;
 void Draw(AHUD* HUD,const AField& F,UCanvas* Canvas)const;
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
 FSalvageFinder Finder;
 FString Notice;
 void Open(AField& F);
 void Search(AField& F,APlayerController& PC,bool Accept);
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AHUD* HUD,AField& F,UCanvas* Canvas)const;
};
