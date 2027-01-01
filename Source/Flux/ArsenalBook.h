#pragma once
#include "ArchipelagoBook.h"

// Only the service socket is shared. Model, inventory and art codes are
// stable, independent of a mesh path, localization or icon order.
namespace Arsenal
{
constexpr int First=Archipelago::End, FirstModel=Archipelago::ModelCount;
constexpr int Models=101, End=1400, ModelCount=FirstModel+Models, Houses=7;
constexpr int Tide=1120,TideModel=134,TideRows=8;
constexpr int LongRows=24, Wide=LongRows*9;
enum class EPump:unsigned char { Beat,Run,Focus,Rest,Repeat,Change,Rise,Fade,Burst,Low,Opening,
    Hit,Crit,Volley,Vent,Forward,Back,Brace,Land,Reverse,
    Hitch,Tack,Haul,Reef,Glide,Thaw,Scull,Crack };
enum class EFlight:unsigned char { Line,Bore,Bank,Skip,Seed,Meteor,Spiral,Sine,Hook,Vault,Braid,Weft,Facet };
enum class EGift:unsigned char { Pierce,Chain,Blast,Freeze,Scorch,Quick,Needle,Return,Stagger,Execute,Surge };
enum class EMotion:unsigned char { Lyre,Gong,Crook,Piston,Wreath,Talon,Cage,Palm,Fin,Iris,Spire,Globe };
struct FDesign
{
    int Index,Port,House,Art,Legacy,Arm;
    EPump Pump;
    int Cost;
    EFlight Flight;
    EGift Gift;
    EMotion Motion;
    int Period,Rays,Zoom,Reach;
    unsigned Glow;
};
inline constexpr FDesign Designs[]={
#include "ArsenalRegister.inl"
};
constexpr bool Gun(int Id){return Id>=First&&Id<End;}
constexpr bool Real(int I){return I>=0&&I<Models;}
constexpr int Split=TideModel-FirstModel;
constexpr int FirstIn(int I){
    if(!Real(I))return -1;
    if(I<Split)return First+8*I+(I<LongRows?I:LongRows);
    const int J=I-Split;
    return Tide+8*J+(J<TideRows?J:TideRows);
}
constexpr int Variants(int I){return Real(I)?8+int(I<LongRows||(I>=Split&&I<Split+TideRows)):0;}
constexpr int Family(int Id){
    if(!Gun(Id))return -1;
    if(Id<Tide)return Id<First+Wide?(Id-First)/9:LongRows+(Id-First-Wide)/8;
    return Split+(Id<Tide+TideRows*9?(Id-Tide)/9:TideRows+(Id-Tide-TideRows*9)/8);
}
constexpr int Tune(int Id){return Gun(Id)?Id-FirstIn(Family(Id)):-1;}
constexpr int ModelFor(int Id){return Gun(Id)?FirstModel+Family(Id):-1;}
constexpr bool Handles(int M){return M>=FirstModel&&M<ModelCount;}
constexpr const FDesign& Design(int M){return Designs[Handles(M)?M-FirstModel:0];}
constexpr const FDesign& Rule(int Id){return Design(ModelFor(Id));}
constexpr int Quick(int M){
    constexpr int Roles[]={0,1,2,3,4,5,6,7,5,7};
    return Handles(M)?Roles[Design(M).Arm]:-1;
}
constexpr int Summit(int M){
    constexpr int Roles[]={2,0,1,1,2,0,1,2,0,0};
    return Handles(M)?Roles[Design(M).Arm]:-1;
}
constexpr int Socket(int M){return Handles(M)?Design(M).Port:M;}
constexpr float Zoom(int M){return Handles(M)?float(Design(M).Zoom):0.f;}
constexpr int Audio(int M,int Event){
    if(!Handles(M)||Event<0||Event>=4)return -1;
    return (M<TideModel?2096+(M-FirstModel)*4:2600+(M-TideModel)*4)+Event;
}
constexpr int HouseFilter=65,Filter=HouseFilter+Houses,Groups=Filter+Models;
constexpr int HouseStart[]={0,11,22,33,50,67,84,101};
constexpr bool Discovery(int Serial){return Serial>0&&(Serial%3)!=0;}
constexpr bool Layout()
{
    for(int I=0;I<Models;++I){
        const auto& R=Designs[I];
        if(R.Index!=I||R.House<0||R.House>=Houses||I<HouseStart[R.House]||I>=HouseStart[R.House+1])return false;
        if(R.Port<53||R.Port>56||R.Rays<1||R.Rays>9||R.Rays%2==0||R.Cost<1||R.Art<0||R.Art>2||R.Legacy<0||R.Legacy>=6)return false;
        if(R.Arm<0||R.Arm>=10)return false;
        for(int J=0;J<Variants(I);++J){
            const int Id=FirstIn(I)+J;
            if(Family(Id)!=I||Tune(Id)!=J||ModelFor(Id)!=I+FirstModel)return false;
        }
    }
    return true;
}
static_assert(sizeof(Designs)/sizeof(*Designs)==Models&&First==560&&FirstModel==67&&Groups==173);
static_assert(Layout()&&Tide==FirstIn(66)+Variants(66)&&ModelCount==168&&Audio(133,3)==2363);
static_assert(End==FirstIn(Models-1)+Variants(Models-1)&&Audio(134,0)==2600&&Audio(167,3)==2735);

#if defined(TEXT)
struct FLabel {const TCHAR* Name;const TCHAR* Prefix;const TCHAR* Idle;const TCHAR* Ready;const TCHAR* Flight;};
inline const FLabel& Label(int M)
{
    static const FLabel Words[]={
#include "ArsenalLabels.inl"
    };
    static_assert(sizeof(Words)/sizeof(*Words)==Models);
    return Words[Handles(M)?M-FirstModel:0];
}
inline const TCHAR* Effect(int Id)
{
    static const TCHAR* const Text[]={
#include "ArsenalHints.inl"
    };
    static_assert(sizeof(Text)/sizeof(*Text)==End-First);
    return Gun(Id)?Text[Id-First]:TEXT("");
}
#endif
}
