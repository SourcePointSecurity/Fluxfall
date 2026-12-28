#include "RailSoles.h"

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxRailSolesTest,"Flux.Studio.RailSoles",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxRailSolesTest::RunTest(const FString&)
{
    using namespace SightlineMotion;
    using namespace RailSoles;
    int Count=0;
    float Dip=0,Separation=0;
    for(int Type:{0,1,2,7,9,10,15,16,18,19})for(int Tier:{0,1,2})
    for(int Phase=0;Phase<12;++Phase)
    {
        FJoint Source[12];
        const float T=.5227f*Phase;
        const FInput I={Type,Tier,T,Phase==0?0.f:1.f,std::sin(T),T*.2f,
            Phase==1?.89f:0.f,Phase==2?.21f:0.f,0,0,-8,1};
        if(Type<=2)SightlineMotion::Evaluate(I,Source);
        else BattalionMotion::Evaluate(I,0,0,Source);
        const FBoot Boot(Type);
        FJoint Display[12];
        FMemory::Memcpy(Display,Source,sizeof(Display));
        Set({},Type,Tier,Display);
        if(FMemory::Memcmp(Source,Display,sizeof(Source)))return TestTrue(TEXT("Unaltered flat floor"),false);
        for(float Rate:{.25f,.30f})for(int Degrees=0;Degrees<360;Degrees+=30)
        for(float Low:{-2048.f,-21.f,0.f,23.f})for(float High:{0.f,19.f,2048.f})
        {
            if(High-Low<1000.f)continue;
            const float Heading=Degrees*ToRadians;
            const FGrade G{std::cos(Heading),std::sin(Heading),Rate,Low,High};
            FMemory::Memcpy(Display,Source,sizeof(Display));
            Set(G,Type,Tier,Display);
            if(FMemory::Memcmp(Display+2,Source+2,4*sizeof(FJoint))||
               FMemory::Memcmp(Display+10,Source+10,2*sizeof(FJoint)))
                return TestTrue(TEXT("Safe upper body"),false);
            for(int Leg=0;Leg<2;++Leg)
            {
                const auto& Foot=Display[Tier==0?8+Leg:Leg];
                if(Tier==0)
                {
                    const auto& Shin=Display[6+Leg];
                    const auto Heel=At(Shin,0,0,-42*Shin.Stretch);
                    const float Error=std::abs(Foot.X-Heel.X)+std::abs(Foot.Y-Heel.Y)+std::abs(Foot.Z-Heel.Z);
                    if(!FMath::IsFinite(Error))return TestTrue(TEXT("Finite ankle placement"),false);
                    if(Error>Separation)Separation=Error;
                }
                for(float Y:{Boot.Half-4,4-Boot.Half})for(float X:{-12.f,Boot.Front})
                {
                    const auto P=At(Foot,X,Y,(Tier==0?-10.f:-85.f)*Foot.Stretch);
                    const float Gap=85+P.Z-G.Height(G.Project(P.X,P.Y));
                    if(!FMath::IsFinite(Gap))return TestTrue(TEXT("Finite contact"),false);
                    if(Gap<Dip)Dip=Gap;
                }
            }
            ++Count;
        }
    }
    AddInfo(FString::Printf(TEXT("Rail soles poses=%d worst tread dip=%.4f joint error=%.4f cm"),Count,-Dip,Separation));
    TestEqual(TEXT("All 10 rigs and 3 tiers"),Count,51840);
    TestTrue(TEXT("Tread penetration below one millimetre"),Dip>-.1f);
    TestTrue(TEXT("Ankle drift below one millimetre"),Separation<.1f);
    return true;
}
#endif
