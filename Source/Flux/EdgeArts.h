#pragma once
#include "CoreMinimal.h"
#include "EdgeArtsBook.h"
#include "RuneStroke.h"
#include "ArmatureReply.h"
#include "UObject/StrongObjectPtr.h"
class AField;
class AFluxHUD;
class APlayerController;
class UTexture2D;
class UCanvas;
struct FFluxEdgeFight;

struct FFluxEdgeArts
{
    EdgeArts::FClock Flow;
    RuneArms::FStrike Rune;
    Armature::FReply Reply;
    TStrongObjectPtr<UTexture2D> Badges;
    bool Page=false,Diagram=false;
    int Row=0,Side=0,LastWave=-1,Event=0;
    float Age=0,EventTime=0;
#if !UE_BUILD_SHIPPING
    int Paid=0,Counters=0,Finishes=0,Caught=0,Credits=0;
#endif
    static bool Eligible(const AField& F);
    void Tick(AField& F,float Dt);
    bool Start(AField& F,int Item,bool Tapped);
    float Intercept(AField& F,float Incoming,bool Major);
    void Miss(const AField& F);
    void Pay(AField& F,FFluxEdgeFight& Blade,const EdgeArts::FResult& Result);
    void Impact(AField& F,const FVector& At,const FVector& Prior,bool Wounded,int Index)const;
    FTransform Pose(const FTransform& Base,int Id,double Phase,double Motion)const;
    void Open(AField& F,FFluxEdgeFight& Blade);
    void Input(AField& F,APlayerController& PC,FFluxEdgeFight& Blade,bool Accept,bool Exit);
    void Draw(AFluxHUD& H,AField& F,UCanvas& C,const FFluxEdgeFight& Blade)const;
    void Meter(AFluxHUD& H,AField& F,UCanvas& C,const FFluxEdgeFight& Blade)const;
    FString Cue(const AField& F)const;
};
