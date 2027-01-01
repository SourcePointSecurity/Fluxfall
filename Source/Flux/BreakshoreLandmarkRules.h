#pragma once
#include "BreakshoreVistaRules.h"
#include <cmath>
#include <cstdint>

// Shared between the native coverage pass and the game. Geometry always
// points into the district from the far side of the physical walls.
namespace BreakshoreLandmarks
{
enum ESource:int {
    Fair,Skiff,Pump,Garden,Nursery,Engine,Wagon,Furnace,Bell,Chime,Dish,Arc,Needle,Ink,Flag,Archive,Wings,Sources
};
struct FOriginal{const char* Key;int Faces;};
inline constexpr FOriginal Library[]={
    {"sky_fair_base_lo",752},{"drift_skiff",2052},{"vector_pump",832},{"beacon_garden",1520},
    {"vector_nursery",548},{"relay_engine_lo",1648},{"relay_wagon_lo",904},{"vector_furnace",1000},
    {"drift_bell",2072},{"beacon_chime",628},{"dish",1148},{"beacon_arch",1760},
    {"signal_needle",1868},{"sky_ink_base_lo",604},{"beacon_flag",548},{"vector_archive",260},{"signal_wings",1124}
};
static_assert(sizeof(Library)/sizeof(Library[0])==Sources);
inline constexpr int MaxFull=5900,MaxSparse=3200;
inline constexpr int Coverage=350,Families=12;
inline constexpr double NorthX=11200.;
static_assert(Families==BreakshoreVista::Carvings);
constexpr bool Enabled(int District,int Coast,int Weather,bool Classic)
{
    return District>=0&&District<Coverage&&!Coast&&Weather>=0&&Weather<=2&&!Classic;
}
struct FPlan
{
    int District=-1,Kind=-1,Paint=0,Ribs=0;
    bool Sparse=false;
    double Half=0.,Rise=0.,Offset=0.;
    constexpr int Budget()const{return Sparse?MaxSparse:MaxFull;}
};
constexpr FPlan Design(int District,int Climate,bool Sparse)
{
    if(District<0||District>=Coverage||Climate<0||Climate>3)return {};
    const auto Town=BreakshoreVista::Design(District,Climate,0);
    // 2 sides x 7 bays x 5 roof spans x 5 cornice heights. The north
    // landmark and its outline survive rerolls of weather and cache sites.
    return {District,Town.Carving,Town.Paint,3+(District/25)%7,Sparse,
        1000.+60.*((District/5)%5),794.+42.*(District%5),
        (District<175?-1.:1.)*(4520.+80.*((District/25)%7))};
}
struct FPoint
{
    double X=0.,Y=0.,Z=0.;
    FPoint operator+(FPoint B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    FPoint operator-(FPoint B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    FPoint operator*(double T)const{return {X*T,Y*T,Z*T};}
    FPoint operator*(FPoint B)const{return {X*B.X,Y*B.Y,Z*B.Z};}
    FPoint Turn(int N)const
    {
        switch(N&3){
        case 1:return {-Y,X,Z};
        case 2:return {-X,-Y,Z};
        case 3:return {Y,-X,Z};
        default:return *this;
        }
    }
    FPoint Cross(FPoint B)const{return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    double Dot(FPoint B)const{return X*B.X+Y*B.Y+Z*B.Z;}
    FPoint Unit()const
    {
        const auto L2=Dot(*this);
        return L2>1.e-14?*this*(1./std::sqrt(L2)):FPoint{};
    }
};
struct FBoxFit
{
    FPoint Low{1.e7,1.e7,1.e7},High{-1.e7,-1.e7,-1.e7};
    void Include(FPoint P)
    {
        Low={P.X<Low.X?P.X:Low.X,P.Y<Low.Y?P.Y:Low.Y,P.Z<Low.Z?P.Z:Low.Z};
        High={P.X>High.X?P.X:High.X,P.Y>High.Y?P.Y:High.Y,P.Z>High.Z?P.Z:High.Z};
    }
    bool Usable()const{return High.X-Low.X>.001&&High.Y-Low.Y>.001&&High.Z-Low.Z>.001;}
    FPoint Fit(FPoint P)const
    {
        const auto V=P*2.-Low-High,D=High-Low;
        return {V.X/D.X,V.Y/D.Y,V.Z/D.Z};
    }
};
struct FDye{std::uint8_t R=0,G=0,B=0,Glow=0;};
inline constexpr FDye Shadow{31,39,55,0},Steel{87,107,125,0},Brass{193,148,81,5},
    Ivory{241,226,182,10},Porcelain{250,242,219,42},Nickel{168,184,197,1};
inline constexpr FDye Lacquer[]={{36,108,145,3},{170,75,42,3},{56,114,83,3},{100,69,150,3},
    {38,135,144,3},{148,96,49,3},{72,96,155,3},{148,67,102,3}};
struct FFace{FPoint A,B,C;FDye Pigment;};
inline bool Within(int Group,FPoint P)
{
    if(Group==0)
        return P.X>=10570.&&P.X<=11840.&&std::abs(P.Y)>=3110.&&std::abs(P.Y)<=6440.&&P.Z>=0.&&P.Z<=2980.;
    if(Group<1||Group>4)return false;
    const auto Q=P.Turn(1-Group);
    return Q.X>=10506.&&Q.X<=10840.&&std::abs(Q.Y)<=395.&&Q.Z>=570.&&Q.Z<=1055.;
}
constexpr int Primary(int Kind)
{
    constexpr int Keys[]={Fair,Skiff,Pump,Nursery,Engine,Furnace,Bell,Chime,Dish,Arc,Needle,Ink};
    return Kind>=0&&Kind<Families?Keys[Kind]:-1;
}
}
