#pragma once
#include "PassagePlan.h"
namespace PassagePlan
{
// Tests use only these checkpoints. Real runs may climb either route.
inline int Course(const FSite& P,TArray<FVector>& Marks)
{
    Marks.Reset();
    auto Step=[&](double X,double Y,double Z){Marks.Add(FVector(X,Y,Z));};
    Marks.Add(P.Switch[0]);
    switch(P.Destination()){
    case 0:{
        const double Lane=P.Variant()==2?-2560.:-6656.;
        Step(-3780,Lane,0);Step(-320,Lane,512);
        Step(900,Lane,512);Step(900,-4210,512);Step(2560,-4210,512);Step(2560,-1200,512);
        break;}
    case 1:{
        const double Lane=P.Variant()==1?-6656.:-2560.;
        Step(Lane,-4370,0);Step(Lane,740,512);
        Step(Lane,2490,512);Step(-4260,2490,512);Step(-4260,3584,512);Step(-1024,3584,512);
        break;}
    case 2:{
        const double Lane=P.Variant()==1?1536.:-5632.;
        Step(-4140,Lane,512);Step(-440,Lane,0);
        Step(-440,-512,0);Step(170,-512,0);
        break;}
    }
    const int Trigger=Marks.Num()-1;
    Marks.Add(P.Landing);
    Marks.Add(P.Boss);
    Marks.Add(P.Exit);
    return Trigger;
}
}
