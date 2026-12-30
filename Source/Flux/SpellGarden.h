#pragma once
#include "PetLaw.h"
#include "RecastRules.h"
#include <cmath>

// A temporary side room for the loan console. It has no drill number,
// recorded score, comparison slot or saved settings.
namespace SpellGarden
{
constexpr int Rows=4,Layouts=3,Targets=5;
constexpr int Cycle(int V,int D,int Count){return (V+D%Count+Count)%Count;}
struct FChoice
{
    int Left=0,Right=1,Pet=FieldPet::Nori,Layout=0;
    constexpr bool Valid()const
    {
        return SpellRecast::Valid(Left)&&SpellRecast::Valid(Right)&&Left!=Right&&
            FieldPet::Valid(Pet)&&Layout>=0&&Layout<Layouts;
    }
    constexpr void Swap(){const int A=Left;Left=Right;Right=A;}
    constexpr void Pick(int Row,int Delta)
    {
        if(!Valid()||Delta==0)return;
        if(Row==0||Row==1)
        {
            int& Item=Row?Right:Left;
            const int Other=Row?Left:Right;
            const int Next=Cycle(Item,Delta,SpellRecast::Schools);
            if(Next==Other)Swap();else Item=Next;
        }
        else if(Row==2)Pet=FieldPet::Pick(Pet,Delta);
        else if(Row==3)Layout=Cycle(Layout,Delta,Layouts);
    }
};
struct FStand
{
    bool Active=false;
    int Cursor=0;
    FChoice Using,Draft;
    constexpr void Queue(int Left,int Right,int Pet)
    {
        Draft={Left,Right,FieldPet::Valid(Pet)?Pet:FieldPet::Nori,Using.Layout};
        if(!Draft.Valid())Draft={};
        Cursor=0;
    }
};
struct FLocation{double X,Y;};
inline FLocation Place(int Layout,int Target,double Seconds)
{
    if(Target==0)return {Layout==1?315.:Layout==2?980.:780.,0.};
    const double Side=Target%2?-1.:1.;
    const bool Outer=Target>=3;
    if(Layout==1)return {Outer?384.:316.,Side*(Outer?320.:150.)};
    if(Layout==2)
    {
        const double Phase=Seconds*.94+Target*1.71;
        return {(Outer?1210.:844.)+std::sin(Phase)*128.,Side*((Outer?496.:239.)+std::cos(Phase)*59.)};
    }
    return {Outer?1080.:936.,Side*(Outer?390.:195.)};
}
// Start every unused school with all 12 points invested. A player who
// tuned the loan before entering keeps those choices on the practice copy.
template<class TProfile>
void Prepare(TProfile& P)
{
    for(int Id=0;Id<SpellRecast::Schools;++Id)
    {
        if(P.SpellPoints(Id)!=12)continue;
        constexpr int Preset[]={0,1,2,3,4,5,0,1,2,3,4,6};
        for(int Index:Preset)P.SpellLearn(Id,Index);
    }
}
constexpr int Tree()
{
    int Build=0;
    for(int I=0;I<FieldPet::Trees;++I)
    {
        const int Root=I*FieldPet::Rows;
        for(int J=0;J<4;++J)Build=FieldPet::Upgrade(Build,FieldPet::MaxBond,Root+J/2);
    }
    return Build;
}
static_assert(FieldPet::Spent(Tree())==FieldPet::MaxBond);
static_assert(FChoice{}.Valid());
}
