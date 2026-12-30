#pragma once
#include "CoreMinimal.h"
#include "BuildGuideRules.h"
#include "Pairings.h"
#include "Loadout.generated.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;

// Save only stable catalog IDs, free choices and paid-for point allocations.
// Skills are rank bytes in the order defined by FLoadoutRules. No stats,
// inventory snapshots, roll payloads or resource counters belong here.
USTRUCT()
struct FFluxPreset
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Version=0;
 UPROPERTY(SaveGame) int32 Label=0;
 UPROPERTY(SaveGame) int32 Hero=0;
 UPROPERTY(SaveGame) int32 Spec=0;
 // A pre-1.2.1 preset selects the original foundation with its current training.
 UPROPERTY(SaveGame) int32 CallingId=INDEX_NONE;
 UPROPERTY(SaveGame) int64 CallingCode=INDEX_NONE;
 UPROPERTY(SaveGame) int32 CallingFocus=INDEX_NONE;
 UPROPERTY(SaveGame) TArray<int32> Outfit;
 UPROPERTY(SaveGame) int32 Gun=0;
 UPROPERTY(SaveGame) int32 Relic=0;
 UPROPERTY(SaveGame) int32 Scion=INDEX_NONE;
 UPROPERTY(SaveGame) int32 Trait=INDEX_NONE;
 UPROPERTY(SaveGame) int32 Focus=INDEX_NONE;
 UPROPERTY(SaveGame) int32 First=0;
 UPROPERTY(SaveGame) int32 Second=1;
 UPROPERTY(SaveGame) int32 CoreA=0;
 UPROPERTY(SaveGame) int32 CoreB=0;
 // Pre-evolution presets keep the wearer's current school choices.
 UPROPERTY(SaveGame) int32 EvolveA=INDEX_NONE;
 UPROPERTY(SaveGame) int32 EvolveB=INDEX_NONE;
 UPROPERTY(SaveGame) int32 VerseA=INDEX_NONE;
 UPROPERTY(SaveGame) int32 VerseB=INDEX_NONE;
 // Absent fields in earlier v1 builds mean "retain the currently worn armor".
 // INDEX_NONE explicitly captures a new unarmored build.
 UPROPERTY(SaveGame) int32 PlateId=-2;
 UPROPERTY(SaveGame) int32 PlateStyle=0;
 // Absent in old v1 builds. Keep the target operator's current path.
 UPROPERTY(SaveGame) int32 PathCode=INDEX_NONE;
 // Older saves retain the weapon’s current fittings.
 UPROPERTY(SaveGame) int32 PrismCode=INDEX_NONE;
 // -1 leaves the target specialization unchanged on a legacy recall.
 UPROPERTY(SaveGame) int32 LensCode=INDEX_NONE;
 UPROPERTY(SaveGame) int64 BenchCode=INDEX_NONE;
 UPROPERTY(SaveGame) int32 LegacyWord=INDEX_NONE;
 UPROPERTY(SaveGame) int32 CraftWord=INDEX_NONE;
 UPROPERTY(SaveGame) int32 EdgeId=INDEX_NONE;
 UPROPERTY(SaveGame) int32 EdgeCode=INDEX_NONE;
 UPROPERTY(SaveGame) int32 EdgeRoute=INDEX_NONE;
 // A legacy preset keeps the current companion. No discovery counters are captured.
 UPROPERTY(SaveGame) int32 MoonCode=INDEX_NONE;
 // Legacy slots retain the wearer's choice. Never capture research or cooldown.
 UPROPERTY(SaveGame) int32 WakeCode=INDEX_NONE;
 // Absent in legacy slots. Collection and active combat state stay with the account.
 UPROPERTY(SaveGame) int32 LoomCode=INDEX_NONE;
 // -1 keeps the destination operator's fit in old presets. Zero explicitly
 // recalls four empty sockets. Never capture the collection, pin or timing.
 UPROPERTY(SaveGame) int32 InlayCode=INDEX_NONE;
 UPROPERTY(SaveGame) TArray<uint8> Ranks;
};

struct FLoadoutRules
{
 enum : int32 { Slots=4, Labels=12, Version=1, Talents=0, Choices=6, Base=9, Advanced=24,
                Doctrine=39, Art=44, BookA=59, BookB=68, Entries=77 };
 static const TCHAR* Name(int32 Label);
 static void Repair(UFluxSave& P);
 static bool Valid(const FFluxPreset& B);
 static FFluxPreset Capture(const UFluxSave& P,int32 Label);
 static bool Same(const FFluxPreset& A,const FFluxPreset& B);
 static UFluxSave* Preview(const UFluxSave& P,const FFluxPreset& B,FString& Reason);
 static bool Commit(UFluxSave& P,const FFluxPreset& B,FString& Reason);
 static FString Blocked(const AField& F);
 static bool Apply(AField& F,const FFluxPreset& B,FString& Reason);
};

struct FLoadoutMenu
{
 bool Active=false,Confirm=false;
 bool Guided=false,BossPlan=false,Repath=false,Armed=false;
 BuildGuide::FGesture Binding;
 bool PairMode=false;
 CrewPairings::FProposal PairOffer;
 CrewPairings::EView PairPage=CrewPairings::EView::Fit;
 TWeakObjectPtr<UFluxSave> PairOwner;
 void PairPreview(AField& F);
 void PairInput(AField& F,APlayerController& PC,bool Accept);
 void PairDraw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;
 FFluxPreset Proposed,Original;
 void Guide(AField& F);
 void GuideInput(AField& F,APlayerController& PC,bool Accept);
 void GuideDraw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const;
 void Compare(AField& F,const FFluxPreset& B);
 int32 Row=0,Tag=0,Page=0;
 FString Problem,Notice,Receipt;
 float ReceiptUntil=0;
 struct FChange {FString Group,Choice,Before,After;};
 TArray<FChange> Changes;
 int32 Pages()const{return 1+(Changes.Num()+8)/9;}
 void Reset(AField& F);
 void Open(AField& F);
 void Refresh(AField& F);
 void Input(AField& F,APlayerController& PC,bool Accept);
 void Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const;
};
