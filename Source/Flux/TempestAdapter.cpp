#include "Progress.h"

Tempest::FDraft UFluxSave::TempestDraft() const
{
    return {TempestSelected,TempestTier,TempestWave,TempestPaid,Sparks,TempestDuplicates,TempestLastRoll,TempestSuspended};
}

void UFluxSave::WriteTempest(const Tempest::FDraft& D)
{
    TempestSelected=D.SelectedTier;
    TempestTier=D.Tier;
    TempestWave=D.ActiveWave;
    TempestPaid=D.PaidWave;
    Sparks=D.Sparks;
    TempestDuplicates=D.DuplicateSparks;
    TempestLastRoll=D.LastRoll;
    TempestSuspended=D.Suspended;
}

void UFluxSave::NormalizeTempest()
{
    if(StormRosterWave<0 || StormRosterWave>Wave)StormRosterWave=0;
 if(CarillonRosterWave<0||CarillonRosterWave>Wave)CarillonRosterWave=0;
 if(RootwakeRosterWave<0||RootwakeRosterWave>Wave)RootwakeRosterWave=0;
    if(RouteRewardWave<0 || RouteRewardWave>Wave)RouteRewardWave=0;
    RoutesWon=FMath::Clamp(RoutesWon,RouteRewardWave?1:0,Wave);
    auto D=TempestDraft();
    Tempest::Repair(D,{Level,Wave,false},LootSerial);
    WriteTempest(D);
    for(int32 Id=0;Id<Rolls.Num();++Id)
    {
        auto& R=Rolls[Id];
        auto A=R.Alternate();
        Tempest::Repair(R.TempestGear(Owned.Contains(Id)),A);
        R.LearnedTraits=A.Learned;
        R.ActiveTrait=A.Active;
    }
}

bool UFluxSave::GrantRouteReward(bool Practice)
{
    if(Practice || !TempestCampaign || Wave<1 || Wave!=TempestWave ||
       TempestPaid>=Wave || RouteRewardWave>=Wave)return false;
    auto D=TempestDraft();
    Tempest::Grant(D,2);
    WriteTempest(D);
    RouteRewardWave=Wave;
    RoutesWon=FMath::Min(RoutesWon,MAX_int32-1)+1;
    return true;
}

int32 UFluxSave::BeginTempest(bool Practice)
{
    TempestCampaign=!Practice;
    if(Practice)return 0;
    auto D=TempestDraft();
    const int32 Tier=Tempest::Begin(D,{Level,Wave,false},LootSerial);
    WriteTempest(D);
    return Tier;
}

int32 UFluxSave::CloseTempest(bool Practice)
{
    if(Practice || !TempestCampaign || Wave<2 || TempestWave!=Wave-1)return 0;
    auto D=TempestDraft();
    const int32 Added=Tempest::Clear(D,{Level,Wave-1,false});
    WriteTempest(D);
    return Added;
}

void UFluxSave::TempestDrop(bool Unchanged)
{
    // Sector-clear and chapter rolls use the exiting sector's allowance.
    if(!TempestCampaign || (Wave!=TempestWave && Wave-1!=TempestWave))return;
    auto D=TempestDraft();
    Tempest::Duplicate(D,{Level,TempestWave,false},LootSerial,Unchanged);
    WriteTempest(D);
}

Tempest::FStatus UFluxSave::CheckTempest(int32 Id,Tempest::EAction Action,int32 Choice,bool Practice) const
{
    const auto& R=Roll(Id);
    return Tempest::Check(TempestDraft(),{Level,Wave,Practice},Action,Choice,
        R.TempestGear(Rolls.IsValidIndex(Id) && Owned.Contains(Id)),R.Alternate());
}

Tempest::FStatus UFluxSave::ApplyTempest(int32 Id,Tempest::EAction Action,int32 Choice,bool Practice)
{
    const auto& R=Roll(Id);
    auto A=R.Alternate();
    auto D=TempestDraft();
    const auto Status=Tempest::Act(D,{Level,Wave,Practice},Action,Choice,
        R.TempestGear(Rolls.IsValidIndex(Id) && Owned.Contains(Id)),A);
    if(!Status.Allowed())return Status;
    WriteTempest(D);
    if(Rolls.IsValidIndex(Id))
    {
        Rolls[Id].LearnedTraits=A.Learned;
        Rolls[Id].ActiveTrait=A.Active;
    }
    return Status;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTempestProgressTest,"Flux.Tempest.Progression",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext |
    EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FFluxTempestProgressTest::RunTest(const FString& Parameters)
{
    using Act=Tempest::EAction;
    auto* P=NewObject<UFluxSave>();
    P->Level=300;
    P->Wave=104;
    for(int32 I=0;I<P->GunCount();++I)
    {
        P->Owned.AddUnique(I);
        auto& R=P->Rolls[I];
        R.Quality=9;R.Primary=1;R.Secondary=3;R.FirstValue=R.SecondValue=26;
    }
    P->Normalize();
    TestEqual(TEXT("Default remains standard"),P->BeginTempest(false),0);
    TestFalse(TEXT("Practice cannot buy a tier"),P->ApplyTempest(-1,Act::Schedule,5,true).Allowed());
    TestTrue(TEXT("Queue fifth tier without gun selection"),P->ApplyTempest(-1,Act::Schedule,5,false).Allowed());
    TestEqual(TEXT("Restart keeps standard"),P->BeginTempest(false),0);
    TestEqual(TEXT("Cannot claim before clear"),P->CloseTempest(false),0);
    for(int32 I=0;I<9;++I)P->RollLoot(true);
    TestEqual(TEXT("Sector duplicate allowance"),P->TempestDraft().Sparks,6);
    P->Advance();
    TestEqual(TEXT("Standard has no bounty"),P->CloseTempest(false),0);
    TestEqual(TEXT("New sector activates challenge"),P->BeginTempest(false),5);
    P->Advance();
    TestEqual(TEXT("Full bounty"),P->CloseTempest(false),11);
    TestEqual(TEXT("One bounty only"),P->CloseTempest(false),0);
    TestEqual(TEXT("Advance drop used outgoing allowance"),P->TempestDraft().Sparks,18);
    P->BeginTempest(false);
    P->StormRosterWave=P->Wave;
    TestTrue(TEXT("Objective once per sector"),!P->GrantRouteReward(true) && P->GrantRouteReward(false) &&
        !P->GrantRouteReward(false) && P->RoutesWon==1 && P->TempestDraft().Sparks==20);
    const float Damage=P->Damage();
    const int32 Mag=P->Magazine();
    TestFalse(TEXT("No primary duplicate"),P->ApplyTempest(0,Act::Research,1,false).Allowed());
    TestTrue(TEXT("Unlock replacement"),P->ApplyTempest(0,Act::Research,0,false).Allowed());
    TestTrue(TEXT("Trait changes damage and replaces capacity"),P->Damage()>Damage && P->Magazine()<Mag &&
        P->Roll(0).Secondary==3 && P->AffixText(0,true).Contains(TEXT("damage")) && P->TempestDraft().Sparks==8);
    P->ApplyTempest(0,Act::LowerNow,2,false);
    P->RollLoot(false);
    TArray<uint8> Bytes;
    if(!UGameplayStatics::SaveGameToMemory(P,Bytes))return false;
    auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Restore draft"),Q))return false;
    Q->Normalize();
    TestTrue(TEXT("Start does not rearm suspended tier"),Q->BeginTempest(false)==2 &&
        Q->TempestDraft().Suspended && Q->TempestDraft().Sparks==9 && Q->TempestDraft().DuplicateSparks==1);
    TestTrue(TEXT("Persist objective and roster"),Q->StormRosterWave==Q->Wave && Q->RouteRewardWave==Q->Wave &&
        Q->RoutesWon==1 && !Q->GrantRouteReward(false));
    TestTrue(TEXT("Learned trait survives"),Q->Roll(0).EffectiveSecondary()==0 && Q->Roll(0).LearnedTraits==1);
    const float WithAlternate=Q->Damage();
    const int32 WithoutCapacity=Q->Magazine();
    TestTrue(TEXT("Free restore"),Q->ApplyTempest(0,Act::Restore,0,false).Allowed() && Q->Magazine()>WithoutCapacity &&
        Q->Damage()<WithAlternate && Q->TempestDraft().Sparks==9);
    Q->Advance();
    TestEqual(TEXT("Suspended bounty stays forfeited"),Q->CloseTempest(false),0);
    Q->BeginTempest(true);
    const int32 Before=Q->TempestDraft().Sparks;
    Q->RollLoot(true);
    TestEqual(TEXT("Practice cannot earn"),Q->TempestDraft().Sparks,Before);
    Q->BeginTempest(false);
    TestTrue(TEXT("Fresh objective eligible"),Q->GrantRouteReward(false) && Q->RoutesWon==2);
    Q->StormRosterWave=Q->RouteRewardWave=MAX_int32;Q->RoutesWon=-1;
    Q->Normalize();
    TestTrue(TEXT("Malformed objective stamps"),!Q->StormRosterWave && !Q->RouteRewardWave && !Q->RoutesWon);
    return true;
}
#endif
