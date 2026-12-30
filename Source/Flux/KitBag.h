#pragma once

#include "CoreMinimal.h"
#include "KitBag.generated.h"

class AField;
class AFluxHUD;
class APlayerController;
class UCanvas;
class UFluxSave;

// These are references into the player's permanent collections. Recalling a
// kit never recreates an old roll, awards an item, or spends any currency.
USTRUCT()
struct FFluxGearKit
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) int32 Gun=INDEX_NONE;
    UPROPERTY(SaveGame) int32 Plate=INDEX_NONE;
    UPROPERTY(SaveGame) int32 Lining=0;
    UPROPERTY(SaveGame) int32 Edge=0;
    UPROPERTY(SaveGame) int32 Prism=0;
    UPROPERTY(SaveGame) int64 Fit=0;
    bool Empty()const{return Gun==INDEX_NONE;}
    bool Same(const FFluxGearKit& Other)const;
    static FFluxGearKit Capture(const UFluxSave& P);
    bool Available(const UFluxSave& P,FString& Why)const;
    bool Equip(UFluxSave& P,FString& Why)const;
};

USTRUCT()
struct FFluxKitBag
{
    GENERATED_BODY()
    enum : int { Slots=8 };
    UPROPERTY(SaveGame) int32 ArmorStars=0;
    UPROPERTY(SaveGame) TArray<int32> MeleeStars;
    UPROPERTY(SaveGame) TArray<FFluxGearKit> Packs;
    void Repair(const UFluxSave& P);
    bool Star(const UFluxSave& P,int Tab,int Id)const;
    bool Toggle(UFluxSave& P,int Tab,int Id);
    bool Save(const UFluxSave& P,int Slot,FString& Why);
    static const TCHAR* Role(int Index);
};

struct FKitBagMenu
{
    enum : int { Kits=0,Guns=1,Armor=2,Melee=3,Rows=8 };
    enum class EConfirm : uint8 { None,Save,Apply };
    bool Active=false,Favorites=false,StickArmed=false;
    int Tab=0,Row=0,Style=0;
    EConfirm Confirm=EConfirm::None;
    FString Notice;
    TArray<int32> Visible;
    FFluxGearKit Proposal,AtPrompt,Previous;
    TWeakObjectPtr<UFluxSave> Owner;
    struct FStats {
        float Power=0,DPS=0,Reload=0,Strike=0,WardDelay=0;
        int32 Mag=0,Block=0,Reserve=0;
    };
    FStats Current,Preview;
    FString Problem;
    void Open(AField& F,APlayerController& PC);
    void Input(AField& F,APlayerController& PC,bool Accept);
    void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas);
    void Refresh(AField& F,int Prefer=INDEX_NONE);
    void Inspect(const UFluxSave& P);
    bool Apply(AField& F,APlayerController& PC);
    int Selected()const{return Visible.IsValidIndex(Row)?Visible[Row]:INDEX_NONE;}
};
