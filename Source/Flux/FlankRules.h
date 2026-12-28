#pragma once
namespace FlankRules
{
constexpr bool Family(int T){return T==7||T==9||T==10||T==15||T==16||T==18||T==19;}
constexpr bool Heavy(int T){return T==7||T==16||T==18||T==19;}
constexpr bool Partner(int T){return T==9||T==10||T==15||T==18||T==19;}
constexpr bool Allowed(int Wave,bool Fallback,bool Practice,bool Warden)
{
    return Wave>=6&&!Fallback&&!Practice&&!Warden;
}
constexpr float Warning(int T)
{
    return T==19?.90f:T==18?.86f:T==16?.79f:T==10?.72f:T==7?.62f:.60f;
}
constexpr float Recovery(int T)
{
    return T==7?1.50f:T==9?1.35f:T==10?1.90f:T==15?2.70f:T==16?2.f:T==18?2.65f:3.f;
}
constexpr float Tail(int T){return T==19?1.72f:T==18?1.38f:T==16?1.11f:T==7?.62f:.22f;}
constexpr float Pace(int T){return T==9?.72f:T==10||T==18?.45f:.41f;}
constexpr float Cycle=.83f;
constexpr float Stall=.39f;
constexpr int Rings(bool Moving,bool Pressed){return !Moving?1:Pressed?2:3;}
// Reservations only close an existing opening. They cannot grant permission
// to fire, reduce a normal cooldown, or replace the global pressure budget.
struct FGate
{
    float Start=0,Danger=0;
    bool Accept(float Time,int Type,bool Bound,bool Threat,bool UnderFire)const
    {
        if(!Family(Type))return true;
        if(Time<Start)return false;
        if(!Heavy(Type))return true;
        return !Bound&&!Threat&&!UnderFire&&Time>=Danger;
    }
    void Book(float Time,int Type,bool Pressed)
    {
        Start=Time+(Pressed?.48f:.31f);
        if(Heavy(Type))Danger=Time+Warning(Type)+Tail(Type);
    }
};
// A short lateral route must improve separation from the leader's lane,
// stay in view and avoid closing the distance for a point blank ambush.
constexpr bool Post(double OldSeparation,double NewSeparation,double OldRange,double NewRange,
                    double Cone,double Room,double Rise)
{
    return Cone>.52&&Room>=144&&Rise>=-38&&Rise<=38&&NewSeparation>=OldSeparation+82
        &&NewRange>=OldRange-32&&NewRange<=OldRange+120&&NewRange>=440;
}
constexpr bool Interrupt(bool Stunned,bool Working,bool Open,bool Live)
{
    return !Live||Stunned||!Working||!Open;
}
}
