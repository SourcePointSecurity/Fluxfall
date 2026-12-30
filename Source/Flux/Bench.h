#pragma once
#include "CoreMinimal.h"
#include "BenchRules.h"
#include "KeepsakeRules.h"
#include "Bench.generated.h"

class UFluxSave;
struct FPartFind
{
 int Index=INDEX_NONE,Old=0,Tier=0,Salvage=0;
 int Charm=0,Previous=0,Rank=0;
 bool Tracked=false;
 bool New()const{return Index>=0&&!Old;}
 bool Higher()const{return Tier>Old;}
 bool Found()const{return Index>=0;}
};

USTRUCT()
struct FFluxBench
{
 GENERATED_BODY()
 // Only the best example needs a slot. Replacing a lower tier upgrades every
 // fitted example in this profile and never invalidates a saved design.
 UPROPERTY(SaveGame) TArray<uint8> Collection;
 UPROPERTY(SaveGame) TArray<uint8> Charms;
 int CharmsFound()const;
 int TrackedSlot()const;
 int TrackedPart()const;
 int Goal()const;
 int Need(int Slot,int Item)const;
 void ClaimCharm(FPartFind& Drop,const UFluxSave& P,int Seed,bool Due);
 UPROPERTY(SaveGame) TArray<int64> Assembled;
 UPROPERTY(SaveGame) TArray<int64> Drawings;
 UPROPERTY(SaveGame) int32 Spares=0;
 UPROPERTY(SaveGame) int32 Receipts=0;
 UPROPERTY(SaveGame) int32 Tracked=INDEX_NONE;
 UPROPERTY(SaveGame) int32 Tracker=0;
 UPROPERTY(Transient) bool Loan=false;
 bool Track(int Slot,int Item);
 int TrackLevel()const;
 void TrimTarget(bool Restart);
 void Repair(const UFluxSave& P);
 void Range();
 int Tier(int Slot,int Item) const;
 int Total()const;
 int Capacity(const UFluxSave& P,int Gun)const;
 int64 Get(int Gun) const{return Assembled.IsValidIndex(Gun)?Assembled[Gun]:0;}
 int Part(int Gun,int Slot)const{return BenchRules::Read(Get(Gun),Slot);}
 bool CanFit(const UFluxSave& P,int Gun,int64 Code)const;
 bool Fit(const UFluxSave& P,int Gun,int64 Code);
 bool Record(const UFluxSave& P,int Gun,int Page,int64 Code);
 int64 Pattern(int Gun,int Page) const;
 int Price(int Slot,int Item)const;
 bool Craft(int Level,int Slot,int Item);
 FPartFind Claim(const UFluxSave& P,int Seed,bool Major,bool Officer=false);
 BenchRules::FStats Evaluate(int64 Code)const;
 BenchRules::FStats Stats(int Gun)const{return Evaluate(Get(Gun));}
};

