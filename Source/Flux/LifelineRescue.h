#pragma once
#include "LifelineRules.h"

namespace LifelineOps
{
// The operator occupies the last seat. Negative travel means no usable route.
// Human aid requires actual reach. Squadmates walk their routes before they
// can pay a revive, so a planned assignment is never a heal by itself.
struct FRescuePlan
{
    static constexpr int CrewSize=Wing+1;
    int To[CrewSize]={-1,-1,-1,-1};
    int Duty(int Patient)const
    {
        for(int I=0;I<CrewSize;++I)if(To[I]==Patient)return I;
        return -1;
    }
};
struct FRescueGrid
{
    static constexpr int CrewSize=FRescuePlan::CrewSize;
    bool Ready[CrewSize]={};
    float Left[CrewSize]={};
    float Travel[CrewSize][CrewSize]={};
    bool Touch[CrewSize][CrewSize]={};
    bool Pressure=false;
    FRescuePlan Assign(const FRescuePlan& Prior)const
    {
        FRescuePlan Out;
        // A player standing by a casualty keeps hands-on priority without
        // monopolising the rest of the squad. Preserve a treatment in progress.
        if(Ready[Wing])
        {
            int& Pick=Out.To[Wing];
            for(int J=0;J<Wing;++J)
            {
                if(Left[J]<=0||!Touch[Wing][J])continue;
                if(Pick<0||Prior.To[Wing]==J||(Prior.To[Wing]!=Pick&&Left[J]<Left[Pick]))Pick=J;
            }
        }
        int Cover=0;
        for(int I=0;I<Wing;++I)if(Ready[I])++Cover;
        bool Seen[CrewSize]={};
        for(int Row=0;Row<CrewSize&&Cover>0;++Row)
        {
            // Operator first, followed by the shortest bleed window.
            int Patient=-1;
            for(int J=Wing;J>=0;--J)
            {
                if(Seen[J]||Left[J]<=0||Out.Duty(J)>=0)continue;
                if(Patient<0||(Patient!=Wing&&Left[J]<Left[Patient]))Patient=J;
            }
            if(Patient<0)break;
            Seen[Patient]=true;
            // While the operator is down under fire, keep one ally on the
            // attackers unless a second casualty is about to bleed out.
            if(Patient!=Wing&&Pressure&&Cover==1&&Left[Wing]>0&&Left[Patient]>4.f)continue;
            int Best=-1;
            float Cost=0;
            for(int I=0;I<Wing;++I)
            {
                if(!Ready[I]||I==Patient||Out.To[I]>=0||Travel[I][Patient]<0)continue;
                const float Score=Travel[I][Patient]-(I==0?245.f:0.f)
                    -(Prior.To[I]==Patient?560.f:0.f)-(Touch[I][Patient]?1500.f:0.f);
                if(Best<0||Score<Cost){Best=I;Cost=Score;}
            }
            if(Best>=0){Out.To[Best]=Patient;--Cover;}
        }
        return Out;
    }
};
// Add to ordinary target scoring after weapon range, cloak and sight checks.
// A deliberate player designation always outranks these automatic preferences.
constexpr int LiftPriority(int Role,bool Inside,bool Threat,bool Winding,bool Armor)
{
    if(Role==1)return (Inside?5900:0)+(Threat?2100:0)+(Winding?420:0);
    if(Role==2)return (Inside?2250:0)+(Threat?2250:0)+(Winding?1750:0)+(Armor?1100:0);
    return (Inside?3250:0)+(Threat?2700:0)+(Winding?650:0);
}
}
