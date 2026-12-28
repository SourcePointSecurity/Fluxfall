#pragma once
#include "Arena.h"
#include "Sliprace.h"

namespace Sliprace
{
// Small integer placement budget, no random stream consumption. Search high
// aqueducts first, then seeded cross streets and the common arrival lane.
struct FTrack
{
    FVector Grate=FVector::ZeroVector,Along=FVector::ZeroVector,Across=FVector::ZeroVector;
    double Length=0,Rise=0;
    int Site=-1;
    static constexpr int End=427;
    FVector Point(double X,double Y=0.)const
    {
        return Grate+Along*X+Across*Y;
    }
    FVector Feet(const FFluxNav& Nav,double X,double Y=0.)const
    {
        auto P=Point(X,Y);
        P.Z+=Unit(X/Length)*Rise;
        return Nav.OnFloor(P);
    }
    void Lay(FVector A,FVector Direction,double Distance)
    {
        Along=Direction;Across=FVector(-Along.Y,Along.X,0);
        Grate=A;Length=Distance;Rise=0;
    }
    bool Candidate(const FFluxNav& Nav,unsigned Key,int I)
    {
        if(I<16)
        {
            const int N=Nav.Spans.Num();
            if(I/2>=N)return false;
            const auto& Deck=Nav.Spans[(I/2+int(Key%unsigned(N)))%N];
            const double S=((I^Key)&1)?-1.:1.;
            if(!Deck.Layer)
            {
                const auto Axis=Deck.Vertical?FVector(0,S,0):FVector(S,0,0);
                Lay(Deck.At(-S*(Deck.Outer()+284.),0,0),Axis,Deck.Outer()-Deck.HalfDeck()+458.);
                return true;
            }
            if(Deck.Layer==2&&Deck.Width>=329.&&S>0)
            {
                Lay(Deck.Center-Deck.Axis*295.,Deck.Axis,2530.);
                return true;
            }
            if(Deck.Layer==1)
            {
                const auto Dir=FRotator(0,90.*((Key/64+I/2)%2),0).Vector()*S;
                Lay(Deck.Center-Dir*185.+FVector(0,0,512),Dir,1180.);
                return true;
            }
            return false;
        }
        if(I<112)
        {
            const int J=I-16;
            const int Index=(J*13+int(Key%96))%96;
            const int Ring=Index/16;
            auto Out=FRotator(0,22.5*(Index%16),0).Vector();
            const auto Cross=FVector(-Out.Y,Out.X,0);
            const bool Tangent=(Ring&1)>0;
            const auto Dir=Tangent?Cross*(Key&1024?-1.:1.):Out;
            Lay(Out*(942.+432.*Ring)-Dir*(Tangent?457.:0.),Dir,1140.+135.*(Index%3));
            return true;
        }
        if(I<176)
        {
            const int N=((I-112)*27+int(Key%64))%64;
            const auto Out=FRotator(0,45.*(N%8),0).Vector();
            const auto Lateral=FVector(-Out.Y,Out.X,0.);
            Lay(Out*(1160.+431.*(N/8))+Lateral*(Key&32?362.:-362.),Out*(-1.),1010.);
            return Point(Length).Size2D()>870.;
        }
        if(I<224)
        {
            const int N=((I-176)*13+int(Key%48))%48;
            const auto Out=FRotator(0,22.5*(N%16),0).Vector();
            const auto Dir=FVector(-Out.Y,Out.X,0)*(Key&1024?1.:-1.);
            Lay(Out*(1374.+864.*(N/16))-Dir*457.,Dir,1100.);
            return true;
        }
        // Final pass down the footways parallel to block edges. In tight
        // rail districts the arrival street can contain a reserved relay.
        if(I<416)
        {
            const int J=((I-224)*17+int(Key%192))%192;
            const auto Out=FRotator(0,90.*(J%4),0).Vector();
            const auto Dir=FVector(-Out.Y,Out.X,0)*((J/4)%2?1.:-1.);
            Lay(Out*(1150.+644.*(J/32))+Dir*(-1700.+910.*((J/8)%4)),Dir,1060.);
            return true;
        }
        if(I>=End)return false;
        const double Side=((I^Key)&1)?1.:-1.;
        const double Y=I<426?Side*(462.-90.*((I-416)/2)):0.;
        Lay(FVector(866,Y,0),FVector(1,0,0),1310.);
        return true;
    }
    bool Near(FVector P,double Radius)const
    {
        const auto D=P-Grate;
        const double X=D|Along;
        if(X<Rear-Radius||X>Length+Radius||std::abs(D|Across)>Half+Radius)return false;
        return std::abs(D.Z-Unit(X/Length)*Rise)<289.;
    }
    template<class Geometry>
    bool Free(const FFluxNav& Nav,Geometry Envelope)const
    {
        // All three passages share the same world volume, including jump
        // clearance. Break lines up the ramp so the sweep follows the grade.
        const int N=std::abs(Rise)<1.?1:FMath::CeilToInt((Length+362.)/216.);
        auto Last=Feet(Nav,Rear)+FVector(0,0,189);
        for(int K=1;K<=N;++K)
        {
            const auto Next=Feet(Nav,Rear+(Length-Rear+82.)*K/N)+FVector(0,0,189);
            if(!Envelope(Last,Next))return false;
            Last=Next;
        }
        return true;
    }
    template<class Reserve,class Room>
    bool Test(const FFluxNav& Nav,Reserve Taken,Room Clear)
    {
        Grate=Nav.OnFloor(Grate);
        if(Grate.Size2D()<780.||Grate.Size2D()>5900.||!Nav.Connected(Grate)||Taken(Grate))return false;
        const auto Box=Nav.OnFloor(Point(Length));
        Rise=Box.Z-Grate.Z;
        if(std::abs(Rise)>515.||!Nav.Walkable(Box)||Taken(Box))return false;
        // Grate and wheel have solid flat bases. Require a walkable full
        // width, a continuous plane across and never cross a sealed deck edge.
        FVector Previous{};
        const int Samples=FMath::CeilToInt((Length-Rear+48.)/54.);
        for(int I=0;I<=Samples;++I)
        {
            const double X=Rear+I*(Length-Rear+48.)/Samples;
            const auto Mid=Feet(Nav,X);
            if(!Nav.Walkable(Mid)||std::abs(Mid.Z-Grate.Z-Unit(X/Length)*Rise)>99.||
               (I>0&&std::abs(Mid.Z-Previous.Z)>17.))return false;
            if((std::abs(X)<=157.&&std::abs(Mid.Z-Grate.Z)>1.)||
               (X>=Length-80.&&std::abs(Mid.Z-Box.Z)>1.))return false;
            for(int J=-4;J<=4;++J)if(J)
            {
                const auto P=Feet(Nav,X,J*67.);
                if(std::abs(P.Z-Mid.Z)>1.||!Nav.Walkable(P))return false;
            }
            Previous=Mid;
        }
        return Clear(*this,Box);
    }
};
}
