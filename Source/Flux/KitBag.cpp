#include "KitBag.h"
#include "Progress.h"
#include "PrismRules.h"
#include "BenchRules.h"

namespace KitBagRules
{
static bool Owned(const UFluxSave& P,int Tab,int Index)
{
    switch(Tab){
        case FKitBagMenu::Guns:
            return Index>=0&&Index<UFluxSave::GunCount()&&P.Rolls.IsValidIndex(Index)&&P.Owned.Contains(Index);
        case FKitBagMenu::Armor:
            return UndertowPlate::Valid(Index)&&P.PlateRank(Index)>0;
        case FKitBagMenu::Melee:
            return P.Edges.Owned(Index);
    }
    return false;
}

static bool Structural(const FFluxGearKit& K)
{
    // Preserve structurally sound plans with temporarily unavailable parts.
    // A player can inspect such a plan and earn the missing item.
    return K.Gun>=0&&K.Gun<UFluxSave::GunCount()&&
        UndertowPlate::CanFit(K.Plate,K.Lining,UndertowPlate::Cap)&&
        EdgeLaw::Valid(K.Edge)&&K.Prism>=0&&K.Prism<=24&&BenchRules::Shape(K.Fit);
}
}

bool FFluxGearKit::Same(const FFluxGearKit& Other)const
{
    return Gun==Other.Gun&&Plate==Other.Plate&&Lining==Other.Lining&&
        Edge==Other.Edge&&Prism==Other.Prism&&Fit==Other.Fit;
}

FFluxGearKit FFluxGearKit::Capture(const UFluxSave& P)
{
    FFluxGearKit Out;
    Out.Gun=P.Equipped;Out.Plate=P.Plate;Out.Lining=P.Lining;
    Out.Edge=P.Edges.Worn();
    if(Out.Gun>=0&&Out.Gun<P.GunCount()){
        Out.Prism=P.PrismKit(Out.Gun);Out.Fit=P.Bench.Get(Out.Gun);
    }
    return Out;
}

bool FFluxGearKit::Available(const UFluxSave& P,FString& Why)const
{
    Why.Reset();
    auto Deny=[&](const TCHAR* Text){Why=Text;return false;};
    if(Empty())return Deny(TEXT("Empty kit. Save your current gear here."));
    if(!KitBagRules::Structural(*this))return Deny(TEXT("Invalid kit. Save a fresh selection here."));
    if(!KitBagRules::Owned(P,FKitBagMenu::Guns,Gun))
        return Deny(TEXT("Collect this weapon before equipping the kit."));
    if(!P.Edges.Owned(Edge))return Deny(TEXT("Collect the missing melee weapon first."));
    if(!UndertowPlate::CanFit(Plate,Lining,Plate==INDEX_NONE?0:P.PlateRank(Plate)))
        return Deny(TEXT("Earn the armor and its lining first."));
    if(!P.PrismKits.IsValidIndex(Gun)||!::Prism::Available(P.PrismMask,Prism))
        return Deny(TEXT("A Prismforge fitting is missing."));
    if(!P.Bench.CanFit(P,Gun,Fit))return Deny(TEXT("A Gunsmith part is unavailable for this weapon."));
    return true;
}

bool FFluxGearKit::Equip(UFluxSave& P,FString& Why)const
{
    if(!Available(P,Why))return false;
    // Complete every fallible operation before committing any part of the fit.
    // Copy only the parts ledger. All other inventory records stay in place.
    if(P.Bench.Get(Gun)!=Fit){
        auto Proposed=P.Bench;
        if(!Proposed.Fit(P,Gun,Fit)){
            Why=TEXT("Gunsmith could not fit those parts. Reopen the kit.");
            return false;
        }
        P.Bench=MoveTemp(Proposed);
    }
    P.Equipped=Gun;P.Plate=Plate;P.Lining=Lining;P.Edges.Equipped=Edge;
    P.PrismKits[Gun].Kit=Prism;
    return true;
}

void FFluxKitBag::Repair(const UFluxSave& P)
{
    static_assert(UndertowPlate::Count<31);
    ArmorStars&=(1<<UndertowPlate::Count)-1;
    for(int I=0;I<UndertowPlate::Count;++I)
        if(!P.PlateStock.IsValidIndex(I)||!P.PlateStock[I])ArmorStars&=~(1<<I);
    TArray<int32> Kept;
    for(int Id:MeleeStars)if(P.Edges.Owned(Id))Kept.AddUnique(Id);
    MeleeStars=MoveTemp(Kept);
    Packs.SetNum(Slots);
    for(auto& K:Packs)if(!KitBagRules::Structural(K))K=FFluxGearKit{};
}

bool FFluxKitBag::Star(const UFluxSave& P,int Tab,int Id)const
{
    if(Tab==FKitBagMenu::Guns)return P.Rolls.IsValidIndex(Id)&&P.Rolls[Id].Favorite;
    if(Tab==FKitBagMenu::Armor)return UndertowPlate::Valid(Id)&&(ArmorStars&(1<<Id))!=0;
    return Tab==FKitBagMenu::Melee&&EdgeLaw::Valid(Id)&&MeleeStars.Contains(Id);
}

bool FFluxKitBag::Toggle(UFluxSave& P,int Tab,int Id)
{
    if(!KitBagRules::Owned(P,Tab,Id))return false;
    if(Tab==FKitBagMenu::Guns)P.Rolls[Id].Favorite=!P.Rolls[Id].Favorite;
    else if(Tab==FKitBagMenu::Armor)ArmorStars^=1<<Id;
    else if(MeleeStars.Remove(Id)==0)MeleeStars.Add(Id);
    return true;
}

bool FFluxKitBag::Save(const UFluxSave& P,int Slot,FString& Why)
{
    if(Slot<0||Slot>=Slots){Why=TEXT("Select a kit slot first.");return false;}
    const auto Gear=FFluxGearKit::Capture(P);
    if(!Gear.Available(P,Why))return false;
    Packs.SetNum(Slots);
    Packs[Slot]=Gear;
    return true;
}

const TCHAR* FFluxKitBag::Role(int Index)
{
    static const TCHAR* const Names[]={TEXT("Warden"),TEXT("Horde"),TEXT("Keep"),TEXT("Marksman"),
        TEXT("Close range"),TEXT("Storm"),TEXT("Support"),TEXT("Wildcard")};
    static_assert(UE_ARRAY_COUNT(Names)==Slots);
    return Index>=0&&Index<Slots?Names[Index]:TEXT("Kit");
}
