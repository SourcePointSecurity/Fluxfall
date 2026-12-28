#include "GalleryFlight.h"
#include "Field.h"
#include "ZephyrPlan.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

void FGalleryFlight::Begin(AField& F)
{
 const auto* Roof=FluxZephyr(F.GetWorld());
 if(!Roof||Roof->Id<0||Roof->Id>=Zephyr::Total||!F.P)return;
 Site=Roof->Id;
 Wave=F.P->Wave;
 const auto Speaker=Roof->Hero+FVector(0,0,260);
 Air.Begin(Roof->SoundAnchor.Get(),733+Roof->Region(),Speaker,.235f,13100.f);
 Eligible=F.Trek.Mode(F)&&!F.Proof.Active&&!F.Practice&&!F.Automation;
 Mask=Eligible?Updraft::Read(Wave,F.P->GyreSector,F.P->GyreMask):0;
 Zephyr::Mark(F.GetWorld(),Eligible?Mask:Updraft::Full);
}

FString FGalleryFlight::Status()const
{
 const auto* Leap=(Mask&Updraft::Leap)?TEXT("Crossing paid"):TEXT("Cross the gap for a bonus");
 return FString::Printf(TEXT("GYRES   %d / 3     %s"),Updraft::Count(Mask),Leap);
}

void FGalleryFlight::Pay(AField& F,int Index,const FVector& Position)
{
 auto& P=*F.P;
 const auto Q=Updraft::Offer(Mask,Index);
 if(!Q.Bit||!Visible()||P.Wave!=Wave||!F.Trek.Mode(F)||
    Mask!=Updraft::Read(Wave,P.GyreSector,P.GyreMask))return;
 const int Old=P.Alloy;
 const int Gun=P.Equipped;
 if(!P.GunXP.IsValidIndex(Gun))return;
 const int Prior=P.GunXP[Gun];
 const int Order=Updraft::Count(Mask);
 Mask|=Q.Bit;
 P.GyreSector=Wave;
 P.GyreMask=Mask;
 P.GrantAlloy(Q.Alloy);
 P.AwardMastery(Q.Mastery);
 if(Q.Mana)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Q.Mana);
 Zephyr::Mark(F.GetWorld(),Mask);
 F.SavePending=true;
 const FString Name=Index==3?FString(TEXT("GAP CLEARED")):Q.Complete?FString(TEXT("ALL GYRES")):
  FString::Printf(TEXT("GYRE  %d / 3"),Order+1);
 F.Message(FString::Printf(TEXT("%s     +%d alloy   +%d weapon XP"),*Name,P.Alloy-Old,P.GunXP[Gun]-Prior),Index==3?739:740+Order);
 F.NoticeColor=Q.Complete?FLinearColor(1.f,.71f,.18f):FLinearColor(.34f,.94f,1.f);
 F.Burst(Position,Q.Complete?18:8,true);
}

void FGalleryFlight::Step(AField& F,float Dt,bool JumpStart)
{
 if(Site<0)return;
 const auto* Roof=FluxZephyr(F.GetWorld());
 if(!Roof||Roof->Id!=Site||!F.P||F.P->Wave!=Wave)return;
 Air.Feed();
 const FVector At=F.GetActorLocation();
 if((Cadence-=Dt)<=0.f)
 {
  Cadence=4.32f+.37f*Roof->Region();
  const auto Speaker=Roof->Hero+FVector(0,0,260);
  if(FVector::DistSquared(At,Speaker)<4020.*4020.)
   FluxWorldSound(F.GetWorld(),736+Roof->Region(),Speaker,.38f,4190.f);
 }
 if(!Visible()||Mask==15||!F.Trek.Mode(F)||F.Dead||F.Clear||F.Menu||F.Chart||!F.Ready||
    F.HP<=0||F.Proof.Active||F.Practice||F.Automation||F.Wait>0||F.Trek.Choosing(F))
 {
  Line.Clear();
  return;
 }
 if(Last>=0&&F.Clock-Last>Dt+.006f)Line.Clear();
 Last=F.Clock;
 auto* M=F.GetCharacterMovement();
 const auto FloorZ=At.Z-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const bool Ground=M->IsMovingOnGround();
 const bool Taken=F.Slip.IsTethered()||F.Slip.Traveling()||F.Slip.Riding()||F.Mobility.Launch||F.Mobility.Airborne;
 if(!(Mask&Updraft::Leap)){
  const FVector Normal=(Roof->Land-Roof->Launch).GetSafeNormal2D();
  const FVector Delta=At-Roof->Launch;
  const double X=FVector::DotProduct(Delta,Normal);
  const double Y=Normal.X*Delta.Y-Normal.Y*Delta.X;
  if(Line.Move(Dt,X,Y,FloorZ,Ground,JumpStart,Taken||(!Ground&&!M->IsFalling())))
   Pay(F,3,At-FVector(0,0,75));
 }
 if(!M->IsFalling()||Taken||Updraft::Count(Mask)==3)return;
 for(int I=0;I<3;++I)
 {
  const auto D=At-Roof->Seal[I];
  if(!(Mask&(1<<I))&&Updraft::Touch(D.X,D.Y,D.Z,FloorZ,true))
  {
   Pay(F,I,Roof->Seal[I]);
   break;
  }
 }
}
