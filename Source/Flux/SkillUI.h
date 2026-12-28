#pragma once
#include "CoreMinimal.h"

class AHUD;
class UFluxSave;
class UCanvas;

int32 MoveSkill(int32 Node, int32 DX, int32 DY);
void DrawSkillTree(AHUD* HUD, const UFluxSave* Profile, int32 Node, float Width, float Height, UCanvas* Canvas, bool Teach=false);
