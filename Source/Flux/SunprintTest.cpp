#if WITH_DEV_AUTOMATION_TESTS
#include "SunprintRules.h"
#include "Hero.h"
#include "Loadout.h"
#include "PathRules.h"
#include "AfterimageRig.h"
#include "FluxShapeData.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSunprintDriveTest,"Flux.Sunprint.Casts",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSunprintDriveTest::RunTest(const FString&)
{
    using SunprintLaw::FGauge;
    for(int Mode=0;Mode<=2;++Mode)
    {
        const int Picks[3]={0,0,Mode};
        auto Lens=Crew::Snapshot(Crew::Suri,nullptr,Picks,9);
        Lens.Stamp=3;
        const auto Turbine=Crew::Snapshot(Crew::Kest,nullptr,Picks,9);
        FGauge G;
        G.Start(Lens);
        TestFalse(TEXT("Pre-cast shots cannot charge"),G.Commit(Lens,1,2,3));
        TestTrue(TEXT("Clear primary"),G.Commit(Lens,1,3,3));
        G.Advance(Lens,1,0);
        TestFalse(TEXT("A later pellet cannot spend the same trigger"),G.Commit(Lens,1,3,4));
        for(int32 I=0;I<UFluxSave::SchoolCount;++I)TestTrue(TEXT("Spell feeds lens"),G.Feed(Lens,I));
        TestEqual(TEXT("Reserve limit"),G.Bright,4);
        TestEqual(TEXT("Concentrated and split target caps"),G.Targets(Lens),Mode==1?1:Mode==2?3:2);
        TestTrue(TEXT("Spell damage bonus"),G.Damage(Lens,80)>Lens.RayDamage(80,false));
        TestTrue(TEXT("Spends one bright shot"),G.Commit(Lens,G.Targets(Lens),4,4)&&G.Bright==3&&G.Spent==1);
        G.Start(Turbine);
        TestTrue(TEXT("Turbine loaded, no inherited rays"),G.Pressure==1&&G.Bright==0);
        TestFalse(TEXT("Empty cone waits for a target"),G.Commit(Turbine,0,-1,4));
        TestTrue(TEXT("One impulse for a whole pack"),G.Commit(Turbine,Turbine.Targets,-1,4)&&G.Pressure==0.);
        G.Advance(Turbine,.1,5000);
        TestEqual(TEXT("Travel between rooms grants no charge"),G.Pressure,0.);
        for(int I=0;I<50;++I)G.Advance(Turbine,.02,16);
        TestTrue(TEXT("A full stride refills a wave"),G.Ready(Turbine));
        TestTrue(TEXT("Keep one extra from a spell"),G.Feed(Turbine,7)&&G.Pressure==2.);
        TestTrue(TEXT("Held wave, fixed firing interval"),G.Commit(Turbine,1,-1,6)&&!G.Ready(Turbine)&&G.Pressure==1.);
        TestTrue(TEXT("Rescue cannot decrease stronger shields"),!SunprintLaw::Barrier(100.f,40.f,Turbine.Shield));
        TestEqual(TEXT("Rescue only fills to a quarter"),SunprintLaw::Barrier(100,24,Turbine.Shield),Mode==2?1.f:0.f);
        G.Advance(Turbine,8,0);
        TestFalse(TEXT("No post-expiry shot"),G.Commit(Turbine,1,-1,10));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSunprintRosterTest,"Flux.Sunprint.Presets",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSunprintRosterTest::RunTest(const FString&)
{
    auto* P=NewObject<UFluxSave>();
    P->Level=46;P->Shards=P->BossKills=9;P->CampaignSeed=757;
    FFluxPreset Builds[3];
    for(int H:{Crew::Orris,Crew::Suri,Crew::Kest})
    {
        P->Hero=H;
        if(!TestTrue(TEXT("Path storage for this pilot"),P->HeroPaths.IsValidIndex(H)))return false;
        TestTrue(TEXT("Separate starting budget"),Crew::Points(P)==9&&!Crew::Learn(P,5));
        for(int N:{0,1,2,3,4,5,2,3,4})TestTrue(TEXT("Valid rank"),Crew::Learn(P,N));
        TestFalse(TEXT("Cannot exceed budget"),Crew::Learn(P,0));
        for(int N:{0,3,4})TestTrue(TEXT("Select three styles"),Crew::Select(P,N));
        const auto Old=Crew::Build(P);
        Crew::Select(P,5);
        const auto New=Crew::Build(P);
        TestTrue(TEXT("Snapshot remains immutable"),Old.Mode==1&&New.Mode==2&&Old.Resource==1&&Old.Stance==2);
        P->HeroPaths[H]=H==Crew::Kest?26:13;
        const int Slot=H-Crew::Orris;
        Builds[Slot]=FLoadoutRules::Capture(*P,Slot);
        if(H==Crew::Orris)continue;
        TestTrue(TEXT("Either capstone changes play"),Old.Targets<New.Targets&&Old.Hit>New.Hit);
        for(const auto Plan:CrewPairings::Deck[H])
        {
            const auto Partial=CrewPairings::Suggest(Plan,0,0);
            const auto Full=CrewPairings::Suggest(Plan,Filigree::Full,0);
            TestTrue(TEXT("Partial collections can find missing pieces"),Partial.After==0&&Filigree::Valid(Partial.Missing));
            TestTrue(TEXT("Both recommended pairs obtainable"),CrewPairings::Match(Plan,Full.After)==2);
        }
        for(int Gate:{1,2})
        {
            using namespace SlipPaths;
            FWindow W;
            W.Begin(H,Gate+12,P->Level,0,1);
            const auto Event=H==Crew::Suri?(Gate==1?EGoal::Ray:EGoal::Spell):(Gate==1?EGoal::Jet:EGoal::Dash);
            TestTrue(TEXT("Unique path trigger"),W.GoalNow()==Event&&W.Signal(H,2,Event,W.Serial-1)==ESignal::Idle);
            if(Gate==1)TestTrue(TEXT("First attack"),W.Signal(H,3,Event,W.Serial)==ESignal::Idle);
            TestTrue(TEXT("Arm and commit once"),W.Signal(H,4,Event,W.Serial)==ESignal::Ready&&W.Spend(H,5)&&!W.Spend(H,5));
            TestTrue(TEXT("Finish gift"),W.Signal(H,6,W.GoalNow(),W.Serial)==ESignal::Reward);
        }
    }
    // Synthetic, in-memory builds only. Never touch a slot on disk.
    FString Why;
    for(int Slot:{0,2,1})
    {
        const int Before=P->Hero;
        const auto* Preview=FLoadoutRules::Preview(*P,Builds[Slot],Why);
        TestTrue(TEXT("Preview before commit"),Preview&&P->Hero==Before&&Preview->Hero==Crew::Orris+Slot);
        TestTrue(TEXT("Preset returns full operator build"),FLoadoutRules::Commit(*P,Builds[Slot],Why)&&
            P->Hero==Crew::Orris+Slot&&FLoadoutRules::Same(Builds[Slot],FLoadoutRules::Capture(*P,Slot)));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSunprintStudioTest,"Flux.Sunprint.Studio",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FSunprintStudioTest::RunTest(const FString&)
{
    using namespace Afterimage;
    for(int H:{Crew::Suri,Crew::Kest})
    {
        const auto Name=FString(Crew::Name(H)).ToLower();
        TestTrue(TEXT("Deck binding"),Available(H)&&FString(Mesh(H,Body))==FString(TEXT("deck_"))+Name);
        for(int J=0;J<JointCount+2;++J)
        {
            const auto Part=J<JointCount?FString(Mesh(H,J)):J==JointCount?Name:Name+TEXT("_stand");
            const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/(Part+TEXT(".tri"));
            FString Data;
            FluxShapeData::FParts Sections;
            if(!TestTrue(*Part,FFileHelper::LoadFileToString(Data,*Path)&&
                FluxShapeData::Read(Data.GetCharArray().GetData(),Data.Len(),Sections)&&Sections.Num()>0))return false;
        }
        for(int M=0;M<3;++M)
        {
            FTransform Start[JointCount],End[JointCount];
            Pose(H,EMove(M),0,Start);Pose(H,EMove(M),.295f,End);
            TestFalse(TEXT("Floating instrument moves"),Start[Device].Equals(End[Device],.01));
            for(int J=0;J<JointCount;++J)
                TestTrue(TEXT("Normalized joint"),!End[J].ContainsNaN()&&End[J].GetRotation().IsNormalized());
        }
    }
    return true;
}
#endif
