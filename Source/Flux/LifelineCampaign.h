#pragma once

namespace LifelineOps
{
namespace Road
{
// Twelve rosters, ten encounters each. IDs below 100 remain the stock
// regulars. Higher IDs are local dispatch tickets, never indices into the
// stock health / animation / attack tables.
constexpr int Fronts=12,Length=10,Stages=Fronts*Length,Guests=20;
enum ECondition : int { Patrol, Ambush, Reinforced, Airlift, Convoy, Static, Crossfire, Relief, Overrun, LastStand };
struct FSector
{
    int Regular[6];
    int Visitor[4];
    int Warden;
};
constexpr FSector Districts[]={
    {{0,1,2,3,4,7},     {132,131,121,101},5},
    {{0,1,7,8,9,10},    {112,133,123,104},6},
    {{1,2,4,9,15,16},   {111,135,134,102},11},
    {{0,3,8,17,18,20},  {123,122,121,124},12},
    {{1,4,9,10,15,19},  {103,113,124,134},13},
    {{2,3,7,16,20,27},  {131,141,133,142},14},
    {{0,1,8,17,19,28},  {132,135,143,144},21},
    {{2,4,7,9,18,29},   {111,112,113,102},23},
    {{0,1,10,16,27,28}, {104,103,101,102},25},
    {{3,7,8,15,20,29},  {142,141,144,143},30},
    {{0,2,9,17,27,29},  {124,143,104,111},31},
    {{1,4,16,19,28,29}, {144,113,123,103},32}
};
static_assert(sizeof(Districts)/sizeof(Districts[0])==Fronts);
constexpr int GuestsById[]={101,102,103,104,111,112,113,121,122,123,124,131,132,133,134,135,141,142,143,144};
static_assert(sizeof(GuestsById)/sizeof(GuestsById[0])==Guests);
constexpr int Stage(int Wave){return Wave<1?1:1+(Wave-1)%Stages;}
constexpr int Cycle(int Wave){return Wave<1?0:(Wave-1)/Stages;}
constexpr int Front(int Wave){return (Stage(Wave)-1)/Length;}
constexpr int Slot(int Wave){return (Stage(Wave)-1)%Length;}
constexpr int Veteran(int Wave){return Wave<=1?0:Wave>Stages?Fronts:(Wave-1)/Length;}
constexpr bool Final(int Wave){return Slot(Wave)==Length-1;}
constexpr const FSector& Group(int Wave){return Districts[Front(Wave)];}
constexpr ECondition Rule(int Wave)
{
    // Rotate the nine field conditions with each new roster. The tenth
    // encounter is always the named commander of that sector.
    return Final(Wave)?LastStand:ECondition((Slot(Wave)+Front(Wave)*5)%9);
}
constexpr int Risk(int Wave){return Final(Wave)?3:Slot(Wave)==4?2:0;}
constexpr bool Ordinary(int K)
{
    return (K>=0&&K<=4)||(K>=7&&K<=10)||(K>=15&&K<=20)||(K>=27&&K<=29);
}
constexpr bool Ecological(int Code){return (Code>=131&&Code<=135)||(Code>=141&&Code<=144);}
constexpr int Base(int Code)
{
    switch(Code)
    {
    case 101:case 122:case 144:return 1;
    case 102:case 134:case 143:return 2;
    case 103:return 10;
    case 104:case 133:case 142:return 8;
    case 111:return 7;
    case 112:case 123:case 131:case 141:return 3;
    case 113:return 9;
    case 121:case 132:return 0;
    case 124:return 19;
    case 135:return 4;
    default:return Ordinary(Code)?Code:-1;
    }
}
constexpr int Lead(int Wave,int Column){return Group(Wave).Visitor[(Slot(Wave)+Column)%4];}
constexpr int Seat(int Wave,int Issued,unsigned Ticket)
{
    const auto& Row=Group(Wave);
    const ECondition Mode=Rule(Wave);
    const int Span=Mode==LastStand||Mode==Convoy?4:5;
    // Every first patrol introduces one specialist, then rotate through all
    // four before repeating. Regular slots use a shuffled local formation.
    if(Issued%Span==2)return Lead(Wave,Issued/Span);
    const int Pick=!Issued?Slot(Wave)%6:int((Ticket+unsigned(Issued))%6u);
    // A Vanguard medic needs the one available healing host. Reserve it
    // before the opening regulars arrive, even when the random seat rolls
    // a second healer. Keep the substitution in the local patrol roster.
    if(Issued<2&&Base(Lead(Wave,0))==10&&Row.Regular[Pick]==10)
        return Row.Regular[(Pick+1)%6];
    if(!Issued)return Row.Regular[Pick];
    if(Mode==Airlift&&Issued%Span==1)return (Issued&1)?3:8;
    if(Mode==Relief&&Issued%Span==3)return 10;
    if(Mode==Ambush&&Issued%Span==3)return Issued%2?0:7;
    if(Mode==Overrun&&Issued%Span==1)return 4;
    return Row.Regular[Pick];
}
constexpr int Variant(int Wave,int Issued)
{
    if(Wave<3||Issued<=0)return 0;
    const auto Mode=Rule(Wave);
    if(Mode==Reinforced&&Issued%4==1)return 3;
    if(Mode==Crossfire&&Issued%4==3)return 2;
    if(Mode==Overrun&&Issued%4==1)return 1;
    const int Period=Wave>=71?6:Wave>=31?8:10;
    return Issued%Period==3?1+(Issued/Period+Front(Wave)+Slot(Wave))%3:0;
}
constexpr float RadioPeriod(int Wave)
{
    return (Veteran(Wave)>=2?27.f:32.f)+(Rule(Wave)==Static?9.f:0.f);
}
constexpr float Pace(int Wave)
{
    return Rule(Wave)==Overrun?.84f:Rule(Wave)==Ambush?.91f:Rule(Wave)==Convoy?1.13f:1.f;
}
constexpr float BeaconBoost(int Wave){return Veteran(Wave)>=7?.32f:.22f;}
constexpr int Browse(int Shown,int Delta)
{
    const int M=(Shown-1+Delta)%Stages;
    return (M<0?M+Stages:M)+1;
}
}
}
