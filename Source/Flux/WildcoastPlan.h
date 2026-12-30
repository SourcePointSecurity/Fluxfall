#pragma once
#include "CoreMinimal.h"
#include "WildcoastPaths.h"

namespace Wildcoast
{
struct FMount
{
    FVector At=FVector::ZeroVector;
    double Facing=0.,Scale=1.;
};

struct FPlan
{
    int Id=INDEX_NONE;
    FVector Wells[Sites]{};
    int Built=0;
    TArray<FMount> Peaks,Stands,Shores,Streams,Fords;
    bool Active()const{return Valid(Id);}
    int Kind()const{return Region(Id);}
    int Cell(FVector Where)const{
        for(int I=0;I<Built;++I){
            const FVector V=Where-Wells[I];
            if(Over(V.X*V.X+V.Y*V.Y,V.Z))return I;
        }
        return INDEX_NONE;
    }
};
}

