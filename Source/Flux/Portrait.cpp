#include "Portrait.h"
#include "PortraitMotion.h"
#include "OperatorModels.h"
#include "Field.h"
#include "Hero.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Misc/CommandLine.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

bool FStudioPortrait::Classic()
{
 static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicPortraits"));
 return Enabled;
}

void FStudioPortrait::Hide()
{
 if(Active!=INDEX_NONE){
  for(auto& Link:Part)if(auto* C=Link.Get())C->SetVisibility(false);
 }
 Active=INDEX_NONE;
 Body=Helmet=Shoulder=FTransform::Identity;
}

void FStudioPortrait::Load(AField& F,int32 Pilot,const FString& Asset)
{
 Hide();
 if(Afterimage::Keel(Pilot)){
  FluxLoadMesh(F.DisplayGun.Get(),OperatorModels::Key(Pilot,Afterimage::Body));
  return;
 }
 if(Pilot>=0&&Pilot<PortraitMotion::Count&&!Classic()){
  static const TCHAR* const Suffix[]={TEXT("_chest"),TEXT("_head"),TEXT("_left"),TEXT("_right"),TEXT("_tool")};
  static_assert(UE_ARRAY_COUNT(Suffix)==Count);
  bool Complete=true;
  for(int32 I=0;I<Count;I++){
   auto* C=Part[I].Get();
   if(!C){
    C=NewObject<UProceduralMeshComponent>(&F);
    C->SetupAttachment(F.DisplayGun.Get());
    C->SetCanEverAffectNavigation(false);C->SetGenerateOverlapEvents(false);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCastShadow(false);
    C->SetVisibility(false);
    C->RegisterComponent();
    Part[I]=C;
   }
   FluxLoadMesh(C,Asset+Suffix[I]);
   if(C->GetNumSections()==0){Complete=false;break;}
  }
  if(Complete){
   FluxLoadMesh(F.DisplayGun.Get(),Asset+TEXT("_base"));
   if(F.DisplayGun->GetNumSections()>0){
    Started=F.Clock;
    Active=Pilot;
    for(auto& Link:Part)Link->SetVisibility(true);
    return;
   }
  }
  UE_LOG(LogTemp,Warning,TEXT("Studio portrait %s incomplete, using the original display"),*Asset);
 }
 FluxLoadMesh(F.DisplayGun.Get(),Asset);
}

void FStudioPortrait::Pose(AField& F,int32 Pilot)
{
 if(Pilot!=Active)Hide();
 auto* Plate=F.Deck.Cuirass.Get();
 if(Active!=INDEX_NONE){
  // The authors' neutral cm positions remain intact in the triangulated meshes.
  // Compensate each pivot once in the parent's space, then compose child to parent.
  const auto P=PortraitMotion::Sample(Pilot,F.Clock-Started,F.Tune[6]>.5f,F.Deck.Fitting);
  auto Joint=[](const PortraitMotion::FAngles& A,FVector Pivot){
   const FQuat Q=FRotator(A.Pitch,A.Yaw,A.Roll).Quaternion();
   return FTransform(Q,Pivot-Q.RotateVector(Pivot)+FVector(0,0,A.Lift));
  };
  Body=Joint(P.Chest,FVector(0,0,-50));
  Helmet=Joint(P.Head,FVector(0,0,1))*Body;
  Shoulder=Joint(P.Left,FVector(0,-24,-17))*Body;
  const FTransform Frames[]={Body,Helmet,Shoulder,Joint(P.Right,FVector(0,24,-17))*Body,
                            Joint(P.Tool,FVector(16,34,26))*Helmet};
  for(int32 I=0;I<Count;I++)if(auto* C=Part[I].Get())C->SetRelativeTransform(Frames[I]);
  if(!F.Deck.Fitting){
   // Key stays neutral to preserve plate finish. Slight emphasis at the gesture apex.
   if(auto* L=F.Deck.Rim.Get()){
    L->SetRelativeLocation(FVector(33,14+Pilot%4,6+Pilot%5));
    L->SetIntensity(74.f+2.f*(Pilot%4)+10.f*P.Key);
   }
  }
 }
 if(Plate&&Plate->IsVisible())Plate->SetRelativeTransform(FTransform(FVector(5.5,0,-26))*Body);
}
