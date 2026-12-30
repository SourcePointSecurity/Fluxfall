// Standalone production-solver regression, C++20. No Unreal or save access.
#include "../Source/Flux/PursuitMotion.h"
#include "../Source/Flux/RivetArmsMotion.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <fstream>
#include <cstring>
#include <vector>
#define CHECK(C) do{if(!(C)){std::fprintf(stderr,"FAIL line %d %s\n",__LINE__,#C);return EXIT_FAILURE;}}while(false)
using namespace SightlineMotion;
using namespace RivetArms;
namespace {
void Pose(FInput I,FJoint (&J)[12],const StudioMotion::FStride& G)
{
    const auto* Feet=G.Blend>.001f?&G:nullptr;
    if(I.Type==4||I.Type==0)PursuitMotion::Evaluate(I,0.f,J,Feet,-1.f);
    else if(BattalionMotion::Supports(I.Type))BattalionMotion::Evaluate(I,0.f,0.f,J,Feet);
    else Evaluate(I,J,Feet);
}
float Offset(FJoint A,FJoint B)
{
    return std::sqrt((A.X-B.X)*(A.X-B.X)+(A.Y-B.Y)*(A.Y-B.Y)+(A.Z-B.Z)*(A.Z-B.Z));
}
void Sim(FBody& B,int Action,float Age)
{
    B.Air=B.Climb=B.Land=B.Dodge=0;
    if(Action==0||Action==3)return;
    if(Action==1)
    {
        if(Age<.14f)B.Climb=520;
        else if(Age<=.67f)
        {
            const float T=(Age-.14f)/.53f;
            B.Air=296*T*(1-T);
            B.Climb=558.49f*(1-2*T);
        }
        else B.Land=Clamp(1.f-(Age-.67f)/.22f,0.f,1.f);
    }
    else B.Dodge=(Action==2?-1.f:1.f)*std::sin(3.14159265f*Clamp(1-Age/.51f,0.f,1.f));
}
}
int main(int argc,char** argv)
{
    std::ofstream File;
    if(argc==2&&std::strcmp(argv[1],"--poses")==0)
    {
        File.open("Saved/Release13/RivetArms.csv");CHECK(File.good());
    }
    unsigned Tests=0,Locks=0,Landings=0,Airborne=0,Clips=0;
    float Reach=0,Drift=0,FootError=0;
    for(int T=0;T<20;++T)
    {
        if(RivetGuardMotion::Index(T)<0)continue;
        for(int Tier=0;Tier<3;++Tier)
        {
            float EyeMax=0,ToeMax=0;
            for(int Fps:{30,60,144})
            for(int Action=0;Action<5;++Action)
            for(int Walk=0;Walk<9;++Walk)
            for(int Intensity=0;Intensity<=1;++Intensity)
            for(int Tilt:{-13,0,13})
            {
                FBody Body;
                StudioMotion::FStride G;
                const float Dt=1.f/Fps;
                const float Dx=float(Walk%3)-1,Dy=float(Walk/3)-1;
                for(int Frame=-Fps;Frame<=Fps;++Frame)
                {
                    const float Age=Frame*Dt;
                    const float Speed=205+95*std::sin(Age*7.f);
                    const float X=Speed*Dt*Dx,Y=Speed*Dt*Dy*.74f;
                    const float Turn=Dt*21.3f*std::cos(Age*4.37f);
                    if(Frame>=0)Sim(Body,Action,Age);
                    const bool Quiet=Intensity==0;
                    const auto Before=Body;
                    const auto Prior=G;
                    G.Step(X,Y,Dt,true);
                    Body.Observe(G,X,Y,Turn,Dt,Tier==0,ImpactMotion::Heavy(T),true,Quiet,Dy);
                    const FInput I={T,Tier,Age*7.5f,G.Blend,Dy,Age,0,0,0,0,float(Tilt),1};
                    FJoint J[12]{},Copy[12]{};
                    Pose(I,J,G);std::memcpy(Copy,J,sizeof(J));
                    Body.Pose(I,G,Quiet,false,J);
                    Body.Pose(I,G,Quiet,false,Copy);
                    CHECK(std::memcmp(Copy,J,sizeof(J))==0);
                    const auto& Anchor=J[Tier?4:5];
                    const auto Center=At(Anchor,Tier?19.f:18.f,0,Tier?79.f:12.f);
                    EyeMax=std::max(EyeMax,Offset(Center,{0,0,79}));
                    if(Tier==0)
                    {
                        for(int K=0;K<2;++K)
                        {
                            const auto& Boot=J[8+K];
                            const auto& Shin=J[6+K];
                            const auto& Hip=J[K];
                            const float D=Offset(At(Shin,0,0,-42*Shin.Stretch),Boot);
                            const float E=Offset(At(Hip,0,0,-40*Hip.Stretch),Shin);
                            CHECK(D<.005f&&E<.005f);
                            const auto& Arm=J[2+K];
                            CHECK(Offset(At(Arm,0,0,-29),J[10+K])<.002f);
                            CHECK(Boot.Z>=-75.001f);
                            CHECK((K?1:-1)*Boot.Y>9.f);
                            Reach=std::max(Reach,Hip.Stretch);
                            if(Quiet||Body.Air>0)CHECK(!Body.Foot[K].Held);
                            const auto& Prev=Before.Foot[K];
                            const auto& Now=Body.Foot[K];
                            if(!Now.Held||!Prev.Held||Now.Phase>=G.Stance||
                               Prev.Phase>=Prior.Stance||Prev.Phase>Now.Phase)continue;
                            const float C=std::cos(Turn*ToRadians),S=std::sin(Turn*ToRadians);
                            const float M=C*Prev.X+S*Prev.Y-X,N=C*Prev.Y-S*Prev.X-Y;
                            const float Slip=Offset({M,N,0},{Boot.X,Boot.Y,0});
                            Drift=std::max(Drift,Slip);
                            if(Slip>.001f)++Clips;
                            FootError+=Slip;
                            ++Locks;
                        }
                        ToeMax=std::max(ToeMax,std::max(J[8].Z,J[9].Z)+75);
                        if(Action==1&&Age>.27f&&Age<.56f)
                        {
                            CHECK(J[8].Z>-74&&J[9].Z>-74);
                            CHECK(std::abs(J[8].Z-J[9].Z)>1.5);
                            ++Airborne;
                        }
                    }
                    for(int K=0;K<(Tier?5:12);++K)
                    {
                        const auto& U=J[K];
                        CHECK(std::isfinite(U.X+U.Y+U.Z+U.Pitch+U.Yaw+U.Roll+U.Stretch));
                        if(File.is_open()&&Tier==0&&Fps==60&&Frame>=0&&Walk==5&&Intensity==1&&Tilt==0)
                            File<<T<<' '<<Action<<' '<<Frame<<' '<<K<<' '<<U.X<<' '<<U.Y<<' '<<U.Z+Body.Air
                                <<' '<<U.Pitch<<' '<<U.Yaw<<' '<<U.Roll<<' '<<U.Stretch<<'\n';
                    }
                    ++Tests;
                }
            }
            std::printf("role %2d tier %d  eye %6.3f  boot lift %6.3f\n",T,Tier,EyeMax,ToeMax);
            CHECK(EyeMax<28);
        }
    }
    for(int H=1;H<=250;++H)for(int V=-1400;V<=1400;V+=10)
    {
        const float Height=float(H),Velocity=float(V);
        CHECK(Descent(Height,Velocity,0)==Height);
        CHECK(Descent(Height,Velocity,.287f)==0);
        for(int N=0;N<60;++N)
        {
            const float Lift=Descent(Height,Velocity,float(N)/170.f);
            CHECK(Lift>=0&&Lift<=Height+4.001f);
            ++Landings;
        }
    }
    CHECK(Locks>1000&&Clips<Locks/12);
    std::printf("PASS poses %u  flights %u  fall samples %u  planted pairs %u  capped %u  peak %.3f  mean drift %.6f  reach %.3f\n",
        Tests,Airborne,Landings,Locks,Clips,Drift,FootError/Locks,Reach);
    return 0;
}
