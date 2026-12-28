#include "CaravanLoot.h"
#include "Field.h"
#include "AudioFX.h"

namespace CaravanLoot
{
    static int32 Preferred(const UFluxSave& P)
    {
        const int32 Id=P.Equipped;
        // Called from an elite's tell. Legacy patterns never steer a core
        // upgrade and do not need a family-wide study here.
        if(!P.PatternCuts.IsValidIndex(Id)||!CaravanLaw::Signature(P.PatternCuts[Id]))return 0;
        return PatternLaw::Worn(P,Id);
    }
}

const TCHAR* CaravanLoot::Preview(const AField& F,int32 Kind)
{
    if(!F.Trek.Mode(F)||F.P->ReadOnly()||F.P->CaravanPaid>=F.P->Wave)return nullptr;
    const auto& P=*F.P;
    const auto Prize=CaravanLaw::Grant(P.CaravanCores,P.Wave,P.Wave,Kind,Preferred(P));
    if(!Prize)return nullptr;
    return Prize.Alloy?TEXT("Alloy"):FWeaponPatterns::Name(Prize.Die);
}

FString CaravanLoot::Claim(AField& F,int32 Kind)
{
    if(!F.Trek.Mode(F)||F.P->ReadOnly())return {};
    auto& P=*F.P;
    const auto Prize=CaravanLaw::Grant(P.CaravanCores,P.Wave,P.CaravanPaid,Kind,Preferred(P));
    if(!Prize)return {};
    P.CaravanCores=Prize.Book;
    if(Prize.Alloy)
    {
        const int32 Before=P.Alloy;
        P.GrantAlloy(Prize.Alloy);
        return P.Alloy==Before?TEXT("Cores complete / Alloy full"):
            FString::Printf(TEXT("Cores complete / +%d alloy"),P.Alloy-Before);
    }
    const TCHAR* Name=FWeaponPatterns::Name(Prize.Die);
    FluxSoundAtGain(F.GetWorld(),Prize.Rank==1?777:778,.66f);
    return Prize.Rank==1?FString::Printf(TEXT("New %s / Forge > Patterns"),Name):
        FString::Printf(TEXT("%s / Rank %d of 3"),Name,Prize.Rank);
}
