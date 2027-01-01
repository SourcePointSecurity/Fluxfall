#pragma once
#include <cstdint>

// A field station is a one-use choice for the current encounter. Walking into
// range, jumping, sliding or shooting through a station never chooses a perk.
namespace BreakshorePosts
{
enum class ECard : int {Guard,Spotter,Stride};
enum class EStep : int {Ready,Charged,Carrying,Spent};
enum class EEvent : int {None,Pick,Leave,Single,Pair,Expire};
inline constexpr float LockTime=.45f,HoldTime=1.1f,LinkTime=16.f,FinishTime=.35f;
inline constexpr double Radius=355.,Sight=495.,StandOff=235.;
constexpr unsigned Bit(ECard Card){return 1u<<unsigned(Card);}
constexpr std::uint32_t Mix(std::uint32_t K)
{
    K^=K>>16;K*=0x7feb352du;K^=K>>15;K*=0x846ca68bu;return K^(K>>16);
}
struct FOrder
{
    std::uint32_t Key=0;
    ECard Type[2]{};
    void Deal(std::uint32_t Seed,int Wave,int Journey,int Surge)
    {
        const auto Deck=Mix(Seed+std::uint32_t(Wave)*911382323u+std::uint32_t(Journey)*0x9E3779B9u);
        Key=Mix(Deck+std::uint32_t(Surge)*0x85ebca6bu);
        const unsigned A=(Deck%3u+unsigned(Surge))%3u;
        Type[0]=ECard(A);
        Type[1]=ECard((A+1u+((Deck>>8)&1u))%3u);
    }
};
struct FDecision
{
    EStep State=EStep::Ready;
    int Start=-1,Target=-1;
    float Dwell=0,Left=0;
    bool Lift=false;
    bool Entered()const{return State==EStep::Charged||State==EStep::Carrying;}
    float Goal()const{return State==EStep::Ready?LockTime:State==EStep::Charged?HoldTime:FinishTime;}
    void Interrupt()
    {
        if(State==EStep::Spent)return;
        if(State==EStep::Charged){State=EStep::Ready;Start=-1;}
        Dwell=0;Target=-1;Lift=true;
    }
    EEvent Step(float Dt,int At,bool Held,bool Steady)
    {
        if(!(Dt>0.f&&Dt<=.25f)||State==EStep::Spent)return EEvent::None;
        if(!Held)Lift=false;
        if(State==EStep::Carrying){
            Left-=Dt;
            if(Left<=0){
                *this={};
                Lift=Held;
                return EEvent::Expire;
            }
        }
        const int Pick=At>=0&&At<2&&Held&&Steady&&!Lift?At:-1;
        if(State==EStep::Charged&&Pick!=Start){
            State=EStep::Carrying;Left=LinkTime;Dwell=0;Target=-1;
            return EEvent::Leave;
        }
        if(Pick<0||(State==EStep::Carrying&&Pick==Start)){
            Dwell=0;Target=-1;return EEvent::None;
        }
        if(Target!=Pick){Dwell=0;Target=Pick;}
        Dwell+=Dt;
        if(Dwell+.00001f<Goal())return EEvent::None;
        Dwell=0;
        if(State==EStep::Ready){
            Start=Pick;State=EStep::Charged;
            return EEvent::Pick;
        }
        const bool Both=State==EStep::Carrying;
        State=EStep::Spent;Left=0;
        return Both?EEvent::Pair:EEvent::Single;
    }
};
struct FGrant
{
    unsigned Mask=0;
    float Time=0,Pulse=0;
    int Catch=0,Refund=0;
    bool Has(ECard Card)const{return Time>0&&(Mask&Bit(Card))!=0;}
    void Start(const FOrder& Deal,int Seat,bool Both)
    {
        Mask=Bit(Deal.Type[Seat])|(Both?Bit(Deal.Type[1-Seat]):0u);
        Time=Both?8.f:5.f;Pulse=0;
        Catch=Has(ECard::Guard)?(Both?5:3):0;
        Refund=Has(ECard::Stride)?(Both?2:1):0;
    }
};
}
