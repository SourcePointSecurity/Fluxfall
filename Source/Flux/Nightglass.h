#pragma once
#include "CoreMinimal.h"
#include "NightglassRules.h"

class AActor;
class AField;
class AFluxHUD;
class UCanvas;
class UAudioComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FNightglassLedger;

struct FNightglass
{
    struct FBody
    {
        TWeakObjectPtr<UProceduralMeshComponent> Shape;
        TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
        int32 Model=INDEX_NONE;
        int32 Hue=INDEX_NONE;
    };
    struct FRound
    {
        TSharedPtr<FNightglassLedger> File;
        FBody Body;
        TWeakObjectPtr<AActor> Anchor;
        FVector At=FVector::ZeroVector,Velocity=FVector::ZeroVector,Tip=FVector::ZeroVector;
        FVector Offset=FVector::ZeroVector,Previous=FVector::ZeroVector;
        double Travel=0,Time=0,Fuse=0,Paint=0;
        int32 Model=INDEX_NONE,Bone=INDEX_NONE,Hand=0;
        uint64 Ticket=0;
        bool Skipped=false,Empowered=false,Embedded=false;
    };
    struct FGuide
    {
        FVector P=FVector::ZeroVector;
        int32 Kind=0; // 0 flight, 1 skip, 2 charged flight, 3 final
    };
    TArray<FRound> Live;
    TArray<FBody> Pool;
    TArray<FGuide> Path;
    int32 Fired[4]={},Landed[4]={},Techniques[4]={};
    int32 Projectiles=0,Skips=0,Arcs=0,Shatters=0,Deflections=0,Shards=0,Crowns=0;
    int32 Splashes=0,WorldHits=0,Crates=0,RightShots=0,LeftShots=0,DrawStarts=0;
    int32 ArmedId=INDEX_NONE;
    bool InFlight()const{return !Live.IsEmpty();}
    bool Charging()const{return Lever.Loading;}
    bool Down()const{return Lever.Down&&!Lever.Locked;}
    int32 LastHand()const{return Pair.Last;}
    int32 NextHand()const{return Pair.Next;}
    float Recoil(int32 Hand=0)const{return Springs[Hand==1?1:0];}
    float Charge()const{return Lever.Draw/Nightglass::Full;}
    int32 Blades()const{return Lever.HeldCount;}
    int32 Streak()const{return Sockets.Streak;}
    bool Crowned()const{return Sockets.Charged();}
    bool Linked()const{return Pair.Remaining>0&&Mark.IsValid();}
    float Flash()const{return Glint;}

    void Reset(AField& F);
    void Equip(AField& F);
    void Cancel();
    void Sample(AField& F,float Pressure);
    bool Request(AField& F,float Dt);
    void Shoot(AField& F);
    void Tick(AField& F,float Dt);
    void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;

private:
    Nightglass::FLever Lever;
    Nightglass::FSocketRun Sockets;
    Nightglass::FPair Pair;
    TWeakObjectPtr<AActor> Mark;
    TWeakObjectPtr<UAudioComponent> ChargeAudio;
    float Springs[2]={},Glint=0,GuideAge=0,ShatterCue=0;
    FRandomStream Art{20237};
    void MuzzleFX(AField& F,int M,FVector Tip,int Hand,int Count,bool Charged);
    FBody Spawn(AField& F,int Model);
    void Reclaim(FRound& R);
    void Paint(AField& F,FRound& R);
    void HitFX(AField& F,FVector At,int Model,bool Special);
    void Lattice(AField& F,FVector From,FVector To,int Index);
    void Predict(AField& F);
    bool Step(AField& F,FRound& R,double Dt);
    bool Embed(AField& F,FRound& R,double Dt);
    void Direct(AField& F,FRound& R,int Target,int Bone,bool Crit);
    void Scatter(AField& F,FRound& R,AActor* Exclude);
    void Chain(AField& F,FRound& R,AActor* Exclude,FVector Origin);
    void ResolveMote(AField& F,const FRound& R,bool Connected);
};
void FluxNightglassTrial(AField& F,float Previous);
