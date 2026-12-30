#pragma once
#include "FieldSpecies.h"
#include "Wildhunt.h"
namespace FluxLife {
 void Think(AField& F,FHostile& B,float Dt);
 bool Deploying(const FHostile& B);
 bool Charge(AField& F,FHostile& B,float Dt);
 void Tell(AField& F,FHostile& B);
 void AimLine(AField& F,FHostile& B,float Before);
 void Attack(AField& F,FHostile& B);
 void Flight(AField& F,FHostile& B,float Dt,float Speed);
 void Scatter(AField& F,const FHostile& B);
 FVector Body(const FHostile& B);
 FVector Lens(const FHostile& B);
 FVector Muzzle(const FHostile& B);
 int Samples(const FHostile& B);
 Wildhunt::FBodySample Sample(const FHostile& B,int Slot);
 float RoomHeight(const FHostile& B);
 void Follow(const AField& F,const FHostile& B,bool Pursuing,FVector& Heading,float& Rate);
 float Hit(AField& F,FHostile& B,float Amount,bool Critical);
}

