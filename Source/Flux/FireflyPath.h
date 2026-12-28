#pragma once
#include "BreadcrumbPath.h"
#include "FireflyRules.h"

namespace FireflyRules
{
// Ground projection must be continuous along the entire span. Neither a
// raised wraparound deck nor an open window lets the decoy change floors.
template<class TClear>
double Move(const FFluxNav& N,FVector& At,const FVector& Ahead,double Want,TClear&& Open)
{
 double Gone=0;
 while(Want-Gone>.0001)
 {
  const double Step=Want-Gone<StepSize?Want-Gone:StepSize;
  const auto End=N.OnFloor(At+Ahead*Step);
  if(!N.Walkable(End)||!Highline::LegalRise(At,End)||!FBreadcrumbPath::Straight(N,At,End))break;
  if(!Open(At,End))break;
  Gone+=Step;At=End;
 }
 return Gone;
}
}
