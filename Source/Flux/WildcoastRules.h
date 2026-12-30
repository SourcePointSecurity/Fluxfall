#pragma once

// All time and distance checks are in simulation seconds and field centimetres.
// Ordinary districts keep their existing deck IDs, cache ownership and names.
namespace Wildcoast
{
constexpr int Regions=6,Charts=4,Sites=3,Count=Regions*Charts,All=(1<<Sites)-1;
enum ERegion:int { Cinder,Water,Island,Desert,Stadium,Hills };
constexpr int Board[Regions][Charts]={
    {0,9,14,15}, {5,11,18,21}, {1,10,13,17},
    {7,12,16,19}, {2,4,6,23}, {3,8,20,22}
};
constexpr const char* Names[]={"Lava Fields","Floodwater","Palm Island","Ochre Desert","Halo Stadium","Cloud Hills"};
constexpr int Plan(int District){
    if(District<0||District>=Count)return -1;
    for(int R=0;R<Regions;++R)for(int C=0;C<Charts;++C)
        if(Board[R][C]==District)return R*Charts+C;
    return -1;
}
constexpr int Region(int Id){return Id>=0&&Id<Count?Id/Charts:-1;}
constexpr bool Valid(int Id){return Region(Id)>=0;}
constexpr bool Enabled(bool Fresh,int Wave,int Stamp){
    return Wave>0&&(Fresh||Stamp==Wave);
}
constexpr bool Associations(){
    for(int D=0;D<Count;++D)if(!Valid(Plan(D)))return false;
    return true;
}
static_assert(Associations());

enum EPhase:int { Open,Warning,Surge };
enum EEvent:int { None,Arrived,Alarm,Drain,Avoid,Closed,Circuit };
constexpr double Radius=298.,Tell=2.4,Hit=1.6,Quiet=10.,Period=Quiet+Tell+Hit;
constexpr int Kills=25;
constexpr double Shift(int Node){return Node*Period/Sites;}
constexpr int Cycle(int Node,double At){return int((At+Shift(Node))/Period);}
constexpr double Elapsed(int Node,double At){return At+Shift(Node)-Cycle(Node,At)*Period;}
constexpr EPhase State(int Node,double At){
    return Elapsed(Node,At)<Quiet?Open:Elapsed(Node,At)<Quiet+Tell?Warning:Surge;
}
constexpr double Until(int Node,double At){
    const double T=Elapsed(Node,At);
    return (T<Quiet?Quiet:T<Quiet+Tell?Quiet+Tell:Period)-T;
}
constexpr bool Over(double Distance2,double Height){
    return Distance2>=0.&&Distance2<=Radius*Radius&&Height>=-25.&&Height<=155.;
}

// The three tide wells offer one optional circuit. Blue grants a resource
// immediately. Gold announces a pulse well before the active red centre.
// Landing during red costs mana once per pulse. A dodge or jump clears it.
// No health, XP, items or saved progress can be lost or farmed by re-entry.
struct FRun
{
    int Bits=0,LastKills=0,Standing=-1;
    int Warned[Sites]={-1,-1,-1},Spent[Sites]={-1,-1,-1};
    constexpr int Paid()const{return (Bits&1)+((Bits>>1)&1)+((Bits>>2)&1);}
    constexpr bool Done()const{return Bits==All;}
    constexpr int Need(int TotalKills)const{
        const int Earned=TotalKills>=LastKills?TotalKills-LastKills:0;
        return !Done()||Earned>=Kills?0:Kills-Earned;
    }
    constexpr bool PaidAt(int Node)const{return Node>=0&&Node<Sites&&(Bits&(1<<Node));}
    constexpr EEvent Advance(int Node,double Time,int TotalKills,bool Evading){
        if(Time<0.||!(Time<1.e8)||TotalKills<0||Node>=Sites||Node<-1)return None;
        const bool Entered=Node!=Standing;
        Standing=Node;
        if(Done()&&Need(TotalKills)==0&&Node<0)Bits=0;
        if(Node<0)return None;
        const int Lap=Cycle(Node,Time);
        if(State(Node,Time)==Warning){
            if(Warned[Node]==Lap)return None;
            Warned[Node]=Lap;
            return Alarm;
        }
        if(State(Node,Time)==Surge){
            if(Spent[Node]==Lap)return None;
            Spent[Node]=Lap;
            return Evading?Avoid:Drain;
        }
        if(!Entered)return None;
        if(PaidAt(Node))return Closed;
        Bits|=1<<Node;
        if(!Done())return Arrived;
        LastKills=TotalKills;
        return Circuit;
    }
};
}

