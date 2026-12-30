#pragma once
#include "CoreMinimal.h"
#include "LootLensRules.h"
#include "LootPrefs.generated.h"

USTRUCT()
struct FLootPrefs
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Display=FluxLootLens::Classic;
 UPROPERTY(SaveGame) int32 Reasons=FluxLootLens::Everyday;
 UPROPERTY(SaveGame) int32 Grade=FluxLootLens::FloorDefault;
 UPROPERTY(SaveGame) int32 Route=FluxLootLens::Off;
 UPROPERTY(SaveGame) int32 Credit=0;
 UPROPERTY(SaveGame) int32 Awards=0;
 UPROPERTY(SaveGame) int32 LastCredit=0;
 FluxLootLens::FPolicy Read()const{
  using namespace FluxLootLens;
  return {Fix(Display,Quiet),Fix(Reasons,All,Everyday),Fix(Grade,11,FloorDefault),Fix(Route,Two)};
 }
 bool Write(FluxLootLens::FPolicy Plan){
  if(!Plan.Sane())return false;
  Display=Plan.Mode;Reasons=Plan.Flags;Grade=Plan.Floor;Route=Plan.Study;
  return true;
 }
 void Repair(){
  Write(Read());
  Credit=FluxLootLens::Fix(Credit,FluxLootLens::Complete-1);
  Awards=FMath::Max(0,Awards);
 }
};
