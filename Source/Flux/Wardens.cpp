#include "Field.h"
#include "BlastCue.h"
#include "Engine/World.h"
#include "AudioFX.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

void AField::Signature(FHostile& B){
 const FVector Player=GetActorLocation(), Start=B.At(128);
 const bool Rage=B.HP<B.Max*.5f;
 switch(B.Type){
 case 23:case 24:EclipseStrike(B);break;
 case 21:{
  // Three divergent lanes fan from the heads with a gap between each.
  FVector Axis=(Player-B.Pos).GetSafeNormal2D();
  for(int I=-1;I<=1;I++){
   FVector Dir=Axis.RotateAngleAxis(24*I,FVector::UpVector);
   FVector Neck=Start+FVector::CrossProduct(Dir,FVector::UpVector)*I*112;
   if(GetWorld()->LineTraceTestByChannel(Start,Neck,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))Neck=Start;
   for(int J=0;J<(Rage?3:2);J++)Bolt(Neck,Neck+Dir*FVector::Dist2D(Player,B.Pos)+FVector(0,0,Player.Z-Neck.Z),610+J*280,12);
   Zone(Player+Dir.RotateAngleAxis(90,FVector::UpVector)*I*448,184,21,1.1f+.19f*FMath::Abs(I));
  }
  Message(TEXT("TRIDENT   /   SLIP BETWEEN LANES"),16);break;
 }
 case 22:{
  // These rows advance away from the Regent. Crossing half health
  // cannot superimpose a second set over the one the player is reading.
  if(Zones.ContainsByPredicate([](const FZone& Z){return Z.Royal&&Z.Life>0;}))break;
  FVector Forward=(Player-B.Pos).GetSafeNormal2D();
  if(Forward.IsNearlyZero())Forward=-FRotator(0,GetControlRotation().Yaw,0).Vector();
  FVector Side=Forward.RotateAngleAxis(90,FVector::UpVector);
  const int Gap=B.Pattern%2?1:-1;
  const int First=Zones.Num();
  for(int Row=0;Row<(Rage?3:2);Row++)for(int N=-3;N<=3;N++){
   if(N==(Row%2?-Gap:Gap))continue;
   Zone(Player+Side*N*329+Forward*Row*350,195,19,1.4f+Row*.61f);
   Zones.Last().Royal=true;
  }
  // Only the leading rank can advance straight into a clear lane.
  // Record its original axis. The Regent may strafe after casting.
  if(FVector::Dist2D(B.Pos,Player)>500.)for(int I=First;I<First+6;++I){
   auto& Mark=Zones[I];
   if(FluxContact::ClearLane(*this,Mark.Pos,Mark.Pos-Forward*288.))Mark.Seam=-Forward*288.;
  }
  Message(TEXT("ROYAL GUARD   /   CROSS THE RANKS"),16);break;
 }
 case 11:{
  // A gravity well drags the player into a delayed cross of strikes.
  if(Evade<=0&&!GetWorld()->LineTraceTestByChannel(Start,Player,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))
  {
   Slip.Suspend(*this);
   LaunchCharacter((B.Pos-Player).GetSafeNormal2D()*610+FVector(0,0,85),true,true);
  }
  for(int I=0;I<5;I++)Zone(Player+FVector(360*(I-2),0,0).RotateAngleAxis(B.Turn,FVector::UpVector),242,22,.92f+.15f*I);
  Message(TEXT("UNDERTOW   /   DODGE SIDEWAYS"),16);break;
 }
 case 12:{
  // The expanding cage leaves clear diagonal exits.
  for(int I=0;I<6;I++)Zone(Player+FVector(535,0,0).RotateAngleAxis(I*60+Age*17,FVector::UpVector),200,23,1.36f);
  Zone(Player,244,27,1.24f);Message(TEXT("SOLAR CAGE   /   FIND A GAP"),16);break;
 }
 case 13:{
  for(int I=0;I<(Rage?3:2);I++){
   Zone(B.Pos,880,20,3.1f+.64f*I);Zones.Last().Wave=true;
   Zones.Last().Ring->SetWorldScale3D(FVector(.08,.08,1));
  }
  Message(TEXT("FORGE QUAKE   /   JUMP THE RINGS"),16);break;
 }
 case 14:{
  FVector Side=FVector::CrossProduct((Player-Start).GetSafeNormal2D(),FVector::UpVector);
  for(int I=-3;I<=3;I++){
   FVector From=Start+Side*I*190+FVector(0,0,110*FMath::Abs(I));
   // Keep the entire fan on the caster's side of a wall or ceiling.
   if(I!=0&&GetWorld()->LineTraceTestByChannel(Start,From,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))continue;
   Bolt(From,Player+GetVelocity()*.45,850+85*FMath::Abs(I),14);
   Burst(From,6,true);
  }
  Message(TEXT("FORESIGHT   /   REVERSE COURSE"),15);break;
 }
 }
}
