#pragma once
#include "CoreMinimal.h"

class AHUD;
class UCanvas;
class UFluxSave;

namespace FluxArmory { void Preview(UCanvas* Canvas,int32 Model,const TCHAR* Frame,FVector2D Center,float Scale); }
int32 LootGroupCount();
int32 MoveLootFilter(int32 Filter,int32 DX);
// Cursor always indexes Owned, even after a filter or sort change.
int32 MoveLoot(const UFluxSave* P, int32 Cursor, int32 Sort, int32 Filter, int32 DY);
int32 MoveForge(int32 Row,int32 DX,int32 DY);
void DrawArmory(AHUD* HUD, const UFluxSave* P, int32 Cursor, int32 Sort, int32 Filter, UCanvas* Canvas, bool Practice=false,int32 ForgeRow=-1,bool InRange=false);
