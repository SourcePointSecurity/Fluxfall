#pragma once
#include <cmath>
namespace VaultPlan
{
// Presentation consumes the authoritative room snapshot. No timer here can
// unlock, grant or reopen anything, including after a checkpoint reload.
struct FMotion
{
    int Done=0,Linked=0,Focus=0;
    bool Chest=false,Exit=false;
    double Time=0.,Opened=0.,Raised=0.,Next=-1.;
    double Phase[3]{},At[3]{};
    static double Ease(double T)
    {
        return T<=0.?0.:T>=1.?1.:T*T*(3.-2.*T);
    }
    bool Set(int LinkedCount,bool Claimed,bool Ready,int Lamps=-1,int Goal=-2)
    {
        if(LinkedCount<0||LinkedCount>3||LinkedCount<Done)return false;
        if(Lamps==-1)Lamps=(1<<LinkedCount)-1;
        if(Goal==-2)Goal=LinkedCount==3?-1:LinkedCount;
        if(Lamps<0||Lamps>7||(Lamps&Linked)!=Linked||Goal< -1||Goal>2)return false;
        if(Goal>=0&&(Lamps&(1<<Goal)))return false;
        if((Lamps&1)+((Lamps>>1)&1)+((Lamps>>2)&1)!=LinkedCount)return false;
        bool Updated=Linked!=Lamps||Focus!=Goal;
        Linked=Lamps;Focus=Goal;
        if(LinkedCount>Done)
        {
            for(int K=Done;K<LinkedCount;++K)At[K]=Time;
            if(Time>.18)Next=Time+.72;
            else for(int K=Done;K<LinkedCount;++K)At[K]=Time-2.;
            Done=LinkedCount;Updated=true;
        }
        if(Claimed&&!Chest){Chest=true;Opened=Time>.18?Time:Time-2.;Updated=true;}
        if(Ready&&!Exit){Exit=true;Raised=Time>.18?Time:Time-2.;Updated=true;}
        return Updated;
    }
    bool Step(double Dt)
    {
        if(!(Dt>0.))return false;
        Time+=Dt;
        for(int K=0;K<3;++K)
            Phase[K]=K<Done?Ease((Time-At[K])*.82):0.;
        if(Next<0.||Time<Next)return false;
        Next=-1.;return true;
    }
    double Lid()const{return Chest?Ease((Time-Opened)*1.91):0.;}
    double Gate()const{return Exit?Ease((Time-Raised)*1.1):0.;}
};
}
