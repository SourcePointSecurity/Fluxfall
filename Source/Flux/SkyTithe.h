#pragma once
#include "TitheRoute.h"

class AField;
class AFluxHUD;
class AActor;
class UCanvas;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

struct FSkyTithe
{
    SkyTithe::FRun Run;
    SkyTithe::FLane Lane;
    TWeakObjectPtr<AActor> Owner;
    FVector At{},Pulse{},Box{},Left{},Right{},Core{};
    int32 Hits=0,Warnings=0,Interrupted=0;
    bool IsRunning()const{return Run.Engaged();}
    bool VisibleEvent()const{return Owner.IsValid()&&Run.Stage!=SkyTithe::EStage::Absent&&!Run.Terminal();}
    void Step(AField& F,float Dt);
    void Reset(AField& F);
    void Shot(AField& F);
    void Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const;
    void Map(AFluxHUD& Hud,const AField& F,UCanvas& C,float X,float Y,float Scale,float U)const;
    FVector Goal()const{return Run.Last()?Lane.C:Lane.A;}
    FVector Vent()const{return Run.Vent()==SkyTithe::EMark::Gun?Right:Left;}
private:
    int32 Room=0;
    FVector LastRibbon{};
    double Along=1.,Dock=1.,Heading=180.,NextRay=0.,NextTrace=0.;
    bool Lens=false,Heard=false,Seen=false,BoxSeen=false,LiveLeft=false,LiveRight=false,Primed=false;
    SkyTithe::EMark Queued=SkyTithe::EMark::None;
    TWeakObjectPtr<UProceduralMeshComponent> Parts[9],Band,Sweep;
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamps[9],BandColor;
    void Erase();
    bool Deploy(AField&);
    bool Assemble(AField&);
    void Pose(AField&,float Dt);
    void Telegraph(AField&);
    void Feedback(AField&,SkyTithe::EBeat);
    SkyTithe::EMark Reticle(const AField& F)const;
};
void FluxTitheTrial(AField& F,float Previous);
