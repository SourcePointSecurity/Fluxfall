#include "SkylinePass.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "SkylineCourse.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkylinePassCheck,"Flux.Parallax.Passing",
  EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|
  EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FSkylinePassCheck::RunTest(const FString&)
{
    using namespace SkylineCourse;
    for(int Id=0;Id<162;++Id)for(int Mood=0;Mood<4;++Mood)for(int Hz:{20,60,144})
    {
        constexpr double Cycle=6.283185307179586/(.082*.65);
        double Crossing=(4.71238898038469/.65-Id*.751-Mood*.541)/.082;
        while(Crossing<1.)Crossing+=Cycle;
        const double Dt=1./Hz;
        const double First=Crossing-.5*Dt;
        FPass Cue;
        if(Cue.Cross(First-Dt,First,Id,Mood)||!Cue.Cross(First,First+Dt,Id,Mood)||
           Cue.Cross(First+Cycle,First+Cycle+Dt,Id,Mood))
            return TestTrue(TEXT("Only one crossing per visit"),false);
        const auto Ship=Pose(Id%4,Id,Mood,false,Crossing).Joint[Convoy].P;
        if(std::abs(std::hypot(Ship.X,Ship.Y)-16318.)>.01)
            return TestTrue(TEXT("At closest orbit"),false);
        FPass Jump;
        if(Jump.Cross(First,First+.4,Id,Mood)||!Jump.Spent)
            return TestTrue(TEXT("A clock jump consumes a muted cue"),false);
    }
    return true;
}
#endif
