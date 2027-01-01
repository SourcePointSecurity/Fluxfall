#pragma once
#include <cstdint>

// Portable board rules shared by the profile adapter, map, and traversal.
namespace Outland
{
constexpr int Width=5,Shore=Width*Width,Sites=2*Shore,Home=Shore/2;
constexpr int64_t All=(int64_t(1)<<Sites)-1;
constexpr int LastCycle=9999;
namespace LayoutUI
{
constexpr float GridLeft=44.f,GridTop=138.f,DX=151.f,DY=93.f,CellW=141.f,CellH=83.f;
constexpr float Info=824.f,Wide=408.f;
constexpr float LocalX=416.f,LocalY=364.f,LocalSize=442.f;
constexpr float TileX(int Id){return GridLeft+(Id%Width)*DX;}
constexpr float TileY(int Id){return GridTop+((Id%Shore)/Width)*DY;}
}
enum class EJob : uint8_t { Light, Courier, Break, Rescue, Hold, Hunt, Race, Scan, Count };

constexpr bool Valid(int Id){return Id>=0&&Id<Sites;}
constexpr int Safe(int Id){return Valid(Id)?Id:Home;}
constexpr int64_t Bit(int Id){return Valid(Id)?int64_t(1)<<Id:0;}
constexpr int64_t Bits(int64_t Mask){return Mask<0?0:Mask&All;}
constexpr bool Has(int64_t Mask,int Id){return (Bits(Mask)&Bit(Id))!=0;}
constexpr int Pop(int64_t Mask)
{
    int Count=0;
    for(int64_t M=Bits(Mask);M;M&=M-1)++Count;
    return Count;
}
constexpr int AbsDiff(int A,int B){return A>B?A-B:B-A;}
constexpr int Distance(int A,int B)
{
    return AbsDiff(A%Width,B%Width)+AbsDiff(A/Width,B/Width);
}
constexpr int Risk(int Id)
{
    const int D=Distance(Home,Safe(Id)%Shore);
    return D==4?5:D+int(Id>=Shore);
}
constexpr int Neighbor(int Id,int Way)
{
    if(!Valid(Id)||Way<0||Way>3)return -1;
    const int Next=Id+(Way==0?-Width:Way==1?1:Way==2?Width:-1);
    return Valid(Next)&&Distance(Id,Next)==1?Next:-1;
}
constexpr int Opposite(int Way){return (Way+2)%4;}
constexpr bool Ferry(int Id,int Way)
{
    const int To=Neighbor(Id,Way);
    return Valid(To)&&To/Shore!=Id/Shore;
}
constexpr int OtherSide(int Id){return (Safe(Id)+Shore)%Sites;}

constexpr int Toward(int From,int Target)
{
    if(!Valid(From)||!Valid(Target)||From==Target)return -1;
    int Best=-1;
    for(int Way=0;Way<4;++Way)
    {
        const int Next=Neighbor(From,Way);
        if(Valid(Next)&&Distance(Next,Target)<Distance(From,Target))
        {
            if(Best<0||Risk(Next)<Risk(Neighbor(From,Best)))Best=Way;
        }
    }
    return Best;
}
// The preview and the physical exits always choose the same next district.
// Indexes 0..49 fit in a mask even on a route through both shores.
struct FTrip
{
    int64_t Trail=0;
    int Transfer=-1;
    int Legs=0;
};
constexpr FTrip Itinerary(int From,int To)
{
    if(!Valid(From)||!Valid(To))return {};
    FTrip Trip;
    Trip.Trail=Bit(From);
    for(int At=From;At!=To&&Trip.Legs<Sites;)
    {
        const int Way=Toward(At,To);
        if(Way<0)return {};
        if(Ferry(At,Way))Trip.Transfer=At;
        At=Neighbor(At,Way);
        Trip.Trail|=Bit(At);
        ++Trip.Legs;
    }
    return Trip;
}
constexpr int Neighbors(int Id,int64_t Taken)
{
    int Count=0;
    for(int Way=0;Way<4;++Way)Count+=int(Has(Taken,Neighbor(Id,Way)));
    return Count;
}
constexpr int64_t Corners=Bit(0)|Bit(4)|Bit(20)|Bit(24)|Bit(25)|Bit(29)|Bit(45)|Bit(49);
constexpr bool CanJump(int Id,int Destination,int64_t Taken)
{
    return Valid(Id)&&Valid(Destination)&&Id!=Destination&&
        (Destination==Home||Has(Taken,Destination));
}
constexpr int Region(int Cycle){return Cycle<0?0:Cycle>LastCycle?LastCycle:Cycle;}
constexpr int Card(int Id,int Cycle)
{
    // Permute the 50 storage slots associated with this region.
    return Region(Cycle)*Sites+1+((Safe(Id)+Sites-Home)*7+3)%Sites;
}
constexpr uint32_t Layout(uint32_t Seed,int Wave)
{
    return Seed+7919u*uint32_t(Wave);
}
constexpr EJob Job(uint32_t Seed,int Id,int Cycle)
{
    if(!Valid(Id)||Id==Home)return EJob::Light;
    if(Id==Home+Shore)return EJob::Scan;
    const int Local=Id%Shore;
    const int Ordinal=Local>Home?Local-1:Local;
    const uint32_t Key=(Seed%65521u)+uint32_t(Region(Cycle))*3571u+uint32_t(Id/Shore)*21u;
    // Three assignments of each family per shore plus both central ports.
    return EJob((uint32_t(Ordinal)*((Key%4u)*2u+1u)+Key/4u)%uint32_t(EJob::Count));
}
constexpr int NextTask(int Mask)
{
    for(int I=0;I<3;++I)if(!(Mask&(1<<I)))return I;
    return -1;
}
constexpr bool Sequence(EJob JobType)
{
    return JobType==EJob::Courier||JobType==EJob::Race;
}
constexpr bool Available(EJob JobType,int Mask,int I)
{
    return I>=0&&I<3&&!(Mask&(1<<I))&&(!Sequence(JobType)||I==NextTask(Mask));
}
constexpr int Complete(EJob JobType,int Mask,int I)
{
    return ((Mask&7)|(Available(JobType,Mask,I)?1<<I:0));
}
constexpr int Boss(int Id,int Cycle)
{
    constexpr int Pool[]={5,6,11,12,13,14,21,22,23,24,25,26,30,31,32};
    return Pool[(Safe(Id)*7+Region(Cycle)*11+6)%15];
}
constexpr float Channel(EJob JobType)
{
    return JobType==EJob::Hold?8.f:JobType==EJob::Scan?1.4f:
           JobType==EJob::Light?2.25f:.18f;
}
constexpr float Radius(EJob JobType)
{
    return JobType==EJob::Hold?620.f:JobType==EJob::Race?325.f:260.f;
}
constexpr bool FrontCover(double Incident,bool Tucked,bool Shot)
{
    return Tucked&&Shot&&Incident>.40;
}
constexpr int CountPins(int Mask){return Pop(Mask&7);}
static_assert(Sites==50&&Neighbor(Home,0)==7&&Toward(24,Home)==0);
static_assert(Neighbor(49,2)==-1&&Ferry(20,2)&&Ferry(29,0)&&Pop(All)==50&&Pop(Corners)==8);
static_assert(Card(Home,0)==4&&Job(757,Home,0)==EJob::Light);
}
