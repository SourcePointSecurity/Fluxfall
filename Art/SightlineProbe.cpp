// Standalone motion audit, no Unreal dependency. stdout feeds the Blender scene.
#include "../Source/Flux/SightlineMotion.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace SightlineMotion;
static void Check(bool Ok,const char* Message)
{
    if(!Ok){std::fprintf(stderr,"%s\n",Message);std::exit(2);}
}
static float Distance(FJoint A,FJoint B)
{
    const float X=A.X-B.X,Y=A.Y-B.Y,Z=A.Z-B.Z;
    return std::sqrt(X*X+Y*Y+Z*Z);
}
static float Wave(int F,int A,int B){return Ease(float(F-A)/float(B-A));}
static FInput Act(int T,int Tier,int Frame)
{
    const float S=Wave(Frame,2,11)*(1-Wave(Frame,68,84));
    const float Strafe=Wave(Frame,39,55)*(1-Wave(Frame,68,82));
    const float Phase=float(Frame-1)*.219f;
    const float Strike=Frame>=108?std::max(0.f,.34f-float(Frame-108)/30.f):0;
    const float Wind=Frame>=108?0.f:Wave(Frame,83,107);
    const float Flash=Frame>=124?std::max(0.f,.13f-float(Frame-124)/30.f):0;
    const float Stun=Frame>=132?std::max(0.f,.49f-float(Frame-132)/30.f):0;
    return {T,Tier,Phase,S,Strafe,float(Frame-1)/30,Wind,Strike,Flash,Stun,-4*Wind,1};
}
static float PeakEye[3][3]{},PeakGap=0;
static void Test(FInput I,int Frame)
{
    FJoint J[12];
    const float Level=Evaluate(I,J);
    Check(std::isfinite(Level)&&Level>=0,"Bad intensity");
    for(int K=0;K<(I.Tier?5:12);++K)
    {
        const auto& P=J[K];
        Check(std::isfinite(P.X+P.Y+P.Z+P.Pitch+P.Yaw+P.Roll+P.Stretch)&&P.Stretch>.45f&&P.Stretch<1.4f,"Bad joint");
        if(Frame)std::printf("%d %d %d %d %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",
            I.Type,I.Tier,Frame,K,P.X,P.Y,P.Z,P.Pitch,P.Yaw,P.Roll,P.Stretch,Level);
    }
    auto& Peak=PeakEye[I.Type][I.Tier];
    FJoint Eye=I.Tier?At(J[4],20.5f,0,79):At(J[5],19.5f,0,12);
    Peak=std::max(Peak,Distance(Eye,{0,0,79}));
    if(!I.Tier)for(int K=0;K<2;++K)
    {
        PeakGap=std::max(PeakGap,Distance(At(J[K],0,0,-40),J[K+6]));
        PeakGap=std::max(PeakGap,Distance(At(J[K+6],0,0,-42),J[K+8]));
        PeakGap=std::max(PeakGap,Distance(At(J[K+2],0,0,-29),J[K+10]));
        Check(J[K+8].Z>=-75.001f,"Ankle below deck");
    }
}
int main()
{
    for(int T=0;T<3;++T)for(int Q=0;Q<3;++Q)
    {
        for(int F=1;F<=150;++F)Test(Act(T,Q,F),F);
        for(int N=0;N<6000;++N)
        {
            auto Fr=[](){return float(std::rand())/RAND_MAX;};
            const float Wind=N%3==1?Fr():0,Strike=N%3==2?.34f*Fr():0;
            Test({T,Q,Fr()*6.29f,Fr(),Fr()*2-1,Fr()*4,Wind,Strike,.13f*Fr(),N%10==0?.4f:0,26*Fr()-13,N%2?1.f:-1.f},0);
        }
        std::fprintf(stderr,"Role %d LOD %d eye %.3f cm\n",T,Q,PeakEye[T][Q]);
        Check(PeakEye[T][Q]<28.f,"Eye outside critical sample");
    }
    std::fprintf(stderr,"Peak joint separation %.6f cm\n",PeakGap);
    Check(PeakGap<.001f,"Rig detached");
}

