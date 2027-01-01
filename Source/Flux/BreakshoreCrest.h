#pragma once
#include "BreakshoreCrestRules.h"

class AField;
struct FHostile;
namespace BreakshoreCrest
{
void Strip(FHostile& B);
void Fit(FHostile& B);
void Turn(FHostile& B,const FInput& I);
#if !UE_BUILD_SHIPPING
void Trial(AField& F,float Previous);
#endif
}
