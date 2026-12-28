// Private tail of RailArt.cpp. One missed read at most, using the same
// validated loaders, resident byte budgets and LOD keys as actor binding.
#include "DistrictWarm.h"
#include "RayvoltMotion.h"
#include "FurnacebackDrive.h"

namespace DistrictWarm
{
namespace Kiln
{
struct FPart {const TCHAR* Name; int Main,Aux;};
#include "FurnacebackParts.inl"
}
bool NextHunt(int Kind,int& Cursor)
{
    if(Kind<1||Kind>2)return false;
    const int N=Kind==1?int(UE_ARRAY_COUNT(Kiln::Castings)):int(RayvoltMotion::Count);
    while(Cursor<2*N)
    {
        const int Slot=Cursor++;
        FString Name;
        if(Kind==1)Name=Kiln::Castings[Slot/2].Name;
        else Name=FString(TEXT("rayvolt_"))+UTF8_TO_TCHAR(RayvoltMotion::Parts[Slot/2].Name);
        if(Slot&1)Name+=TEXT("_lo");
        bool Cold=false;
        ThunderMetal::Works::Parts<false>(Name,&Cold);
        if(Cold)return true;
    }
    return false;
}
bool NextEscort(int Kind,int& Cursor)
{
    if(Kind<1||Kind>3)return false;
    const int N=CaravanDrive::Parts(Kind);
    while(Cursor<2*N)
    {
        const int Slot=Cursor++,J=Slot/2;
        const int K=CaravanVisual::Cache::Rows[Kind-1][Slot&1][J];
        auto& Data=CaravanVisual::PieceAt(K);
        if(Data.Tried)continue;
        const bool Lit=J==2||J==CaravanDrive::Emitter(Kind,0)||J==CaravanDrive::Emitter(Kind,1);
        if(!Data.Build(CaravanVisual::Cache::Manifest[K],Lit,Kind))
        {
            // A transient precache miss must not poison the live load.
            Data=CaravanVisual::Cache::FPiece{};
        }
        return true;
    }
    return false;
}
}
