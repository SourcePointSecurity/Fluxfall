#pragma once
#include "CoreMinimal.h"
#include "FurnaceRules.h"

class AField;
class AActor;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FHostile;

struct FFurnacePowers
{
    struct FSalvo
    {
        FVector From=FVector::ZeroVector,To=FVector::ZeroVector;
        double Rise=0;
        float Age=0,Draw=0;
        int Source=INDEX_NONE;
        bool Manual=false;
        FVector At(double T) const {return From+(To-From)*T+FVector(0,0,Rise*FurnaceLogic::Arch(T));}
    };
    struct FMark
    {
        TWeakObjectPtr<AActor> Key;
        FurnaceLogic::FFracture Armor;
    };
    struct FTrack
    {
        TWeakObjectPtr<AActor> Key;
        FVector Last=FVector::ZeroVector,Speed=FVector::ZeroVector;
    };
    Crew::FCast Kit;
    uint32 Serial=0;
    int Level=1,Source=INDEX_NONE,Hits=0,Returns=0,Landings=0,FollowHits=0;
    float Time=0,Travel=0,Frame=0,Sample=0,Light=0,SoundWait=0;
    FVector At=FVector::ZeroVector,Direction=FVector::ZeroVector;
    FRotator Body=FRotator::ZeroRotator,Aim=FRotator::ZeroRotator,Sight=FRotator::ZeroRotator;
    int Search=0;
    FurnaceLogic::FSpin Spin;
    FurnaceLogic::FRack Rack;
    bool Deployed=false;
    TArray<TWeakObjectPtr<AActor>> Cut;
    TArray<FSalvo> Salvos;
    TArray<FMark> Marks;
    TArray<FTrack> Tracks;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
    TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Lamps;

    bool Active() const {return Deployed||Salvos.Num()>0||Marks.Num()>0;}
    bool CanPlace(AField& F);
    void Begin(AField& F);
    void Reset(AField& F);
    void Update(AField& F,float Dt);
    float Contact(AField& F,FHostile& Target,int Hero,uint32 ShotSerial,bool& Used);
    bool CanFollow(AField& F,int Hero);
    void Follow(AField& F,int Hero);
    FString Status() const;
private:
    FVector Site=FVector::ZeroVector,PlanCenter=FVector::ZeroVector,PlanSide=FVector::ZeroVector;
    FSalvo ManualShell;
    TArray<TWeakObjectPtr<AActor>> Sweep;
    void Disc(AField& F,float Dt);
    void Slice(AField& F,FVector End);
    void Cart(AField& F,float Dt);
    void Fly(AField& F,float Dt);
    void Detonate(AField& F,const FSalvo& Shell);
    void Build(AField& F);
    void Pose(AField& F,float Dt);
    void ClearRig();
    void ShowShell(AField& F,FSalvo& Shell,FVector Tail,FVector Nose,float Fraction);
    void ShowImpact(AField& F,FVector Spot);
};
