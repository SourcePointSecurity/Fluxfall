#pragma once
#include <cmath>
#include <initializer_list>
#include <cstdint>

// Highcourt uses the established rigs, hit volumes, phase rules and relic
// contracts. A form never takes a slot in the old serialized enemy table.
// All distances are in cm relative to one locked, horizontal attack frame.
namespace Highcourt
{
enum class EKind:uint8_t {Cinder,Arc,Brine,Sun,Void,Rime};
enum class EBreak:uint8_t {Grit,Pierce,Move,Veil};
enum class EStrike:uint8_t {Lance,Fork,Eye,Cross,Mill,Rail,Bow,Split,Orbit,Comb,Pin,Rain,Flare};
struct FCard
{
    int Host;
    const char* Name;
    EKind Kind;
    EStrike Song[3];
    EBreak Answer;
};
inline constexpr int Original[18]={5,6,11,12,13,14,21,22,23,24,25,26,30,31,32,33,34,35};
inline constexpr FCard Cards[]={
    {5,"Kilnjaw",EKind::Cinder,{EStrike::Lance,EStrike::Flare,EStrike::Comb},EBreak::Grit},
    {6,"Kite Widow",EKind::Arc,{EStrike::Fork,EStrike::Cross,EStrike::Orbit},EBreak::Pierce},
    {11,"Sounder",EKind::Brine,{EStrike::Eye,EStrike::Rail,EStrike::Bow},EBreak::Move},
    {12,"Bright Taxman",EKind::Sun,{EStrike::Cross,EStrike::Split,EStrike::Fork},EBreak::Veil},
    {13,"Hammer Choir",EKind::Cinder,{EStrike::Mill,EStrike::Lance,EStrike::Rain},EBreak::Grit},
    {14,"Blindneedle",EKind::Void,{EStrike::Rail,EStrike::Pin,EStrike::Eye},EBreak::Pierce},
    {21,"Copper Asp",EKind::Arc,{EStrike::Bow,EStrike::Comb,EStrike::Split},EBreak::Move},
    {22,"Frost Marshal",EKind::Rime,{EStrike::Split,EStrike::Rain,EStrike::Mill},EBreak::Veil},
    {23,"Penumbral",EKind::Void,{EStrike::Orbit,EStrike::Eye,EStrike::Rail},EBreak::Grit},
    {24,"Iron Archivist",EKind::Sun,{EStrike::Comb,EStrike::Bow,EStrike::Pin},EBreak::Pierce},
    {25,"Salt Diver",EKind::Brine,{EStrike::Pin,EStrike::Mill,EStrike::Flare},EBreak::Move},
    {26,"White Squall",EKind::Rime,{EStrike::Rain,EStrike::Fork,EStrike::Cross},EBreak::Veil},
    {30,"Red Astrolabe",EKind::Cinder,{EStrike::Flare,EStrike::Orbit,EStrike::Split},EBreak::Grit},
    {31,"Still Singer",EKind::Void,{EStrike::Cross,EStrike::Rain,EStrike::Bow},EBreak::Pierce},
    {32,"Thunderbloom",EKind::Arc,{EStrike::Eye,EStrike::Comb,EStrike::Fork},EBreak::Move},
    {5,"Bellows Rex",EKind::Brine,{EStrike::Rail,EStrike::Bow,EStrike::Mill},EBreak::Veil},
    {6,"High Prism",EKind::Sun,{EStrike::Mill,EStrike::Eye,EStrike::Flare},EBreak::Grit},
    {11,"Maw of Glass",EKind::Rime,{EStrike::Pin,EStrike::Split,EStrike::Orbit},EBreak::Pierce},
    {12,"Last Beacon",EKind::Arc,{EStrike::Bow,EStrike::Fork,EStrike::Rail},EBreak::Move},
    {13,"Wellbreaker",EKind::Brine,{EStrike::Rain,EStrike::Lance,EStrike::Pin},EBreak::Veil},
    {14,"Fire Scribe",EKind::Cinder,{EStrike::Lance,EStrike::Mill,EStrike::Cross},EBreak::Grit},
    {21,"Pearl Hydra",EKind::Rime,{EStrike::Split,EStrike::Pin,EStrike::Comb},EBreak::Pierce},
    {22,"Grave Landlord",EKind::Void,{EStrike::Flare,EStrike::Rail,EStrike::Eye},EBreak::Move},
    {23,"Goldwing",EKind::Sun,{EStrike::Fork,EStrike::Flare,EStrike::Bow},EBreak::Veil},
    {24,"Fuse Castle",EKind::Arc,{EStrike::Orbit,EStrike::Lance,EStrike::Rain},EBreak::Grit},
    {25,"Coke Beetle",EKind::Cinder,{EStrike::Comb,EStrike::Cross,EStrike::Mill},EBreak::Pierce},
    {26,"Keelhaul",EKind::Brine,{EStrike::Lance,EStrike::Orbit,EStrike::Fork},EBreak::Move},
    {30,"Cold Arithmetic",EKind::Rime,{EStrike::Rain,EStrike::Split,EStrike::Lance},EBreak::Veil},
    {31,"Daybreak",EKind::Sun,{EStrike::Pin,EStrike::Bow,EStrike::Eye},EBreak::Grit},
    {32,"Nightshade",EKind::Void,{EStrike::Mill,EStrike::Comb,EStrike::Orbit},EBreak::Pierce},
    {33,"Abyss Duchess",EKind::Brine,{EStrike::Orbit,EStrike::Pin,EStrike::Rain},EBreak::Move},
    {34,"Cathedral Forge",EKind::Cinder,{EStrike::Flare,EStrike::Mill,EStrike::Lance},EBreak::Veil},
    {35,"Glass Harrier",EKind::Arc,{EStrike::Rail,EStrike::Fork,EStrike::Cross},EBreak::Grit},
    {33,"Polar Leviathan",EKind::Rime,{EStrike::Bow,EStrike::Split,EStrike::Comb},EBreak::Pierce},
    {34,"Gilded Tyrant",EKind::Sun,{EStrike::Comb,EStrike::Eye,EStrike::Pin},EBreak::Move},
    {35,"The Unspun",EKind::Void,{EStrike::Fork,EStrike::Rail,EStrike::Flare},EBreak::Veil},
};
constexpr int Count=sizeof(Cards)/sizeof(*Cards),FieldCount=30,FinalCount=6;
constexpr bool Valid(int Id){return Id>=0&&Id<Count;}
constexpr bool Peak(int Id){return Id>=FieldCount&&Id<Count;}
constexpr int Sound(int Id,int Slot){return Valid(Id)&&Slot>=0&&Slot<4?2423+4*Id+Slot:-1;}
constexpr int HostIndex(int Host){
    for(int I=0;I<18;++I)if(Original[I]==Host)return I;
    return -1;
}
constexpr int Summit(int Region,int Level){
    return Region<0||Region>2||Level<1||Level>2?-1:FieldCount+(Level-1)*3+Region;
}
constexpr unsigned Salt(unsigned A){
    A^=A>>16;A*=0x7feb352du;A^=A>>15;A*=0x846ca68bu;return A^(A>>16);
}
constexpr int Ticket(int Host,int Face){
    const int I=HostIndex(Host);
    if(I<0||Face<1||Face>2)return -1;
    return I<15?(Face-1)*15+I:Summit(I-15,Face);
}
// One of each of the three forms per chassis in every three consecutive
// shuffles. The stride can vary with the campaign seed, never on a retry.
// Special contracts and old, partially cleared districts have their own rule.
constexpr int Identity(int Host,int Seed,int Wave){
    const int I=HostIndex(Host);
    if(Wave<1||I<0)return -1;
    const int Cycle=I<15?(Wave-1)/15:(Wave>=17?(Wave-17)/48:0);
    const unsigned K=Salt(unsigned(Seed)^0x65f24791u);
    const int Step=1+int((K>>8)&1u);
    const int Face=(int(K%3u)+I*Step+Cycle)%3;
    return Ticket(Host,Face);
}
constexpr int Phase(float HP,float Max){
    return !(Max>0.f)||HP>Max*.66f?0:HP>Max*.33f?1:2;
}
constexpr int Index(int Id,int Pass,int Cast){
    if(!Valid(Id)||Pass<0||Pass>2||Cast<0)return 0;
    const bool Final=Peak(Id);
    // Early expressions teach one signature at a time. Advanced expressions
    // introduce the next shape sooner and end on its reversed cadence.
    constexpr int Sequence[3][6]={{0,1,0,2,0,1},{1,2,0,1,0,2},{2,1,0,2,0,1}};
    const int N=Cast%6;
    return Sequence[Pass][N==0?0:Final&&Pass?6-N:N];
}
constexpr float Tell(int Id,int Pass){
    return (Peak(Id)?2.12f:1.9f)-.16f*Pass+.055f*float(Id%3);
}
constexpr float Delay(int Id,int Pass){
    return (Peak(Id)?3.81f:4.42f)-.43f*Pass+.19f*float(Id%5);
}
constexpr float Cost(int Id,int Pass){
    return .0225f+.004f*Pass+(Peak(Id)?.006f:0.f);
}
constexpr float Wound(int Id,int Pass){
    return (Peak(Id)?10.f:8.f)+1.8f*Pass+float(Id%3);
}
constexpr float Vulnerable(int Id,int Pass){return (Peak(Id)?1.45f:1.9f)+.18f*Pass;}
constexpr int Allowance(int Id){return !Valid(Id)?0:Peak(Id)?128:52+8*(Id%3);}
constexpr int Trophy(int Id,bool Medal){return Allowance(Id)+(Valid(Id)&&Medal?(Peak(Id)?64:28):0);}
constexpr bool Check(){
    if(Count!=36||Sound(Count-1,3)!=2566||Trophy(-1,true)||Trophy(Count,true))return false;
    int Used[13]{},Breaks[4]{},Kinds[6]{};
    for(int I=0;I<Count;++I){
        const auto& A=Cards[I];
        if(Ticket(A.Host,I<15||(I>=30&&I<33)?1:2)!=I)return false;
        for(auto X:A.Song)++Used[int(X)];
        ++Breaks[int(A.Answer)];++Kinds[int(A.Kind)];
        if(A.Song[0]==A.Song[1]||A.Song[1]==A.Song[2]||A.Song[0]==A.Song[2])return false;
        for(int J=0;J<I;++J){
            const auto& B=Cards[J];
            if(B.Song[0]==A.Song[0]&&B.Song[1]==A.Song[1]&&B.Song[2]==A.Song[2])return false;
        }
    }
    for(int X:Used)if(X<3)return false;
    for(int X:Breaks)if(X!=9)return false;
    for(int X:Kinds)if(X!=6)return false;
    return true;
}
static_assert(Check());

// The same capsules supply the warning paint and the damage test. A player
// is hit at most once, including at a junction of several painted lines.
struct FStroke
{
    double A=0,B=0,C=0,D=0,R=0;
    bool In(double X,double Y)const{
        const double U=C-A,V=D-B,Q=U*U+V*V;
        const double T=Q>0?((X-A)*U+(Y-B)*V)/Q:0.;
        const double H=T<0?0:T>1?1:T;
        const double DX=X-A-H*U,DY=Y-B-H*V;
        return DX*DX+DY*DY<=R*R;
    }
};
struct FStencil
{
    static constexpr int Capacity=9;
    FStroke Stroke[Capacity]{};
    int Size=0;
    bool In(double X,double Y)const{
        for(int J=0;J<Size;++J)if(Stroke[J].In(X,Y))return true;
        return false;
    }
};
// The floor is locked at the player's feet when the call starts. Local X
// points away from the boss. Local Y is across the attack. No homing during
// the cue and no larger 'invisible' damage volume after the call resolves.
inline FStencil Draw(EStrike Call,int Pass,int Hand)
{
    const double K=1.+.067*(Pass>2?2:Pass<0?0:Pass);
    const double H=Hand<0?-1.:1.;
    FStencil P;
    auto Line=[&](double X,double Y,double U,double V,double R){
        if(P.Size<FStencil::Capacity)P.Stroke[P.Size++]={X,H*Y,U,H*V,R*K};
    };
    auto Dot=[&](double X,double Y,double R){Line(X,Y,X,Y,R);};
    switch(Call){
        case EStrike::Lance:
            Line(-994,0,803,0,173);
            Line(628,-308,829,0,100);Line(628,308,829,0,100);
            break;
        case EStrike::Fork:
            Line(-712,0,872,0,103);
            for(int S:{-1,1})Line(-712,0,851,668*S,88);
            break;
        case EStrike::Eye:
            Dot(0,0,218);for(int N=0;N<8;++N){
                const double T=.7853981633974483*N;
                Dot(573*std::cos(T),573*std::sin(T),123);
            }
            break;
        case EStrike::Cross:
            Line(-775,0,775,0,117);Line(0,-775,0,775,117);break;
        case EStrike::Mill:
            Line(-715,-467,715,467,91);Line(467,-715,-467,715,91);
            Line(715,467,669,719,91);Line(-715,-467,-669,-719,91);
            break;
        case EStrike::Rail:
            Line(-851,0,851,0,126);Line(-851,-480,851,-480,115);
            Dot(-542,410,213);Dot(488,410,213);break;
        case EStrike::Bow:
            Line(0,0,367,-310,159);Line(0,0,367,310,159);
            Line(367,-310,541,-695,129);Line(367,310,541,695,129);
            Dot(-574,0,165);break;
        case EStrike::Split:
            Line(-887,-451,787,441,124);
            Line(-887,451,787,-441,124);
            Line(-281,-676,254,-676,83);
            break;
        case EStrike::Orbit:
            Dot(0,0,164);
            for(int N=0;N<6;++N){
                const double T=1.047197551196598*N+.27;
                Line(429*std::cos(T),429*std::sin(T),745*std::cos(T+.42),745*std::sin(T+.42),106);
            }
            break;
        case EStrike::Comb:
            Line(-514,-635,-514,635,102);
            for(int N=-1;N<=1;++N)Line(-514,N*537,741,N*537,90);
            break;
        case EStrike::Pin:
            Dot(0,0,262);
            for(int N:{-1,1}){Dot(420,N*527,171);Dot(-420,N*527,171);}
            break;
        case EStrike::Rain:
            Dot(0,0,172);Dot(481,-215,186);Dot(475,389,143);Dot(-418,245,183);
            Dot(-560,-347,184);Dot(13,-589,134);Dot(0,665,159);break;
        case EStrike::Flare:
            Line(-615,0,580,0,97);Line(-364,-636,367,634,97);Line(364,-636,-367,634,97);
            break;
    }
    return P;
}
enum class EStep:uint8_t {Ready,Paint,Recover,Expose};
enum class ESignal:uint8_t {Still,Prime,Collapse,Evade,Deflect,Break,Reset};
struct FClock
{
    int Id=-1,Pass=0,Cast=0,Counters=0,Slips=0,Hurts=0,Strokes=0,Turns=0;
    EStep Stage=EStep::Ready;
    float Left=0,Length=0,Absorbed=0;
    EStrike Call=EStrike::Lance;
    bool Primed=false;
    void Start(int Key){
        *this={};
        if(Valid(Key)){Id=Key;Set(EStep::Ready,Peak(Key)?2.88f:1.39f+.19f*float(Key%4));}
    }
    void Set(EStep Step,float Span){
        Stage=Step;Length=Left=Span;Absorbed=0;Primed=false;
    }
    bool Live()const{return Stage==EStep::Paint;}
    bool Open()const{return Stage==EStep::Expose;}
    bool Medal()const{return Counters>=1||Slips>=2;}
    float Fraction()const{
        return Length>0.f&&Left>0.f?Left>=Length?1.f:Left/Length:0.f;
    }
    void Wound(float Amount,float Maximum,bool Precision){
        if(!Valid(Id)||!Live()||!(Amount>0&&Maximum>0))return;
        Absorbed+=Amount/Maximum;
        switch(Cards[Id].Answer){
         case EBreak::Grit:Primed|=Absorbed>=Cost(Id,Pass);break;
         case EBreak::Pierce:Primed|=Precision;break;
         default:break;
        }
    }
    ESignal Counter(){
        ++Counters;Set(EStep::Expose,Vulnerable(Id,Pass));
        return ESignal::Break;
    }
    ESignal Advance(float Dt,int Next,bool CanStart,bool Suspended,bool Hit,bool Guarded,bool Avoided,double Travel2){
        if(!Valid(Id)||!(Dt>0.f&&Dt<=.25f))return ESignal::Still;
        Left=Dt<Left?Left-Dt:0.f;
        if(Live()){
            if(Primed)return Counter();
            if(Suspended){
                Set(EStep::Recover,1.02f);return ESignal::Deflect;
            }
            if(Cards[Id].Answer==EBreak::Move&&Travel2>=452.*452.)return Counter();
            if(Cards[Id].Answer==EBreak::Veil&&Left<.36f&&(Avoided||Guarded))return Counter();
            if(Left>0)return ESignal::Still;
            ++Strokes;
            const bool Landed=Hit&&!Guarded&&!Avoided;
            if(Landed)++Hurts;else ++Slips;
            Set(EStep::Recover,Landed?.56f:.86f);
            return Landed?ESignal::Collapse:ESignal::Evade;
        }
        if(Left>0)return ESignal::Still;
        if(Stage!=EStep::Ready){
            Set(EStep::Ready,Delay(Id,Pass));return ESignal::Reset;
        }
        if(Suspended||!CanStart)return ESignal::Still;
        if(Next>Pass){Pass=Next>2?2:Next;Cast=0;}
        Call=Cards[Id].Song[Index(Id,Pass,Cast)];
        Cast=(Cast+1)%6;++Turns;
        Set(EStep::Paint,Tell(Id,Pass));
        return ESignal::Prime;
    }
};
}
