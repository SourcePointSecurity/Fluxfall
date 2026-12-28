#include "EscortRig.h"
#include "GroundKinetics.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <fstream>
#include <vector>
using namespace GroundKinetics;
#define CHECK(test) do{if(!(test)){std::fprintf(stderr,"Failure line %d ID %d sample %d sequence %d\n",__LINE__,Id,N,Seq);std::exit(1);}}while(false)

static FEscortPose Show(int Id,float T)
{
    FEscortPose P;P.Id=Id;P.Time=T;
    P.Bond=T<4.f?1:T<8.f?6:12;
    P.Tier=T<4.f?0:T<8.f?1:2;
    auto Pulse=[T](float A,float B){return Ease(A,A+.25f,T)*(1-Ease(B-.25f,B,T));};
    P.Move=Pulse(2.f,6.3f);
    P.Speed=(144+267*Ease(3.55f,4.6f,T))*P.Move;
    const float Pace=144/Stride(Id);
    P.Stride=Loop(T*Pace+(T>4?(T-4)*(4.1f-Pace):0));
    P.Air=Pulse(5.24f,5.89f);
    P.Settle=1-P.Move;
    P.Pivot=.44f*Pulse(.06f,1.03f)-.51f*Pulse(8.79f,9.61f);
    P.Pitch=13*Cos(1.23f*T);
    P.Yaw=28*Sin(T*2.15f);
    P.Wind=T<7.5f?Sat((T-6.73f)/.77f):0;
    P.Strike=T>=7.5f?Sat(1-(T-7.5f)/.32f):0;
    P.Call=T>=1.05f?Sat(1-(T-1.05f)/.75f):0;
    P.Joy=T>=8.04f?Sat(1-(T-8.04f)/.78f):0;
    const float Step=Pulse(9.f,10.f);
    for(int I=0;I<Feet(Id);++I)P.FootZ[I]=Step*(I<2?5.f:-4.f);
    return P;
}
static FEscortPose Stress(int Id,int I)
{
    FEscortPose P;
    P.Id=Id;P.Time=I/137.f;
    const float T=P.Time;
    const auto B=[&](float A){return .5f+.5f*Sin(A*T);};
    P.Speed=B(4.21f)*1450;P.Move=Ease(18,129,P.Speed);
    P.Air=Ease(.87f,.96f,B(9.56f));
    P.Settle=1-P.Move;
    P.Stride=Loop(T*5.47f);
    if(I%7==0) {P.Move=P.Speed=0;P.Pivot=Sin(T*3.f);}
    else P.Pivot=Sin(T*2.65f)*Sat(1-P.Speed/118.f);
    P.Pitch=67*Cos(5.81f*T);P.Yaw=135*Sin(3.89f*T);
    P.Reduced=I%8<2;
    P.Flash=I%8<3?0.f:1.f;
    const auto Kind=(I/19)%5;
    const float T0=Loop(5.32f*T);
    switch(Kind){
        case 0:P.Call=T0;break;
        case 1:P.Joy=T0;break;
        case 2:P.Wind=T0;break;
        case 3:P.Strike=T0;break;
        default:break;
    }
    for(int K=0;K<Feet(Id);++K)P.FootZ[K]=9*Sin(float(K)+3.27f*T);
    return P;
}

static void Probe(int Id,std::ifstream& File,bool Bounds)
{
    std::vector<V> Hull[MaxJoints];
    if(Bounds)
    {
        for(int I=0;I<Count(Id);++I)
        {
            int Num=0;
            if(!(File>>Num)||Num<4||Num>9000)std::exit(2);
            Hull[I].resize(Num);
            for(auto& P:Hull[I])if(!(File>>P.X>>P.Y>>P.Z))std::exit(3);
        }
    }
    float ZMin=1.e6f,RMax=0,ZMax=0,TipLow=1000,TipHigh=0;
    float Short=1,Long=1,Slack=0;
    int MinI=0,MinN=0,Ground=0,LongI=0,ShortI=0;
    for(int Seq=0;Seq<2;++Seq)for(int N=0;N<(Seq?34000:501);++N)
    {
        Frame F;
        const FEscortPose P=Seq?Stress(Id,N):Show(Id,N*.02f);
        Solve(F,P);
        if(!Seq)
            std::printf("%d %d %d %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g",
                Id,N,P.Tier,P.Move,P.Air,P.Wind,P.Strike,P.Joy,P.Call,F.Face,F.Lamp,F.Tip.X,F.Tip.Y,F.Tip.Z);
        CHECK(F.Tip.Len()<115&&std::isfinite(F.Tip.Len())&&F.Face>0&&F.Lamp>0);
        TipLow=std::min(TipLow,F.Tip.Z);TipHigh=std::max(TipHigh,F.Tip.Z);
        float Floor=0;
        for(int I=0;I<Feet(Id);++I)
        {
            const auto A=Foot(Id,I);
            const auto L=Length(Id,I<2);
            const auto* B=&F.Parts[8+I*3];
            CHECK((B[0].Place(L)-B[1].At).Len()<.001f);
            CHECK((B[1].Place(L)-B[2].At).Len()<.001f);
            CHECK(B[2].At.Z>=P.FootZ[I]*(1-P.Air)+A.Z-.001f);
            if(F.Planted[I])
            {
                const auto Error=std::fabs(B[2].At.Z-A.Z-P.FootZ[I]*(1-P.Air));
                Slack=std::max(Slack,Error);++Ground;
                CHECK(Error<.002f);
            }
            Floor=std::min(Floor,P.FootZ[I]*(1-P.Air));
            for(int J=0;J<2;++J)
            {
                if(B[J].SX<Short){Short=B[J].SX;ShortI=8+3*I+J;}
                if(B[J].SX>Long){Long=B[J].SX;LongI=8+3*I+J;}
            }
        }
        for(int I=0;I<Count(Id);++I)
        {
            const Joint& J=F.Parts[I];const V A=J.At;
            CHECK(std::isfinite(J.Pitch+J.Yaw+J.Roll+A.Len()+J.SX+J.SY+J.SZ));
            CHECK(J.SX>.01f&&J.SY>.01f&&J.SZ>.01f);
            if(!Seq)std::printf(" %.7g %.7g %.7g %.7g %.7g %.7g %.7g %.7g %.7g",
                A.X,A.Y,A.Z,J.Pitch,J.Yaw,J.Roll,J.SX,J.SY,J.SZ);
            if(Bounds)
            {
                const V X=J.Place(1)-A,Y=J.Place(0,1)-A,Z=J.Place(0,0,1)-A;
                for(const auto& Q:Hull[I])
                {
                    const V W=A+X*Q.X+Y*Q.Y+Z*Q.Z;
                    const float R2=W.X*W.X+W.Y*W.Y;
                    if(W.Z-Floor<ZMin){ZMin=W.Z-Floor;MinI=I;MinN=N;}
                    ZMax=std::max(ZMax,W.Z);
                    RMax=std::max(RMax,R2);
                }
            }
        }
        if(!Seq)std::printf("\n");
    }
    std::fprintf(stderr,"ID%d 34501 poses, %d plant residual %.6f. Tip Z %.2f..%.2f. Leg scales %.3f (J%d)..%.3f (J%d)\n",Id,Ground,Slack,TipLow,TipHigh,Short,ShortI,Long,LongI);
    if(Bounds)std::fprintf(stderr,"  All meshes minimum z above lowest trace %.4f (J%d N%d), max z %.2f radius %.2f\n",ZMin,MinI,MinN,ZMax,std::sqrt(RMax));
    if(Bounds&&(ZMin<-.003f||ZMax>124.f||RMax>(Id==1?80*80:Id==2?64*64:66*66)))std::exit(8);
}
static void Plants(int Id)
{
    int Checked=0;
    float Worst=0;
    for(bool Turn:{false,true})for(int Hz:{30,48,60,90,120,165,240})
    for(float Speed:{75.f,95.f,114.f,214.f,271.f,410.f,640.f,880.f,1100.f,1450.f})
    {
        const float Rate=std::min(4.1f,Speed/Stride(Id));
        const float R=Id==1?30.f:Id==2?36.f:24.f;
        if(Turn&&Speed>Stride(Id)*4.1f)continue;
        Frame Prev;
        FEscortPose P;
        P.Id=Id;
        if(Turn)P.Pivot=Speed/(4.1f*Stride(Id));
        else {P.Move=1;P.Speed=Speed;}
        for(int I=0;I<Hz*5;++I)
        {
            P.Time=I/float(Hz);
            P.Stride=Loop(P.Time*Rate);
            Frame Next;Solve(Next,P);
            if(I>0)for(int K=0;K<Feet(Id);++K)
            {
                if(!(Prev.Planted[K]&&Next.Planted[K]))continue;
                V A=Prev.Parts[3*K+10].At;
                V B=Next.Parts[3*K+10].At;
                const float L=Speed/Hz;
                if(Turn)B=V{Cos(L/R)*B.X-Sin(L/R)*B.Y,Sin(L/R)*B.X+Cos(L/R)*B.Y,B.Z};
                else B.X+=L;
                Worst=std::max(Worst,(A-B).Len());++Checked;
            }
            Prev=Next;
        }
    }
    std::fprintf(stderr,"ID%d %d planted consecutive foot pairs, worst stationary drift %.5f cm\n",Id,Checked,Worst);
    if(Worst>.003f||Checked<5000)std::exit(7);
}
int main(int argc,char** argv)
{
    std::ifstream File;
    if(argc>1)File.open(argv[1]);
    for(int Id:{1,2,5}){Probe(Id,File,argc>1);Plants(Id);}
}
