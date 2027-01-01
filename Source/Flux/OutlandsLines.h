#pragma once

#include "OutlandsAtlas.h"

// Every site has exactly one place in a line. A completed stop is a bit
// on the regional chart. A shipment in the field is never serialized.
namespace Outland::Lines
{
constexpr int Count=10,Stops=5;
constexpr bool ValidLine(int Id){return Id>=0&&Id<Count;}
constexpr bool Trunk(int Id){return Id>=2&&Id<=6;}
constexpr int Route(int District)
{
    if(!Valid(District))return -1;
    const int Row=District/Width;
    return Trunk(Row)?2+District%Width:Row;
}
constexpr int Site(int Id,int Step)
{
    if(!ValidLine(Id)||Step<0||Step>=Stops)return -1;
    return Trunk(Id)?(Step+2)*Width+Id-2:Id*Width+((Id&1)?Stops-1-Step:Step);
}
constexpr int Stage(int District)
{
    const int Id=Route(District);
    if(!ValidLine(Id))return -1;
    if(Trunk(Id))return District/Width-2;
    return (Id&1)?Stops-1-District%Width:District%Width;
}
constexpr int Advance(int District){return Site(Route(District),Stage(District)+1);}
constexpr int Back(int District){return Site(Route(District),Stage(District)-1);}
constexpr int64_t Prefix(int Id,int Length)
{
    int64_t Mask=0;
    for(int I=0;I<Stops&&I<Length;++I)Mask|=Bit(Site(Id,I));
    return Mask;
}
constexpr int Recorded(int Id,int64_t Stamps)
{
    int I=0;
    while(I<Stops&&Has(Stamps,Site(Id,I)))++I;
    return I;
}
constexpr int64_t Normalize(int64_t Stamps,int64_t Secured)
{
    // Require a secured origin. An intermediate pass can legitimately be
    // earned in a hostile district before its independent order is finished.
    int64_t Mask=0;
    for(int Id=0;Id<Count;++Id)
        if(Has(Secured,Site(Id,0)))Mask|=Prefix(Id,Recorded(Id,Stamps));
    return Mask;
}
constexpr bool Delivered(int Id,int64_t Stamps){return Recorded(Id,Stamps)==Stops;}
constexpr int Finished(int64_t Stamps)
{
    int N=0;
    for(int Id=0;Id<Count;++Id)N+=int(Delivered(Id,Stamps));
    return N;
}
constexpr int Resume(int Id,int64_t Stamps,int64_t Secured)
{
    if(!Has(Secured,Site(Id,0)))return -1;
    const int N=Recorded(Id,Stamps);
    return N==Stops?-1:Site(Id,N?N-1:0);
}
constexpr bool CanCollect(int District,int64_t Stamps,int64_t Secured)
{
    return Valid(District)&&Resume(Route(District),Stamps,Secured)==District;
}
constexpr bool CanArrive(int From,int To,int Entered,int64_t Stamps,int64_t Secured)
{
    return Valid(From)&&Valid(To)&&Advance(From)==To&&Neighbor(To,Entered)==From&&
        Has(Stamps,From)&&CanCollect(From,Stamps,Secured);
}
constexpr int XP(int Step){return Step==1?65:Step==2?85:Step==3?95:Step==4?175:0;}
constexpr int Alloy(int Step){return Step==1?22:Step==2?30:Step==3?38:Step==4?80:0;}
constexpr float Shield(int District,int64_t Stamps)
{
    return Delivered(Route(District),Stamps)?.12f:0.f;
}
constexpr bool Geometry()
{
    int64_t AllSites=0;
    int Changes=0;
    for(int Id=0;Id<Count;++Id)
        for(int I=0;I<Stops;++I)
        {
            const int D=Site(Id,I);
            if(!Valid(D)||Has(AllSites,D)||Stage(D)!=I||Route(D)!=Id)return false;
            AllSites|=Bit(D);
            if(!I)continue;
            const int A=Site(Id,I-1),Way=Toward(A,D);
            if(Neighbor(A,Way)!=D||Advance(A)!=D||Back(D)!=A)return false;
            Changes+=int(Ferry(A,Way));
        }
    return AllSites==All&&Changes==Width;
}
static_assert(Geometry()&&Site(4,0)==Home&&Site(4,4)==32);
static_assert(Normalize(All,All)==All&&Normalize(All,0)==0);
}
