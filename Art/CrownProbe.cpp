// Offline production solver samples and invariants. This is a small standalone
// C++ test, with no dependency on the Unreal engine or any user save.
#include "../Source/Flux/ArcShowMotion.h"
#include <cstdio>
#include <cstdlib>
using namespace FathomMotion;
static void Check(bool Ok,const char* Msg)
{
    if(!Ok){std::fprintf(stderr,"%s\n",Msg);std::exit(2);}
}
static void Row(int Family,int Kind,int Focus,int Frame,int Fov,FLayer P)
{
    Check(std::isfinite(P.X+P.Y+P.Z+P.Size+P.Light+P.Roll+P.Yaw+P.Pitch+P.Height),"Nonfinite pose");
    Check(P.Size>=0&&P.Height>=0&&P.Light>=0&&P.Light<6,"Invalid visual envelope");
    std::printf("%d %d %d %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",Family,Kind,Focus,Frame,Fov,
        P.X,P.Y,P.Z,P.Pitch,P.Yaw,P.Roll,P.Size,P.Height,P.Light);
}
int main()
{
    const int Zoom[]={24,34,42,55,68,94,104};
    for(int S=0;S<6;++S)for(int F=0;F<2;++F)
    {
        for(int K=0;K<2;++K)for(int V:Zoom)for(int N=0;N<=48;++N)
        {
            const auto P=Palm(S,K!=0,N/120.f,float(V),F!=0);
            if(N==0||N>=46)Check(P.Size==0,"Palm outside gesture");
            if(N>=11&&N<=25)Check(P.Size>.17f,"Missing held prop");
            if(P.Size>0)Check(P.X>35 && (P.Y+(S<4?6.1f:6.91f)*P.Size)/P.X<(S<4?-.08f:-.032f),"Crosshair clearance");
            Row(S,K,F,N,V,P);
        }
        if(S>=4)continue;
        for(int K=0;K<2;++K)for(int N=0;N<=120;++N)
        {
            const auto E=S==0?Flash:S==1?Burst:S==2?Storm:K?Claw:Summon;
            const float Life=S==2?2.f:Duration(E),Time=N/60.f;
            const auto P=World(E,K!=0,Time,Life-Time,1,F!=0);
            if(Time>=Life)Check(P.Size==0,"Stale impact");
            Row(S,K+2,F,N,0,P);
        }
    }
    for(int N=0;N<=108;++N)
        Row(1,4,1,N,0,World(Snare,true,N/60.f,1.8f-N/60.f,1,true));
    std::fprintf(stderr,"Motion study passed\n");
}

