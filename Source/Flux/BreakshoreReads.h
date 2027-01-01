#pragma once
#include "BreakshoreReadRules.h"

class AField;
struct FHostile;
namespace BreakshoreReads
{
struct FBatch;
void Hurt(FHostile& B,float Now,float Lost,bool Critical);
void Present(AField& F);
void Reset(AField& F);
#if !UE_BUILD_SHIPPING
struct FFragment
{
    // Center-line endpoints and width of one silver or amber strip,
    // projected directly from the submitted impact mesh.
    double X=0.,Y=0.,U=0.,V=0.,Width=0.;
};
struct FAudit
{
    FPlacement Marks[Slots];
    FFragment Fragments[6];
    int FragmentCount=0;
    int Sign[Slots]{},Phase[Slots]{};
    int Seen=0,Count=0,Rejected=0,Queries=0,Overlaps=0,Sections=0,Faces=0,Response=0;
    double Millis=0.;
};
bool Inspect(const AField& F,FAudit& Stats);
void Trial(AField& F,float Previous);
#endif
}
