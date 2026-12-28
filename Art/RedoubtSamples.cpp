#include "RedoubtMotion.h"
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <limits>

using namespace RedoubtMotion;
#define VERIFY(Q) do {if(!(Q)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#Q);std::exit(1);}}while(false)

static int Tested;
static void verify(int K,float T,int G,float Pitch,float Yaw,float Fire,float HP,float Active,int Frame)
{
    const auto S=Pose(K,T,G,Pitch,Yaw,Fire,HP,Active);
    const auto Again=Pose(K,T,G,Pitch,Yaw,Fire,HP,Active);
    VERIFY(S.Tint>=0&&S.Tint<7&&S.Power>=0&&S.Power<=62);
    VERIFY(S.Rank>=0&&S.Rank<=3);
    VERIFY((S.Rank==0)==(Defense(K)&&G<=0));
    if(Frame>=0)std::printf("%d %d %d %d %d %d",K,Frame,S.Rank,S.Tint,S.Power,Count(K));
    for(int J=0;J<Count(K);++J){
        const auto& V=S.Joint[J];
        const auto& Q=Again.Joint[J];
        VERIFY(std::isfinite(V.X+V.Y+V.Z+V.Pitch+V.Yaw+V.Roll));
        VERIFY(V.X==Q.X&&V.Y==Q.Y&&V.Z==Q.Z&&V.Pitch==Q.Pitch&&V.Yaw==Q.Yaw&&V.Roll==Q.Roll);
        VERIFY(Parent(K,J)<J);
        VERIFY(J?Parent(K,J)>=0:Parent(K,J)==-1);
        if(J)VERIFY(Grade(K,Parent(K,J))<=Grade(K,J));
        if(Frame>=0)std::printf(" %d %d %.8g %.8g %.8g %.8g %.8g %.8g",Parent(K,J),int(Grade(K,J)<=S.Rank),
                                   V.X,V.Y,V.Z,V.Pitch,V.Yaw,V.Roll);
    }
    if(K==Cannon){
        VERIFY(S.Joint[3].Pitch>=-42&&S.Joint[3].Pitch<=72);
        VERIFY(S.Joint[4].X<=0&&S.Joint[4].X>=-8);
        VERIFY(Tip(K).X+S.Joint[4].X>=60&&Tip(K).X+S.Joint[4].X<=68);
    }
    if(K==Coffer&&Active<=.17f)VERIFY(S.Joint[1].Pitch==0);
    if(K==Coffer&&Active>=1)VERIFY(S.Joint[1].Pitch>=88.9f);
    VERIFY(Tip(K).Bone>0&&Tip(K).Bone<Count(K));
    if(Frame>=0)std::puts("");
    ++Tested;
}
int main(int Argc,char**)
{
    VERIFY(Count(-1)==0&&Count(6)==0);
    for(int K=0;K<6;++K){
        const float Bad=std::numeric_limits<float>::quiet_NaN();
        verify(K,Bad,0,Bad,Bad,Bad,Bad,Bad,-1);
        for(int J=0;J<30000;++J)
            verify(K,J*.1137f,J%6-1,-90+float(J%183),J*4.091f,float(J%23)/19,float(J%73)/72,float(J%63)/61,-1);
        for(int J=0;J<(Argc>1?640:300);++J){
            const float T=J/30.f;
            const float Shot=std::max(0.f,1.f-std::fmod(T,.96f)/.35f);
            const int G=J>=190?3:J>=105?2:J>=25?1:0;
            const float Open=Ease((T-2)/1.33f)-Ease((T-6)/1.84f)+Ease((T-8)/1.62f);
            const float E=K==Engine||K==Station?Ease(T*2.f):K==Coffer?Open:1.f;
            const float H=K==Engine?1.f-Ease((T-2)/5)*.91f+Ease((T-7)/1.68f)*.91f:1.f;
            if(Argc>1){
                const float Aim=-42+114*(J%16)/15.f;
                verify(K,J*1.1331f,3,Aim,J*57.07f,((J/16)%5)/4.f,(J/80)%2?1.f:.19f,float((J/160)%4)/3,J);
            }else verify(K,T,G,9+16*std::sin(.98f*T),34*std::sin(T*1.53f),Shot,H,E,J);
        }
    }
    std::fprintf(stderr,"Tested %d analytic poses\n",Tested);
}
