#pragma once
#include "VaultPlan.h"

namespace VaultPlan
{
// The only mobile keys are the two sentinels. Prefer their authored posts.
// The other pads lie inside the marked lane between the start and the exit.
struct FRecall
{
    static constexpr int Count=6;
    static FVector At(const FRoom& R,int Key,int Index)
    {
        switch(Index)
        {
            case 0:return R.Guard[Key&1];
            case 1:return R.Guard[1-(Key&1)];
            case 2:return FVector(490,0,0);
            case 3:return R.Exit-FVector(460,0,0);
            case 4:return FVector(970,0,0);
            default:return R.Exit-FVector(950,0,0);
        }
    }
    static bool Member(const FRoom& R,int Key,FVector Location)
    {
        for(int I=0;I<Count;++I)if(Location.Equals(At(R,Key,I),.1))return true;
        return false;
    }
};
}
