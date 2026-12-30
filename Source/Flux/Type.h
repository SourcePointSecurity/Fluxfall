#pragma once
#include "CoreMinimal.h"
class UCanvas;
float FluxTextWidth(const FString& Text,float Size);
void FluxText(UCanvas* Canvas,const FString& Text,float X,float Y,float Size,FLinearColor Color,bool Center=false);
