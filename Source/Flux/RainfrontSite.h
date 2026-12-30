#pragma once
#include "RainfrontRules.h"
namespace Rainfront
{
struct FSite
{
    int Id=-1,Waters=0,Towers=0;
    FVector Lake[Pools]{},Plinth[4]{};
    double Heading[4]{};
    bool Active()const{return Valid(Id);}
    int Belt()const{return Region(Id);}
    EFlow Flow()const{return Medium(Belt());}
    bool Ready()const{return Active()&&Waters==Pools&&Towers==4;}
    int At(FVector Spot)const{
        if(Ready())for(int J=0;J<Pools;++J)
            if(Inside(FVector::DistSquared2D(Lake[J],Spot),Spot.Z-Lake[J].Z))return J;
        return -1;
    }
};
}
