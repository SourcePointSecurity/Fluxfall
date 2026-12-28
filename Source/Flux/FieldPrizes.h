#pragma once
#include "CoreMinimal.h"

class UFluxSave;
class AField;

namespace FieldPrizes
{
 struct FAward
 {
  int32 Id=INDEX_NONE,Mastery=0,Study=0,Bond=0,Alloy=0,NewBond=0;
 };
 void Repair(UFluxSave& P);
 bool Room(const AField& F);
 bool Grant(UFluxSave& P,bool Race,int Score,FAward& Award);
 void Announce(AField& F,const FAward& Award,FVector At,const FString& Header);
 void Mask(AField& F,int Kind,int Breaks,FVector At);
}
