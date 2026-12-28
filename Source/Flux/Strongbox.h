#pragma once
#include "CoreMinimal.h"
#include "StrongboxRules.h"
class AField;
class AFluxHUD;
class UCanvas;
class UProceduralMeshComponent;

struct FGalleryCase
{
 TWeakObjectPtr<AActor> Stand;
 TWeakObjectPtr<UProceduralMeshComponent> Trays[2];
 FVector Place{},Facing{},Sights[2]{};
 int Wave=0,Shown=INDEX_NONE,Selection=INDEX_NONE,Fixture=INDEX_NONE,Refreshes=0;
 bool Near=false,Guard=false,Noticed=false;
 float PingAt=0;
 FString DropLine,Name,Line,Stats,Change;
 GalleryCase::FQuote Card;
 GalleryCase::FHold Hold;

 void Reset();
 void Cancel();
 void Build(AField& F);
 void Tick(AField& F,float Dt);
 void Chart(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
 void Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const;
 bool FindSite(AField& F);
 void Display(AField& F,int Index,int Id);
 void Inspect(AField& F,const GalleryCase::FQuote& Q);
};
