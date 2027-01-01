#pragma once

#include "CoreMinimal.h"
#include "BreakshoreRules.h"

class AActor;
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UWorld;

namespace Breakshore
{
struct FChannel
{
    FVector Origin,Forward,Side;
    FVector At(double X,double Y,double Z=0.)const{
        return Origin+Forward*X+Side*Y+FVector(0.,0.,Z);
    }
};
struct FSite
{
    int District=-1,Num=0;
    FVector Pad[Pads]{};
    double Heading[Pads]{};
    TArray<FChannel> Channels;
    void Channel(FVector Origin,double Yaw){
        const FVector Ahead=FRotator(0,Yaw,0).Vector();
        Channels.Add(FChannel{Origin,Ahead,FVector(-Ahead.Y,Ahead.X,0.)});
    }
    void Add(const FVector& Position,double Yaw)
    {
        if(Num<Pads){Pad[Num]=Position;Heading[Num++]=Yaw;}
    }
    int At(const FVector& P)const
    {
        for(int I=0;I<Num;++I)
            if(OnPad(FVector::DistSquared2D(P,Pad[I]),P.Z-Pad[I].Z))return I;
        return -1;
    }
};
struct FSea;
struct FStage
{
    FSite Sites;
    FRun Run;
    FTideRun Tide;
    TSharedPtr<FSea> Ocean;
    TWeakObjectPtr<UProceduralMeshComponent> Dial[Pads];
    TWeakObjectPtr<UMaterialInstanceDynamic> Light[Pads];
    double Time=0,Next=0;
    int LastLight[Pads]={-1,-1,-1,-1};
    bool Explained=false;
    void Start(AActor* Owner,const FSite& Layout);
    void Advance(float Dt);
    void Touch(AField& F);
    FLinearColor Hue(int Index)const;
    const TCHAR* Reward()const;
    void BuildSea(AActor* Owner);
    void AdvanceSea();
    void EnterSea(AField& F,bool Ground);
    bool Soaked(FVector Point)const;
    bool Ripple(FVector Point,FVector Normal,float Power);
};
FStage* Find(UWorld* World);
}

#if !UE_BUILD_SHIPPING
void FluxBreakshoreTrial(AField& F,float Previous);
void FluxBreakshoreFaunaTrial(AField& F,float Previous);
#endif
