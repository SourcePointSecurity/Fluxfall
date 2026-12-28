#pragma once
#include "CoreMinimal.h"
#include "RedoubtMotion.h"

namespace RedoubtArt
{
inline const TCHAR* Key(int Family,int Part)
{
    static const TCHAR* const Names[6][RedoubtMotion::Capacity]={
        {TEXT("watchrig_plant"), TEXT("watchrig_rotor"), TEXT("watchrig_governor"), TEXT("watchrig_seed"), TEXT("watchrig_leaf"), TEXT("watchrig_leaf"), TEXT("watchrig_leaf"), TEXT("watchrig_dial")},
        {TEXT("watchrig_pad"), TEXT("watchrig_pintle"), TEXT("watchrig_mount"), TEXT("watchrig_carriage"), TEXT("watchrig_bore"), TEXT("watchrig_drum"), TEXT("watchrig_drum"), TEXT("watchrig_rail"), TEXT("watchrig_rail"), TEXT("watchrig_finder")},
        {TEXT("watchrig_pad"), TEXT("watchrig_tower"), TEXT("watchrig_flux"), TEXT("watchrig_prism"), TEXT("watchrig_fork"), TEXT("watchrig_fork"), TEXT("watchrig_cage"), TEXT("watchrig_horn"), TEXT("watchrig_horn"), TEXT("watchrig_horn")},
        {TEXT("watchrig_pad"), TEXT("watchrig_spool"), TEXT("watchrig_ruff"), TEXT("watchrig_mask"), TEXT("watchrig_fan"), TEXT("watchrig_fan"), TEXT("watchrig_halo"), TEXT("watchrig_vane"), TEXT("watchrig_vane")},
        {TEXT("watchrig_station"), TEXT("watchrig_compass"), TEXT("watchrig_guide"), TEXT("watchrig_switch"), TEXT("watchrig_switch")},
        {TEXT("watchrig_case"), TEXT("watchrig_hood"), TEXT("watchrig_catch"), TEXT("watchrig_catch"), TEXT("watchrig_tray"), TEXT("watchrig_prize")}
    };
    return Names[Family][Part];
}
inline bool Supported(const FString& Name)
{
    for(int K=0;K<6;++K)
        for(int J=0;J<RedoubtMotion::Count(K);++J)
            if(Name.Equals(Key(K,J),ESearchCase::CaseSensitive))return true;
    return false;
}
}
