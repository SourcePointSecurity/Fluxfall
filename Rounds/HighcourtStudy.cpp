#include "HighcourtRules.h"
#include "BreakshoreCounter.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <cstdio>
#include <set>
#include <string>
#include <cmath>
#include <cstdint>
#include <array>

int main(){
    using namespace Highcourt;
    std::uint64_t Tests=0;
    auto Require=[&](bool Good){++Tests;assert(Good);};
    std::set<std::string> Seen;
    std::set<int> Cues;
    for(int I=0;I<Count;++I){
        const auto& D=Cards[I];
        Require(Seen.insert(D.Name).second);
        for(int K=0;K<4;++K){
            Require(Cues.insert(Sound(I,K)).second);
            Require(Sound(I,K)==(I<PriorCount?2423+4*I:I<51?2936+4*(I-36):2872+4*(I-51))+K);
        }
        Require(Trophy(I,true)>Trophy(I,false)&&Allowance(I)>0);
    }
    Require(Seen.size()==54&&Cues.size()==216);
    for(int Host=-4;Host<=115;++Host)for(int Tier=-1;Tier<=4;++Tier){
        int X=Ticket(Host,Tier);
        Require(Valid(X)==(HostIndex(Host)>=0&&Tier>=1&&Tier<=3));
        if(Valid(X))Require(Cards[X].Host==Host);
    }
    for(int K=1;K<=16384;++K){
        const int Seed=int(0x3bd39e10u*unsigned(K));
        for(int Cycle=0;Cycle<4;++Cycle){
            int Hits[Count]{},Plain[18]{};
            for(int H=0;H<18;++H){
                for(int Pass=0;Pass<Variants;++Pass){
                    const int R=Variants*Cycle+Pass;
                    // The new shuffle does not depend on the slot occupied
                    // by a host inside a 15-sector or 48-sector interval.
                    int W=H<15?1+15*R:17+48*R;
                    int Id=Identity(Original[H],Seed,W);
                    int Again=Identity(Original[H],Seed,W+K%(H<15?15:48));
                    Require(Id==Again);
                    if(Id<0){Plain[H]++;continue;}
                    Require(Id<Count&&Cards[Id].Host==Original[H]);
                    Hits[Id]++;
                }
            }
            for(int X:Hits)Require(X==1);
            for(int X:Plain)Require(X==1);
        }
    }
    std::set<std::string> Shapes;
    for(int P=0;P<3;++P)for(int J=0;J<StrikeCount;++J){
        auto A=Draw(EStrike(J),P,1),B=Draw(EStrike(J),P,-1);
        Require(A.Size>0&&A.Size<=FStencil::Capacity&&A.Size==B.Size&&A.In(0.,0.));
        for(int S=0;S<A.Size;++S){
            auto L=A.Stroke[S];
            Require(A.In(L.A,L.B)&&A.In(L.C,L.D)&&A.In((L.A+L.C)/2.,(L.B+L.D)/2.));
        }
        std::string Shape;
        int Bad=0,Good=0;
        for(int X=-1150;X<=1150;X+=15)for(int Y=-1150;Y<=1150;Y+=15){
            bool In=A.In(X,Y);
            Require(In==B.In(X,-Y));
            double Best=1.e9;
            for(int S=0;S<A.Size;++S){
                auto L=A.Stroke[S];
                double DX=L.C-L.A,DY=L.D-L.B,Len=std::hypot(DX,DY);
                double AX=X-L.A,AY=Y-L.B;
                double Along=Len>0?(AX*DX+AY*DY)/Len:0.;
                const auto D=Along<=0?std::hypot(AX,AY):Along>=Len?std::hypot(X-L.C,Y-L.D):
                    std::abs(AX*DY-AY*DX)/Len;
                Best=std::min(Best,D-L.R);
            }
            Require(std::abs(Best)<1.e-6||In==(Best<0.));
            if(X*X+Y*Y<=360*360)(In?Bad:Good)++;
            Shape+=In?'1':'0';
        }
        // All patterns threaten a stationary player and leave a first
        // dodge available in the first 360 cm even at the last threshold.
        Require(Good>=35&&Bad>=100);
        Require(Shapes.insert(Shape).second);
    }
    std::uint64_t Traces=0;
    constexpr int Rates[]={12,18,24,30,45,60,72,90,120,144,240};
    for(int Id=0;Id<Count;++Id)for(int Rate:Rates)for(int P=0;P<3;++P)
    for(int M=0;M<8;++M)for(int Cycle=0;Cycle<6;++Cycle){
        const float Delta=1.f/Rate;
        FClock State;
        State.Start(Id);State.Pass=P;State.Cast=Cycle;
        auto Tick=[&](bool Ready,bool Suspend,bool In,bool Safe,bool Avoid,double Move){
            return State.Advance(Delta,P,Ready,Suspend,In,Safe,Avoid,Move);
        };
        for(int N=0;N<4*Rate;++N)
            Require(Tick(false,false,false,false,false,0)==ESignal::Still);
        Require(Tick(true,false,true,false,false,0)==ESignal::Prime);
        Require(State.Live()&&State.Fraction()==1&&State.Call==Cards[Id].Song[Index(Id,P,Cycle)]);
        int Frames=0;ESignal Last=ESignal::Still;
        while(State.Live()){
            bool Counter=M==7;
            if(Counter)State.Wound(8,100,true);
            if(Counter&&Rival(Id)){
                const auto Method=Cards[Id].Answer;
                const double Far=Method==EBreak::Return&&Frames?0.:452.;
                Last=State.Advance(Delta,P,true,false,Method!=EBreak::Settle,false,false,Far*Far,
                    Method==EBreak::Rush?-Far:Far,Far,0.);
            }else Last=Tick(true,M==1,M!=2,M==3,M==4,Counter?452.*452.:0.);
            if(Counter&&State.Live()&&Cards[Id].Answer==EBreak::Veil&&State.Left<.5f)
                Last=Tick(true,false,true,true,false,0.);
            ++Frames;
            Require(Frames<Rate*4&&State.Fraction()>=0&&State.Fraction()<=1.f);
        }
        if(M==0||M==5||M==6){
            Require(Last==ESignal::Collapse&&State.Hurts==1&&!State.Open());
            Require(std::abs(Frames*Delta-Tell(Id,P))<=Delta+.0004f);
        }else if(M==1)Require(Last==ESignal::Deflect&&!State.Hurts&&!State.Counters);
        else if(M==7)Require(State.Open()&&State.Medal()&&State.Counters==1);
        else Require(!State.Hurts&&(State.Slips+State.Counters)==1);
        Require(State.Turns==1);
        for(int J=0;J<Rate*3;++J)Tick(false,false,true,false,false,0);
        Require(State.Stage==EStep::Ready&&State.Turns==1);
        ++Traces;
    }
    // Exercise the board's actual illustrations against the same moving
    // hit profile used in the game, including two separate shot windows.
    int Guides=0;
    for(int Id=PriorCount;Id<Count;++Id)for(int Rate:Rates)
    for(int Pass=0;Pass<3;++Pass)for(int Cast=0;Cast<6;++Cast){
        FClock S;
        S.Start(Id);S.Pass=Pass;S.Cast=Cast;S.Turns=Cast;S.Left=0;
        const float Dt=1.f/Rate;
        Require(S.Advance(Dt,Pass,true,false,false,false,false,0.)==ESignal::Prime);
        const auto Pattern=Draw(S.Call,Pass,(Id+S.Turns)%2?-1:1);
        Breakshore::FMove Last;
        for(int Frame=0;Frame<Rate*4&&S.Live();++Frame){
            const double P=1.-S.Fraction();
            const auto M=Breakshore::Demonstrate(Id,Pass,S.Turns,P,Pattern);
            const auto Shape=Sweep(Id,Pass,S.Turns,P).Move(Pattern);
            const double Speed=std::hypot(M.X-Last.X,M.Y-Last.Y)/Dt;
            if(M.Shoot&&!Last.Shoot)S.Wound(2.f,100.f,false);
            Require(Speed<1060.);
            S.Advance(Dt,Pass,true,false,Shape.In(M.X,M.Y),false,false,M.X*M.X+M.Y*M.Y,M.X,M.Y,Speed);
            Last=M;
        }
        Require(S.Open()&&S.Counters==1&&!S.Hurts);
        ++Guides;
    }
    std::printf("Breakshore PASS %d live counter illustrations\n",Guides);
    std::printf("Highcourt PASS %zu challengers, %zu cues, %zu danger maps, %llu rotations at 12-240 Hz / %llu checks\n",
           Seen.size(),Cues.size(),Shapes.size(),Traces,Tests);
}
