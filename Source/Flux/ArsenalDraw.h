#pragma once
#include "CoreMinimal.h"
#include "FluxShapeData.h"

class AField;

namespace ArsenalDraw
{
// Only ShapeList publishes consumed geometry. Preview data stays private
// until requested by the exact same resolved file name on the game thread.
using FCache=TMap<FString,TUniquePtr<FluxShapeData::FParts>>;
FCache& Shapes();
bool Take(const FString& Name,FluxShapeData::FParts& Destination);
void Decode(const FString& Path,FluxShapeData::FParts& Parts);
void Tick(AField& F,float Dt);
void Close(const AField& F);

#if !UE_BUILD_SHIPPING
bool Original();
#if WITH_DEV_AUTOMATION_TESTS
bool AuditPacket();
#endif
void Preview(AField& F,int32 Model,int64 Fit,int32 Sockets);
struct FMeasure
{
    double Start=0,Core=0,Mechanism=0,Read=0,Assembly=0;
    int32 Family,Cold=0,Ready=0,Grain=0,Primer=0;
    double Peak=0;
    FString Slowest;
    FMeasure* Before=nullptr;
    explicit FMeasure(int32 Model);
    void Receiver();
    void Rig();
    ~FMeasure();
};
struct FSectionTime
{
    FMeasure* Live;
    double At=0;
    bool Binding;
    const FString* Label;
    explicit FSectionTime(bool Shape,const FString* Part=nullptr);
    ~FSectionTime();
};
#endif
}
