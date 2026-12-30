#pragma once
#include <cmath>

// Four armored duelists for existing, non-principal reinforcement seats.
// The rest of the roster, game difficulty multipliers and layout stream
// never need to know that this ordinary seat is an elite.
namespace SaltVow
{
inline constexpr int Lancer=40,Vane=41,Cantor=42,Mason=43,Count=4;
inline constexpr int Round=3,FirstSound=1568;
inline constexpr double Pi=3.14159265358979323846;
inline constexpr bool Kind(int Id){return Id>=Lancer&&Id<=Mason;}
inline constexpr int Index(int Id){return Kind(Id)?Id-Lancer:0;}
inline constexpr int Cue(int Id,int Step){return Kind(Id)&&Step>=0&&Step<4?FirstSound+4*Index(Id)+Step:-1;}
struct FStyle
{
    const char* Title;
    const char* Hint;
    const char* Piece;
    float Base,Speed,Reach,Wind,Recovery,Damage,Crack;
};
inline constexpr FStyle Styles[Count]={
    {"TIDE LANCER","STEP SIDEWAYS","lance",618.f,324.f,2110.f,1.34f,2.74f,14.f,.165f},
    {"EMBER VANE","LEAVE THE CROSS","vane",571.f,361.f,1840.f,1.43f,2.68f,13.f,.174f},
    {"HALO CANTOR","ENTER OR LEAVE RING","halo",644.f,272.f,2200.f,1.62f,3.28f,15.f,.192f},
    {"QUAY MASON","MOVE IN OR OUT","mason",752.f,243.f,1750.f,1.71f,3.31f,16.f,.203f}
};
inline constexpr const FStyle& Style(int Id){return Styles[Index(Id)];}
inline constexpr unsigned Scramble(unsigned X)
{
    X^=X>>16;X*=0xa24baed5u;X^=X>>13;X*=0x9fb21c65u;
    return X^(X>>17);
}
// Four ordinary signed rooms cover the full cast. Skip the Keep while
// counting appointments. The seed chooses the lead and direction only.
inline constexpr int Guest(unsigned Seed,int Mode,int Sector)
{
    if((Mode!=0&&Mode!=1)||Sector<(Mode==1?5:3)||Sector>=2147483647||
        (Mode==1&&Sector%4==0))return 0;
    const unsigned Offset=Mode==1?unsigned(Sector-5-(Sector-5)/4):unsigned(Sector-3);
    const unsigned Key=Scramble(Seed^0xb67ff1c9u^(unsigned(Mode)*0x68152d4bu));
    return Lancer+int((Key+Offset*((Key&16u)?3u:1u))&3u);
}
inline constexpr bool Seat(int Stage,int Issued,int Total)
{
    return Stage==Round&&Total>=20&&Total<=64&&Issued>=4&&Issued<Total-3;
}
inline constexpr float Health(int Id,float Multiplier,float Output)
{
    if(!Kind(Id)||!(Multiplier>0.f&&Multiplier<1.e10f))return 0.f;
    const float Base=Style(Id).Base*Multiplier;
    const float Target=(Output>0.f&&Output<1.e12f)?Output*(Id==Mason?4.35f:3.8f):0.f;
    const float Max=Base*1.65f;
    return Target<Base?Base:Target>Max?Max:Target;
}

struct FShift
{
    float Along=0,Side=0,Pace=1;
};
inline constexpr FShift Footwork(int Id,float Distance,int Side,int Cast,bool Exposed)
{
    if(Exposed)return {};
    const float Turn=Side<0?-1.f:1.f;
    switch(Id)
    {
    case Lancer:return {Distance<655.f?-.43f:Distance>1390.f?.51f:0.f,.47f*Turn,.87f};
    case Vane:return {Distance<724.f?-.39f:Distance>1180.f?.58f:0.f,.90f*Turn,1.f};
    case Cantor:return {Distance<1100.f?-.52f:Distance>1600.f?.54f:0.f,(Cast%2?.47f:.17f)*Turn,.86f};
    default:return {Distance<396.f?-.31f:Distance>810.f?.62f:0.f,.18f*Turn,.83f};
    }
}

// Planar centimeters along the enemy's aim, then to its right.
struct FPoint
{
    double Along=0.,Across=0.;
    constexpr FPoint operator+(FPoint V)const{return {Along+V.Along,Across+V.Across};}
    constexpr FPoint operator-(FPoint V)const{return {Along-V.Along,Across-V.Across};}
    constexpr FPoint operator*(double Scale)const{return {Along*Scale,Across*Scale};}
    constexpr double Dot(FPoint V)const{return Along*V.Along+Across*V.Across;}
    constexpr double Size2()const{return Dot(*this);}
    constexpr FPoint Turn()const{return {-Across,Along};}
};
inline FPoint Polar(double A,double Radius=1.){return {Radius*std::cos(A),Radius*std::sin(A)};}
struct FMark
{
    FPoint Center,Axis{1.,0.};
    double Radius=0.,Half=0.,Hole=0.;
    constexpr bool Covers(FPoint Test,double Margin=0.)const
    {
        if(!(Radius>Margin&&Margin>=0.))return false;
        const FPoint D=Test-Center;
        const double U=D.Dot(Axis);
        const auto Q=D-Axis*(U>Half?Half:U< -Half?-Half:U);
        const double R=Radius-Margin,H=Hole+Margin,S=Q.Size2();
        return S<=R*R&&(Hole<=0.||S>=H*H);
    }
    // Four quadrants, including both straight sides of a capsule.
    FPoint Outline(double Progress,bool Inside=false)const
    {
        const auto Side=Axis.Turn();
        if(Half==0.)return Center+Polar(Progress*(2.*Pi),Inside?Hole:Radius);
        const double Q=Progress*4.;
        if(Q<1.)
        {
            const double A=Q*Pi;
            return Center+Axis*(Half+Radius*std::sin(A))+Side*(Radius*std::cos(A));
        }
        if(Q<2.)return Center+Axis*(Half*(3.-2.*Q))-Side*Radius;
        if(Q<3.)
        {
            const double A=(Q-2.)*Pi;
            return Center-Axis*(Half+Radius*std::sin(A))-Side*(Radius*std::cos(A));
        }
        return Center+Axis*(Half*(2.*Q-7.))+Side*Radius;
    }
};
struct FPattern
{
    FMark Mark[3]{};
    int Used=0;
    constexpr bool Danger(FPoint Point,double Margin=5.)const
    {
        for(int I=0;I<Used;++I)if(Mark[I].Covers(Point,Margin))return true;
        return false;
    }
};
inline FPattern Paint(int Id,int Beat,bool Late)
{
    FPattern P;
    const double Mirror=Beat%2?-1.:1.;
    if(Id==Lancer)
    {
        P.Used=1;
        P.Mark[0]={{-25.,0.},Polar(Late?Mirror*.23:0.),Late?113.:98.,268.,0.};
    }
    if(Id==Vane)
    {
        P.Used=2;
        for(int I=0;I<2;++I)
        {
            const double Angle=(I?-.25:.25)*Pi+(Late?.19*Mirror:0.);
            P.Mark[I]={{0.,0.},Polar(Angle),Late?72.:64.,225.,0.};
        }
    }
    if(Id==Cantor)
    {
        P.Used=1;
        P.Mark[0]={{0.,216.*Mirror},{1.,0.},Late?328.:310.,0.,Late?115.:130.};
    }
    if(Id==Mason)
    {
        P.Used=3;
        P.Mark[0]={{},{1.,0.},Late?147.:134.,0.,0.};
        for(int I=1;I<3;++I)
            P.Mark[I]={{Late?75.*Mirror:0.,(I==1?1.:-1.)*266.},{1.,0.},120.,0.,0.};
    }
    return P;
}
// In a cramped room, use a smaller visible impact if a normal pattern
// would cross a railing. The full shape can never reappear in that cast.
inline constexpr FPattern Compact()
{
    FPattern P;
    P.Used=1;
    P.Mark[0].Radius=92.;
    return P;
}
struct FContest
{
    int Id=0,Contacts=0;
    float Pressure=0.f,Elapsed=0.f,Duration=0.f;
    bool Live=false,Late=false,Small=false;
    FPattern Pattern;
    void Begin(int Opponent,int Beat,bool Wounded,bool Confined,float Seconds)
    {
        *this={};
        if(!Kind(Opponent)||!(Seconds>=Style(Opponent).Wind&&Seconds<10.f))return;
        Id=Opponent;Late=Wounded;Small=Confined;
        Duration=Seconds;
        Pattern=Small?Compact():Paint(Id,Beat,Late);Live=true;
    }
    constexpr void Advance(float Dt){if(Live&&Dt>0.f&&Dt<=.25f)Elapsed+=Dt;}
    constexpr bool Cancel()
    {
        const bool Was=Live;Live=false;
        return Was;
    }
    constexpr bool Strike(float Ratio,bool Critical,bool Infused,bool Melee)
    {
        if(!Live||!(Ratio>0.f&&Ratio<1.f))return false;
        ++Contacts;
        const float Factor=Melee?2.1f:Infused?1.67f:1.f;
        Pressure+=Ratio*Factor;
        if(!Critical&&Pressure<Style(Id).Crack)return false;
        return Cancel();
    }
    constexpr bool Release(bool Visible)
    {
        // Engine may cancel, shorten or interrupt a tell. Do not release
        // until the original warning has actually been displayed.
        return Cancel()&&Visible&&Elapsed+.015f>=Duration;
    }
    constexpr bool Touch(FPoint Point,double Height,double Deck,bool Sight)const
    {
        return Sight&&Height>=46.&&Height<=139.&&Deck>=-38.&&Deck<=38.&&Pattern.Danger(Point);
    }
};

// Only a live, cleared room can settle. All counters and route signatures
// live inside FOpeningRanks, which is reset on deployment and on retry.
struct FPass
{
    int Mode=-1,Room=0,Seed=0,Lane=0,Gun=-1;
    constexpr bool Same(const FPass& B)const
    {
        return Mode==B.Mode&&Room==B.Room&&Seed==B.Seed&&
            (Mode==0||(Mode==1&&Lane==B.Lane&&Gun==B.Gun));
    }
};
struct FVisit
{
    FPass Started;
    int Id=0,Blade=-1,Breaks=0,Alloy=0,Study=0;
    bool Down=false,Settled=false;
    constexpr bool Appointment(const FPass& Signature,int Item)
    {
        if(Id||Signature.Seed==0||Item<0||
            (Signature.Mode==1&&(Signature.Lane<1||Signature.Lane>2||Signature.Gun<0)))return false;
        Id=Guest(unsigned(Signature.Seed),Signature.Mode,Signature.Room);
        if(!Id)return false;
        Started=Signature;Blade=Item;
        return true;
    }
    constexpr bool Defeat(int Opponent,int Interrupts)
    {
        if(!Kind(Opponent)||Id!=Opponent||Down||Settled||Interrupts<0)return false;
        Down=true;Breaks=Interrupts;return true;
    }
    constexpr bool Close(const FPass& Here,bool Won,bool Rewardable)
    {
        if(!Down||Settled||!Won||!Started.Same(Here)||
            !Kind(Id)||Guest(unsigned(Here.Seed),Here.Mode,Here.Room)!=Id)return false;
        Settled=true;
        return Rewardable;
    }
    constexpr int Metal()const{return Breaks>0?12:7;}
    constexpr int XP()const{return Breaks>0?8:3;}
};
static_assert(Cue(Lancer,0)==1568&&Cue(Mason,3)==1583&&Guest(73,1,4)==0);
}
