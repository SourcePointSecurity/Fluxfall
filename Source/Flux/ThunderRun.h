#pragma once
#include "CoreMinimal.h"
#include "ThunderRules.h"

class AField;
struct FHostile;
namespace Wildhunt {struct FBodySample;}
namespace FurnacebackVisual {struct FRig;}
namespace RayvoltVisual {struct FRig;}

namespace Thunder
{
Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
FVector Aim(const FHostile& B);
void Pose(AField& F,FHostile& B,float Dt,float Speed);
void Release(FHostile& B);
const TCHAR* Name(int K);
const TCHAR* Prompt(const FHostile& B);
bool Eligible(const AField& F);

// The locked footprint is owned by one ordinary hunt actor. A missing
// support cell is silent, invisible and never used by the damage query.
struct FFront
{
    FVector Origin=FVector::ZeroVector,Axis=FVector::ZeroVector;
    int32 Mask=0,Echo=0;
    bool Fused=false;
    // Recess the flame collar to fit the live electric center inside it.
    // The reverse score fills the four spaces between the lightning arms
    // with flared petals. In either direction both masks share ONE impact.
    int Cells(int K,bool Extra)const
    {
        return !Extra?Panes(K):K==Furnaceback?5:4;
    }
    FPane Shape(int K,int I,bool Extra)const
    {
        if(!Extra)
        {
            auto Q=Face(K,I);
            if(Fused&&K==Furnaceback)
                for(int J:{0,3}){Q.P[J].X*=232./151.;Q.P[J].Y*=232./151.;}
            return Q;
        }
        if(K==Furnaceback)
        {
            auto Q=Face(Rayvolt,I);
            for(auto& P:Q.P){P.X*=.4;P.Y*=.4;}
            return Q;
        }
        FPane Q{{{106,106},{304,106},{239,239},{106,304}}};
        for(auto& P:Q.P)for(int J=0;J<I;++J)P={-P.Y,P.X};
        return Q;
    }
    FVector Local(FPane::XY P)const
    {
        return Origin+FVector(Axis.X*P.X-Axis.Y*P.Y,Axis.Y*P.X+Axis.X*P.Y,0.);
    }
    int Inside(int K,FVector At)const
    {
        const FVector V=At-Origin;
        const double X=V.X*Axis.X+V.Y*Axis.Y,Y=V.Y*Axis.X-V.X*Axis.Y;
        for(int I=0;I<Panes(K);++I)
            if((Mask&(1<<I))&&Shape(K,I,false).Covers(X,Y))return I;
        if(Echo)for(int I=0;I<Cells(K,true);++I)
            if((Echo&(1<<I))&&Shape(K,I,true).Covers(X,Y))return Panes(K)+I;
        return -1;
    }
    // Reject a contour that would stretch down the side of a slab.
    // Check the wide dark border as well as the narrow lit stroke.
    template<class Grid,class Draw>
    static bool Ribbon(const Grid& Nav,FVector A,FVector B,double Width,bool Ink,Draw&& Vertex)
    {
        const FVector D=B-A;
        const int N=FMath::Max(1,FMath::CeilToInt(D.Size2D()/42.));
        const auto Axis=D.GetSafeNormal2D();
        const double Half=Width*.5+(Ink?3.4:0.);
        const auto Offset=FVector(-Axis.Y,Axis.X,0.)*Half;
        FVector Previous[2]{};
        for(int J=0;J<=N;++J)
        {
            const auto P=A+D*(double(J)/N);
            const auto Z=Nav.OnFloor(P).Z;
            for(int I=0;I<2;++I)
            {
                const auto V=Nav.OnFloor(I?P+Offset:P-Offset);
                if(FMath::Abs(V.Z-Z)>.55*Half+2.||
                   (J&&FMath::Abs(V.Z-Previous[I].Z)>4.+.55*D.Size2D()/N))return false;
                Vertex(V+FVector(0,0,Ink?8.:10.));
                Previous[I]=V;
            }
        }
        return true;
    }

    // Pen tracks actual perimeter edges, including sides of any missing
    // panes on a ledge. Chevrons point into the fire band's outer lip.
    template<class Pen> void Sketch(int K,Pen&& Draw,bool Extra=false)const
    {
        auto Part=[&](int I){return ((Extra?Echo:Mask)&(1<<I))!=0;};
        for(int I=0;I<Cells(K,Extra);++I)
        {
            if(!Part(I))continue;
            const auto Cell=Shape(K,I,Extra);
            FVector V[4];
            for(int J=0;J<4;++J)V[J]=Local(Cell.P[J]);
            if(Extra&&K==Rayvolt)
            {
                for(int J=0;J<4;++J)Draw(V[J],V[(J+1)%4],8.);
                const auto Tip=V[0]+(V[2]-V[0])*.71;
                for(int J:{1,3})Draw(V[0]+(V[J]-V[0])*.40,Tip,8.);
            }
            else if(!Extra&&K==Furnaceback)
            {
                Draw(V[1],V[2],9.);
                Draw(V[3],V[0],8.);
                if(!Part((I+11)%12))Draw(V[0],V[1],7.);
                if(!Part((I+1)%12))Draw(V[2],V[3],7.);
                const auto Inner=(V[3]+V[0])*.5;
                const auto Run=(V[1]+V[2])*.5-Inner;
                const auto Wing=(V[2]-V[1])*.19;
                const auto Tip=Inner+Run*.68;
                Draw(Inner+Run*.42-Wing,Tip,7.);
                Draw(Tip,Inner+Run*.42+Wing,7.);
            }
            else if(I)
            {
                for(int J=0;J<3;++J)Draw(V[J],V[J+1],9.);
                const auto L=(V[0]+V[3])*.5;
                const auto Run=V[1]-V[0];
                const auto Width=V[3]-V[0];
                // Repeated diagonal cuts read separately from the existing
                // two-rail dive warning and direct a strafe to either side.
                for(double T:{.2,.5,.8})
                {
                    const auto Mid=L+Run*T;
                    const auto Slash=Width*.27+Run*.08;
                    Draw(Mid-Slash,Mid+Slash,7.);
                }
            }
            else
            {
                Draw(V[0],V[2],8.);
                Draw(V[1],V[3],8.);
                for(int J=0;J<4;++J)if(!Part((J+3)%4+1))Draw(V[J],V[(J+1)%4],9.);
            }
        }
    }

};
// True only if an independent, readable floor projection was created.
bool Project(AField& F,FHostile& B,const FFront& Site);
void Extinguish(FHostile& B);

// One ticket for the sector. No persistent counter, kill, order, wave
// quota or boss latch is borrowed to stage this fight.
struct FTwin;
struct FRun
{
    TSharedPtr<FTwin> Standby;
    bool Convergence=false,Withdraw=false;
    int32 Original=0,Grounds=0,Changes=0;
    FCycle Cycle{};
    FFront Front{};
    bool Stormfront=false; // Remains available during the synchronous loot claim.
    int32 Bursts=0;
    FVector Beacon=FVector::ZeroVector,Start=FVector::ZeroVector,End=FVector::ZeroVector;
    int32 State=0,Kind=0,Wave=0,BeatCount=0,Attempts=0,Resets=0,FinalBreaks=0;
    FVector PreviousPlayer=FVector::ZeroVector;
    float Clock=0,Retry=0,Pulse=0,SightLost=0,Focus=0,Announce=0,Track=0;
    bool Announced=false,Victory=false;
    bool Active()const{return State==2;}
    bool Warning()const{return State==1;}
    bool Stop(AField& F,float Dt);
    void Tick(AField& F,FHostile& B,float Dt);
    bool Cut(AField& F,FHostile& B,int Slot);
    void Down(AField& F,int Index);
    void Retire(AField& F,int Index);
};

// These hooks own only the two rig presentations and the iris marker.
// FTwin never owns a second enemy or an independently ticking actor.
bool PrepareTwin(AField& F,FHostile& B,FRun& R);
bool ChangeForm(AField& F,FHostile& B,FRun& R);
void Iris(AField& F,FHostile& B,FRun& R);
}
