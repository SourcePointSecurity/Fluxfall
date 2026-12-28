#pragma once
#include "CoreMinimal.h"
#include "KeeperPose.h"

namespace BellKeeper
{
inline const TCHAR* const Art[]={
 TEXT("keeper_hull"),TEXT("keeper_sun"),TEXT("keeper_weight"),TEXT("keeper_weight"),
 TEXT("keeper_shutter_l"),TEXT("keeper_shutter_r"),TEXT("keeper_toll"),TEXT("keeper_toll"),
 TEXT("keeper_halo"),TEXT("keeper_boot"),TEXT("keeper_piston"),TEXT("keeper_stay"),
 TEXT("keeper_boot"),TEXT("keeper_piston"),TEXT("keeper_stay"),TEXT("keeper_epaulette"),TEXT("keeper_epaulette"),
 TEXT("keeper_davit"),TEXT("keeper_davit"),TEXT("keeper_chain"),TEXT("keeper_chain"),
 TEXT("keeper_helm"),TEXT("keeper_beard"),TEXT("keeper_equator"),TEXT("keeper_crown"),
 TEXT("keeper_mantle"),TEXT("keeper_mantle"),TEXT("keeper_ecliptic"),TEXT("keeper_plinth")
};
static_assert(UE_ARRAY_COUNT(Art)==Parts);
inline bool Supported(const FString& Name)
{
 for(const TCHAR* Entry:Art)if(Name.Equals(Entry,ESearchCase::CaseSensitive))return true;
 return false;
}
}
