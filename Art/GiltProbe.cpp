#include "../Source/Flux/AetherKinetics.h"
#include "VanguardRules.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace VanguardKinetics;
void Check(bool OK,const char* Why){if(!OK){std::fprintf(stderr,"Failed: %s\n",Why);std::exit(1);}}
int main()
{
    int Census[4]={},Checks=0;
    for(unsigned Seed=0;Seed<512;++Seed)
    {
        for(int Wave=1;Wave<=240;++Wave)
        {
            const int Guild=Vanguard::Appointment(Seed,Wave);
            const int Job=AetherGuard::Rank(1,Wave,Guild,false);
            Check(!AetherGuard::Rank(1,Wave,Guild,true),"classic");
            Check(!AetherGuard::Rank(0,Wave,Guild,false),"campaign");
            Check(!AetherGuard::Rank(2,Wave,Guild,false),"swarm");
            Check(bool(Job)==(Wave>=13&&Guild!=0&&Guild!=3),"schedule");
            Check(!Job||AetherGuard::HostGuild(Job)==Guild,"guild");
            Check(!Job||AetherGuard::Prepare(Job)>Vanguard::Tell(Guild),"tell time");
            ++Census[Job];++Checks;
        }
    }
    std::fprintf(stderr,"Scheduling %d slots: %d Vesper %d Piledriver %d Harrier\n",Checks,Census[1],Census[2],Census[3]);
    int Feet=0;
    float Slide=0;
    for(int Kind:{1,2,4})
    {
        for(int Deg=-180;Deg<=180;Deg+=5)
        {
            const float X=std::cos(Deg*Rad),Y=std::sin(Deg*Rad);
            const float Span=AetherGuard::ReachStep(Kind,Y);
            FInput T;T.Kind=Kind;T.Move=1.f;
            FState Drive;V Begin{};
            for(int Frame=0;Frame<=120;++Frame)
            {
                const float Phase=Frame/120.f;
                T.Step=Phase*.5f*Tau;
                FFrame Test;
                Follow(Drive,T,0);AetherGuard::Pose(Test,T,Drive,float(Deg));
                const V Foot=Test.Part[9].P+V{X,Y,0}*(2*Span*Phase);
                if(Frame==0)Begin=Foot;
                Slide=std::max(Slide,Length(Foot-Begin));
                Check(Length(Test.Part[9].P-Test.Part[10].P)>20,"foot separation");
                ++Feet;
            }
        }
        float Peak=0,Drift=0,Min=999,Gap=0;
        FFrame P;FState D;
        for(int F=1;F<=32000;++F)
        {
            const bool Demo=F<=210;
            auto Rnd=[](){return float(std::rand())/RAND_MAX;};
            FInput I;I.Kind=Kind;
            const float Lead=AetherGuard::Prepare(Kind==4?3:Kind);
            if(Demo)
            {
                I.Age=F/30.f;I.Step=.29f*F;I.Move=Ease((F-10)/11.f)*Ease((65-F)/14.f);
                const float At=(F>=138?187-F:111-F)/30.f;
                I.Telling=At>0&&At<Lead;I.Wind=I.Telling?1-At/Lead:0;
                I.Strike=F>=111&&F<128?Clamp(.42f+At,0,.42f):0;
                I.Run=Kind==4&&F>=111&&F<136?Clamp(.79f+At,0,.79f):0;
                I.Broken=F>=174?1.4f-(F-174)/30.f:0;
                if(I.Broken>0){I.Telling=false;I.Wind=0;}
                I.Mending=Kind==3&&I.Telling;
                I.Lift=Kind==4?86*Ease((F-1)/27.f)*Ease((135-F)/18.f):0;
                if(F>=174&&F<179)I.Hurt=(179-F)*.026f;
            }
            else
            {
                I.Telling=Rnd()>.55f;I.Wind=I.Telling?Rnd():0;I.Mending=Kind==3&&I.Telling;
                I.Strike=!I.Telling?Rnd()*.42f:0;I.Run=Kind==4&&!I.Telling?Rnd()*.79f:0;
                I.Hurt=Rnd()*.13f;I.Move=Rnd();I.Broken=Rnd()>.8f?Rnd()*1.4f:0;
                I.Age=Rnd()*720;I.Step=Rnd()*400;I.Seed=Rnd()*6;I.Lift=Kind==4?Rnd()*86:0;
            }
            Follow(D,I,Demo?1.f/30:0);AetherGuard::Pose(P,I,D);
            for(int J=0;J<Count;++J)
            {
                const auto& Q=P.Part[J];
                const float Twist=J==15||J==16?P.Twist[J-15]:0;
                const float C=std::cos(Twist*Rad),S=std::sin(Twist*Rad);
                const auto A=Q.At({C-S*2,S+C*2,3});
                Check(std::isfinite(Length(A))&&Length(A)<235&&Q.SZ>0,"joint");
                if(J==3)Drift=std::max(Drift,Length(Q.P-V{20,0,164}));
                if(J>=5&&J<=8)Gap=std::max(Gap,Length(Q.At({0,0,-33})-P.Part[J+2].P));
                Peak=std::max(Peak,std::abs(Q.P.Y));Min=std::min(Min,Q.P.Z);
                if(Demo)std::printf("%d %d %d %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g\n",
                    Kind,F,J,Q.P.X,Q.P.Y,Q.P.Z,Q.Pitch,Q.Yaw,Q.Roll,Q.SZ,Twist,A.X,A.Y,A.Z,I.Lift,I.Wind,I.Broken);
            }
        }
        std::fprintf(stderr,"Kind %d lateral socket %.3f minimum ankle %.4f max eye drift %.5f leg gap %.8f\n",Kind,Peak,Min,Drift,Gap);
        Check(Drift<5&&Gap<.00006f&&Peak<=72&&Min>=9.999f,"bounds");
    }
    std::fprintf(stderr,"Planted foot %d checks, drift %.8f cm\n",Feet,Slide);
    Check(Slide<.0001f,"foot slide");
}
