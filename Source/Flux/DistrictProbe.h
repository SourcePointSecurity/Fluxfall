#pragma once
#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
class AField;
namespace DistrictProbe
{
enum EBucket {Game,Room,Yard,Spawn,Arrange,Hunt,Shape,Rail,Disk,Prep,Total};
struct FScope
{
    EBucket Key;
    double Start=0.;
    const FString* Name=nullptr;
    explicit FScope(EBucket In,int Kind=-1,const FString* Asset=nullptr);
    ~FScope();
    void Finish();
};
void Frame(AField& F);
void Census(AField& F);
}
#endif
