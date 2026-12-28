#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "LootUI.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

struct FTempestTestAccess
{
    static UFluxSave* Copy(UFluxSave* P)
    {
        TArray<uint8> Data;
        if(!UGameplayStatics::SaveGameToMemory(P,Data))return nullptr;
        UFluxSave* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
        if(Q)Q->Normalize();
        return Q;
    }
    static void ShrinkLegacy(UFluxSave* P)
    {
        P->Rolls.SetNum(128);P->GunXP.SetNum(128);
        P->Skins.SetNum(128);P->WeaponRanks.SetNum(128*15);
    }
    static UFluxSave* Setup(bool Maxed=false)
    {
        auto* P=NewObject<UFluxSave>();
        P->Level=300;P->Wave=103;P->CampaignSeed=21843;
        for(int32 I=0;I<P->GunCount();++I)
        {
            P->Owned.AddUnique(I);
            auto& R=P->Rolls[I];
            R.Quality=Maxed?9:7;R.Primary=1;R.Secondary=3;R.FirstValue=R.SecondValue=Maxed?26:22;
        }
        P->BeginTempest(false);
        return P;
    }
    static void Wallet(UFluxSave* P,int32 Value){P->Sparks=Value;}
    static int32 Arts(const UFluxSave* P){return P->WeaponRanks.Num();}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTempestMigration,"Flux.Tempest.LegacyAndArrays",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)
bool FFluxTempestMigration::RunTest(const FString& Parameters)
{
    auto* P=NewObject<UFluxSave>();
    P->Owned.Add(127);P->Equip(127);P->AwardMastery(1980);P->Learn(45);
    P->EquipSpell(0,3);P->EquipSpell(1,2);P->AwardSpellXP(3,840);
    P->Rolls[127].Quality=7;P->Rolls[127].Favorite=true;P->Skins[127]=2;
    FTempestTestAccess::ShrinkLegacy(P);
    auto* Q=FTempestTestAccess::Copy(P);
    if(!TestNotNull(TEXT("Legacy lengths decode"),Q))return false;
    const int32 N=Q->GunCount();
    if(!TestTrue(TEXT("Parallel arrays repaired"),Q->Rolls.Num()==N && Q->Skins.Num()==N &&
        Q->GunXP.Num()==N && FTempestTestAccess::Arts(Q)==N*15))return false;
    TestTrue(TEXT("Old inventory, abilities and spell slots survive"),Q->Equipped==127 &&
        Q->Rank(45)==1 && Q->GunXP[127]==1980 && Q->Skins[127]==2 && Q->Roll(127).Favorite &&
        Q->SpellSlot(0)==3 && Q->SpellSlot(1)==2 && Q->SpellMK(3)==P->SpellMK(3));
    TestTrue(TEXT("No free rewards"),Q->BeginTempest(false)==0 && !Q->TempestDraft().Sparks &&
        Q->Roll(N-1).ActiveTrait==-1 && !Q->Roll(N-1).LearnedTraits);
    Q->Rolls[127].ActiveTrait=42;Q->Rolls[127].LearnedTraits=-1;
    Q->Rolls[N-1].ActiveTrait=2;Q->Rolls[N-1].LearnedTraits=255;
    auto* Restored=FTempestTestAccess::Copy(Q);
    if(!TestNotNull(TEXT("Damaged inventory decodes"),Restored))return false;
    TestTrue(TEXT("Invalid and unowned slots reset"),Restored->Roll(127).ActiveTrait==-1 &&
        !Restored->Roll(127).LearnedTraits && Restored->Roll(N-1).ActiveTrait==-1 && !Restored->Roll(N-1).LearnedTraits);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTempestClaims,"Flux.Tempest.ClaimBoundaries",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)
bool FFluxTempestClaims::RunTest(const FString& Parameters)
{
    using E=Tempest::EAction;
    UFluxSave* P=FTempestTestAccess::Setup(true);
    if(!TestTrue(TEXT("Can schedule"),P->ApplyTempest(-1,E::Schedule,5,false).Allowed()))return false;
    P->RollLoot(false);P->RollLoot(true);
    auto* Q=FTempestTestAccess::Copy(P);
    if(!TestNotNull(TEXT("Mid-sector reload"),Q))return false;
    TestTrue(TEXT("No same-sector raise"),Q->BeginTempest(false)==0 && Q->TempestDraft().Sparks==2 &&
        Q->TempestDraft().SelectedTier==5 && !Q->ApplyTempest(0,E::LowerNow,5,false).Allowed());
    for(int32 I=0;I<30;++I)Q->RollLoot(I%2==0);
    TestTrue(TEXT("Cap survives reload"),Q->TempestDraft().Sparks==6 && Q->TempestDraft().DuplicateSparks==6);
    Q->Advance();Q->CloseTempest(false);
    TestTrue(TEXT("Tier activated, objective claim"),Q->BeginTempest(false)==5 &&
        Q->GrantRouteReward(false) && !Q->GrantRouteReward(false) && Q->TempestDraft().Sparks==8);
    TestTrue(TEXT("Lowering shows penalty"),Q->CheckTempest(-1,E::LowerNow,2,false).Forfeits &&
        Q->ApplyTempest(-1,E::LowerNow,2,false).Allowed() && Q->ApplyTempest(-1,E::Schedule,5,false).Allowed());
    auto* R=FTempestTestAccess::Copy(Q);
    if(!TestNotNull(TEXT("Reload after lowering"),R))return false;
    TestTrue(TEXT("Locked lower tier and route"),R->BeginTempest(false)==2 && R->TempestDraft().Suspended &&
        !R->GrantRouteReward(false) && R->RoutesWon==1);
    R->Advance();
    TestTrue(TEXT("No bounty after lowering"),R->CloseTempest(false)==0 && R->BeginTempest(false)==5);
    R->Advance();
    TestTrue(TEXT("Next full bounty pays once"),R->CloseTempest(false)==11 && R->CloseTempest(false)==0);
    auto* S=FTempestTestAccess::Copy(R);
    if(!TestNotNull(TEXT("Closed profile reload"),S))return false;
    TestEqual(TEXT("No duplicate after load"),S->CloseTempest(false),0);
    const int32 Money=S->TempestDraft().Sparks;
    S->BeginTempest(true);
    S->RollLoot(false);
    TestTrue(TEXT("Practice isolated"),!S->GrantRouteReward(true) && !S->ApplyTempest(0,E::Research,0,true).Allowed() &&
        !S->ApplyTempest(-1,E::Schedule,0,true).Allowed() && S->TempestDraft().Sparks==Money);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTempestAffixPreview,"Flux.Tempest.ResearchAndArmory",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)
bool FFluxTempestAffixPreview::RunTest(const FString& Parameters)
{
    using E=Tempest::EAction;
    using Why=Tempest::EReason;
    auto* P=FTempestTestAccess::Setup();
    FTempestTestAccess::Wallet(P,72);
    const int32 Id=151;
    const int32 Index=P->Owned.IndexOfByKey(Id);
    const int32 OldMag=P->MagazineFor(Id);
    const float Base=P->DamageFor(Id),Active=P->Damage(),DPS=P->DPSFor(Id);
    const FString Original=P->AffixText(Id,true);
    TestTrue(TEXT("No conflicting, duplicate or unknown gun"),P->CheckTempest(Id,E::Research,1,false).Why==Why::Primary &&
        P->CheckTempest(Id,E::Research,3,false).Why==Why::Original &&
        !P->ApplyTempest(-1,E::Research,0,false).Allowed() && P->TempestDraft().Sparks==72);
    auto Preview=P->CheckTempest(Id,E::Research,0,false);
    TestTrue(TEXT("Signed values match current roll"),Preview.CurrentAmount==374 && Preview.ProposedAmount==220 &&
        Preview.Allowed() && Preview.Cost==12 && Preview.Current==3 && Preview.Proposed==0);
    if(!TestTrue(TEXT("Buy on unequipped gun"),P->ApplyTempest(Id,E::Research,0,false).Allowed()))return false;
    // Affix and rarity both add to the weapon's base power. A +22% line is
    // +22 percentage points on top of quality VII, not 22% of the total.
    const float QualityBonus=.032f*7;
    const float Expected=Base*(1.f+QualityBonus+.22f)/(1.f+QualityBonus);
    TestTrue(TEXT("Replacing capacity removes its magazine bonus"),P->MagazineFor(Id)<OldMag);
    TestTrue(TEXT("Damage added once to base"),FMath::IsNearlyEqual(P->DamageFor(Id)/Expected,1.f,.0001f));
    TestTrue(TEXT("Sustained DPS includes magazine trade"),P->DPSFor(Id)>DPS);
    TestTrue(TEXT("Trait displayed on the correct weapon"),P->AffixText(Id,true).Contains(TEXT("+22% damage")) &&
        P->Damage()==Active && P->Equipped==0);
    TestTrue(TEXT("No repeated expense"),P->ApplyTempest(Id,E::Research,0,false).Why==Why::Known &&
        P->TempestDraft().Sparks==60);
    for(int32 T:{2,4,5,6,7})TestTrue(TEXT("Learn distinct trait"),P->ApplyTempest(Id,E::Research,T,false).Allowed());
    auto* Q=FTempestTestAccess::Copy(P);
    if(!TestNotNull(TEXT("Load learned slots"),Q))return false;
    TestTrue(TEXT("All choices retained, original unchanged"),Q->Roll(Id).LearnedTraits==245 &&
        Q->Roll(Id).Secondary==3 && Q->Roll(Id).EffectiveSecondary()==7 && !Q->TempestDraft().Sparks);
    for(int32 Sort=0;Sort<5;++Sort)
        TestEqual(TEXT("Harpoon filter retains owned index"),MoveLoot(Q,Index,Sort,10,0),Index);
    TestTrue(TEXT("Restore for free"),Q->ApplyTempest(Id,E::Restore,0,false).Allowed() &&
        Q->MagazineFor(Id)==OldMag && Q->AffixText(Id,true)==Original && Q->DamageFor(Id)==Base);
    TestTrue(TEXT("Free switch"),Q->ApplyTempest(Id,E::Equip,6,false).Allowed() &&
        Q->AffixText(Id,true).Contains(TEXT("+44% vs bosses")) && !Q->TempestDraft().Sparks);
    return true;
}
#endif
