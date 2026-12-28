#pragma once
#include "CoreMinimal.h"

class AField;
namespace AviaryLoot
{
 bool Claimed(const AField& F);
 void Claim(AField& F,float Seconds,int32 Breaks);
}
