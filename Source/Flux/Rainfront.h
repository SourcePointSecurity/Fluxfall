#pragma once
#include "CoreMinimal.h"
#include "RainfrontSite.h"
class AField;
class AActor;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UWorld;

namespace Rainfront
{
enum EReply:int {Waiting,Arc,Freeze,Steam};
constexpr EReply React(float Wet,float Rest,float Shock,float Chill,float Fire,float Now)
{
    if(!(Wet>Now&&Rest<=Now))return Waiting;
    return Shock>Now?Arc:Chill>Now?Freeze:Fire>0?Steam:Waiting;
}
struct FStage
{
    FSite Sites;
    TWeakObjectPtr<UProceduralMeshComponent> Hand[Pools],Rotor[Pools],Face[Pools];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lens[Pools];
    int Art=0,Entered=0,Primes=0,PlayerStep[Pools]={-1,-1,-1,-1},Last=-1;
    double Time=0,Next=0,NextFoot=0,NextShot=0,NextWind=0;
    bool Special=false,Hinted=false;
    void Start(AActor* Owner,const FSite& Plan);
    void Advance(UWorld* World,float Dt);
    void Touch(AField& F);
    void Splash(AField& F,FVector Point,bool Shot);
    FString Status()const;
    const TCHAR* Lesson()const;
};
FStage* Find(UWorld* World);
struct FLinks
{
    float Time=0,NextSound=0;
    int Contact[4]{};
    void Step(AField& Field);
};
}
