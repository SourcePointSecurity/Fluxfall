#include "Progress.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArcanumTest,"Flux.Arcanum.Progression",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxArcanumTest::RunTest(const FString& Parameters)
{
    // A missing spell section emulates a profile created before Arcanum. No disk slots.
    auto* P=NewObject<UFluxSave>();
    P->CampaignSeed=9595;
    P->Hero=7;
    P->HeroRanks[45]=2;
    P->Owned.Add(127);
    P->Equip(127);
    P->AwardMastery(1980);
    P->Learn(45);
    P->Rolls[127].Quality=7;
    P->Spellbooks.Reset();
    P->EquippedSpells.Reset();
    P->Normalize();
    TestTrue(TEXT("Prior profile preserved"),P->Hero==7 && P->HeroRanks[45]==2 && P->Equipped==127 &&
        P->Rarity(127)==7 && P->GunLevel(127)==12 && P->Rank(45)==1);
    TestTrue(TEXT("Starter spell slots"),P->SpellSlot(0)==0 && P->SpellSlot(1)==1);
    TestTrue(TEXT("Swap existing slot"),P->EquipSpell(0,1) && P->SpellSlot(1)==0 && P->SpellSlot(0)==1);
    TestTrue(TEXT("Replace, then swap"),P->EquipSpell(0,3) && P->EquipSpell(1,2) &&
        P->EquipSpell(0,2) && P->SpellSlot(0)==2 && P->SpellSlot(1)==3);
    TestTrue(TEXT("Reject invalid slots and no-op"),!P->EquipSpell(2,1) && !P->EquipSpell(0,UFluxSave::SchoolCount) &&
        !P->EquipSpell(0,2) && P->SpellSlot(-1)==INDEX_NONE);
    TestTrue(TEXT("Invalid school, node and catalyst handled"),!P->SpellLearn(-1,1) &&
        !P->SpellLearn(0,9) && !P->SpellLearn(0,59) && !P->SpellLearn(0,69) &&
        !P->SpellRefund(UFluxSave::SchoolCount,0) && !P->SpellReset(UFluxSave::SchoolCount) && !P->CatalystOwned(0,31) &&
        !P->CycleCatalyst(-1) && P->Spell(UFluxSave::SchoolCount).Count==0);
    TSet<FString> Unique;
    constexpr int32 Targets[]={4,1,7,1,1,2,3,2},Full[]={8,3,11,3,1,4,5,4};
    constexpr float Cost[]={22,30,36,38,32,36,34,32},Base[]={72,130,29,50,94,58,95,138};
    for(int32 School=0;School<UFluxSave::SchoolCount;++School)
    {
        P->Spec=0;
        const auto Plain=P->Spell(School);
        TestTrue(TEXT("Fresh school defaults"),P->SpellMK(School)==1 && P->SpellPoints(School)==1 &&
            P->SpellProgress(School)==0 && P->SpellNeed(School)==40 && Plain.Cost==Cost[School] &&
            Plain.Count==Targets[School] && Plain.Damage==Base[School] && !P->CycleCatalyst(School));
        P->Spec=2;
        const auto Arc=P->Spell(School);
        TestTrue(TEXT("Arcanist affinity independent of Nova"),FMath::IsNearlyEqual(Arc.Cooldown,Plain.Cooldown*.8f) &&
            FMath::IsNearlyEqual(Arc.Cost,Plain.Cost*.85f));
        P->Spec=0;
        TestTrue(TEXT("First point, shared page indexing"),P->SpellLearn(School,60) &&
            P->SpellRank(School,0)==1 && !P->SpellLearn(School,1) && P->Spell(School).Damage>Plain.Damage);
        P->AwardSpellXP(School,-20);
        for(int32 Mk=1;Mk<12;++Mk)
        {
            P->AwardSpellXP(School,(Mk+1)*20-1);
            TestTrue(TEXT("XP one short"),P->SpellMK(School)==Mk && P->SpellProgress(School)==P->SpellNeed(School)-1);
            P->AwardSpellXP(School,1);
            TestTrue(TEXT("Exact mastery boundary"),P->SpellMK(School)==Mk+1 && P->SpellProgress(School)==0 &&
                P->SpellPoints(School)==Mk);
        }
        TestTrue(TEXT("Mastery unaffected by reset"),P->SpellReset(School) && P->SpellPoints(School)==12 &&
            !P->SpellReset(School) && P->SpellMK(School)==12);
        for(int32 I=0;I<9;++I)
        {
            Unique.Add(FString(P->SpellNode(School,I).Name));
            TestTrue(TEXT("Ranks by row"),P->SpellMax(60+I)==3-I/3);
        }
        for(int32 Col=0;Col<3;++Col)
        {
            P->SpellReset(School);
            TestFalse(TEXT("Cannot skip linked root"),P->SpellLearn(School,3+Col));
            for(int32 I=0;I<3;++I) P->SpellLearn(School,I);
            for(int32 I=3;I<6;++I) P->SpellLearn(School,I);
            TestFalse(TEXT("Six prior points insufficient"),P->SpellLearn(School,6+Col));
            P->SpellLearn(School,4);
            TestTrue(TEXT("One capstone per school"),P->SpellLearn(School,6+Col) &&
                !P->SpellLearn(School,6+(Col+1)%3) && P->SpellPoints(School)==4);
            const auto Effect=P->Spell(School);
            TestTrue(TEXT("Correct active effect"),Effect.Echo==(School<4&&Col==0) && Effect.Execute==(School<4&&Col==1) &&
                Effect.Mode==(School>=4&&Col<2?Col+1:0) &&
                Effect.Leech==(Col==2) && Effect.Count==Full[School] && Effect.Cooldown>0 &&
                Effect.Cost>0 && Effect.Radius>0 && Effect.Damage>0 && Effect.Interval>0 && Effect.Duration>0);
            if (School==1) TestTrue(TEXT("Fireball restores HP"),Effect.Heal>0);
            if (School==2) TestTrue(TEXT("Ice armor shields"),Effect.Shield>0);
            TestTrue(TEXT("Root refund removes dependencies"),P->SpellRefund(School,Col) &&
                P->SpellRank(School,3+Col)==0 && !P->SpellRank(School,6+Col) && P->SpellPoints(School)>4);
        }
        P->SpellReset(School);
        P->SpellLearn(School,School%3);
        TestEqual(TEXT("School budgets independent"),P->SpellPoints(0),11);
    }
    TestEqual(TEXT("Distinct spell nodes"),Unique.Num(),72);
    P->Hero=6;P->Spec=1;
    TestTrue(TEXT("Cross-hero persistence"),P->SpellRank(3,60)==1 && P->SpellRank(1,61)==1);
    auto* Reference=NewObject<UFluxSave>();
    auto* Books=NewObject<UFluxSave>();
    Reference->CampaignSeed=Books->CampaignSeed=4137;
    for(int32 I=1;I<=4*UFluxSave::SchoolCount;++I)
    {
        const FString Notice=Books->RollTome(true);
        const int32 School=Books->LastTomeSchool;
        if (!TestTrue(TEXT("Elite guarantee"),!Notice.IsEmpty() && School>=0 && School<UFluxSave::SchoolCount)) return false;
        if (I==1) TestTrue(TEXT("First award is rare with fitted catalyst"),Books->LastTomeGrade==1 &&
            Books->TomeRank(School)==1 && Books->Catalyst(School)>0);
        if (I%4==0) TestEqual(TEXT("Fourth elite always legendary"),Books->LastTomeGrade,3);
    }
    TestEqual(TEXT("No change to gun drop sequence"),Books->RollLoot(false),Reference->RollLoot(false));
    for (int32 I=0;I<UFluxSave::SchoolCount;++I) TestTrue(TEXT("Eight unique legendary tomes"),Books->TomeGrade(I)==3 &&
        Books->CatalystOwned(I,4));
    int32 Gap=0;
    for(int32 I=0;I<500;++I)
    {
        ++Gap;
        const FString Notice=P->RollTome(false);
        if (!TestTrue(TEXT("Bounded dry streak"),Gap<=20)) return false;
        if (!I) TestTrue(TEXT("First ordinary drop"),P->LastTomeGrade==1 && !Notice.IsEmpty());
        if (Notice.IsEmpty())
        {
            if (!TestTrue(TEXT("No stale item visual"),P->LastTomeGrade==0 && P->LastTomeSchool==INDEX_NONE)) return false;
        }
        else Gap=0;
    }
    for(int32 I=0;I<512;++I) P->RollTome(true);
    for(int32 School=0;School<UFluxSave::SchoolCount;++School)
    {
        for(int32 Id=0;Id<5;++Id)
            if (!TestTrue(TEXT("Collected catalyst retained"),P->CatalystOwned(School,Id))) return false;
        for(int32 I=0;I<5 && P->Catalyst(School)!=0;++I) P->CycleCatalyst(School);
        const auto Neutral=P->Spell(School);
        TestTrue(TEXT("Emberglass trade"),P->CycleCatalyst(School) && P->Spell(School).Damage>Neutral.Damage &&
            P->Spell(School).Cost>Neutral.Cost);
        TestTrue(TEXT("Wellspring trade"),P->CycleCatalyst(School) && P->Spell(School).Cost<Neutral.Cost &&
            P->Spell(School).Damage<Neutral.Damage);
        TestTrue(TEXT("Clockwork trade"),P->CycleCatalyst(School) && P->Spell(School).Cooldown<Neutral.Cooldown &&
            P->Spell(School).Radius<Neutral.Radius);
        TestTrue(TEXT("Starshard defense"),P->CycleCatalyst(School) && P->Spell(School).Shield>Neutral.Shield &&
            P->Spell(School).Radius>Neutral.Radius && P->Spell(School).Damage>Neutral.Damage);
    }
    const int32 EliteCount=P->EliteCycle;
    P->RollTome(true);
    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Isolated spell save"),UGameplayStatics::SaveGameToMemory(P,Bytes))) return false;
    auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestNotNull(TEXT("Reload spell profile"),Copy)) return false;
    Copy->Normalize();
    TestTrue(TEXT("Loadout and pity counters retained"),Copy->EquippedSpells==P->EquippedSpells &&
        Copy->EliteCycle==(EliteCount+1)%4 && Copy->TomeSerial==P->TomeSerial && Copy->LastTomeSchool==INDEX_NONE);
    for(int32 I=0;I<UFluxSave::SchoolCount;++I) TestTrue(TEXT("School round trip"),Copy->Spellbooks[I].Ranks==P->Spellbooks[I].Ranks &&
        Copy->SpellMK(I)==P->SpellMK(I) && Copy->Catalyst(I)==4 && Copy->TomeGrade(I)==3 &&
        Copy->TomeRank(I)==P->TomeRank(I));
    for(int32 I=0;I<40;++I) TestEqual(TEXT("Deterministic tome stream"),Copy->RollTome(I%5==0),P->RollTome(I%5==0));
    Copy->AwardSpellXP(0,MAX_int32);Copy->AwardSpellXP(0,MAX_int32);
    TestTrue(TEXT("Saturating XP with capped budget"),Copy->Spellbooks[0].Experience==MAX_int32 &&
        Copy->SpellProgress(0)>=0 && Copy->SpellProgress(0)<Copy->SpellNeed(0) && Copy->SpellPoints(0)==11);
    Copy->EquippedSpells={3,3};Copy->Spellbooks[1].Ranks.Init(255,50);
    Copy->Spellbooks[2].ActiveCatalyst=999;Copy->Spellbooks[3].Experience=-1;
    Copy->Normalize();
    TestTrue(TEXT("Repair malformed save"),Copy->SpellSlot(1)!=3 && Copy->SpellPoints(1)>=0 &&
        Copy->Catalyst(2)==0 && Copy->SpellMK(3)==1);
    return true;
}
#endif
