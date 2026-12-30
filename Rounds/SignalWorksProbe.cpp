// Standalone fixture for every supported grip, trigger and moving target.
#include "../Source/Flux/PursuitMotion.h"
#include "../Source/Flux/RivetArmature.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <fstream>
#define CHECK(C) do{if(!(C)){std::fprintf(stderr,"FAIL line %d %s\n",__LINE__,#C);return EXIT_FAILURE;}}while(false)
using namespace SightlineMotion;
using namespace RivetArms;
namespace {
void Solve(FInput I,FJoint (&J)[12],const StudioMotion::FStride& G)
{
    const auto* Feet=G.Blend>.001f?&G:nullptr;
    if(I.Type==4||I.Type==0)PursuitMotion::Evaluate(I,0.f,J,Feet,-1.f);
    else if(BattalionMotion::Supports(I.Type))BattalionMotion::Evaluate(I,0.f,0.f,J,Feet);
    else Evaluate(I,J,Feet);
}
float Offset(const FJoint& A,const FJoint& B)
{
    return Size(Difference(A,B));
}
}
int main(int argc,char** argv)
{
    std::ofstream File;
    if(argc==2&&std::strcmp(argv[1],"--poses")==0)
    {
        File.open("Saved/Release13/SignalWorks.csv");CHECK(File.good());
    }
    unsigned Boots=0,Hands=0,Pairs=0,Shots=0,Cases=0,Contacts=0;
    float Sleeve=0,Elbow=0,MaxGap=0,AimError=0,Clips=0;
    for(int T=0;T<20;++T)
    {
        if(RivetGuardMotion::Index(T)<0)continue;
        float Near=0,Far=0;
        for(int Tier=0;Tier<3;++Tier)
        for(int Fps:{30,60,144})
        for(int Angle=-2;Angle<=2;++Angle)
        for(int Pitch=-2;Pitch<=2;++Pitch)
        for(int Mode=0;Mode<=3;++Mode)
        {
            FBody Body;
            StudioMotion::FStride G;
            FMount M;M.Armed=true;
            const float Dt=1.f/Fps;
            float Old=0;
            for(int Frame=-Fps/2;Frame<=Fps*2;++Frame)
            {
                const float Age=Frame*Dt;
                const float Speed=Mode==0?270.f:Mode==1?190.f:Mode==2?310.f:0.f;
                const float X=Speed*Dt*(Mode==2?-1.f:1.f),Y=Speed*Dt*.27f;
                if(Mode==2&&Age<0){Body.Air=570.f*(Age+.5f)*-Age;Body.Climb=570.f*(-.5f-2*Age);}
                else Body.Air=Body.Climb=0;
                Body.Dodge=Mode==1&&Age<0?std::sin(6.28318531f*Age):0;
                const float Wind=Age>0&&Age<1?Age:0;
                const float Strike=Age>=1?.34f-(Age-1):0;
                const bool Lock=Wind>0||Strike>0;
                const bool Quiet=Mode==3;
                G.Step(X,Y,Dt,!Lock);
                Body.Observe(G,X,Y,0,Dt,Tier==0,ImpactMotion::Heavy(T),!Lock,Quiet,.27f);
                const FInput I={T,Tier,Age*7.5f,G.Blend,.27f,Age,Wind,Strike,0,0,float(Pitch)*6.f,1};
                FJoint J[12]{},Copy[12]{};
                Solve(I,J,G);
                Body.Pose(I,G,Quiet,Lock,J);
                std::memcpy(Copy,J,sizeof(J));
                M.Aim={450,float(Angle)*96.f,17+float(Pitch)*121.f};
                if(Frame==Fps&&Shooter(T))M.FiringEvent();
                M.Travel(Dt);M.Pose(I,Body,Quiet,J);
                if(Frame==Fps&&Shooter(T)){CHECK(M.Pressure()==1);++Shots;}
                if(Frame==Fps-1&&Shooter(T)&&T!=18)
                {
                    const auto Target=Unit(Difference(M.Aim,M.Port));
                    const float R=Tier?J[3].Pitch-12:M.Palm.Pitch;
                    const float Yaw=Tier?J[3].Yaw:M.Palm.Yaw;
                    const auto Bore=At({0,0,0,R,Yaw,0},1,0,0);
                    const float Gap=Offset(Bore,Target);
                    AimError=std::max(AimError,Gap);
                    if(Tier)Far=std::max(Far,Gap);else Near=std::max(Near,Gap);
                }
                if(Tier==0)
                {
                    for(int K=0;K<2;++K)
                    {
                        CHECK(Offset(J[8+K],Copy[8+K])<.0001f);
                        ++Boots;
                        if(!K&&(!Pair(T)||!Shooter(T)))continue;
                        const auto& Arm=J[2+K];
                        const auto& Wrist=J[10+K];
                        const auto Socket=K?M.Palm:At(M.Palm,15,-10,0);
                        const float D=Offset(At(Wrist,0,0,-34*Wrist.Stretch),Socket);
                        const float E=Offset(At(Arm,0,0,-29),Wrist);
                        MaxGap=std::max(MaxGap,D);
                        Elbow=std::max(Elbow,E);
                        Sleeve=std::max(Sleeve,Wrist.Stretch);
                        Clips=std::max(Clips,std::abs(Arm.Stretch-1));
                        CHECK(std::isfinite(M.Palm.X+M.Palm.Y+M.Palm.Z+M.Port.X+M.Port.Y+M.Port.Z));
                        ++Hands;if(!K)++Pairs;
                    }
                    if(Frame==Fps-1&&!Shooter(T))++Contacts;
                    if(File.is_open()&&Fps==60&&Angle==0&&Pitch==0&&Mode==0)
                    for(int K=0;K<13;++K)
                    {
                        const auto& U=K==12?M.Palm:J[K];
                        File<<T<<' '<<Frame<<' '<<K<<' '<<U.X<<' '<<U.Y<<' '<<U.Z
                            <<' '<<U.Pitch<<' '<<U.Yaw<<' '<<U.Roll<<' '<<U.Stretch<<'\n';
                    }
                }
                if(Old>0&&Age>1.4f)CHECK(M.Pressure()==0);
                Old=Age;
                ++Cases;
            }
        }
        std::printf("T=%d bore near %.6f far %.6f\n",T,Near,Far);
    }
    std::printf("Cases %u Boots %u Hands %u Pairs %u Shots %u Melee %u\n",
        Cases,Boots,Hands,Pairs,Shots,Contacts);
    std::printf("elbow %.6f palm %.6f stretch %.6f shoulder %.6f bore %.6f\n",Elbow,MaxGap,Sleeve,Clips,AimError);
    CHECK(Elbow<.005f&&MaxGap<.006f&&Sleeve<1.12f&&Clips<.0004f&&AimError<.004f);
    return 0;
}
