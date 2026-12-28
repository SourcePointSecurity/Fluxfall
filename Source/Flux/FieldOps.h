#pragma once
#include "CoreMinimal.h"
#include "Ironwork.h"

class AField;
class AFluxHUD;
class AActor;
class UCanvas;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
struct FHostile;

struct FFieldOps
{
    Ironwork::FHeat Heat;
    TWeakObjectPtr<AActor> Rig,Carrier,Crew[3];
    TWeakObjectPtr<UProceduralMeshComponent> Press,Head,Choice[2],Collar;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[5];
    int32 Last[5]={-1,-1,-1,-1,-1};
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Lines;
    FVector Center=FVector::ZeroVector,Axis=FVector::RightVector;
    Ironwork::EJob Job=Ironwork::EJob::Ram;
    float Tell=0,Charged=0,Delay=0,Scout=0,Notice=0,Pulse=0,Phase=0,DrawAt=0;
    int32 Wave=0,Seed=0,Spoils=0,XP=0,Gun=-1,WinId=-1;
    int32 Starts=0,Links=0,Disarms=0,Drains=0,Moves=0,Banks=0,Vents=0,Proofs=0,Spins=0;
    bool Chosen=false,Stoke=false,Panel=false,Confirm=false,Reached=false,Ready=false;
    FString Banner;
    bool Paid(const AField& F)const;
    bool Eligible(const AField& F)const;
    bool Regular(const AField& F)const;
    bool Inside(const AField& F)const;
    int32 Pad(const AField& F)const;
    FVector Socket(int Sign)const{return Center+Axis*(Sign*Ironwork::Cell);}
    void Reset(AField& F);
    bool Input(AField& F,bool Open,bool Accept,bool Close,int Step);
    void Tick(AField& F,float Dt);
    void Hit(AField& F,const FHostile& B,float Damage,bool Crit);
    bool Route(AField& F,const FHostile& B,FVector& Direction,float& Speed);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
    void Chart(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
private:
    bool Locate(AField& F);
    void Start(AField& F);
    void Resolve(AField& F);
    void Choose(AField& F,float Dt);
    void Combat(AField& F,float Dt);
    void Break(AField& F,const FHostile& B);
    void Assemble(AField& F);
    void Display(AField& F);
    void Remove(AField& F);
};
void FluxFieldOpsTrial(AField& F,float Previous);
