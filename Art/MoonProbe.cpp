#include "../Source/Flux/MoonStride.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace MoonStride;
static void Test(bool Ok,const char* Message)
{
    if(!Ok){std::fprintf(stderr,"MoonStrike failed %s\n",Message);std::exit(1);}
}
int main()
{
    for(int T=0;T<3;++T)
    {
        FPose O;FDrive D;
        float Gap=0,Stretch=0,Low=100,MinKnee=999,MinAnkle=999,PlantedError=0;
        int Checks=0;
        auto R=[](){return float(std::rand())/RAND_MAX;};
        for(int F=1;F<=32000;++F)
        {
            FInputs I;I.Form=T;
            const bool Demo=F<=180;
            const float Lead=T==0?.26f:T==1?.32f:.38f;
            if(Demo)
            {
                I.Age=F/30.f;I.Motion=Ease((F-25)/10.f)*Ease((83-F)/9.f);
                I.Stride=.035f*(F<25?0.f:F>80?55.f:F-25.f)*13.f;
                I.Wind=F<110?Ease(1-(110-F)/(30*Lead)):0;
                I.Lunge=F>=110?Clamp(.24f-(F-110)/30.f,0,.24f):0;
                I.Guard=Ease((F-78)/14.f)*Ease((144-F)/18.f);
                I.Turn=I.Motion*std::sin(F*.16f);I.Aim=F<130?1.f:std::sin(F*.09f)*10;
            }
            else
            {
                I.Age=R()*500;I.Motion=R();I.Stride=R()*200;
                I.Wind=R();I.Lunge=R()>.7f?R()*.24f:0;I.Guard=R();
                I.Aim=R()*54-26;I.Turn=R()*2-1;I.Index=F%3;
            }
            D.Follow(I,Demo?1/30.f:0);Shape(O,I,D);
            float Floor[4]{};
            if(!Demo)for(auto& V0:Floor)V0=42*R()-21;
            SetLegs(O,Floor);
            for(int L=0;L<4;++L)
            {
                const auto* J=&O.J[9+L*3];
                for(int N=0;N<2;++N)
                {
                    Gap=std::max(Gap,Length(J[N].At({0,0,-33})-J[N+1].P));
                    Stretch=std::max(Stretch,J[N].SZ);Low=std::min(Low,J[N].SZ);
                }
                Test(J[2].P.Z>=Floor[L]+7.99f,"floor");
                if(O.Planted[L])Test(std::abs(J[2].P.Z-Floor[L]-8)<.001f&&std::abs(J[2].Pitch)<.001f,"planted");
                if(L<2)
                {
                    MinKnee=std::min(MinKnee,Length(J[1].P-J[7].P));
                    MinAnkle=std::min(MinAnkle,Length(J[2].P-J[8].P));
                }
            }
            for(int N=0;N<Count;++N)
            {
                const auto J=O.J[N];const V A=J.At({1,2,3});
                Test(std::isfinite(A.X+A.Y+A.Z)&&Length(A)<205&&J.SZ>0,"transform");
                ++Checks;
                if(Demo)std::printf("%d %d %d %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g %.8g\n",T,F,N,J.P.X,J.P.Y,J.P.Z,J.Pitch,J.Yaw,J.Roll,J.SZ,A.X,A.Y,A.Z);
            }
        }
        for(int L=0;L<4;++L)
        {
            float Start=0;bool Last=false;
            for(int U=0;U<1500;++U)
            {
                FInputs I;I.Form=T;I.Motion=1;I.Stride=.035f*U;
                D.Follow(I,0);Shape(O,I,D);
                const float Anchor=O.Toes[L].X+U;
                if(Last&&O.Planted[L])PlantedError=std::max(PlantedError,std::abs(Anchor-Start));
                Last=O.Planted[L];Start=Anchor;
            }
        }
        Test(MinKnee>=15.99f&&MinAnkle>=21.f,"folded leg clearance");
        Test(PlantedError<.002f&&Gap<.0001f,"stance or segment drift");
        std::fprintf(stderr,"form %d joints %d gap %.7f bone range %.3f..%.3f knee %.2f paw %.2f planted %.6f\n",T,Checks,Gap,Low,Stretch,MinKnee,MinAnkle,PlantedError);
    }
}

