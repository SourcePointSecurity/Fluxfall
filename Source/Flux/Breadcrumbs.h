#pragma once
#include "CoreMinimal.h"
#include "Arena.h"
#include "BreadcrumbPath.h"

class AField;
class AFluxHUD;
class UCanvas;

struct FBreadcrumbs
{
    enum class EFocus : uint8 { Auto, First, Second, Strongbox, Off, Ascent, PostA, PostB };
    enum class EGoal : uint8 { None, Relay, Start, GateA, GateB, Finish, Survey, Chest, Enemy, Valve, Ascent, PostA, PostB };
    EFocus Mode=EFocus::Auto;
    EGoal Goal=EGoal::None;
    FBreadcrumbPath Path,Other;
    FVector Destination=FVector::ZeroVector;
    float Refresh=0,Hidden=0,Steady=0;
    bool Classic=false,Obstructed=false;
    void Reset();
    int32 Climb=-1;
    void Cycle(AField& F);
    bool CycleClimb(AField& F);
    uint32 PostKey=0;
    bool LinkedLeg=false;
    bool TrackingPost()const{return Mode==EFocus::PostA||Mode==EFocus::PostB;}
    bool CanPinPost(const AField& F)const;
    int32 PostPin(const AField& F)const;
    int32 NextPost(const AField& F)const;
    bool CyclePost(AField& F);
    void Tick(AField& F,float Dt,bool Force=false);
    bool Guided(FVector Target)const;
    bool Visible(const AField& F)const;
    void Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas,bool Chart)const;
};
void FluxBreadcrumbTrial(AField& F,float Previous);
