#pragma once
#include "CoreMinimal.h"
#include "AttireRules.h"
#include "MantleBook.h"
#define FLUX_VICTORY_MANTLES 1
#include "Attire.generated.h"

// Worn entries use FluxAttire::Wear, preserving the original bytes. Tier is one-based, with
// zero meaning uncollected. Each inventory owns its own dye and skill ranks.
USTRUCT()
struct FFluxAttire
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) TArray<uint8> Worn;
 UPROPERTY(SaveGame) TArray<uint8> Stock;
 UPROPERTY(SaveGame) TArray<uint8> Dye;
 UPROPERTY(SaveGame) TArray<uint8> Skills;
 UPROPERTY(SaveGame) TArray<int32> Earned;
 UPROPERTY(SaveGame) int32 Paid=0;
 UPROPERTY(SaveGame) int32 Mantle=0;
 UPROPERTY(SaveGame) int32 MantleMove=0;
 FluxAttire::FBenefits Current;
 void Repair(int32 Kills);
 void Range();
 bool Ready()const;
 int32 At(int32 Slot)const;
 int32 Tier(int32 Id)const;
 int32 Experience(int32 Id)const;
 int32 Paint(int32 Id)const;
 int32 Code(int32 Id)const;
 int32 Where(int32 Id)const;
 int32 Count()const;
 int32 Price(int32 Id,int32 Level)const;
 int32 Strength(int32 Id)const;
 bool Purchase(int32 Id,int32 Level,int32 Expected,int32& Alloy);
 bool Set(int32 Slot,int32 Id,int32 Color,int32 V);
 bool Apply(const TArray<int32>& Kit);
 void Export(TArray<int32>& Kit)const;
 void Update();
 FluxAttire::FBenefits Preview(int32 Slot,int32 Id,int32 V)const;
 FluxAttire::FDrop Award(int32 Seed,int32 Kills,int32 Level,bool Major);
};
