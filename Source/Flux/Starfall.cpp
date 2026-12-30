#include "Starfall.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "Hero.h"
#include "Type.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace FluxStar {
 bool Open(const AField& F,FVector From,FVector To)
 {
  if(F.GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return false;
  return true;
 }
 static int32 Find(const AField& F,const FMark& M)
 {
  AActor* Actor=M.Actor.Get();
  if(!Actor)return INDEX_NONE;
  return F.Bots.IndexOfByPredicate([&](const FHostile& B){return B.Actor==Actor&&B.HP>0;});
 }
 static UProceduralMeshComponent* Piece(AField& F,const TCHAR* Name,FVector Point)
 {
  auto* Mesh=NewObject<UProceduralMeshComponent>(&F);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetCanEverAffectNavigation(false);Mesh->SetCastShadow(false);
  Mesh->SetWorldLocation(Point);FluxLoadMesh(Mesh,Name);Mesh->RegisterComponent();
  return Mesh;
 }
 static void Flash(AField& F,FVector Point,int32 Hue,int32 Count,float Radius,float Duration,float Offset)
 {
  for(int I=0;I<Count;++I){
   const FVector A=FVector::ForwardVector.RotateAngleAxis(360.*I/Count+Offset,FVector::UpVector);
   const FVector B=A.RotateAngleAxis(279./Count,FVector::UpVector);
   F.TraceLight(Point+A*Radius,Point+B*Radius,Hue,3.4f,Duration);
  }
 }
}

void FConstellation::Clear(AField& F,bool ResetCounts)
{
 if(Active())F.PowerTime=0;
 if(auto* C=Body.Get())C->DestroyComponent();
 if(auto* C=Orbit.Get())C->DestroyComponent();
 Veil.Clear();for(auto& M:Marks)M.Compass.Clear();
 Orbit.Reset();Body.Reset();Marks.Reset();Kit=Crew::FCast{};
 Elapsed=NextSound=Light=0;Returning=Chained=false;
 if(ResetCounts)Charges=Used=Hits=Missed=Pulses=Level=0;
}

bool FConstellation::CanPlace(AField& F)
{
 if(F.P->Hero<Crew::Lyra)return true;
 if(Active()||F.HP<=0)return false;
 if(F.P->Hero==Crew::Lyra)return true;
 const auto Start=F.GetActorLocation();
 const auto Aim=F.GetControlRotation().Vector().GetSafeNormal2D();
 if(Aim.IsNearlyZero())return false;
 // Shorten placement at a wall rather than putting a field behind cover.
 const FCollisionQueryParams Q(NAME_None,false,&F);
 FHitResult Hit;
 const auto Goal=Start+Aim*440.;
 Anchor=F.GetWorld()->SweepSingleByChannel(Hit,Start,Goal,FQuat::Identity,ECC_Visibility,
              FCollisionShape::MakeSphere(32.f),Q)?Hit.Location-Aim*10.:Goal;
 if(FVector::DistSquared2D(Start,Anchor)<FMath::Square(115.)){
  F.Message(TEXT("Face an open lane to cast Ward Bell"),13);
  return false;
 }
 return true;
}

void FConstellation::Begin(AField& F)
{
 const auto Where=Anchor;
 Clear(F);
 Anchor=Where;Kit=F.ActiveCrew;Level=F.P->Level;
 F.PowerTime=Kit.Duration;
 if(Painting()){
  Marks.Reserve(Kit.Targets);
  FluxSound(F.GetWorld(),92);
  F.Flare(F.Eye->GetComponentLocation()+F.Eye->GetRightVector()*-34.+F.Eye->GetForwardVector()*67.-F.Eye->GetUpVector()*22.,
   FLinearColor(1.5f,.08f,2.8f),27,.33f,1,1.32f);
 }else{
  Veil.Spawn(F,false,Anchor);
  Body=FluxStar::Piece(F,TEXT("ward_cage"),Anchor);
  Orbit=FluxStar::Piece(F,TEXT("ward_dial"),Anchor);
  Barricade(F);
  FluxWorldSound(F.GetWorld(),96,Anchor,.84f);
  F.Flare(Anchor,FLinearColor(3.2f,.76f,.06f),104,.5f,1,2.f);
 }
}
void FConstellation::Paint(AField& F,const FHostile& Bot)
{
 if(!Painting()||Returning||!Bot.Actor||Bot.HP<=0||F.P->Hero!=Kit.Hero||Elapsed>=Kit.Duration)return;
 for(auto& T:Marks)if(T.Actor.Get()==Bot.Actor)return;
 if(Marks.Num()>=Kit.Targets)Cull(F);
 if(Marks.Num()>=Kit.Targets)return;
 const auto Eye=F.Eye->GetComponentLocation(),P=FluxWeakspot::Center(Bot,123);
 if((P-Eye).SizeSquared()>FMath::Square(Kit.Range)||!FluxStar::Open(F,Eye,P))return;
 auto& M=Marks.AddDefaulted_GetRef();M.Actor=Bot.Actor;
 M.Compass.Spawn(F,true,Bot.At(6));
 ++Used;
 if(NextSound<=Elapsed){FluxWorldSound(F.GetWorld(),93,P,.55f,6200.f);NextSound=Elapsed+.066f;}
 F.Flare(Bot.At(160),FLinearColor(2.4f,.22f,3.1f),98,.245f,1,1.46f);
}

void FConstellation::Volley(AField& F,float Dt)
{
 using namespace FluxStar;
 const FVector Eye=F.Eye->GetComponentLocation();
 Cull(F);
 if(!Returning&&Elapsed>=Kit.Duration){
  Returning=true;
  // Spread the hits over a short burst, including in single-target mode.
  for(int I=0;I<Marks.Num();++I)Marks[I].Due=Kit.Duration+.075f*I;
  if(Marks.IsEmpty()){FluxSound(F.GetWorld(),95);Clear(F,false);return;}
 }
 for(int I=0;I<Marks.Num();++I){
  auto& M=Marks[I];
  int K=Find(F,M);
  if(K<0)continue;
  FVector At=FluxWeakspot::Center(F.Bots[K],124);
  M.Hidden=!Open(F,Eye,At);
  const auto& B=F.Bots[K];
  M.Compass.Pose(B.At(6),FMath::Clamp(104.f*B.Scale,76.f,255.f),Elapsed,Returning?1.f:0.f,Elapsed/Kit.Duration);
  if(!Returning||Elapsed+.00001f<M.Due)continue;
  if(M.Hidden){
   if(Elapsed>M.Due+Crew::SightGrace){++Missed;M.Actor.Reset();}
   continue;
  }
  // If a mark returns from behind cover, play out its remaining shots at
  // the normal rate. Never collapse a delayed burst into a single frame.
  const bool First=M.Delivered==0;
  const bool Major=F.Bots[K].Boss();
  const FVector Above=At+FVector((M.Delivered-1)*48.,(I%2?125.:-125.),560.);
  FHitResult Ceiling;
  const bool Roof=F.GetWorld()->LineTraceSingleByChannel(Ceiling,At,Above,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
  const FVector Top=Roof?Ceiling.Location:Above;
  if(Chained&&Kit.Mode==2&&Open(F,Link,At))F.TraceLight(Link,At,3,3,.15f);
  F.TraceLight(Top,At,3,7,.15f);
  F.TraceLight(Top,At,1,2.1f,.21f);
  F.Flare(At,FLinearColor(3.6f,.19f,3.f),136,.32f,2,1.78f);
  F.Burst(At,8,true);
  F.Flare(Top,FLinearColor(.43f,.72f,2.7f),73,.24f,1,1.28f);
  if(NextSound<=Elapsed){FluxWorldSound(F.GetWorld(),94,At,.68f,7100.f);NextSound=Elapsed+.058f;}
  if(First)F.Bots[K].Stun=FMath::Max(F.Bots[K].Stun,Kit.Stun*(Major?.2f:1.f));
  Link=At;Chained=true;
  ++Hits;++M.Delivered;
  M.Due=Elapsed+.104f;
  if(M.Delivered>=Kit.Shots)M.Actor.Reset();
  F.Damage(K,Kit.LoomDamage(Level));
  // The array may now have been compacted. Resolve by actor again next hit.
 }
 Cull(F);
 if(Returning&&Marks.IsEmpty()){
  if(Missed)FluxSound(F.GetWorld(),95);
  Clear(F,false);
  return;
 }
 const float Left=Returning?FMath::Max(.10f,Kit.Duration+Crew::SightGrace-Elapsed):Kit.Duration-Elapsed;
 F.PowerTime=FMath::Max(.10f,Left+Dt);
}

bool FConstellation::Catch(AField& F,FVector Start,FVector End,bool Terminates)
{
 if(Kit.Hero!=Crew::Beryl||Charges>=Kit.Capacity||!F.P||F.P->Hero!=Crew::Beryl||F.HP<=0)return false;
 const double U=FluxStar::Entry(Start,End,Anchor,Kit.Radius);
 if(U<0.||(Terminates&&U>=1.-1.e-5))return false;
 const FVector At=Start+(End-Start)*U;
 if(!FluxStar::Open(F,Anchor,At))return false;
 ++Charges;
 F.Paths.Signal(F,SlipPaths::EGoal::Bell);
 Light=.24f;
 F.TraceLight(At,Anchor,4,2.2f,.13f);
 F.Flare(At,FLinearColor(1.35f,2.8f,.65f),70,.22f,2,1.76f);
 if(NextSound<=Elapsed){FluxWorldSound(F.GetWorld(),97,At,.84f);NextSound=Elapsed+.063f;}
 return true;
}

void FConstellation::Release(AField& F)
{
 if(Kit.Hero!=Crew::Beryl)return;
 if(Charges>0){
  ++Pulses;
  const bool Heal=Kit.Mode==1;
  const int Hue=Heal?4:0;
  const auto Tint=Heal?FLinearColor(.16f,2.9f,1.22f):FLinearColor(4.f,.74f,.06f);
  F.Flare(Anchor,Tint,173,.37f,2,2.64f);
  FluxStar::Flash(F,Anchor, Hue,20,Kit.Radius,.31f,0);
  F.Burst(Anchor,22,Heal);
  FluxWorldSound(F.GetWorld(),Heal?99:98,Anchor,.88f);
  if(Heal){
   F.Shield+=Kit.BellShield(Charges,F.P->MaxHP(),F.Shield);
   F.TraceLight(Anchor,F.GetActorLocation()+FVector(0,0,-23),4,4,.295f);
  }
  for(int I=F.Bots.Num()-1;I>=0;--I){
   auto& B=F.Bots[I];
   const auto Where=FluxWeakspot::Center(B,107);
   if(FVector::DistSquared(Anchor,Where)>FMath::Square(Kit.Range)||!FluxStar::Open(F,Anchor,Where))continue;
   F.TraceLight(Anchor,Where,Hue,3.1f,.13f);
   F.Flare(Where,Tint,105,.3f,1,1.82f);
   B.Stun=FMath::Max(B.Stun,Kit.Stun*(B.Boss()?.2f:1.f));
   ++Hits;
   if(!Heal)F.Damage(I,Kit.BellDamage(Level,Charges));
  }
 }else{
  FluxWorldSound(F.GetWorld(),95,Anchor,.4f);
 }
 Clear(F,false);
}
void FConstellation::Barricade(AField&)
{
 Veil.Pose(Anchor,Kit.Radius,Elapsed,Light*4.f,float(Charges)/FMath::Max(1,Kit.Capacity));
 const double Size=Kit.Radius*.01;
 const double Up=FMath::Clamp(Elapsed*3.65f,.0f,1.f);
 const double Pop=.82+.18*Up+.026*FMath::Sin(Elapsed*4.4)+.42*Light;
 if(auto* Cage=Body.Get()){
  Cage->SetWorldScale3D(FVector(Size*Pop));
  Cage->SetWorldRotation(FRotator(0,Elapsed*11,0));
 }
 if(auto* Dial=Orbit.Get()){
  Dial->SetWorldScale3D(FVector(.85+.15*Up+Light));
  Dial->SetWorldLocation(Anchor+FVector(0,0,-20.+7*FMath::Sin(Elapsed*3.2)));
  Dial->SetWorldRotation(FRotator(0,-Elapsed*63-Charges*19,0));
 }
}
void FConstellation::Update(AField& F,float Dt)
{
 if(!Active())return;
 if(!F.P||F.HP<=0||F.P->Hero!=Kit.Hero){Clear(F);return;}
 Elapsed+=Dt;Light=FMath::Max(0.f,Light-Dt);
 if(Painting()){Volley(F,Dt);return;}
 if(Charges>=Kit.Capacity||Elapsed>=Kit.Duration){
  // Resolve the bell's last fraction before the normal pulse. This keeps
  // an earned shield available for impacts later in the same frame.
  if(Charges<Kit.Capacity&&Dt>0.f&&!F.Bolts.IsEmpty())
   F.CatchLastBell(Dt,FMath::Clamp(Kit.Duration-(Elapsed-Dt),0.f,Dt));
  Release(F);return;
 }
 Barricade(F);F.PowerTime=FMath::Max(.05f,Kit.Duration-Elapsed+Dt);
}
FString FConstellation::Status()const
{
 const float Left=FMath::Max(0.f,Kit.Duration-Elapsed);
 if(Painting()){
  if(Returning){
   if(Marks.ContainsByPredicate([](const FluxStar::FMark& M){return M.Hidden;}))return TEXT("Regain sight to fire the volley");
   return TEXT("Star Loom   /   Releasing");
  }
  return FString::Printf(TEXT("MARKED   %d / %d     %.1fs"),Marks.Num(),Kit.Targets,Left);
 }
 if(Kit.Hero==Crew::Beryl)return FString::Printf(TEXT("CAUGHT   %d / %d     %.1fs"),Charges,Kit.Capacity,Left);
 return {};
}
void FConstellation::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
 if(!Painting())return;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 auto Point=[&](float X,float Y,float EndX,float EndY,FLinearColor Tint,float T){
  HUD.DrawLine(X,Y,EndX,EndY,Tint,FMath::Max(1.f,T*U));
 };
 for(const auto& M:Marks){
  const int32 J=FluxStar::Find(F,M);
  if(J<0||M.Hidden)continue;
  const auto Head=F.Bots[J].At(206);
  if(((Head-F.Eye->GetComponentLocation())|F.Eye->GetForwardVector())<=0)continue;
  const FVector Q=HUD.Project(Head);
  if(Q.X<15*U||Q.X>Canvas.SizeX-15*U||Q.Y<90*U||Q.Y>Canvas.SizeY-136*U)continue;
  const float Radius=U*(9.3f+1.15f*FMath::Sin(Elapsed*6.f));
  const FLinearColor Rose(1.f,.43f,.86f);
  for(float S:{-1.f,1.f})for(float D:{-1.f,1.f}){
   Point(Q.X+S*Radius,Q.Y,Q.X,Q.Y+D*Radius,FLinearColor::Black,4.2f);
   Point(Q.X+S*Radius,Q.Y,Q.X,Q.Y+D*Radius,Rose,2.15f);
  }
  HUD.DrawRect(FLinearColor::White,Q.X-1.25f*U,Q.Y-1.25f*U,2.5f*U,2.5f*U);
 }
}


namespace FluxStar
{
 void FGlass::Spawn(AField& F,bool Flat,FVector Origin)
 {
  static const bool Basic=FParse::Param(FCommandLine::Get(),TEXT("SimpleSigils"));
  if(Basic)return;
  auto* Shader=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_StarGlass.M_StarGlass"));
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,Flat?TEXT("/Engine/BasicShapes/Plane.Plane"):TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  if(!Shader||!Mesh)return;
  auto* C=NewObject<UStaticMeshComponent>(&F);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);C->SetCastShadow(false);
  C->SetStaticMesh(Mesh);C->SetWorldLocation(Origin);
  auto* M=UMaterialInstanceDynamic::Create(Shader,C);
  C->SetMaterial(0,M);M->SetScalarParameterValue(TEXT("Plate"),Flat?1.f:0.f);
  if(Flat){
   M->SetVectorParameterValue(TEXT("TintA"),FLinearColor(.53f,.16f,2.05f));
   M->SetVectorParameterValue(TEXT("TintB"),FLinearColor(3.4f,.65f,2.06f));
  }
  C->RegisterComponent();Shell=C;Surface=M;
 }
 void FGlass::Pose(FVector Point,float Radius,float Clock,float Hit,float Stored)
 {
  if(auto* C=Shell.Get()){
   C->SetWorldLocation(Point);C->SetWorldScale3D(FVector(Radius*.02f));
   if(auto* M=Surface.Get())M->SetVectorParameterValue(TEXT("State"),FLinearColor(Clock,Hit,Stored));
  }
 }
 void FGlass::Clear()
 {
  if(auto* C=Shell.Get())C->DestroyComponent();
  Shell.Reset();Surface.Reset();
 }
}
void FConstellation::Cull(const AField& F)
{
 for(int32 I=Marks.Num()-1;I>=0;--I){
  if(FluxStar::Find(F,Marks[I])>=0)continue;
  Marks[I].Compass.Clear();
  Marks.RemoveAt(I,1,EAllowShrinking::No);
 }
}

