#pragma once
#include "SummitRules.h"

namespace TandemRun
{
    constexpr int Ceiling=2147483647;
    constexpr bool Valid(int N){return N>=0&&N<3;}
    // Perfect execution accelerates the hunt. Six ordinary completions at
    // one summit reach the same top reward even without precision timing.
    constexpr int Floor(int Prior,int Risk,int Gold){
        return Prior>=5||(Risk==2&&Gold==3)?11:10;
    }
    constexpr int Stars(int Risk,int Gold){return 1+Risk*4+Gold;}
    template<class S> int Clears(const S& P,int Z)
    {
        if(!Valid(Z)||!P.Tandem.Won.IsValidIndex(Z))return 0;
        const int Peaks=SummitRules::Wins(P,Z);
        const int Counted=P.Tandem.Won[Z];
        // At least one standard win precedes every team record. A bad count
        // cannot be promoted to a full ledger by clamping it to all prior wins.
        return Counted>0&&Counted<Peaks?Counted:0;
    }
    template<class S> int Best(const S& P,int Z)
    {
        if(!Clears(P,Z)||!P.Tandem.Best.IsValidIndex(Z))return 0;
        const int Score=P.Tandem.Best[Z];
        if(Score<1||Score>12)return 0;
        // A difficulty must have been available before the credited win.
        // Preserve a valid team count even if the trophy field was damaged.
        return (Score-1)/4<=SummitRules::Rank(SummitRules::Wins(P,Z)-1)?Score:0;
    }
    template<class S> void Close(S& P)
    {
        auto& T=P.Tandem;
        T.Sector=T.Risk=T.Prior=T.Clears=0; T.Venue=T.Target=-1;
    }
    template<class S> bool Ready(const S& P,int Z,int T,int Gun)
    {
        return SummitRules::Wins(P,Z)>0&&SummitRules::Wins(P,Z)<Ceiling&&SummitRules::CanEnter(P,Z,T,Gun);
    }
    template<class S> bool Enlisted(const S& P)
    {
        const auto& T=P.Tandem;
        return T.Sector>0&&T.Sector==P.Wave&&T.Venue==P.PeakZone&&T.Risk==P.PeakRisk&&T.Target==P.PeakGun&&
            T.Prior==SummitRules::Wins(P,T.Venue)&&T.Clears==Clears(P,T.Venue)&&
            SummitRules::Active(P)&&Ready(P,T.Venue,T.Risk,T.Target);
    }
    template<class S> void Repair(S& P)
    {
        if(P.JourneyId!=1)return;
        auto& T=P.Tandem;
        T.Won.SetNumZeroed(3);T.Best.SetNumZeroed(3);
        for(int I=0;I<3;++I){
            T.Won[I]=Clears(P,I);
            T.Best[I]=Best(P,I);
        }
        if(!Enlisted(P))Close(P);
    }
    template<class S> bool Book(S& P,int Z,int Risk,int Target,bool Team)
    {
        if(Team&&!Ready(P,Z,Risk,Target))return false;
        if(!SummitRules::Open(P,Z,Risk,Target))return false;
        Close(P);
        if(Team){
            auto& T=P.Tandem;
            T.Sector=P.Wave; T.Venue=Z; T.Risk=Risk; T.Target=Target;
            T.Prior=SummitRules::Wins(P,Z);T.Clears=Clears(P,Z);
        }
        return true;
    }
    template<class S> bool Authorized(const S& P,const SummitRules::FOrder& Order,int Marks,int Gold)
    {
        if(!Order.Match(P)||Marks<0||Marks>3)return false;
        if(Gold==-1)return !P.Tandem.Sector;
        return Gold>=0&&Gold<=3&&Marks==3&&Enlisted(P)&&
            P.Tandem.Won.IsValidIndex(Order.Zone)&&P.Tandem.Best.IsValidIndex(Order.Zone);
    }
    // Validate first. This and the base reward then commit in the same save.
    template<class S> void Record(S& P,const SummitRules::FOrder& Order,int Gold,SummitRules::FPrize& Reward)
    {
        if(Gold>=0){
            const int Z=Order.Zone,Risk=Order.Threat,N=Clears(P,Z);
            const int Grade=Floor(N,Risk,Gold);
            auto& T=P.Tandem;
            const int Rank=Stars(Risk,Gold);
            if(Reward.Grade<Grade)Reward.Grade=Grade;
            Reward.Floor=Grade;
            const int Extra=50+Risk*20+Gold*20,Room=Ceiling-P.Alloy-Reward.Metal;
            Reward.Metal+=Room<Extra?Room:Extra;
            T.Best[Z]=Best(P,Z)>Rank?Best(P,Z):Rank;
            T.Won[Z]=N+1;
        }
        Close(P);
    }
}
