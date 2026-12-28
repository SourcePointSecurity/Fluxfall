#include "CaravanArsenal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Progress.h"
#include "PatternLaw.h"
#include "CaravanPose.h"
#include "FluxShapeData.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArsenalCollectionTest,"Flux.Caravan.Arsenal.Collection",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArsenalCollectionTest::RunTest(const FString&)
{
    using namespace CaravanLaw;
    auto* P=NewObject<UFluxSave>();
    P->CampaignSeed=757;P->JourneyId=1;P->Wave=5;P->Normalize();
    const auto Owned=P->Owned;
    const int32 Initial=P->Equipped;
    TestTrue(TEXT("Legacy profiles have no cores"),!Book(*P)&&!PatternLaw::Print(*P,Initial,Giltspike));
    TestTrue(TEXT("Existing dies remain available"),PatternLaw::Print(*P,Initial,PatternLaw::Reline));
    for(int I=0;I<9;++I)
    {
        P->Wave=5+I;P->CaravanPaid=P->Wave;
        const auto D=Grant(P->CaravanCores,P->Wave,P->CaravanPaid,2,PatternLaw::Worn(*P,Initial));
        if(!TestTrue(TEXT("New stamp"),D&&D.Rank>0&&D.Rank<=3&&Total(D.Book)==I+1))return false;
        P->CaravanCores=D.Book;
        TestTrue(TEXT("Sector replay grants nothing"),!Grant(P->CaravanCores,P->Wave,P->Wave,3,Initial));
        if(I==0)
        {
            TestTrue(TEXT("Waxwing gives Murmur first, original selection stays"),
                D.Die==Murmur&&PatternLaw::Worn(*P,Initial)==PatternLaw::Reline);
            TestTrue(TEXT("Free deliberate fit"),PatternLaw::Print(*P,Initial,Murmur));
        }
        if(I==2)TestEqual(TEXT("Different first three even on repeated species"),Discoveries(Book(*P)),3);
        if(I==4)TestEqual(TEXT("Fitted mode upgrades first"),Level(Book(*P),Murmur),3);
    }
    TestTrue(TEXT("All nine ranks persist without altering catalog or weapon"),
        P->Owned==Owned&&P->Equipped==Initial&&Total(Book(*P))==9);
    TArray<uint8> Bytes;
    if(!TestTrue(TEXT("Memory-only round trip"),UGameplayStatics::SaveGameToMemory(P,Bytes)))return false;
    auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!TestNotNull(TEXT("Copy"),Q))return false;
    Q->Normalize();
    TestTrue(TEXT("Selection and exact cursor"),PatternLaw::Worn(*Q,Initial)==Murmur&&Q->CaravanCores==P->CaravanCores);
    const auto Cash=Grant(Q->CaravanCores,16,16,2,Giltspike);
    TestTrue(TEXT("After completion"),Cash.Alloy==BonusAlloy&&!Grant(Cash.Book,16,16,3,Murmur));
    for(int N:{0,2})
    {
        Q->JourneyId=N;
        TestTrue(TEXT("Campaign and Swarm unaffected"),!PatternLaw::Worn(*Q,Initial)&&!PatternLaw::Print(*Q,Initial,4));
    }
    Q->JourneyId=1;Q->CaravanCores=-1;Q->Normalize();
    TestTrue(TEXT("Invalid ranks and cuts removed together"),Q->CaravanCores==0&&!PatternLaw::Worn(*Q,Initial));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxArsenalReleaseTest,"Flux.Caravan.Arsenal.Triggers",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxArsenalReleaseTest::RunTest(const FString&)
{
    using namespace CaravanLaw;
    FDrive S;
    S.Bind(Giltspike,3);
    bool Used=false;
    TestTrue(TEXT("No wind-up, no spike"),S.Contact(1,Used)==EHit::None&&!Used);
    for(int I=0;I<23;++I)S.Step(1.f/60,1,false,false);
    TestTrue(TEXT("Only first pellet arms"),S.Contact(1,Used)==EHit::Spike&&Used&&S.Contact(1,Used)==EHit::None);
    TestTrue(TEXT("Deferred strike only"),S.Step(.02f,0,false,false)==EAction::Shoot&&S.Step(.02f,0,false,false)==EAction::None);
    S.Bind(Murmur,3);
    for(int I=0;I<6;++I)
    {
        Used=false;S.Contact(0,Used);S.Step(.18f,0,false,false);
    }
    TestTrue(TEXT("Five stored darts, aim sends once"),
        S.Load==5&&S.Step(.02f,1,false,false)==EAction::Seek&&S.Step(.02f,1,false,false)==EAction::None);
    S.Bind(Cinderwell,1);Used=false;S.Contact(0,Used);
    for(int I=0;I<301;++I)S.Step(1.f/60,0,false,false);
    TestTrue(TEXT("Expired hit is inert"),S.Step(.02f,0,true,false)==EAction::None);
    S.Bind(Cinderwell,3);Used=false;S.Contact(0,Used);
    int Count=S.Step(.02f,0,true,false)==EAction::Ignite?1:0;
    for(int I=0;I<300;++I)if(S.Step(.02f,0,true,true)==EAction::Pulse)++Count;
    TestEqual(TEXT("Four bounded pulses"),Count,4);
    auto Quiet=CaravanPose::Pose(Giltspike,1,.83,3.4,false);
    TestTrue(TEXT("Reduced motion"),Quiet.Part[1].X==0&&Quiet.Part[2].Roll==0);
    for(const TCHAR* Stem:{TEXT("gilt_body"),TEXT("gilt_feed"),TEXT("gilt_crown"),TEXT("gilt_shot"),TEXT("gilt_break"),
        TEXT("wing_body"),TEXT("wing_upper"),TEXT("wing_lower"),TEXT("wing_dart"),TEXT("cask_body"),TEXT("cask_wheel"),
        TEXT("cask_valve"),TEXT("cask_seed"),TEXT("cask_ring"),TEXT("cask_jet")})
    {
        const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/FString::Printf(TEXT("beacon_gear_%s.tri"),Stem);
        FString Data;
        FluxShapeData::FParts Mesh;
        if(!TestTrue(Stem,FFileHelper::LoadFileToString(Data,*Path)&&FluxShapeData::Read(Data.GetCharArray().GetData(),Data.Len(),Mesh)))return false;
    }
    for(int32 I=1;I<=3;++I)
    {
        const auto Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("HuntCore%d.png"),I);
        TestTrue(TEXT("Bench render staged"),FPaths::FileExists(Path));
    }
    return true;
}
#endif
