#include "WitnessOptic.h"
#include "AetherKinetics.h"
#include "VanguardRules.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
using namespace VanguardKinetics;
#define VERIFY(X) do{if(!(X)){std::fprintf(stderr,"Failed line %d %s\n",__LINE__,#X);std::exit(1);}}while(false)

static void Print(const FJoint& J,float W=0)
{
    std::printf(" %.7g %.7g %.7g %.7g %.7g %.7g %.7g %.7g",J.P.X,J.P.Y,J.P.Z,J.Pitch,J.Yaw,J.Roll,J.SZ,W);
}
int main()
{
    WitnessOptic::FHit Gate;
    VERIFY(Gate.Touch(10)&&!Gate.Touch(10.1f)&&!Gate.Touch(10.299f)&&Gate.Touch(10.33f));
    for(int Style=0;Style<7;++Style)
    {
        const int Rank=Style<4?0:Style-3;
        const int Kind=Rank?AetherGuard::HostGuild(Rank):Style+1;
        const float Tell=Rank?AetherGuard::Prepare(Rank):Vanguard::Tell(Kind);
        FState D;
        const bool Air=Kind==4;
        float Peak=0,PeakMask=0;
        for(int F=0;F<30210;++F)
        {
            auto Rnd=[](){return float(std::rand())/RAND_MAX;};
            const bool Show=F<210;
            FInput I;
            I.Kind=Kind;
            I.Age=F/30.f;
            I.Seed=.37f;
            I.Step=.26f*F;
            float Lead=0;
            bool Gentle=false;
            if(Show)
            {
                I.Move=Ease((F-14)/10.f)*Ease((60-F)/10.f);
                const float Until=(F>=119?165-F:99-F)/30.f;
                I.Telling=Until>0&&Until<Tell&&F<161;
                I.Wind=I.Telling?1-Until/Tell:0;
                I.Strike=(F>=99&&F<118)?Clamp(.42f+Until,0,.42f):0;
                I.Run=Air&&F>=99&&F<130?Clamp((Rank?.79f:.64f)+(99-F)/30.f):0;
                I.Broken=F>=161?Clamp(1.2f+(161-F)/30.f,0,1.2f):0;
                I.Hurt=F>=161?Clamp(.13f+(161-F)/30.f):0;
                Lead=F>=161?(F-161)/30.f:900;
                I.Mending=Kind==3&&I.Telling;
                I.Lift=Air?(1-Ease((F-96)/12.f)*Ease((135-F)/20.f))*(73+7*std::sin(I.Age*2)):0;
            }
            else
            {
                I.Move=Rnd();I.Wind=Rnd();I.Telling=Rnd()>.35f;
                I.Strike=.42f*Rnd();I.Run=Air?Rnd()*.79f:0;I.Broken=Rnd()>.7f?Rnd():0;
                Lead=Rnd()*.36f;I.Hurt=Clamp(.13f-Lead);Gentle=Rnd()<.33f;I.Lift=Air?Rnd()*86:0;
            }
            FFrame Pose;
            Follow(D,I,Show?1.f/30:0);
            if(Rank)AetherGuard::Pose(Pose,I,D,Show?9:300*Rnd()-150);else Solve(Pose,I,D);
            const auto Base=Pose;
            WitnessOptic::FHit Hit;
            Hit.Touch(I.Age-Lead);
            auto L=WitnessOptic::Detail(Pose,I,Rank,Hit,Gentle);
            VERIFY(WitnessOptic::Index(I.Kind,Rank)==Style);
            VERIFY(L.Blink>=0&&L.Blink<=1&&(!Gentle||L.Blink==0));
            VERIFY(Length(Pose.Tip[0]-Base.Tip[0])==0&&Length(Pose.Tip[1]-Base.Tip[1])==0);
            VERIFY(Pose.Open==Base.Open&&Pose.Rush==Base.Rush&&Pose.Interrupted==Base.Interrupted);
            for(int K=0;K<21;++K)
            {
                auto& Q=Pose.Part[K];
                auto& B=Base.Part[K];
                VERIFY(std::isfinite(Length(Q.At({2,3,5})))&&Q.SZ>0);
                if(K!=1&&K!=2&&K!=3&&K!=17&&K!=18)
                    VERIFY(Length(Q.P-B.P)==0&&B.Pitch==Q.Pitch&&B.Yaw==Q.Yaw&&B.Roll==Q.Roll&&B.SZ==Q.SZ);
            }
            Peak=std::max(Peak,Length(Pose.Part[3].P-V{20,0,164}));
            PeakMask=std::max(PeakMask,Length(Pose.Part[3].P-V{0,0,164}));
            VERIFY(Peak<6&&PeakMask<=24.1f);
            if(Show){
                std::printf("%d %d %d %.7g %.7g %.7g %.7g %d %.7g %.7g",Style,F,Kind,I.Lift,I.Broken,Pose.Open,I.Hurt,int(I.Telling),L.Blink,I.Strike);
                for(int K=0;K<21;++K)Print(Pose.Part[K],(K==15||K==16)?Pose.Twist[K-15]:0.f);
                for(const auto& J:L.Leaf)Print(J);
                for(int K:{1,2,3,17,18})Print(Base.Part[K]);
                std::putchar('\n');
            }
        }
        std::fprintf(stderr,"Style %d max drift %.3f cm and locator %.3f cm\n",Style,Peak,PeakMask);
    }
    std::fprintf(stderr,"PASS 211470 local solves and reference poses\n");
}
