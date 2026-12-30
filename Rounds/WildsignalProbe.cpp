// Standalone C++17 motion sweep. The optional output file is a tab-separated
// Blender animation bake. Runtime and source art both consume this solver.
#include "WildsignalPose.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <random>
#include <string>

namespace
{
using namespace WildsignalPose;
struct Frame
{
    float Age=0,Dt=0,Speed=0,Phase=0;
    float Wind=0,Shot=0,Hit=0;
    float Launch=0,Air=0,Land=0;
    float Fold=0,Lean=0,Pitch=0,Stun=0,Guard=0;
    bool Still=false;
};
float Len(FPoint A,FPoint B={})
{
    return std::sqrt((A.X-B.X)*(A.X-B.X)+(A.Y-B.Y)*(A.Y-B.Y)+(A.Z-B.Z)*(A.Z-B.Z));
}
Frame Cycle(int Index)
{
    Frame P;
    P.Age=Index/30.f;P.Dt=1.f/30;
    P.Phase=Index*.39f;
    P.Speed=Index<30?210.f:90.f;
    P.Wind=Index<38?Unit((Index-17)/19.f):0;
    P.Shot=Index>=38?Unit((49-Index)/11.f):0;
    P.Launch=Index<38?Unit((Index-24)/13.f):0;
    P.Air=Unit((Index-38)/18.f);
    P.Land=Index>=56?Unit((69-Index)/13.f):0;
    P.Hit=Index>=69?Unit((82-Index)/13.f):0;
    P.Fold=Unit((Index-76)/13.f)*.75f;
    P.Lean=.32f*std::sin(P.Age*2.f);
    P.Pitch=6.f*std::sin(P.Age*4.f);
    return P;
}
void Print(std::ostream& Out,int Kind,int Index,Frame P)
{
    const auto R=Sample(Kind,P);
    for(int I=0;I<R.Size;++I){
        const auto& J=R.Link[I];
        Out<<Kind<<'\t'<<Index<<'\t'<<I<<'\t'<<J.Parent<<'\t'
            <<J.At.X<<'\t'<<J.At.Y<<'\t'<<J.At.Z<<'\t'
            <<J.Pitch<<'\t'<<J.Yaw<<'\t'<<J.Roll<<'\n';
    }
}
}

int main(int argc,char** argv)
{
    using namespace WildsignalPose;
    std::mt19937 Random(7877);
    auto U=[&](){return (Random()%10001)*.0001f;};
    assert(!Count(0)&&!Count(4)&&Sample(4,Frame{}).Size==0);
    float MinZ=0,TipX=500,KneeSlip=0,LegSpread=0,MaxJitter=0;
    int Checks=0,Poses=0,BadToe=0;
    for(int Kind=1;Kind<=3;++Kind)
    {
        for(int Index=0;Index<48000;++Index){
            Frame P=Cycle(Index%90);
            if(Index>=90){
                P.Age=U()*220;P.Phase=U()*150;P.Speed=U()*770;
                P.Wind=U();P.Shot=U();P.Hit=U();
                P.Launch=U();P.Air=Index%2?U():0;P.Land=U();P.Lean=2*U()-1;
                P.Pitch=U()*125-70;P.Fold=U();P.Stun=U();P.Guard=U();P.Still=Index%20==0;
            }
            const auto R=Sample(Kind,P);
            assert(R.Size==Count(Kind)&&R.Size<=Capacity&&R.Socket<R.Size);
            for(int I=0;I<R.Size;++I){
                const auto& J=R.Link[I];
                assert(J.Parent>=-1&&J.Parent<I);
                const auto V=R.Map(I,{});
                assert(std::isfinite(Len(V))&&Len(V)<181);
                const auto Axis=R.Map(I,{1,0,0});
                assert(std::abs(Len(Axis,V)-1)<.0005f);
                ++Checks;
            }
            const auto M=R.Map(R.Socket,R.Tip);
            assert(M.X>26&&Len(M)<145);
            TipX=std::min(TipX,M.X);
            if(Kind==2){
                for(int I=2;I<R.Size;I+=2){
                    const auto H=R.Link[I].At,K=R.Map(I,{Femur,0,0}),F=R.Map(I+1,{Tibia,0,0});
                    const auto Slip=Len(K,R.Link[I+1].At);
                    KneeSlip=std::max(Slip,KneeSlip);
                    assert(Slip<.002&&std::abs(Len(K,H)-Femur)<.002&&std::abs(Len(K,F)-Tibia)<.002);
                    assert(F.Y*(I<8?-1:1)>25&&F.Z<-43);
                    MinZ=std::min(MinZ,F.Z);LegSpread=std::max(LegSpread,std::abs(F.Y));
                    if(F.Z<-84.66f||(!P.Air&&P.Still&&std::abs(F.Z+84.6f)>.05f))++BadToe;
                    ++Checks;
                }
            }else{
                assert(R.Map(6,{0,-38,0}).Y<R.Map(8,{0,38,0}).Y);
            }
            if(P.Still){
                P.Age+=.42f;P.Phase+=1.6f;
                const auto A=Sample(Kind,P);
                for(int I=0;I<R.Size;++I)MaxJitter=std::max(MaxJitter,Len(R.Map(I,{19,6,2}),A.Map(I,{19,6,2})));
            }
            ++Poses;
        }
    }
    float Skate=0;
    for(int Index=0;Index<2400;++Index){
        Frame P;
        P.Speed=136.f+(Index%302);P.Age=Index/80.f;
        P.Phase=(.56f+.426f*(Index%100)/100.f)*6.28318530718f;
        const auto A=Sample(2,P);
        const float Step=P.Speed/420.f;
        P.Phase+=Step*(6.28318530718f/StepLength);
        P.Age+=1.f/420.f;
        const auto B=Sample(2,P);
        for(int J:{3,7,11}){
            const auto Start=A.Map(J,{Tibia,0,0});
            auto End=B.Map(J,{Tibia,0,0});
            End.X+=Step;
            Skate=std::max(Skate,Len(Start,End));++Checks;
        }
    }
    std::printf("Plant error %.6f cm across 7200 toe samples\n",Skate);
    if(Skate>.0002f)return 4;
    std::printf("Wildsignal %d checks in %d poses, lowest toe %.4f (bad=%d), half spread %.2f, joint separation %.5f cm, muzzle ahead %.2f min, still jitter %.6f\n",Checks,Poses,MinZ,BadToe,LegSpread,KneeSlip,TipX,MaxJitter);
    if(BadToe||MaxJitter>.0001f)return 1;
    if(argc>1){
        std::ofstream Out(argv[1]);
        if(!Out)return 2;
        for(int Kind=1;Kind<=3;++Kind)
            for(int Index=0;Index<90;++Index)Print(Out,Kind,Index,Cycle(Index));
        if(!Out.good())return 3;
    }
    return 0;
}

