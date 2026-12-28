#include "CustodianParts.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "CustodianDrawing.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxPassageGuardians,"Flux.Passages.Custodians",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxPassageGuardians::RunTest(const FString&)
{
    TSet<FString> Loaded;
    int Peak=0;
    for(int Zone=0;Zone<3;++Zone)
    {
        const int Type=33+Zone;
        TestEqual(TEXT("Joint count"),CustodianRig::Count(Type),32);
        for(int J=0;J<32;++J)
        {
            const FString Name(CustodianParts::Key(Type,J));
            if(Loaded.Contains(Name))continue;
            Loaded.Add(Name);
            const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/(Name+TEXT(".tri"));
            const int64 Bytes=IFileManager::Get().FileSize(*Path);
            TestTrue(Name,Bytes>0&&Bytes<=1048576&&CustodianParts::Has(Name));
        }
        for(bool Heroic:{false,true})
        {
            float Last=0;
            for(int W=1;W<=2048;++W)
            {
                const float Growth=float(FMath::Max(0,W-15));
                const float HP=(1+.088f*(W-1)+.055f*Growth)*(1+FMath::Min(.045f*Growth,4.f))*Custodian::Health(W,Heroic,Zone);
                if(!(HP>=Last))return TestTrue(TEXT("Continuous sector scaling"),false);
                Last=HP;
            }
            SummitDuel::FClock Clock;
            Clock.Start(Zone,Heroic?2:0);
            SummitAct::FState State;
            State.Kind=Type;
            SummitAct::FPose Pose;
            for(int Sample=0;Sample<1800;++Sample)
            {
                if(Sample==600)TestTrue(TEXT("First shift"),Clock.Change(68,100));
                if(Sample==1200)TestTrue(TEXT("Final shift"),Clock.Change(33,100));
                Custodian::Tick(Clock,1.f/30.f,true);
                State.Phase=Clock.Stage;State.Lit=Clock.Lit();State.Tell=Clock.Tell();
                State.Age=Sample/30.f;State.Step=State.Age*6;State.Stride=1;
                State.Open=Clock.Open();State.Charge=Clock.Lit()?Clock.U():0;
                State.Broken=Clock.Broken;
                CustodianRig::Move(State,Pose,1.f/30.f,Clock);
                if(Pose.Bodies!=SummitDuel::BodyCount(Zone))return TestTrue(TEXT("Body count"),false);
                for(int J=0;J<3;++J)
                    if(SummitAct::Length(Pose.Target[J]-Pose.J[J+1].P)>.01f)return TestTrue(TEXT("Port follows rig"),false);
                int Lines=Clock.Lit()==3?8:Clock.Lit()?4:0;
                Custodian::Paint(Clock,3450,[&](Custodian::V,float,Custodian::V,float,int,float){++Lines;});
                Peak=FMath::Max(Peak,Lines);
                if(Clock.Lit()&&Clock.U()>.58f)
                {
                    auto Copy=Clock;
                    for(int Side=1;Side<=2;++Side)if(Side&Clock.Lit())
                    {
                        if(!Copy.Cut(Side)||Copy.Cut(Side))return TestTrue(TEXT("One credit per socket"),false);
                    }
                    if(Copy.Open()<2.f||Custodian::Pattern(Copy,900).Num!=0)
                        return TestTrue(TEXT("Complete cut cancels all contacts"),false);
                }
            }
            TestTrue(TEXT("All phases active"),Clock.Changes==2&&Clock.Strikes>=8);
        }
    }
    TestTrue(TEXT("Only named parts allowed"),!CustodianParts::Has(TEXT("wardenride_invalid")));
    TestTrue(TEXT("Pool fits"),Peak<=96&&Peak>=40);
    TestEqual(TEXT("Unique files"),Loaded.Num(),60);
    return true;
}
#endif
