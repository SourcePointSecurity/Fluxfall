#pragma once
#include "OperatorRules.h"

namespace OperatorFollow
{
enum class EShape { Cross,Fan,Burst,Line,Spark,Needle,Pull,Push,Ring };
enum class EBonus { Expose,Haste,Stagger,Heat,Frost,Guard,Mend,Rack,Mana };
struct FEntry{EShape Shape;EBonus Bonus;};
namespace Table
{
using F=EShape;
using G=EBonus;
inline constexpr FEntry Deck[][2]={
#include "OperatorFollow.inl"
};
static_assert(sizeof(Deck)/sizeof(Deck[0])==OperatorRules::Total);
}
constexpr FEntry Spec(int H,bool Alternate)
{
    return Table::Deck[OperatorRules::Valid(H)?H-OperatorRules::First:0][Alternate?1:0];
}
constexpr int Cap(EShape S)
{
    return S==EShape::Needle?1:S==EShape::Spark?3:S==EShape::Ring?6:
           S==EShape::Line||S==EShape::Pull||S==EShape::Push?4:5;
}
}
