#include "Windstep.h"
#include "Field.h"
#include "Airware.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Misc/CommandLine.h"

void FWindstep::Suspend()
{
 State.End();
 Since=Last=-1;
 Cut=false;
}

void FWindstep::Move(AField& F,float Dt,bool JumpStart,bool Tap,bool Held,bool Other,FVector Wish)
{
 using Windstep::EEdge;
 static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicWindstep"));
 if(Classic||!F.Trek.Mode(F)||F.Menu||F.Chart||F.Dead||F.Clear||!F.Ready||F.Wait>0)
 {
  if(Last>=0)Suspend();
  return;
 }
 auto* M=F.GetCharacterMovement();
 const bool Ground=M->IsMovingOnGround();
 const int Path=F.P->Spec;
 // F.Clock advances through non-combat UI. The movement state cannot
 // cross a menu, even if the controller is still held when it closes.
 if(Last>=0&&F.Clock-Last>Dt+.006f)Suspend();
 Last=F.Clock;
 const bool Taken=Other||!M->PendingLaunchVelocity.IsNearlyZero()||F.Evade>0||F.Slide>0||
  F.Bind>0||F.Mobility.Launch||F.Mobility.Airborne||F.Slip.IsTethered()||F.Slip.Traveling()||
  (Tap&&F.Slip.Target!=INDEX_NONE);
 if(Ground&&JumpStart)
 {
  StartZ=F.GetActorLocation().Z;
  Cut=false;
 }
 const EEdge Event=State.Update(Path,Dt,Ground,M->IsFalling(),Ground?JumpStart:Tap,Held,true,Taken);
 Cut=F.Slip.Target!=INDEX_NONE;
 if(Event==EEdge::Land&&Since>=0)
 {
  Airware::Land(F,Path);
  FluxSoundAtGain(F.GetWorld(),732,.18f);
  ++Landings;
 }
 if(!State.Used)Since=-1;
 if(Event!=EEdge::Push)
 {
  if(Since>=0)
  {
   Since+=Dt;
   if(Since<=.42f)Airware::Step(F,Path,Since,Dt);
  }
  return;
 }

 // Sweep the top of the capsule before applying an impulse. Unreal's
 // normal falling simulation still resolves actual travel and contacts.
 const auto* Shape=F.GetCapsuleComponent();
 const double Radius=Shape->GetScaledCapsuleRadius();
 const double Half=Shape->GetScaledCapsuleHalfHeight();
 const FVector At=F.GetActorLocation(),Head=At+FVector::UpVector*(Half-Radius);
 FCollisionQueryParams Q(NAME_None,false,&F);
 FHitResult Impact;
 const bool Cover=F.GetWorld()->SweepSingleByChannel(Impact,Head,Head+FVector::UpVector*264.,
    FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(float(Radius)),Q);
 const auto& V=M->Velocity;
 const auto Jump=Windstep::Plan(Path,V.X,V.Y,V.Z,Wish.X,Wish.Y,At.Z-StartZ,-M->GetGravityZ(),
    Cover?double(Impact.Distance):264.);
 if(!Jump.Ok)return;
 const FVector Result(Jump.X,Jump.Y,Jump.Z);
 // Don't push through a closed geometric edge. Ground contact and
 // obstructions on the rest of the arc use swept character movement.
 if(Result.SizeSquared2D()>450.*450.&&F.GetWorld()->SweepTestByChannel(At,At+Result.GetSafeNormal2D()*44.,
    FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(float(Radius*.95),float(Half*.86)),Q))return;
 F.LaunchCharacter(Result,true,true);
 Airware::Launch(F,Path,Result);
 Since=0;++Launches;
 FluxSoundAtGain(F.GetWorld(),729+Path,Path==0?.37f:.35f);
 F.LineOps.Feedback(F,Path==1?.09f:.15f,.052f,false);
}
