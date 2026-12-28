#pragma once
#include "WatchPlan.h"
namespace WatchPlan
{
// A deterministic route for the controller trial. The alternate inclines
// and drop edges stay available throughout the fight.
inline int WalkCourse(const FSite& P,TArray<FVector>& Marks)
{
    Marks.Reset();
    auto Go=[&](double X,double Y,double Z=0.){Marks.Add(FVector(X,Y,Z));};
    Go(0,0);
    if(P.Id==0){
        Go(0,4608);Go(3490,4608,512);
    }else if(P.Id==1){
        Go(1190,1590);Go(3410,1640);Go(5632,1300);
        Go(5632,5760,512);Go(3770,5760,512);
        Go(3200,5130,512);Go(2800,4750,512);
    }else{
        Go(0,-4608);Go(4700,-4608,512);
    }
    Marks.Add(P.SpringAt[0]);
    return Marks.Num();
}
}
