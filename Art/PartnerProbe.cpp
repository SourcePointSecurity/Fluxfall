// Offline pose extraction and regression checks. Build through PartnerProbe.cmd.
// The only stand-in for Unreal is the int32 alias required by EscortRig.h.
#include "EscortRig.h"
#include "GroundKinetics.h"
#include "RoostChecks.h"
#include "PetReplyPose.h"
#include "BondPose.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>

namespace GK=GroundKinetics;
namespace FL=SkyPetMotion;
namespace
{
constexpr int Frames=601,Rate=60;
constexpr int Slots=26;
using Joint=GK::Joint;
using Record=std::array<float,16+Slots*9>;
int StudyId=0,Frame=0;
void Check(bool Pass,int Line)
{
    if(!Pass){std::fprintf(stderr,"PartnerProbe failed at %d for pet %d frame %d\n",Line,StudyId,Frame);std::exit(2);}
}
#define REQUIRE(Expr) Check((Expr),__LINE__)

FEscortPose Study(int Index,int N,bool Stress)
{
    using namespace GroundKinetics;
    FEscortPose P;
    P.Id=Index;
    const float T=N/float(Rate);
    P.Time=T;
    P.Bond=T<4?1:T<7?6:12;
    P.Tier=FL::Finish(P.Bond);
    auto Window=[T](float Start,float End){return Ease(Start,Start+.23f,T)*(1-Ease(End-.26f,End,T));};
    auto Decay=[T](float Start,float Span){return T<Start?0.f:Sat(1-(T-Start)/Span);};
    P.Move=Window(1.57f,4.8f);
    P.Speed=(119+391*Ease(2.48f,3.51f,T))*P.Move;
    const float Pace=119/Stride(Index);
    P.Stride=Loop(T*Pace+std::max(T-2.9f,0.f)*(4.1f-Pace));
    P.Air=Window(3.7f,4.39f);
    P.Settle=1-P.Move;
    P.Pivot=.44f*Window(4.87f,5.52f);
    P.Yaw=27*Sin(T*2.08f);
    P.Pitch=10*Cos(T*1.27f);
    P.Wind=T<6?Sat((T-5.67f)/.33f):0;
    P.Strike=Decay(6,.32f);
    P.Call=Decay(.48f,.75f);
    P.Joy=Decay(6.62f,.78f);
    P.LinkLeft=5.f*Decay(7.52f,5.f)*(1-Ease(8.04f,8.17f,T));
    P.AnswerLeft=1.75f*Decay(8.06f,1.75f);
    P.ArtLoad=Ease(8.89f,9.35f,T)*(1-Ease(9.35f,9.59f,T));
    P.ArtPulse=Decay(9.35f,.32f);
    if(Stress)
    {
        P.Time=N/137.f;
        auto Unit=[&](float A){return .5f+.5f*Sin(A*P.Time);};
        P.Speed=Unit(4.21f)*1450;P.Move=Ease(18,129,P.Speed);
        P.Air=Ease(.87f,.96f,Unit(9.56f));
        P.Settle=1-P.Move;P.Stride=Loop(P.Time*5.47f);
        if(N%7==0){P.Move=P.Speed=0;P.Pivot=Sin(P.Time*3);}
        else P.Pivot=Cos(P.Time*2.65f)*Sat(1-P.Speed/118.f);
        P.Pitch=67*Cos(5.81f*P.Time);P.Yaw=135*Sin(3.89f*P.Time);
        P.Reduced=N%8<2;P.Flash=N%8<3?0.f:1.f;
        const int Kind=(N/19)%6;
        const float Wave=Loop(5.32f*P.Time);
        P.Call=Kind==0?Wave:0;
        P.Joy=Kind==1?Wave:0;
        P.Wind=Kind==2?Wave:0;
        P.Strike=Kind==3?Wave:0;
        P.LinkLeft=Kind==4?2*Wave:0;
        P.AnswerLeft=Kind==4?Wave:0;
        P.ArtLoad=Kind==5?Wave:0;
        P.ArtPulse=Kind==5?1-Wave:0;
        for(int K=0;K<Feet(Index);++K)P.FootZ[K]=9*Sin(float(K)+3.27f*P.Time);
    }
    return P;
}

Record Solve(const FEscortPose& P)
{
    const auto Reply=FieldPet::FReplyPose::Sample(P.LinkLeft,P.AnswerLeft,P.Flash,P.Reduced);
    const auto Bond=FieldPet::FBondPose::Sample(P);
    const bool Air=FL::Count(StudyId)>0;
    REQUIRE(Air!=(GK::Count(StudyId)>0));
    const int Count=Air?FL::Count(StudyId):GK::Count(StudyId);
    Record R{};
    R[0]=float(P.Tier);
    R[6]=Air?P.Move*std::sin(P.Time*1.72f)*9:0;
    R[7]=Air?P.Move*std::sin(P.Time*3.07f)*(StudyId==FL::Fin?14.f:17.f):0;
    R[8]=P.Move;R[9]=P.Wind;R[10]=P.Strike;R[11]=P.Joy;
    R[12]=P.ArtLoad;R[13]=P.ArtPulse;R[14]=P.Call;
    auto Put=[&](int Index,const auto& Q)
    {
        const int B=16+Index*9;
        R[B]=Q.At.X;R[B+1]=Q.At.Y;R[B+2]=Q.At.Z;
        R[B+3]=Q.Pitch;R[B+4]=Q.Yaw;R[B+5]=Q.Roll;
        R[B+6]=Q.SX;R[B+7]=Q.SY;R[B+8]=Q.SZ;
        REQUIRE(Q.SX>.01f&&Q.SY>.01f&&Q.SZ>.01f);
        REQUIRE(Q.SX<3.4f&&Q.SY<3.4f&&Q.SZ<3.4f);
        REQUIRE(std::abs(Q.At.X)<110&&std::abs(Q.At.Y)<90&&std::abs(Q.At.Z)<120);
    };
    if(Air)
    {
        auto Out=FL::Solve(StudyId,P,R[6],R[7]);
        const auto A=Out.Place(StudyId,1,FL::Port(StudyId));
        Reply.Sky(StudyId,Out);Bond.Sky(StudyId,Out);
        const auto B=Out.Place(StudyId,1,FL::Port(StudyId));
        REQUIRE(A.X==B.X&&A.Y==B.Y&&A.Z==B.Z);
        R[1]=Out.Eyes;R[2]=Out.Signal;R[3]=A.X;R[4]=A.Y;R[5]=A.Z;
        for(int J=0;J<Count;++J)Put(J,Out.J[J]);
    }
    else
    {
        GK::Frame Out;
        GK::Solve(Out,P);
        const auto Raw=Out;
        Reply.Ground(StudyId,Out);Bond.Ground(StudyId,Out);
        const auto V=GK::PartnerTip(StudyId);
        REQUIRE((Out.Parts[1].Place(V.X,V.Y,V.Z)-Out.Tip).Len()<.001f);
        R[1]=Out.Face;R[2]=Out.Lamp;R[3]=Out.Tip.X;R[4]=Out.Tip.Y;R[5]=Out.Tip.Z;
        for(int J=0;J<Count;++J)Put(J,Out.Parts[J]);
        int Mask=0;
        for(int I=0;I<4;++I)
        {
            const auto* Leg=Out.Parts+8+3*I;
            const float L=GK::Length(StudyId,I<2);
            REQUIRE((Leg[0].Place(L)-Leg[1].At).Len()<.001f);
            REQUIRE((Leg[1].Place(L)-Leg[2].At).Len()<.001f);
            REQUIRE((Leg[2].At-Raw.Parts[10+3*I].At).Len()<.001f);
            if(!Out.Planted[I])continue;
            const auto Ground=Leg[2].Place(0,0,-GK::Foot(StudyId,I).Z);
            REQUIRE(std::abs(Ground.Z-P.FootZ[I])<.018f);
            Mask|=1<<I;
        }
        R[15]=float(Mask);
    }
    for(float V:R)REQUIRE(std::isfinite(V));
    REQUIRE(R[1]>0&&R[2]>0&&R[1]<4&&R[2]<5);
    return R;
}
}

int main(int argc,char** argv)
{
    REQUIRE(argc==2);
    std::ofstream File(argv[1],std::ios::binary);
    REQUIRE(File.good());
    int Checks=0;
    REQUIRE(FL::CheckRig(Checks));
    std::printf("Flight checks %d\n",Checks);
    for(StudyId=6;StudyId<=10;++StudyId)
    {
        float Low=999,High=-999;
        for(Frame=0;Frame<Frames;++Frame)
        {
            auto P=Study(StudyId,Frame,false);
            const auto R=Solve(P);
            P.Low=true;REQUIRE(Solve(P)==R);
            File.write(reinterpret_cast<const char*>(R.data()),std::streamsize(R.size()*sizeof(float)));
            Low=std::min(Low,R[5]);High=std::max(High,R[5]);
        }
        FEscortPose Quiet;Quiet.Id=StudyId;Quiet.Reduced=true;
        const auto Still=Solve(Quiet);
        for(Frame=0;Frame<20000;++Frame)
        {
            auto P=Study(StudyId,Frame,true);
            const auto A=Solve(P);
            P.Low=true;const auto B=Solve(P);
            REQUIRE(A==B);
            Quiet.Time=Frame/229.f;
            REQUIRE(Solve(Quiet)==Still);
        }
        std::printf("Pet %d: %d study frames and %d stress frames; socket range %.2f to %.2f cm\n",StudyId,Frames,Frame,Low,High);
    }
    File.close();REQUIRE(File.good());
    std::puts("PASS near/far, kinematics, exact port, planted feet, reduced idle, motion bounds");
    return 0;
}
