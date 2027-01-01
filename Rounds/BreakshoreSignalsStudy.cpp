// Rounds/BreakshoreSignals.py prepends the shipping arena/navigation adapter.
#include "BreadcrumbPath.h"
#include "BreakshoreSignalsRules.h"
#include "SwarmRules.h"
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <cstdio>

namespace SignalStudy
{
using namespace BreakshoreSignals;
int Seed,Wave,Site,HostId,Course;
void Fail(int Line,const char* Expr)
{
    std::fprintf(stderr,"Signals study FAIL seed=%d wave=%d site=%d host=%d course=%d line=%d %s\n",
        Seed,Wave,Site,HostId,Course,Line,Expr);
    std::exit(1);
}
#define SIGNALS_CHECK(TEST) do{if(!(TEST))SignalStudy::Fail(__LINE__,#TEST);}while(0)
constexpr double Tau=6.283185307179586;
constexpr int Rates[]={12,15,20,24,30,45,60,72,90,120,144,240};
struct FCounts
{
    int Maps=0,Feet=0,Upper=0,Pockets=0,Skip=0,Accepted[2]{},Rotated[2]{},Trials[2]{},Coasts[4]{};
    int Lifted[2]{},Crowded[2]{},Dash=0,Cuts=0,Escapes=0,Stand=0,Both[2]{};
    double Run=0.,Clock=100.,Clear=100.,Turn=100.;
};
FVector Heading(int I,int Count=12)
{
    double Yaw=I*Tau/Count;
    return FVector(std::cos(Yaw),std::sin(Yaw),0.);
}
void Policy()
{
    int Allowed=0;
    for(int Host=0;Host<40;++Host)for(int Pulse=-2;Pulse<=32;++Pulse)
    for(int Mode=-1;Mode<=5;++Mode)for(int Wave:{-1,0,1,2,3,4,9,18,145,400,450,906})
    for(int Bits=0;Bits<8;++Bits)
    {
        bool Need=(Host==17||Host==18)&&Pulse>=0&&Pulse%2==0&&Mode>=0&&Mode<3&&Wave>3&&Bits==1;
        bool Got=Select(Host,Pulse,Mode,Wave,Bits&1,Bits&2,Bits&4);
        SIGNALS_CHECK(Got==Need);
        Allowed+=Got;
    }
    SIGNALS_CHECK(Allowed==2*17*3*7);
    std::printf("Signals policy schedules=%d eligible=%d\n",40*35*7*12*8,Allowed);
}

int SwarmSeat(int Key,int Turn,int Type)
{
    for(int Surge=0;Surge<3;++Surge)for(int J=Surge?0:5;J<Endless::Quota(Turn,Surge);++J)
        if(Endless::Role(Key,Turn,Surge,J,false,{})==Type)return Surge*100+J;
    return -1;
}
void Selectors()
{
    for(int Mode:{0,1,2}){
        const int Stage=Mode==0?4:6;
        int Plan=-1;
        int Key=757;
        for(;Key<200000;++Key){
            Plan=Breakshore::Card(Key+7919u*Stage,Stage);
            if(Mode==1?Plan>=350:Plan!=(Mode==0?420:354))continue;
            if(FluxRun::NextBoss(Key,Stage)==Stage)continue;
            if(Mode==2&&(SwarmSeat(Key,Stage,17)<0||SwarmSeat(Key,Stage,18)<0))continue;
            break;
        }
        SIGNALS_CHECK(Key<200000);
        const auto& Route=Samples::Routes[Mode];
        SIGNALS_CHECK(Route.Seed==Key&&Route.Wave==Stage&&Route.Plan==Plan);
        if(Mode==2)for(int K:{0,1})SIGNALS_CHECK(SwarmSeat(Key,Stage,17+K)==Samples::Seat[K]);
        std::printf("Signals route mode=%d wave=%d plan=%d seed=%d swarm=%d/%d\n",Mode,Stage,Plan,Key,
            SwarmSeat(Key,Stage,17),SwarmSeat(Key,Stage,18));
    }
    for(int Host:{17,18}){
        int Key=1;
        for(;Key<5000;++Key){
            auto Roll=FRandomStream(Key).RandRange(0,99);
            if(Roll==(Host==17?86:90))break;
        }
        SIGNALS_CHECK(Key<5000);
        SIGNALS_CHECK(Key==Samples::Roll[Host-17]);
        std::printf("Signals roll host=%d key=%d\n",Host,Key);
    }
    std::fflush(stdout);
}

void Timing(FCounts& C,const FPlan& P)
{
    // A conservative 310 cm/s aimed walk from rest, .33 s of reaction,
    // acceleration, 35 cm of extra travel and a frame boundary at each end.
    for(int Hz:Rates)
    {
        const double Dt=1./Hz;
        const double Lag=std::ceil(.33*Hz)*Dt;
        auto Walk=[&](double Needed){
            double Speed=0.,D=0.,T=Lag;
            while(D<Needed){
                double End=std::min(310.,Speed+1740.*Dt);
                D+=.5*(Speed+End)*Dt;Speed=End;T+=Dt;
            }
            return T;
        };
        if(P.Blink()){
            double Dist=FVector::Dist2D(P.Origin,P.Pad);
            C.Run=std::max(C.Run,Dist);
            auto End=Walk(Dist-PadRadius+35.);
            C.Clock=std::min(C.Clock,Duration(P.Host)-End);
            SIGNALS_CHECK(End<=Duration(P.Host));
            const auto Axis=(P.Pad-P.Origin).GetSafeNormal2D();
            FVector Prev=P.Origin;
            bool Touched=false;
            for(int I=1;I<=int(Hz*.8)+1;++I){
                const auto Next=P.Origin+Axis*(2550.*I*Dt);
                if(Touch(Prev,Next,P.Pad)){Touched=true;break;}
                Prev=Next;
            }
            SIGNALS_CHECK(Touched);
            ++C.Dash;
        }
        double Last=Duration(P.Host)+RingDelay(P.Host,0);
        double Cost=Walk(FVector::Dist2D(P.Origin,P.Exit)+35.);
        C.Clear=std::min(C.Clear,Last-Cost);
        SIGNALS_CHECK(Cost<Last);
        if(P.Blink()){
            const auto Side=std::abs(Dot(P.Exit-P.Origin,Right(P.Axis)));
            SIGNALS_CHECK(Side>205.);
            auto Bolt=Duration(P.Host)-Walk(184.);
            C.Turn=std::min(C.Turn,Bolt);
            SIGNALS_CHECK(Bolt>0.);
        }
        ++C.Escapes;
    }
}


void Validate(FCounts& C,const FFluxNav& Nav,const FPlan& P,FVector Enemy)
{
    SIGNALS_CHECK(P.Choice>=0&&P.Choice<Attempts&&P.Count(false)==(P.Blink()?2:3));
    SIGNALS_CHECK(std::abs(Dot(P.Axis,P.Axis)-1.)<1.e-7);
    auto CheckPoint=[&](FVector A){
        SIGNALS_CHECK(Nav.Walkable(A)&&Nav.Connected(A)&&std::abs(A.Z-Nav.OnFloor(A).Z)<=2.);
    };
    auto CheckWalk=[&](FVector B){
        for(int K=0;K<=48;++K){
            auto Q=P.Origin+(B-P.Origin)*(K/48.);
            CheckPoint(Q);
        }
    };
    CheckWalk(P.Exit);
    if(P.Blink()){
        CheckWalk(P.Pad);
        auto Walk=(P.Pad-P.Origin).GetSafeNormal2D();
        SIGNALS_CHECK(FVector::Dist2D(P.Pad,Enemy)>300.&&Dot(Walk,P.Axis)>.75);
        SIGNALS_CHECK(Touch(P.Pad,P.Pad,P.Pad));
        SIGNALS_CHECK(Touch(P.Pad-Walk*185.,P.Pad+Walk*185.,P.Pad));
        SIGNALS_CHECK(!Touch(P.Pad-Walk*700.,P.Pad+Walk*700.,P.Pad));
        SIGNALS_CHECK(!Touch(P.Pad+FVector(0.,0.,384.),P.Pad+FVector(0.,0.,384.),P.Pad));
        SIGNALS_CHECK(!Touch(P.Origin,P.Exit,P.Pad));
        SIGNALS_CHECK(RingPower(P.Host)==11.f&&Recovery(P.Host)==2.3f);
    }else{
        SIGNALS_CHECK(P.Count(true)==1&&RingPower(P.Host)==16.f&&Recovery(P.Host)==2.65f);
        SIGNALS_CHECK(FVector::Dist2D(P.Ring[0],P.Origin)==0.);
        ++C.Cuts;
    }
    for(int I=0;I<P.Count();++I){
        auto R=P.Ring[I];
        CheckPoint(R);
        if(P.Blink()){
            SIGNALS_CHECK(FVector::Dist2D(P.Pad,R)>PadRadius+SideRadius+30.);
            SIGNALS_CHECK(RingDelay(P.Host,I)==.98f);
        }else{
            CheckWalk(R);
            if(I)SIGNALS_CHECK(RingDelay(P.Host,I)>RingDelay(P.Host,I-1));
        }
        SIGNALS_CHECK(FVector::Dist2D(R,P.Exit)>P.Radius()+80.);
        for(int J=0;J<I;++J)
            SIGNALS_CHECK(FVector::Dist2D(R,P.Ring[J])>P.Radius()*2+64.);
    }
    Timing(C,P);
}

void Probe(FCounts& C,FFluxNav& Nav,FVector Foot,int Kind)
{
    Site=Kind;
    Foot=Nav.OnFloor(Foot);
    Nav.Update(Foot);
    if(!Nav.Connected(Foot)){++C.Skip;return;}
    ++C.Feet;
    C.Pockets+=Kind==2;
    C.Upper+=Kind==3;
    int Accepted[2]{};
    for(int Host:{Specter,Sapper})for(int K=0;K<12;++K)
    {
        HostId=Host;Course=K;
        auto Enemy=Foot+Heading(K)*(Host==Specter?1260.:1450.);
        // Sample inside the host's actual firing band. Physics, moving
        // blockers and camera frustum are additionally checked in game.
        int J=Host-Specter;
        if(!Nav.Walkable(Enemy)||!Nav.Connected(Enemy))continue;
        for(int V=0;V<(J?3:1);++V)for(int Side:{-1,1}){
            FPlan P;
            ++C.Trials[J];
            auto Velocity=Heading(K+V,19)*(V==0?0.:V==1?345.:970.);
            if(!Survey(Nav,Host,Side,Foot,Enemy,Velocity,P))continue;
            ++Accepted[J];++C.Accepted[J];
            if(Kind==3)++C.Lifted[J];
            if(Kind==2)++C.Crowded[J];
            if(P.Choice)++C.Rotated[J];
            if(J&&!V)++C.Stand;
            Validate(C,Nav,P,Enemy);
        }
    }
    if(!Kind)for(int J:{0,1})C.Both[J]+=Accepted[J]>0;
}

bool Find(const FFluxNav& Nav,int Seed,bool High,FVector& Place)
{
    int N=Nav.Queue.Num(),Best=13;
    for(int Id=Seed%43;Id<N;Id+=std::max(1,N/234)){
        auto A=Nav.Site(Nav.Queue[Id]);
        if((A.Z>=384.)!=High||!Nav.Walkable(A)||A.Size2D()>9010.)continue;
        int Clear=0;
        for(int I=0;I<12&&Clear<Best;++I)
            Clear+=Passage(Nav,A,A+Heading(I)*660.);
        if(Clear&&Clear<Best){Place=A;Best=Clear;}
        if(Best==1)break;
    }
    return Best<=12;
}
}


int main()
{
    using namespace FluxArena;
    using namespace SignalStudy;
    Policy();
    Selectors();
    constexpr bool current=true,prior80=false,prior104=false,prior128=false,prior138=false,prior150=false;
    constexpr bool prior162=false,pinned350=false,legacy=false,pinned=false,highline=false,drift=false;
    constexpr bool relayfall=false,undertow=false,longreach=false,focus=false,onlyAir=false;
    constexpr bool atlasCoast=false,rainAtlas=false,onlyCoast=false;
    constexpr int Deck=Breakshore::Count;
    int scanned=0;
    FCounts counts;
    for(int base:{757,1729,9115}){
        int Visits[Deck]{};
        for(int s=1;s<=Deck;++s){
            // ASSEMBLE MAP
            SignalStudy::Seed=base;SignalStudy::Wave=s;
            ++Visits[yard.District];++counts.Maps;
            ++counts.Coasts[Breakshore::Coast(yard.District)];
            Probe(counts,nav,FVector(0.,0.,0.),0);
            Probe(counts,nav,yard.Sites[(s+base)%5],1);
            FVector Pocket;
            if(Find(nav,s+base,false,Pocket))Probe(counts,nav,Pocket,2);
            if(nav.Height.Num()&&Find(nav,s+base,true,Pocket))Probe(counts,nav,Pocket,3);
        }
        for(int n:Visits)SIGNALS_CHECK(n==1);
        std::printf("Signals seed=%d visits=%d landings=%d salvos=%d\n",base,Deck,counts.Accepted[0],counts.Accepted[1]);
        std::fflush(stdout);
    }
    std::printf("Signals maps=%d coast=%d/%d/%d starts=%d pockets=%d elevated=%d skipped=%d\n",
        counts.Maps,counts.Coasts[1],counts.Coasts[2],counts.Coasts[3],counts.Feet,counts.Pockets,counts.Upper,counts.Skip);
    for(int j:{0,1})std::printf("Signals host=%d eligible=%d accepted=%d redirected=%d central=%d pockets=%d elevated=%d\n",
        17+j,counts.Trials[j],counts.Accepted[j],counts.Rotated[j],counts.Both[j],counts.Crowded[j],counts.Lifted[j]);
    std::printf("Signals minHz=12 maxHz=240 dash=%d escapes=%d cut=%d stationary=%d farthest=%.1f minWalk=%.3f minExit=%.3f minTurn=%.3f\n",
        counts.Dash,counts.Escapes,counts.Cuts,counts.Stand,counts.Run,counts.Clock,counts.Clear,counts.Turn);
    std::fflush(stdout);
    SIGNALS_CHECK(counts.Maps==3*Deck&&counts.Pockets>=counts.Maps-5&&counts.Upper>50);
    for(int k:{1,2,3})SIGNALS_CHECK(counts.Coasts[k]==30);
    for(int j:{0,1}){
        SIGNALS_CHECK(counts.Accepted[j]>10000&&counts.Rotated[j]&&counts.Both[j]>=counts.Maps*9/10);
        SIGNALS_CHECK(counts.Crowded[j]&&counts.Lifted[j]);
    }
    SIGNALS_CHECK(counts.Stand&&counts.Cuts==counts.Accepted[1]&&counts.Dash==counts.Accepted[0]*12);
    SIGNALS_CHECK(counts.Escapes==12*(counts.Accepted[0]+counts.Accepted[1]));
    SIGNALS_CHECK(counts.Clock>.04&&counts.Clear>.1&&counts.Turn>.2);
    std::puts("Signals study PASS");
}
