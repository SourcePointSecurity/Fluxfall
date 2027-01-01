#pragma once
#include <cmath>
#include <cstdint>

// Geometry-only decisions shared by the game, automation and the native survey.
// The equipment stream never consumes the simulation or the arena RNG.
namespace Outland::Yard
{
inline constexpr int MaxFaces=12400;
inline constexpr int MaxLoose=9;
inline constexpr int WallLimit=4;
inline constexpr int CargoLimit=3;
inline constexpr int EdgeLimit=4;
inline constexpr int MaxOffsets=16;

constexpr uint32_t Scramble(uint32_t N)
{
    N^=N>>16;N*=0x7feb352du;
    N^=N>>15;N*=0x846ca68bu;
    return N^(N>>16);
}
constexpr uint32_t Draw(uint32_t Seed,uint32_t Index)
{
    return Scramble(Seed+0x9e3779b9u*(1u+Index));
}
struct FPlan
{
    uint32_t Seed;
    int Site,Reach,Row,Berth;
    int Sign;                // Which end of the north seawall carries the skyline.
    int QuayX,QuayY;         // World centimetres, outside the collision wall.
    int Shade;
};
constexpr FPlan Select(uint32_t Campaign,int Slot,int Cycle,int Reach,int Site,uint32_t LayoutSeed)
{
    // CampaignSeed is random for a new profile. Do not include transient flags,
    // route, approach, captured territory, the active mission or the current wave.
    uint32_t Key=Scramble(Campaign^0x57484152u);
    Key=Draw(Key,uint32_t(Slot));
    Key=Draw(Key,uint32_t(Cycle));
    Key=Draw(Key,uint32_t(Reach));
    Key=Draw(Key,uint32_t(Site));
    Key=Scramble(Key^LayoutSeed);
    const int Side=(Draw(Key,0)&1u)?1:-1;
    return {Key,Site,Reach,Site/5,Site%5,Side,
        11655+int(Draw(Key,1)%154u),Side*(7680+int(Draw(Key,2)%281u)),int(Draw(Key,3)%5u)};
}
enum class ESeat : uint8_t { Empty, Frieze, Freight, Rim };
struct FBounds
{
    double X,Y,Z,W,D,H; // Map rectangle centre and half sizes.
    int Kind;
};
struct FSpot
{
    ESeat Seat=ESeat::Empty;
    int Source=-1;
    int Quarter=0; // rotation of local width axis, depth extends towards the viewer
    uint32_t Key=0;
    double X=0.,Y=0.,Z=0.;
    int U()const{return Quarter==0?1:Quarter==2?-1:0;}
    int V()const{return Quarter==1?1:Quarter==3?-1:0;}
    double Along(double A,double B)const{return (A-X)*U()+(B-Y)*V();}
    double Out(double A,double B)const{return (B-Y)*U()-(A-X)*V();}
    double XAt(double SpanWidth,double Depth)const{return X+SpanWidth*U()-Depth*V();}
    double YAt(double SpanWidth,double Depth)const{return Y+SpanWidth*V()+Depth*U();}
    double WalkOut()const{return Seat==ESeat::Frieze?178.:Seat==ESeat::Freight?262.:197.;}
    double Radius()const{return Seat==ESeat::Freight?375.:Seat==ESeat::Frieze?291.:239.;}
};

inline ESeat Socket(const FBounds& B)
{
    const double L=B.W>B.D?B.W:B.D,T=B.W>B.D?B.D:B.W;
    if(std::abs(B.Z-B.H)>.02)return ESeat::Empty;
    // Only a real Carbon-topped shipping container. A rail, barrel, vault ledge,
    // elevated launch, round silo and a room's plan-view footprint never qualify.
    if(B.Kind==0&&std::abs(L-228.)<.02&&std::abs(T-102.5)<.02&&std::abs(B.H-126.)<.02)
        return ESeat::Freight;
    // Whitelist the blank 962 / 483 cm side-room panels and the 517 cm
    // workshop returns. Other long walls carry shutters, ducts, fountains
    // and non-solid trims that cannot be inferred from collision alone.
    const bool SideRoom=std::abs(T-30.)<.02&&(std::abs(L-481.)<.02||std::abs(L-241.5)<.02);
    const bool Workshop=std::abs(T-24.)<.02&&std::abs(L-258.5)<.02;
    if(B.Kind==1&&B.H>=184.&&(SideRoom||Workshop))return ESeat::Frieze;
    return ESeat::Empty;
}
inline FSpot Mount(const FPlan& Plan,const FBounds& B,int Source,int Face)
{
    const ESeat Kind=Socket(B);
    if(Kind==ESeat::Empty)return {};
    const uint32_t Key=Draw(Plan.Seed,96u+uint32_t(Source)*2u+uint32_t(Face));
    const bool AlongX=B.W>B.D;
    FSpot P{Kind,Source,(AlongX?0:1)+(Face?2:0),Key,B.X,B.Y,0.};
    if(Kind==ESeat::Freight)
    {
        // The visual roof in Arena::Cover is a 15 cm cap centred at Z=247.
        P.Z=B.Z+B.H+2.5;
        return P;
    }
    // Leave room at either end for the wide painted jamb beside an opening.
    const double Available=(AlongX?B.W:B.D)-225.;
    const double Limit=Available<366.?Available:366.;
    const double Slide=(double(Draw(Key,0)%2001u)/1000.-1.)*Limit;
    const double Depth=AlongX?B.D:B.W;
    const double A=P.XAt(Slide,Depth);
    P.Y=P.YAt(Slide,Depth);P.X=A;
    P.Z=219.+double(Draw(Key,1)%20u);
    return P;
}
// Rubber floor mats on the dry perimeter only. Empty water approaches,
// high walkways and their run-ups are excluded by the caller.
constexpr FSpot Edge(const FPlan& Plan,int Index)
{
    const uint32_t Key=Draw(Plan.Seed,8u+uint32_t(Index));
    const int Turn=(Index+3)%4;
    const int Lateral=((Index/4)%2?1:-1)*(3540+int(Draw(Key,0)%5431u));
    const int Depth=10287+int(Draw(Key,1)%58u);
    const int DX=Turn==0?1:Turn==2?-1:0;
    const int DY=Turn==1?1:Turn==3?-1:0;
    return {ESeat::Rim,-1,Turn,Key,double(DX*Lateral+DY*Depth),double(DY*Lateral-DX*Depth),.64};
}
inline bool Intrudes(const FSpot& P,const FBounds& B)
{
    // Ignore non-solid map annotations, except a room containing the display.
    if(B.Kind>2)return false;
    const double SpanWidth=P.U()?B.W:B.D;
    const double Depth=P.U()?B.D:B.W;
    const double Along=std::abs(P.Along(B.X,B.Y));
    const double Out=P.Out(B.X,B.Y);
    if(B.Kind==2)return Along<SpanWidth+68.&&std::abs(Out-P.WalkOut())<Depth;
    const double Flank=P.Seat==ESeat::Frieze?151.:213.;
    const double Rear=P.Seat==ESeat::Frieze?0.:122.;
    return Along<SpanWidth+Flank&&Out<Depth+P.WalkOut()+89.&&Out>-Depth-Rear;
}
inline bool ClearOf(const FSpot& P,double X,double Y,double Radius)
{
    const double A=P.X-X,B=P.Y-Y;
    return A*A+B*B>Radius*Radius;
}
inline bool AwayFromLane(const FSpot& P,double X,double Y,double EndX,double EndY)
{
    const double A=EndX-X,B=EndY-Y,Dist=A*A+B*B;
    double T=Dist>1.e-9?((P.X-X)*A+(P.Y-Y)*B)/Dist:0.;
    T=T<0.?0.:T>1.?1.:T;
    return ClearOf(P,X+A*T,Y+B*T,510.);
}
inline bool Footprint(const FSpot& P)
{
    return P.Seat!=ESeat::Empty&&std::abs(P.X)<=10345.&&std::abs(P.Y)<=10345.&&
        ClearOf(P,0.,0.,1375.)&&P.Z>=0.&&P.Z<256.;
}
struct FAllocation
{
    FSpot Spots[MaxLoose]{};
    int Total=0,Friezes=0,Containers=0,Edges=0;
    bool Accept(const FSpot& P)
    {
        if(Total>=MaxLoose||!Footprint(P))return false;
        int& N=P.Seat==ESeat::Rim?Edges:P.Seat==ESeat::Freight?Containers:Friezes;
        const int Limit=P.Seat==ESeat::Rim?EdgeLimit:P.Seat==ESeat::Freight?CargoLimit:WallLimit;
        if(N>=Limit)return false;
        for(int J=0;J<Total;++J)
        {
            const auto& Q=Spots[J];
            if((P.Source>=0&&P.Source==Q.Source)||!ClearOf(P,Q.X,Q.Y,1390.))return false;
        }
        Spots[Total++]=P;
        ++N;
        return true;
    }
};
}
