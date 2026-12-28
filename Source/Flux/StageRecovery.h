#pragma once
#include "DoorPlay.h"

// A relief post belongs to one encounter. It never outlives this search.
namespace StageRecovery
{
struct FPosts
{
    const FVector* At=nullptr;
    int Count=0;
    int First=0;
    int Key=0;
    const FVector* Flank=nullptr; // the same Redoubt lane's alternate post
    bool LanternRoof=false;
    const FVector& Spot(int Index) const {return At[(First+Index)%Count];}
};

bool Staged(const AField& F);
FPosts For(const AField& F,const FHostile& B);

// Unlike a perimeter spawn these anchors have an authored floor, including
// balconies. Check the entire landing spot on the same sheet. Neighborhood
// alternatives must have an unobstructed walk back to the original post.
inline bool Footprint(const FFluxNav& Nav,const FVector& P)
{
    if(!Nav.Connected(P)||FMath::Abs(Nav.OnFloor(P).Z-P.Z)>1.)return false;
    for(int I:{-1,1})for(int J:{0,1})
    {
        const FVector Side=P+FVector(J?I*96.:0.,J?0.:I*96.,0.);
        if(!Nav.Walkable(Side)||FMath::Abs(Nav.OnFloor(Side).Z-P.Z)>1.)return false;
    }
    return true;
}

struct FOffer
{
    FVector At=FVector::ZeroVector;
    double Range2=0.;
    bool Hidden=false;
};

// Query at most six original posts for live sight lines. Offset positions
// never arrive silently, even if behind cover. No per-tick path search.
template<class TSpace,class TShade>
FOffer Choose(const FPosts& Posts,const FFluxNav& Nav,FVector Player,FVector Stuck,
    bool Extended,TSpace&& Space,TShade&& Shade)
{
    FOffer Best;
    auto Try=[&](FVector Point,const FVector* Origin)
    {
        const double Dist=FVector::DistSquared2D(Point,Player);
        if(!DoorPlay::FarEnough(Dist,false)||(Origin&&Dist<=Best.Range2)||
           FVector::DistSquared(Point,Stuck)<242.*242.||!Footprint(Nav,Point))return;
        if(Origin&&(!Nav.Layered()||!Nav.Line(*Origin,Point)))return;
        if(!Space(Point))return;
        const bool Hidden=!Origin&&Shade(Point);
        if(Hidden||Dist>Best.Range2)Best={Point,Dist,Hidden};
    };
    for(int K=0;K<Posts.Count&&!Best.Hidden;++K)Try(Posts.Spot(K),nullptr);
    if(!Extended||Best.Hidden||DoorPlay::FarEnough(Best.Range2,true))return Best;
    if(Posts.Flank)
    {
        Try(*Posts.Flank,nullptr);
        if(Best.Hidden||DoorPlay::FarEnough(Best.Range2,true))return Best;
    }
    // Bounded fan around the same pad. Diagonal extents never exceed
    // the axial search radius by more than one grid cell.
    for(int K=0;K<Posts.Count;++K)
    {
        const FVector& A=Posts.Spot(K);
        // Top lantern: both spawn points share the same center line. Two
        // narrow strips run east, clear of the lens, along the upper rail.
        if(Posts.LanternRoof)for(double X:{1344.,1696.,1984.})for(double Y:{-224.,0.,224.})
            Try(A+FVector(X,Y,0),&A);
        for(double R:{320.,640.,960.})for(double S:{-1.,1.})
        {
            Try(A+FVector(S*R,0,0),&A);
            Try(A+FVector(0,S*R,0),&A);
            for(double T:{-1.,1.})Try(A+FVector(S*.72*R,T*.72*R,0),&A);
        }
    }
    return Best;
}
}

