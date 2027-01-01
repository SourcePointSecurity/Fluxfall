#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "LootUI.h"
#include "Finish.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxBreaklineLootTest,"Flux.BreaklineLoot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxBreaklineLootTest::RunTest(const FString& Parameters)
{
    auto* Restored=NewObject<UFluxSave>();
    Restored->Wave=40;
    Restored->LastRewardedBossWave=16;
    Restored->EliteRewardWave=39;
    Restored->Normalize();
    TestEqual(TEXT("Newer district claim survives migration"),Restored->EliteRewardWave,39);
    Restored->EliteRewardWave=0;
    Restored->Normalize();
    TestEqual(TEXT("Legacy warden stamp imported"),Restored->EliteRewardWave,16);
    Restored->EliteRewardWave=MAX_int32;
    Restored->Normalize();
    TestEqual(TEXT("Invalid future stamp cannot block an unclaimed sector"),Restored->EliteRewardWave,16);
    auto* P=NewObject<UFluxSave>();
    if (!TestEqual(TEXT("Permanent catalog"),P->GunCount(),1400)) return false;
    TestEqual(TEXT("Including unfiltered view"),LootGroupCount(),173);
    TestTrue(TEXT("Old gun and style preserved"),FString(P->Gun(127).Name)==TEXT("Terminus") &&
        FString(Enamel::Model(21))==TEXT("cyclone") && !*P->WeaponBehavior(127));
    const TCHAR* Models[]={TEXT("bullpup"),TEXT("breach"),TEXT("ion"),TEXT("harpoon")};
    const int32 Arts[]={0,1,0,2};
    for(int32 Id=128;Id<152;++Id)
    {
        const auto& G=P->Gun(Id);
        const int32 Family=(Id-128)%4;
        const float Sustained=G.Power*G.Mag/(G.Interval*G.Mag+G.Reload);
        if (!TestTrue(TEXT("Playable cadence, raised unlock, behavior and correct model"),
            G.Model==22+Family && FString(Enamel::Model(G.Model))==Models[Family] && *P->WeaponBehavior(Id) &&
            G.Pellets==1 && G.Spread>0 && G.Interval>.04f && G.Reload>0 && Sustained>140 && Sustained<570 &&
            P->ArtFamily(Id)==Arts[Family] && (Id<132?G.Unlock==2*(1+Family):G.Unlock>P->Gun(Id-4).Unlock)))
            return false;
    }

    // Ordinary finds should satisfy the same family check, even on a high-level migrated profile.
    P->Level=300;
    P->Owned.Add(144);
    TestEqual(TEXT("Skip bullpup if any bullpup owned"),P->RollLoot(true),129);
    TestEqual(TEXT("Next unknown family"),P->RollLoot(true),130);
    for(int32 Id=2;Id<151;++Id) P->Owned.AddUnique(Id);
    for(int32 Id=152;Id<P->GunCount();++Id) P->Owned.AddUnique(Id);
    TestEqual(TEXT("Last missing weapon guaranteed"),P->RollLoot(true),151);
    TestTrue(TEXT("Top-end rarity floor"),P->Rarity(151)>=7);
    for(int32 F=0;F<4;++F)
    {
        for(int32 Sort=0;Sort<5;++Sort)
        {
            int32 Cursor=MoveLoot(P,0,Sort,F+7,0);
            const int32 First=Cursor;
            TSet<int32> Seen;
            for(int32 N=0;N<6;++N)
            {
                if(!TestTrue(TEXT("Filtered index is owned"),P->Owned.IsValidIndex(Cursor))) return false;
                const int32 Id=P->Owned[Cursor];
                Seen.Add(Id);
                TestEqual(TEXT("Family filter"),P->Gun(Id).Model,F+22);
                Cursor=MoveLoot(P,Cursor,Sort,F+7,1);
            }
            TestTrue(TEXT("Each family appears exactly once before wrap"),Seen.Num()==6 && Cursor==First);
        }
    }
    P=NewObject<UFluxSave>();
    for(int32 Id=128;Id<132;++Id)
    {
        P->Level=P->Gun(Id).Unlock-1;
        const int32 Early=P->RollLoot(true);
        TestTrue(TEXT("Elite does not bypass level gate"),P->Gun(Early).Unlock<=P->Level && Early!=Id);
        ++P->Level;
        TestEqual(TEXT("First elite at level threshold"),P->RollLoot(true),Id);
        TestTrue(TEXT("At least Rare"),P->Rarity(Id)>=2);
    }

    // Use unrolled copies for isolated trigger checks. Ammo counts rounds after firing.
    P=NewObject<UFluxSave>();
    auto Hit=[&](int32 Id,int32 Spent,float Range,bool Stun=false)
    {
        P->Owned.AddUnique(Id);
        P->Equip(Id);
        return P->HitBonus(false,false,Stun,.5f,0,Range,P->Magazine()-Spent);
    };
    TestTrue(TEXT("Third round only"),Hit(128,3,900)>Hit(128,2,900) && Hit(128,3,900)>Hit(128,4,900));
    TestTrue(TEXT("Range window inclusive"),Hit(129,1,600)>Hit(129,1,599) && Hit(129,1,1500)>Hit(129,1,1501));
    TestTrue(TEXT("Last third of a 62 cell magazine"),Hit(130,42,1000)>Hit(130,41,1000));
    TestTrue(TEXT("Harpoon requires both stun and distance"),Hit(131,1,999,true)>Hit(131,1,999) &&
        Hit(131,1,999,true)>Hit(131,1,1000,true));
    P->AwardMastery(180);
    const float Both=Hit(131,1,999,true);
    P->Rolls[131].Tuning=3;
    TestTrue(TEXT("Linked tuning"),FMath::IsNearlyEqual(Hit(131,1,999,true),Both+.18f));

    // Serialize the exact old array lengths and exercise recovery from in-memory bytes.
    P=NewObject<UFluxSave>();
    P->GunXP.SetNum(128);P->Rolls.SetNum(128);P->Skins.SetNum(128);P->WeaponRanks.SetNum(128*15);
    P->Owned.Add(127);P->Equip(127);P->AwardMastery(1980);
    P->Rolls[127].Quality=7;P->Skins[127]=2;
    P->AwardSpellXP(3,200);P->EquipSpell(1,3);
    if(!TestTrue(TEXT("Legacy art learned"),P->Learn(45))) return false;
    TArray<uint8> Bytes;
    if(!TestTrue(TEXT("Encode old lengths"),UGameplayStatics::SaveGameToMemory(P,Bytes))) return false;
    auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Decode old lengths"),Q)) return false;
    Q->Normalize();
    if(!TestTrue(TEXT("Parallel arrays grow"),Q->GunXP.Num()==1400 && Q->Rolls.Num()==1400 &&
        Q->Skins.Num()==1400 && Q->WeaponRanks.Num()==1400*15)) return false;
    TestTrue(TEXT("No legacy progress lost"),Q->Equipped==127 && Q->GunXP[127]==1980 && Q->Rank(45)==1 &&
        Q->Rarity(127)==7 && Q->Skins[127]==2 && Q->SpellSlot(1)==3 && Q->SpellMK(3)==P->SpellMK(3));
    TestTrue(TEXT("No unearned rewards"),Q->Owned.Num()==3 && !Q->GunXP[151] && !Q->ArtRank(151,0) &&
        Q->Rarity(151)==0 && !Q->Skins[151] && !Q->DistrictWave && !Q->BeaconWave && !Q->BeaconCount);
    Q->Wave=9;Q->DistrictWave=9;Q->BeaconWave=9;Q->BeaconCount=2;
    Q->Owned.Add(151);Q->Equip(151);Q->AwardMastery(1980);Q->Learn(45);
    Bytes.Reset();
    if(!TestTrue(TEXT("Encode updated save"),UGameplayStatics::SaveGameToMemory(Q,Bytes))) return false;
    auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Decode updated save"),Copy)) return false;
    Copy->Normalize();
    TestTrue(TEXT("Both generations persist"),Copy->Equipped==151 && Copy->Rank(45)==1 &&
        Copy->ArtRank(127,0)==1 && Copy->DistrictWave==9 && Copy->BeaconWave==9 && Copy->BeaconCount==2);
    return true;
}
#endif
