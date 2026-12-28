#include "Progress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRitualTest,"Flux.Wildhunt.Rituals",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)

bool FFluxRitualTest::RunTest(const FString& Parameters)
{
    auto* P=NewObject<UFluxSave>();
    P->CampaignSeed=3249;
    P->Wave=2;
    P->Normalize();
    TestTrue(TEXT("Empty collection"),P->RitualSlot==-1&&P->RitualTarget==-1&&!P->RitualOwned(3));
    TestFalse(TEXT("Trophy cannot be targeted"),P->RitualAction(3,false,false));
    TestFalse(TEXT("Practice cannot mark"),P->RitualAction(1,false,true));
    TestTrue(TEXT("Track Prism"),P->RitualAction(0,false,false));
    TestEqual(TEXT("Not a hunter"),P->RitualCredit(26,false,false),-1);
    TestEqual(TEXT("No unverified boss credit"),P->RitualCredit(7,true,false),-1);
    TestEqual(TEXT("No practice credit"),P->RitualCredit(27,false,true),-1);
    TestEqual(TEXT("Track and hunt"),P->RitualCredit(27,false,false),0);
    TestEqual(TEXT("Bonus first step"),P->RitualProgress(0),2);
    TestEqual(TEXT("No repeat"),P->RitualCredit(27,false,false),-1);
    P->RitualAction(1,false,false);
    P->RitualCredit(28,false,false);
    TestEqual(TEXT("Shared bonus"),P->RitualProgress(1),1);
    P->EliteRewardWave=P->Wave;
    TestEqual(TEXT("Already claimed"),P->RitualCredit(7,true,false),-1);
    auto RoundTrip=[](UFluxSave* Save)->UFluxSave*
    {
        TArray<uint8> Data;
        if(!UGameplayStatics::SaveGameToMemory(Save,Data))return nullptr;
        return Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
    };
    auto* Q=RoundTrip(P);
    if(!TestNotNull(TEXT("Reload"),Q))return false;
    Q->Normalize();
    TestTrue(TEXT("Hunt stamps survive"),Q->RitualTarget==1&&Q->RitualClaimed(0)&&Q->RitualBonusWave==Q->Wave);
    TestEqual(TEXT("No retry farm"),Q->RitualCredit(28,false,false),-1);
    ++Q->Wave;
    Q->EliteRewardWave=Q->Wave;
    TestEqual(TEXT("Boss fallback"),Q->RitualCredit(7,true,false),1);
    TestEqual(TEXT("No boss replay"),Q->RitualCredit(7,true,false),-1);
    Q->RitualCredit(28,false,false);
    Q->RitualCredit(27,false,false);
    Q->RitualCredit(29,false,false);
    TestTrue(TEXT("Later natural credit"),Q->RitualProgress(1)==3&&Q->RitualProgress(0)==3);
    ++Q->Wave;
    Q->RitualAction(2,false,false);
    for(int I=27;I<=29;++I)Q->RitualCredit(I,false,false);
    TestTrue(TEXT("Two completed"),Q->RitualProgress(3)==2&&Q->RitualProgress(2)==3);
    ++Q->Wave;
    Q->RitualCredit(29,false,false);
    TestTrue(TEXT("Trophy, mark cleared, no auto-equip"),Q->RitualOwned(3)&&Q->RitualTarget==-1&&Q->RitualSlot==-1);
    TestTrue(TEXT("No wasted point at cap"),Q->RitualBonusWave!=Q->Wave);
    auto* Control=NewObject<UFluxSave>();
    Control->CampaignSeed=Q->CampaignSeed;
    Control->Wave=Q->Wave;
    Control->Normalize();
    for(int I=0;I<32;++I)
        TestEqual(TEXT("Unchanged tome stream"),Q->RollTome(I%3==0),Control->RollTome(I%3==0));
    const float Damage[]={.85f,1.2f,1.f,.8f},Radius[]={1.3f,.8f,.7f,1.35f};
    for(int I=0;I<4;++I)
    {
        const auto Before=Q->Spell(I);
        TestTrue(TEXT("Equip"),Q->RitualAction(I,false,false));
        const auto After=Q->Spell(I);
        TestFalse(TEXT("Practice locked"),Q->RitualAction(I,true,true));
        TestTrue(TEXT("Only one focus"),!Q->Spell((I+1)%4).Focused);
        TestTrue(TEXT("Unequip"),Q->RitualAction(I,true,false));
        TestTrue(TEXT("Cast snapshot"),!Before.Focused&&After.Focused&&!Q->Spell(I).Focused);
        TestTrue(TEXT("Multipliers"),FMath::IsNearlyEqual(After.Damage,Before.Damage*Damage[I])&&
            FMath::IsNearlyEqual(After.Radius,Before.Radius*Radius[I]));
        TestTrue(TEXT("Cost and counts preserved"),Before.Cost==After.Cost&&Before.Cooldown==After.Cooldown&&Before.Count==After.Count);
        if(I==2)TestTrue(TEXT("Storm cadence"),FMath::IsNearlyEqual(After.Interval,Before.Interval/1.2f)&&
            FMath::IsNearlyEqual(After.Duration,After.Interval*After.Count));
    }
    Q->RitualAction(3,false,false);
    auto* R=RoundTrip(Q);
    if(!TestNotNull(TEXT("Trophy reload"),R))return false;
    R->Normalize();
    TestTrue(TEXT("Trophy persists"),R->Spell(3).Focused);
    R->Spellbooks[0].HuntSteps=-8;
    R->Spellbooks[1].HuntSteps=42;
    R->Spellbooks[1].HuntWave=R->Wave+1;
    R->RitualTarget=1;
    R->RitualBonusWave=R->Wave+1;
    R->Normalize();
    TestTrue(TEXT("Malformed collection repaired"),R->RitualSlot==-1&&R->RitualTarget==-1&&R->RitualBonusWave==0&&
        R->RitualProgress(0)==0&&R->RitualProgress(1)==4&&R->Spellbooks[1].HuntWave==0);
    return true;
}
#endif
