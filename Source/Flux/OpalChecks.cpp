#include "OpalParts.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "OpalScore.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOpalineCourt,"Flux.Opaline.Orchestra",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOpalineCourt::RunTest(const FString&)
{
    TSet<FString> Loaded;
    int Peak=0;
    for(int Role=0;Role<3;++Role)
    {
        for(int Part=0;Part<OpalAct::Count(Role);++Part)
        {
            const FString Name(OpalParts::Key(Role,Part));
            if(Loaded.Contains(Name))continue;
            Loaded.Add(Name);
            const auto Path=FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"));
            const int64 Bytes=IFileManager::Get().FileSize(*Path);
            TestTrue(Name,Bytes>0&&Bytes<=1048576&&OpalParts::Has(Name));
        }
        SummitAct::FState State;
        State.Kind=Role;State.Open=Role?0.f:1.f;
        SummitAct::FPose Pose;
        for(int I=0;I<120;++I)
        {
            State.Age=I/30.f;State.Step=State.Age*6;State.Stride=1;
            if(Role)OpalAct::Dance(State,Pose,1.f/30);
            else OpalAct::Conduct(State,Pose,1.f/30);
            if(!Role&&Pose.Bodies!=SummitDuel::BodyCount(2))return TestTrue(TEXT("Incomplete boss shape"),false);
            if(SummitAct::Length(Pose.Target[0]-Pose.J[1].P)>.01f)return TestTrue(TEXT("Detached weakpoint"),false);
        }
    }
    for(int Boost:{0,2})for(int Stage=0;Stage<3;++Stage)for(int Turn=0;Turn<6;++Turn)
    {
        SummitDuel::FClock C;
        C.Start(2,Boost);C.Stage=Stage;C.Turn=Turn;
        for(int N=0;N<180&&!C.Lit();++N)OpalScore::Advance(C,1.f/30,true);
        TestTrue(TEXT("Act timing"),C.Move==OpalScore::Cue(Stage,Turn));
        auto Full=C;
        if(Full.CanCut(1))Full.Cut(1);
        if(Full.CanCut(2))Full.Cut(2);
        TestTrue(TEXT("Severed both batons"),!Full.Lit()&&Full.Open()>0&&Full.Stops==1&&!Full.Live());
        int Seen=0;
        if(C.Lit()==3)C.Cut(1);
        for(int N=0;N<240;++N)
        {
            OpalScore::Advance(C,1.f/30,true);
            int Lines=0;
            OpalScore::Draw(C,[&](OpalScore::XY,float,OpalScore::XY,float,int,float){++Lines;});
            Peak=FMath::Max(Peak,Lines);
            if(C.Live())
            {
                const int K=OpalScore::Showing(C);
                if(C.Length-C.Left>=OpalScore::Release(C,K))Seen|=1<<K;
                if(C.Live()&C.Broken)return TestTrue(TEXT("Broken side still active"),false);
            }
            if(C.Open()>0||C.Play==SummitDuel::EPlay::Roam)break;
        }
        TestTrue(TEXT("All echoes released"),Seen==((1<<(Stage+1))-1)&&C.Strikes==1);
    }
    TestTrue(TEXT("Theatre mesh set"),Loaded.Num()==34);
    TestTrue(TEXT("Reserve for other warnings"),Peak>0&&Peak<=80);
    return !HasAnyErrors();
}
#endif
