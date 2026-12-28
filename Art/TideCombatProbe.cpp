// Standalone MSVC or C++17 test of the same targeting and pattern code as the engine.
#include "TideDrawing.h"
#include "TideMotion.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <cmath>
using namespace TideGarden;
static int Checks=0,PeakCount=0,Cells=0,Plans=0,Moves=0,Frames=0,DodgeSteps=0,Branches=0;
static void Require(bool Passed,int Line)
{
    ++Checks;
    if(!Passed){std::fprintf(stderr,"Tide combat failed line %d\n",Line);std::abort();}
}
#define REQUIRE(Condition) Require((Condition),__LINE__)
static void Validate(const FClock& S,float Distance)
{
    int Strips=0;
    Draw(S,Distance,0,{123,-155,184},{123,155,184},[&](V A,V B,int Color,float Width)
    {
        REQUIRE(std::isfinite(A.X+A.Y+A.Z+B.X+B.Y+B.Z));
        REQUIRE(SummitAct::Length(A)<8500&&SummitAct::Length(B)<8500);
        REQUIRE(Color>=0&&Color<=4&&Width>=2&&Width<=26);
        ++Strips;
    });
    Strips+=S.Lit()==3?8:S.Lit()?4:0;
    PeakCount=std::max(PeakCount,Strips);
    REQUIRE(Strips<=80);
    if(S.Lit())REQUIRE(Strips>=10);
    ++Frames;
}
static void ProveCell(const FClock& S,float Distance,const FTrace& Warn,const FArea& Q)
{
    ++Cells;
    REQUIRE((S.Live()&Q.Socket)!=0);
    REQUIRE(Q.Width>0&&Q.Height>40&&Q.Height<=300);
    REQUIRE(Q.Travel>=0&&Q.Travel<=1);
    FPlace Mid=Q.P;
    if(Q.Shape==EShape::HalfBloom)
    {
        REQUIRE(!Q.Covers(Q.P,0));
        Mid.Y+=Q.Socket==1?-252.f:252.f;
    }
    REQUIRE(Q.Covers(Mid,0));
    REQUIRE(!Q.Covers(Mid,Q.Height+1)&&!Q.Covers(Mid,-79));
    REQUIRE(!Q.Covers({Distance+6000,0},0));
    REQUIRE(!Q.Covers({0,3000},0));
    if(Q.Shape==EShape::Wake)REQUIRE(!Q.Covers(Mid,77.f));
    bool Seen=false;
    for(int J=0;J<Warn.Num;++J)
    {
        const auto& V0=Warn.Cells[J];
        if(V0.Socket!=Q.Socket)continue;
        REQUIRE(V0.Covers(Mid,0)&&!V0.Active);
        if(Q.Shape==EShape::Wake)
        {
            REQUIRE(std::abs(Mid.X-V0.P.X)+Q.Along<=V0.Along+.01f);
            REQUIRE(Q.Width==V0.Width&&Q.P.Y==V0.P.Y);
        }
        else REQUIRE(Q.P.X==V0.P.X&&Q.P.Y==V0.P.Y&&Q.Width==V0.Width&&Q.Along==V0.Along);
        Seen=true;
    }
    REQUIRE(Seen);
}
static FPlace Escape(const FClock& S)
{
    const float Sgn=S.Turn==4?1.f:-1.f;
    if(S.Zone==0)return {0,S.Move==4?472.f:S.Move==3?348.f:204.f};
    if(S.Zone==1)return S.Move==4?FPlace{0,Sgn*216.f}:FPlace{0,S.Move==3?351.f:226.f};
    if(S.Move==4)return {0,Sgn*199.f};
    return {0,218};
}
static void Sequence(FClock S,float D,int Cuts,int Hz)
{
    const FPlace P={D,0},Step=Escape(S);
    const float T=1.f/Hz;
    const int Live=S.Lit();
    S.Set(EPlay::Tell,ChargeTime(S));
    REQUIRE(ChargeTime(S)>=(Live==3?1.91f:1.35f));
    REQUIRE(!S.Cut(0)&&!S.Cut(3));
    int Broken=0;
    for(int Slot:{1,2})if(Cuts&Slot)
    {
        bool Result=S.Cut(Slot);REQUIRE(Result==bool(Live&Slot));
        if(Result)Broken|=Slot;
        REQUIRE(!S.Cut(Slot));
    }
    REQUIRE(S.Broken==Broken);
    Validate(S,D);
    if(Live==Broken)
    {
        REQUIRE(S.Play==EPlay::Open&&S.Open()>2.4f&&S.Stops==1);
        REQUIRE(!Shapes(S,D,0,0,1).Num);++Branches;return;
    }
    const auto Warning=Shapes(S,D,0,.1f,.1f);
    REQUIRE(!Warning.Contact(P,0)&&Warning.Num==(S.Lit()==3?2:1));
    while(S.Play==EPlay::Tell)Tick(S,T,true,D);
    float Prev=0;
    REQUIRE(S.Play==EPlay::Cast&&S.Strikes==1);
    bool Center=false;
    for(int J=0;S.Play==EPlay::Cast;++J)
    {
        REQUIRE(J<Hz*6);
        if(Hz==20)Validate(S,D);
        const float End=T>=S.Left?1.f:S.U();
        const auto A=Shapes(S,D,0,Prev,End);
        REQUIRE(A.Num>=0&&A.Num<=4);
        for(int K=0;K<A.Num;++K)if(A.Cells[K].Active)ProveCell(S,D,Warning,A.Cells[K]);
        if(A.Contact(P,0))Center=true;
        // Deliberately slower than nominal aimed walking pace. Wait for
        // aim lock plus 300 ms of reaction, then steer in one direction.
        const float Walk=.75f*ChargeTime(S)-.3f+Prev*S.Length;
        const float Travel=std::min(1.f,305.f*Walk/std::abs(Step.Y));
        REQUIRE(!A.Contact(P+Step*Travel,0));++DodgeSteps;
        Prev=S.U();Tick(S,T,true,D);
    }
    if(!Broken)REQUIRE(Center);
    REQUIRE(S.Play==(S.Move==4?EPlay::Open:EPlay::Roam));
    ++Plans;
}
int main()
{
    for(int Z=0;Z<3;++Z)for(int L:{0,2})for(int Phase=0;Phase<3;++Phase)
    {
        FClock C;C.Start(Z,L);C.Stage=Phase;
        for(int J=0;J<60;++J)Tick(C,.05f,false,1400);
        REQUIRE(C.Play==EPlay::Roam&&C.Left>=.34f);
        for(int M=1;M<=4;++M)for(int Turn:{0,4})
        {
            C.Move=M;C.Turn=Turn;C.Set(EPlay::Tell,ChargeTime(C));++Moves;
            REQUIRE(Shapes(C,Range+1,0,0,0).Num==0);
            REQUIRE(Shapes(C,-1,0,0,0).Num==0);
            for(float D:{0.f,40.f,224.f,500.f,975.f,1768.f,2420.f,3911.f,4849.f,6499.f})
                for(int Broken=0;Broken<=3;++Broken)
                    for(int Hz:{20,30,60,144})Sequence(C,D,Broken,Hz);
        }
    }
    std::printf("Garden PASS checks %d cases %d patterns %d interrupted %d hits %d safe samples %d drawn frames %d peak strips %d\n",
        Checks,Moves,Plans,Branches,Cells,DodgeSteps,Frames,PeakCount);
}
