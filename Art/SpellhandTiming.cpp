// Motion keys for a shared Blender/engine comparison.
#include "SpellhandMotion.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cmath>
namespace
{
#define OK(expr) do {if(!(expr)){std::fprintf(stderr,"failed line %d\n",__LINE__);std::exit(1);}}while(false)
}
int main()
{
    using namespace Spellhand;
    int count=0,shown=0;
    for(int s=0;s<3;s++)for(int scenario=0;scenario<Calls+2;scenario++)for(bool dual:{false,true})
    for(bool still:{false,true})for(int cone:{24,40,46,47,52,55,58,63,68,73,78,83,89,94,103,120})
    for(int i=0;i<=80;i++)
    {
        const int k=scenario>=Calls?Operator:scenario;
        const int h=scenario>=Calls?scenario-Operator:k==0||k==5||k==7||k==Mend?Bowl:k==3||k==4||k==6||k==Pulse||k==Operator?Fan:Finger;
        const float t=i/80.f;
        const auto p=Sample(s,k,h,.4f*(1-t),float(cone),dual,still);
        ++count;
        if(i<=18||i>=54||cone<47)OK(!p.Size);
        if(i>26&&i<44&&cone>=47)OK(p.Size>0);
        if(still)OK(p.Index==0&&p.Twist==0&&p.Draw==0&&p.Sweep==0&&p.Roll==(p.Size>0.f&&s==2?29.f:0.f));
        if(p.Size<=0)continue;
        ++shown;
        OK(p.Size<=1.1f&&p.X>30&&p.X<36&&p.Y/p.X<-.245f);
        OK(p.Power>=0&&p.Power<3.f&&p.Flare>=0&&p.Flare<101.f);
        const auto a=FathomMotion::Palm(k,false,t*.4f,float(cone),false);
        const auto b=FathomMotion::Palm(k,true,t*.4f,float(cone),false);
        std::printf("%d %d %d %d %d %d %d",s,scenario,h,int(dual),int(still),cone,i);
        for(float v:{p.X,p.Y,p.Z,p.Pitch,p.Yaw,p.Roll,p.Size,p.Flare,p.Tip,p.Power,p.Draw,p.Across,
                    p.Rise,p.Bend,p.Sweep,p.Twist,p.Index,a.X,a.Y,a.Z,a.Pitch,a.Yaw,a.Roll,a.Size,
                    b.X,b.Y,b.Z,b.Pitch,b.Yaw,b.Roll,b.Size})
        {
            OK(std::isfinite(v));std::printf(" %.8g",double(v));
        }
        std::printf("\n");
    }
    std::fprintf(stderr,"PASS %d samples, %d visible, quiet and full motion.\n",count,shown);
}
