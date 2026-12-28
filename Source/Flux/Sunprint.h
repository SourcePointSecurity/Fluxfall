#pragma once
#include "CoreMinimal.h"
#include "SunprintRules.h"

class AField;
class AFluxHUD;
class AActor;
class UCanvas;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;

struct FPilotRites
{
    Crew::FCast Kit;
    SunprintLaw::FGauge Gauge;
    TWeakObjectPtr<UProceduralMeshComponent> Device;
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
    float Granted=0;
    bool Active()const{return Running;}
    void Begin(AField& F);
    void Spell(AField& F,int32 School);
    void Contact(AField& F,const FHostile& Bot,float Sent);
    void Update(AField& F,float Dt);
    void Reset(AField& F);
    void Draw(AFluxHUD&,AField&,UCanvas&)const;
private:
    bool Running=false,Pending=false;
    int32 Level=1;
    float Launch=-1,Result=0,NextSound=0;
    double Scan=0,Turn=0,Pulse=0;
    FVector Last=FVector::ZeroVector,Spot=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Subject;
    bool Live(const AField& F)const;
    void Release(AField& F,bool Complete);
    void Volley(AField& F);
    void Pose(AField& F,float Dt);
};
#if !UE_BUILD_SHIPPING
void FluxSunprintTrial(AField&,float);
#endif
