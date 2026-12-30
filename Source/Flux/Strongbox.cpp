#include "Strongbox.h"
#include "Field.h"
#include "Finish.h"
#include "Galleria.h"
#include "Arena.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace GalleryTreasure
{
 static void Cue(AField& F,int Id,float Gain){
  FluxSoundAtGain(F.GetWorld(),Id,Gain);
 }
 static bool Clear(AField& F,FVector A,FVector B){
  return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 static UProceduralMeshComponent* Mesh(AActor* Owner){
  auto* M=NewObject<UProceduralMeshComponent>(Owner);
  if(!Owner->GetRootComponent())Owner->SetRootComponent(M);
  else M->SetupAttachment(Owner->GetRootComponent());
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetGenerateOverlapEvents(false);M->SetCanEverAffectNavigation(false);M->SetCastShadow(false);
  return M;
 }
 static bool NearOther(AField& F,FVector At){
  for(auto& Item:F.Supplies)if(FVector::DistSquared2D(Item.Pos,At)<380.*380.)return true;
  for(int I=0;I<F.Soundings.Count;I++)if(FVector::DistSquared2D(F.Soundings.Site[I],At)<410.*410.)return true;
  return false;
 }
}
void FGalleryCase::Reset()
{
 if(Stand.IsValid())Stand->Destroy();
 *this=FGalleryCase{};
}
void FGalleryCase::Cancel()
{
 Hold.Stop();Near=Guard=false;Selection=INDEX_NONE;Card={};
}
bool FGalleryCase::FindSite(AField& F)
{
 const auto* Sites=Galleria::Probe(F.GetWorld());
 if(!Sites||!Sites->Num())return false;
 const unsigned Key=GalleryCase::Seed(F.P->CampaignSeed,F.P->Wave);
 F.Nav.Update(F.GetActorLocation());
 const FCollisionQueryParams Params(NAME_None,false,&F);
 for(int J=0;J<Sites->Num();J++){
  const auto& Site=(*Sites)[(int(Key%unsigned(Sites->Num()))+J)%Sites->Num()];
  const int Shell=int(Site.Shell);
  if(Shell<0||Shell>=int(UE_ARRAY_COUNT(GalleryCase::Points)))continue;
  const auto Anchor=GalleryCase::Points[Shell];
  for(int Side=0;Side<2;Side++){
   const bool Flip=(Key&1)!=unsigned(Side);
   const auto R=FRotator(0,Site.Yaw+(Flip?180.:0.),0);
   const FVector P=Site.Base+R.RotateVector(FVector(Anchor.X,Anchor.Y,0));
   if(P.ContainsNaN()||P.SizeSquared2D()<1100.*1100.)continue;
   const FRotator Pose(0,R.Yaw+Anchor.Angle,0);
   const FVector In=Pose.Vector(),Floor=F.Nav.OnFloor(P);
   const FVector Spot=Floor+In*216.;
   if(FMath::Abs(Floor.Z-P.Z)>32||FMath::Abs(F.Nav.OnFloor(Spot).Z-Floor.Z)>16)continue;
   if(!F.Nav.Walkable(Spot)||F.Nav.Direction(Spot).IsNearlyZero()||
      GalleryTreasure::NearOther(F,Spot)||GalleryTreasure::NearOther(F,Floor))continue;
   const FVector Table=Floor+FVector(0,0,3);
   const FVector A=Table+Pose.RotateVector({0,59,114}),B=Table+Pose.RotateVector({0,-59,114});
   const FVector View=Spot+FVector(0,0,161);
   if(!GalleryTreasure::Clear(F,View,A)||!GalleryTreasure::Clear(F,View,B))continue;
   if(F.GetWorld()->OverlapBlockingTestByChannel(Table+FVector(0,0,68),Pose.Quaternion(),ECC_Visibility,
      FCollisionShape::MakeBox(FVector(38,116,65)),Params))continue;
   if(F.GetWorld()->OverlapBlockingTestByChannel(Spot+FVector(0,0,96),FQuat::Identity,ECC_Visibility,
      FCollisionShape::MakeCapsule(45,88),Params))continue;
   Place=Table;Facing=In;Sights[0]=A;Sights[1]=B;Fixture=Shell;
   return true;
  }
 }
 return false;
}

void FGalleryCase::Display(AField& F,int Index,int Id)
{
 auto* M=Trays[Index].Get();
 if(!M)return;
 const int Model=F.P->Gun(Id).Model;
 if(Index==1){
  if(Shown==Model)return;
  Shown=Model;
  // Copy the equipped frame already in memory. Never parse the preview
  // or instantiate an extra material graph on each crosshair transition.
  if(auto* Gun=F.Weapon.Get()){
   M->ClearAllMeshSections();
   for(int J=0;J<Gun->GetNumSections();J++)if(auto* Section=Gun->GetProcMeshSection(J)){
    M->SetProcMeshSection(J,*Section);M->SetMaterial(J,Gun->GetMaterial(J));
   }
  }
 }
 if(!M->GetNumSections())FluxLoadMesh(M,FString(Enamel::Model(Model))+TEXT("_preview"));
 const auto B=M->CalcBounds(FTransform::Identity);
 const double S=FMath::Min3(48./FMath::Max(1.,B.BoxExtent.Y),48./FMath::Max(1.,B.BoxExtent.X),25./FMath::Max(1.,B.BoxExtent.Z));
 const FRotator Pose(0,90,0);
 M->SetRelativeScale3D(FVector(S));
 M->SetRelativeLocationAndRotation(FVector(0,Index?-59:59,114)-Pose.RotateVector(B.Origin*S),Pose);
 ++Refreshes;
}
void FGalleryCase::Build(AField& F)
{
 if(F.Practice||F.Proof.Active||!F.P||F.P->Wave<GalleryCase::First||Galleria::Classic())return;
 auto& P=*F.P;
 if(P.CaseSector==P.Wave&&P.CaseFind==GalleryCase::Claimed)return;
 if(!FindSite(F))return;
 const bool Fresh=P.CaseSector!=P.Wave;
 if(!P.PrepareCase(false))return;
 Wave=P.Wave;
 auto* A=F.GetWorld()->SpawnActor<AActor>();if(!A)return;
 Stand=A;
 auto* Root=GalleryTreasure::Mesh(A);
 FluxLoadMesh(Root,TEXT("gall_locker"));
 Root->RegisterComponent();
 A->SetActorLocationAndRotation(Place,Facing.Rotation());
 for(int I=0;I<2;I++){
  auto* M=GalleryTreasure::Mesh(A);
  Trays[I]=M;
  M->RegisterComponent();
  Display(F,I,I?P.Equipped:P.CaseFind);
  auto* Glow=NewObject<UPointLightComponent>(A);
  Glow->SetupAttachment(Root);Glow->SetRelativeLocation(FVector(21,I?-59:59,144));
  Glow->SetLightColor(I?FLinearColor(.15f,.73f,1):FLinearColor(1,.57f,.11f));
  Glow->SetIntensity(1750);Glow->SetAttenuationRadius(191);Glow->SetCastShadows(false);Glow->RegisterComponent();
 }
 if(Fresh)F.SavePending=true;
}

void FGalleryCase::Tick(AField& F,float Dt)
{
 if(!Stand.IsValid()||F.Dead||F.Clear||F.Menu||F.Practice||F.Proof.Active||
    !F.P||F.P->Wave!=Wave||!F.Ready||F.HP<=0||F.Wait>0){Cancel();return;}
 auto& P=*F.P;
 const FVector Offset=F.GetActorLocation()-Place;
 const double Front=Offset.Dot(Facing);
 if(FMath::Abs(Offset.Z-95)>55||Front<70||Offset.SizeSquared2D()>760.*760.){Cancel();return;}
 Display(F,1,P.Equipped);
 auto* PC=Cast<APlayerController>(F.GetController());if(!PC){Cancel();return;}
 const FVector Eye=F.Eye->GetComponentLocation(),Forward=F.GetControlRotation().Vector();
 const FVector Target=Place+FVector(0,0,114);
 if((Target-Eye).GetSafeNormal().Dot(Forward)<.58||!GalleryTreasure::Clear(F,Eye,Target)){Cancel();return;}
 if(!Noticed){Noticed=true;GalleryTreasure::Cue(F,217,.38f);}
 if(Offset.SizeSquared2D()>320.*320.||Front<99){Cancel();return;}
 Near=true;
 int Index=INDEX_NONE;
 double Score=.982; // About eleven degrees. No selection in the middle at normal distance.
 for(int I=0;I<2;I++){
  const double R=(Sights[I]-Eye).GetSafeNormal().Dot(Forward);
  if(R>Score&&GalleryTreasure::Clear(F,Eye,Sights[I])){Score=R;Index=I;}
 }
 if(Index<0){Cancel();Near=true;return;}
 const auto Offer=P.CaseOffer(Index);
 if(Offer.Id<0){Cancel();return;}
 if(!Card.Same(Offer)){
  Hold.Stop();Selection=Index;Card=Offer;Inspect(F,Offer);
 }
 const bool Down=PC->IsInputKeyDown(EKeys::RightMouseButton)||PC->IsInputKeyDown(EKeys::Gamepad_LeftTrigger)||
                 PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.32f;
 const bool Shoot=PC->IsInputKeyDown(EKeys::LeftMouseButton)||PC->IsInputKeyDown(EKeys::Gamepad_RightTrigger)||
                  PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.15f;
 // LT + Y is a class signature, and a held Y can also select a path.
 // Cancel the offer on the input edge, even for a cast still on cooldown.
 // A power that lasts several seconds must still allow a fresh aim hold.
 const auto Used=[PC](const FKey& Key){return PC->WasInputKeyJustPressed(Key)||PC->IsInputKeyDown(Key);};
 const bool Skill=Used(EKeys::Gamepad_FaceButton_Top)||Used(EKeys::Gamepad_LeftShoulder)||Used(EKeys::Gamepad_RightShoulder)||
    Used(EKeys::One)||Used(EKeys::Two)||Used(EKeys::Three)||Used(EKeys::Four)||Used(EKeys::Five)||Used(EKeys::Six);
 Guard=!Shoot&&!Skill&&!F.Firing&&F.Fire<=0&&F.Reload<=0&&F.Swap<=0&&F.Slide<=0&&F.Cast<=0&&F.Hurt<=0&&
       F.SinceHit>.65f&&!F.PadFeel.BlockLeft&&!F.Slip.Traveling()&&
       F.GetVelocity().SizeSquared2D()<75.*75.&&
       F.GetCharacterMovement()->IsMovingOnGround();
 const bool Was=Hold.Pressing;
 const bool Pay=Hold.Step(Index,Down,Guard&&Offer.Valid(),Dt);
 if(!Was&&Hold.Pressing&&F.Age>PingAt){GalleryTreasure::Cue(F,220,.26f);PingAt=F.Age+1.f;}
 if(!Pay)return;
 if(P.CollectCase(Offer,F.Practice)){
  F.Message(FString::Printf(TEXT("%s    /    %s"),Offer.Owned?TEXT("TUNED"):TEXT("FOUND"),P.Gun(Offer.Id).Name),Index?219:218);
  F.NoticeColor=Index?FLinearColor(.44f,.87f,1):FLinearColor(1,.75f,.35f);
  DropLine=Change;
  F.Flare(Sights[Index],F.NoticeColor*2,92,.6f,2,1.6f);
  Stand->Destroy();Stand.Reset();
  F.SavePending=true;
 }
 Cancel();
}
