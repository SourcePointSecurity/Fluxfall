// Standalone motion audit, no Unreal dependency. stdout feeds the Blender scene.
#include "../Source/Flux/SlipstreamMotion.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace SlipstreamMotion;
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
static float PeakEye,PeakMiss,PeakAngle,PeakFoot;
static void Probe(FInput I,int Frame,float Dash)
{
    FJoint J[12];
    const float Level=SlipstreamMotion::Evaluate(I,Dash,J);
    Check(std::isfinite(Level)&&Level>0&&Level<15,"Bad intensity");
    for(int K=0;K<(I.Tier?5:12);++K)
    {
        const auto& P=J[K];
        Check(std::isfinite(P.X+P.Y+P.Z+P.Pitch+P.Yaw+P.Roll+P.Stretch)&&P.Stretch>.45f&&P.Stretch<1.4f,"Bad joint");
        if(Frame)std::printf("%d %d %d %d %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",
            I.Type,I.Tier,Frame,K,P.X,P.Y,P.Z,P.Pitch,P.Yaw,P.Roll,P.Stretch,Level);
    }
    const auto Eye=I.Tier?At(J[4],17,0,79):At(J[5],17,0,13);
    PeakEye=std::max(PeakEye,Distance(Eye,{0,0,79}));
    if(I.Tier)return;
    for(int K=0;K<2;++K)
    {
        if(I.Type==4)
        {
            PeakMiss=std::max(PeakMiss,Distance(J[6+K],At(J[K],0,0,-40)));
            PeakMiss=std::max(PeakMiss,Distance(J[10+K],At(J[2+K],0,0,-29)));
            PeakFoot=std::max(PeakFoot,Distance(J[8+K],At(J[6+K],0,0,-42)));
        }
        else
        {
            PeakMiss=std::max(PeakMiss,Distance(J[6+K],At(J[K],0,0,-34)));
            const float X=I.Type==20?25.f:0.f,Z=I.Type==20?0.f:25.f;
            PeakAngle=std::max(PeakAngle,Distance(At(J[8+K],X,0,Z),At(J[2+K],X,0,Z)));
        }
    }
}
int main()
{
    unsigned State=3533894u;
    auto Random=[&State](){State=State*1664525u+1013904223u;return float(State>>8)/16777216.f;};
    for(int T=0;T<=31;++T)Check(Supports(T)==(T==3||T==4||T==8||T==20),"Role mismatch");
    for(int T:{3,4,8,20})for(int L=0;L<3;++L)
    {
        for(int F=1;F<=150;++F)Probe(Act(T,L,F),F,F>=108&&F<118?.33f-float(F-108)/30.f:0);
        for(int F=0;F<20000;++F)
        {
            const float Wind=Random();
            Probe({T,L,Random()*420,Random(),Random()*2-1,Random()*1200,Wind,Random()>.5f?.34f*Random():0,
                Random()*.13f,Random()>.5f?0.f:Random(),Random()*26-13,Random()<.5f?1.f:-1.f},0,.33f*Random());
        }
    }
    std::fprintf(stderr,"n=241800 eye %.3f /28 pin %.5f rotor %.5f ankle %.4f\n",PeakEye,PeakMiss,PeakAngle,PeakFoot);
    Check(PeakEye<28,"Eye escaped");
    Check(PeakMiss<.001f && PeakAngle<.001f && PeakFoot<3,"Link failed");
}
