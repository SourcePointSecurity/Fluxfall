#pragma once
#include <cmath>

// No catalog IDs or roll slots are consumed. The old three dies keep their
// original values. The three new ones are licensed on the Expedition profile.
namespace CaravanLaw
{
    enum EDie : int { Giltspike=4, Murmur=5, Cinderwell=6 };
    constexpr int MaxRank=3, MaxDarts=5, BonusAlloy=16, FirstSector=5;
    constexpr bool Signature(int Die){return Die>=Giltspike&&Die<=Cinderwell;}
    constexpr int Shift(int Die){return 2*(Die-Giltspike);}
    constexpr int Level(long long Code,int Die)
    {
        return Code>0&&Signature(Die)?int((Code>>Shift(Die))&3):0;
    }
    constexpr int Discoveries(long long Code)
    {
        return (Level(Code,Giltspike)>0)+(Level(Code,Murmur)>0)+(Level(Code,Cinderwell)>0);
    }
    constexpr int Total(long long Code)
    {
        return Level(Code,Giltspike)+Level(Code,Murmur)+Level(Code,Cinderwell);
    }
    // Three two-bit ranks, with the last credited sector in the upper bits.
    // The cursor makes a replayed award harmless even once the set is full.
    constexpr long long Clean(long long Code,int Sector)
    {
        if(Code<=0)return 0;
        const auto Last=Code>>6;
        if(Last<FirstSector||Last>Sector||Last>2147483647LL)return 0;
        const int Amount=Total(Code);
        if(!Amount||Amount>Last-FirstSector+1)return 0;
        return Discoveries(Code)<3&&Discoveries(Code)!=Amount?0:Code;
    }
    struct FDrop
    {
        long long Book=0;
        int Die=0,Rank=0,Alloy=0;
        constexpr explicit operator bool()const{return Book!=0;}
    };
    constexpr FDrop Grant(long long Saved,int Sector,int Paid,int Kind,int Fitted)
    {
        if(Kind<1||Kind>3||Sector<FirstSector||Sector!=Paid||(Saved>0&&(Saved>>6)>Sector))return {};
        const auto Code=Clean(Saved,Sector);
        if((Code>>6)>=Sector)return {};
        const long long Next=(static_cast<long long>(Sector)<<6)|(Code&63);
        if(Total(Code)==9)return {Next,0,0,BonusAlloy};
        const bool Collect=Discoveries(Code)<3;
        int Pick=Giltspike+Kind-1;
        if(!Collect&&Signature(Fitted)&&Level(Code,Fitted)<MaxRank)Pick=Fitted;
        for(int J=0;J<3;++J)
        {
            const int Die=Giltspike+(Pick-Giltspike+J)%3;
            const int Before=Level(Code,Die);
            if(Collect?Before==0:Before<MaxRank)return {Next+(1LL<<Shift(Die)),Die,Before+1,0};
        }
        return {};
    }
    template<class T> constexpr long long Book(const T& P)
    {
        if constexpr(requires{P.CaravanCores;})
            return P.JourneyId==1?Clean(P.CaravanCores,P.Wave):0;
        else return 0;
    }
    constexpr float Brace(int Rank){return Rank>=3?.32f:.57f;}
    constexpr int Followers(int Rank){return Rank>=2?2:1;}
    constexpr float Reach(int Rank){return Rank>=3?1800.f:1300.f;}
    constexpr int Darts(int Rank){return 2+Rank;}
    constexpr float Radius(int Rank){return Rank>=2?435.f:325.f;}
    constexpr int Pulses(int Rank){return Rank>=3?4:3;}
    constexpr float Duration=5.f;
    constexpr float Recovery=5.5f;
    constexpr float PulseInterval=.70f;
    constexpr float FlightTime=.34f,Stagger=.073f;
    constexpr float LaneRadius=125.f;
    constexpr int TargetsPerPulse=4;
    inline float Power(float DPS,int Die)
    {
        if(!Signature(Die)||!std::isfinite(DPS)||DPS<=0)return 0;
        const float V=DPS*(Die==Giltspike?.56f:Die==Murmur?.158f:.153f);
        return V<200000000.f?V:200000000.f;
    }
    constexpr bool InLane(double Along,double SideSquared,double Max)
    {
        return Along>0&&Along<=Max&&SideSquared>=0&&SideSquared<=LaneRadius*LaneRadius;
    }
    constexpr float Down(float Value,float Step){return Value>Step?Value-Step:0;}
    enum class EHit { None, Spike, Tag, Prime, Move };
    enum class EAction { None, Arm, Unarm, Shoot, Seek, Ignite, Pulse, Expire };
    // A credit arrives in the middle of a pellet loop. This machine records
    // intent only. Damage and actor lookups happen on the following tick.
    struct FDrive
    {
        int Die=0,Rank=0,Load=0,Pulsed=0;
        float Wind=0,Window=0,Delay=0,Gap=0;
        bool Armed=false,Pending=false;
        constexpr void Bind(int InDie,int InRank)
        {
            *this={};
            if(Signature(InDie)&&InRank>0&&InRank<=MaxRank){Die=InDie;Rank=InRank;}
        }
        EHit Contact(float Sight,bool& Used)
        {
            if(!Die||Used||Pending||!std::isfinite(Sight)||Sight<0||Sight>1)return EHit::None;
            if(Die==Giltspike)
            {
                if(!Armed||Sight<.56f)return EHit::None;
                Used=Pending=true;
                return EHit::Spike;
            }
            if(Die==Murmur)
            {
                if(Sight>.42f||Gap>0||Load>=Darts(Rank))return EHit::None;
                Used=true;
                ++Load;Gap=.14f;Window=Duration;
                return EHit::Tag;
            }
            Used=true;
            const bool Fresh=Window<=0;
            Window=Duration;
            return Fresh?EHit::Prime:EHit::Move;
        }
        EAction Step(float Dt,float Sight,bool Reloading,bool Locked)
        {
            if(!Die||!(Dt>0)||!std::isfinite(Dt)||!std::isfinite(Sight))return EAction::None;
            Gap=Down(Gap,Dt);
            if(Pending)
            {
                Pending=Armed=false;Wind=0;
                return EAction::Shoot;
            }
            if(Pulsed>0&&Pulsed<Pulses(Rank))
            {
                Delay-=Dt;
                if(Delay<=0){++Pulsed;Delay+=PulseInterval;return EAction::Pulse;}
            }
            if(Locked)return EAction::None;
            if(Die==Giltspike)
            {
                if(Reloading||Sight<.56f)
                {
                    Wind=0;
                    if(Armed){Armed=false;return EAction::Unarm;}
                }
                else if(!Armed&&Sight>=.68f)
                {
                    Wind+=Dt;
                    if(Wind>=Brace(Rank)){Armed=true;Wind=Brace(Rank);return EAction::Arm;}
                }
            }
            else if(Window>0)
            {
                if(Die==Murmur&&Load>0&&!Reloading&&Sight>=.68f)
                {
                    Window=0;
                    return EAction::Seek;
                }
                if(Die==Cinderwell&&Reloading)
                {
                    Window=0;Pulsed=1;Delay=PulseInterval;
                    return EAction::Ignite;
                }
                Window=Down(Window,Dt);
                if(!Window){Load=0;return EAction::Expire;}
            }
            return EAction::None;
        }
    };
}
