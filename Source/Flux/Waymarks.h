#pragma once
#include "WaymarkRules.h"
class AField;

// Combat meter is deliberately per sortie. Level alone determines the rank.
struct FFluxWaymarks
{
 FluxWaymark::FCharge Meter;
 float ReceiptUntil=0;
 int Used=0; // 1 shelter, 2 surge
 void Earn(AField& F,int OldLevel,bool Boss);
 bool Invoke(AField& F,bool Mend);
};
