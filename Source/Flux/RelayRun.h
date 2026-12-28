#pragma once
#include "CoreMinimal.h"
#include "TempestRoutes.h"
class AField;
class AFluxHUD;
class UCanvas;
class UProceduralMeshComponent;

// A failed sprint can be retried. Only a successful finish stamps the save.
struct FRelayRun {
 enum class EStep : uint8 { Hidden, Offer, Fork, Finish, Won };
 EStep Step=EStep::Hidden;
 TempestRoutes::FRoute Path;
 TArray<FVector> Stops;
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> Pads;
 float Clock=0,Limit=0,Hold=0,Banner=0;
 int32 Branch=INDEX_NONE;
 int32 Credited=0; // Actual award, independent of later spending while the banner is up.
 bool Running() const {return Step==EStep::Fork||Step==EStep::Finish;}
 bool Visible() const {return Step!=EStep::Hidden&&Step!=EStep::Won;}
 void Offer(AField& F);
 void Reset(AField& F);
 void Tick(AField& F,float Dt);
 bool ChartInput(AField& F,bool Accept,bool Abandon);
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
 void DrawChart(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
 bool Inside(AField& F,int32 Index)const;
private:
 void Refresh(AField& F);
 void Stop(AField& F);
 void RemovePads();
};

