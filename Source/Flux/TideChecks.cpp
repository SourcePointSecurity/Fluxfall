#include "TideParts.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "TideDrawing.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxEstuaryGarden,"Flux.Estuary.Garden",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxEstuaryGarden::RunTest(const FString&)
{
    TSet<FString> Loaded;
    int Peak=0;
    for(int Zone=0;Zone<3;++Zone)
    {
        const int Kind=33+Zone;
        for(int Part=0;Part<TideGarden::Count(Kind);++Part)
        {
            const FString Name(TideParts::Key(Kind,Part));
            if(Loaded.Contains(Name))continue;
            Loaded.Add(Name);
            const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"));
            const int64 Bytes=IFileManager::Get().FileSize(*Path);
            TestTrue(Name,Bytes>0&&Bytes<=1048576&&TideParts::Has(Name));
        }
        for(int Boost:{0,2})for(int Stage=0;Stage<3;++Stage)
        {
            SummitDuel::FClock S;
            S.Start(Zone,Boost);S.Stage=Stage;S.Turn=4;S.Move=4;
            S.Set(SummitDuel::EPlay::Tell,TideGarden::ChargeTime(S));
            TestTrue(TEXT("No damage during wind-up"),!TideGarden::Shapes(S,1768,0,0,1).Contact({1768,0},0));
            TestTrue(TEXT("First break mutes one channel"),S.Cut(1)&&S.Lit()==2&&!S.Cut(1));
            auto Stop=S;
            TestTrue(TEXT("Second break opens core"),Stop.Cut(2)&&Stop.Open()>2&&!Stop.Live());
            for(int Tick=0;Tick<500;++Tick)
            {
                TideGarden::Tick(S,.025f,true,1768);
                if(S.Play==SummitDuel::EPlay::Open)break;
                int Used=0;
                TideGarden::Draw(S,1768,0,{120,-177,210},{120,177,210},
                    [&](SummitAct::V,SummitAct::V,int,float){++Used;});
                Peak=FMath::Max(Peak,Used);
                if(S.Live()&&(S.Live()!=2||S.Lit()))return TestTrue(TEXT("Broken bud fired"),false);
            }
            TestTrue(TEXT("Major attack ends in recovery"),S.Strikes==1&&S.Open()>0&&!S.CutOpen);
            SummitAct::FState State;
            State.Kind=Kind;State.Open=S.Open();State.Phase=Stage;
            SummitAct::FPose Pose;
            TideGarden::Animate(State,Pose,0);
            TestTrue(TEXT("Correct number of body samples"),Pose.Bodies==SummitDuel::BodyCount(Zone));
            TestTrue(TEXT("Core highlights on frame zero"),SummitAct::Signal(State,Pose,1).Tone==1);
        }
    }
    TestTrue(TEXT("Garden mesh set"),Loaded.Num()==45);
    TestTrue(TEXT("Space for secondary warnings"),Peak>0&&Peak<=80);
    return !HasAnyErrors();
}
#endif
