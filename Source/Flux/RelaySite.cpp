#include "Breakline.h"
#include "HudLayout.h"
#include "Galleria.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "Illuminator.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace FluxRelay {
constexpr float Radius=280.f,Time=3.f;
const FLinearColor Glow(.15f,.94f,.87f),Dim(.54f,.70f,.79f),Ink(.004f,.012f,.023f,.92f),Amber(1,.67f,.22f);
void Ring(UProceduralMeshComponent* Mesh,int Index,float RadiusCM,float Band,int Arcs,float Gap,float Turn,float Height,UMaterialInstanceDynamic* Material){
 TArray<FVector> V;TArray<int32> I;
 for(int N=0;N<Arcs;N++){
  double Span=360./Arcs;
  for(int S=0;S<5;S++){
   int K=V.Num();
   for(int J=0;J<2;J++){
    double A=Turn+N*Span+(S+J)*Span*(1.-Gap)/5.;
    const FVector Out=FRotator(0,A,0).Vector();
    V.Add(Out*(RadiusCM-Band)+FVector(0,0,Height));
    V.Add(Out*RadiusCM+FVector(0,0,Height));
   }
   I.Append({K,K+2,K+1,K+1,K+2,K+3});
  }
 }
 TArray<FVector> Normals;Normals.Init(FVector::UpVector,V.Num());
 Mesh->CreateMeshSection(Index,V,I,Normals,{},{},{},false);Mesh->SetMaterial(Index,Material);
}
}

void FBreakline::CloseSite(AField& F){
 if(Lanterns){Lanterns->Release();Lanterns.Reset();}
 if(Pad.IsValid())Pad->DestroyComponent();
 Pad.Reset();
 for(auto& Part:Pylons)if(Part.IsValid())F.Recycle(Part.Get());
 Pylons.Reset();Present=false;
}
void FBreakline::Deploy(AField& F){
 if(F.HasBoss||F.Practice)return;
 const auto Sites=FluxObjectiveSites(F.GetWorld());
 if(Sites.IsEmpty())return;
 // Rotate objectives through the layout. Keep early ones in sight of spawn.
 FRandomStream Choose(int32(uint32(F.LayoutSeed)^0x18ef1a73u));
 int Start=F.P->Wave<=3?0:Choose.RandRange(0,FMath::Min(3,Sites.Num()-1));
 for(int K=0;K<Sites.Num();K++){
  const FVector Candidate=Sites[(K+Start)%Sites.Num()];
  if(!F.Nav.Walkable(Candidate)||Candidate.Size2D()<480)continue;
  // Scene queries may still reference the previous arena during BeginPlay or a rebuild.
  // The generator supplies floor coordinates with reserved, nav-checked approaches.
  Site=Candidate;Present=true;break;
 }
 if(F.P->BeaconWave==F.P->Wave)Present=false;
 if(!Present)return;
 auto* Disc=NewObject<UProceduralMeshComponent>(&F);
 Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Disc->SetCanEverAffectNavigation(false);Disc->SetCastShadow(false);
 Disc->SetWorldLocation(Site+FVector(0,0,3));Disc->RegisterComponent();
 Pad=Disc;
 FluxRelay::Ring(Disc,0,FluxRelay::Radius,8,12,.045f,6,0,F.Paints[1].Get());
 FluxRelay::Ring(Disc,1,FluxRelay::Radius-15,3,48,.35f,0,1,F.Paints[4].Get());
 FluxRelay::Ring(Disc,2,77,10,3,.15f,4,1,F.Paints[1].Get());
 FluxRelay::Ring(Disc,3,53,4,24,.13f,0,1,F.Paints[0].Get());
 Galleria::RelayArtwork(Disc);
 Galleria::RelayApproach(Disc,FVector::DistSquared2D(F.GetActorLocation(),Site));
 Lanterns=MakeShared<Illuminator::FSignal>();
 if(Lanterns->Bind(F,Site,FluxRelay::Radius-12.f))return;
 Lanterns.Reset();
 for(int J=0;J<3;++J){
  const double Angle=120.*J+12.;
  const FVector At=Site+FRotator(0,Angle,0).Vector()*(FluxRelay::Radius-12);
  for(int Layer=0;Layer<3;Layer++){
   const FVector Size=Layer==0?FVector(17,45,10):Layer==1?FVector(12,30,27):FVector(13,31,6);
   auto* Piece=F.Sprite(Layer==2?4:Layer==1?7:6,At+FVector(0,0,Layer==0?5:Layer==1?23:40),Size);
   Piece->SetWorldRotation(FRotator(0,Angle,0));Pylons.Add(Piece);
  }
 }
}
void FBreakline::SiteTick(AField& F,float Dt){
 if(!Present)return;
 if(F.P->BeaconWave==F.P->Wave||F.Practice||F.HasBoss){CloseSite(F);return;}
 const auto Here=F.GetActorLocation();
 const bool In=!F.Slip.Traveling()&&FVector::DistSquared2D(Here,Site)<=FluxRelay::Radius*FluxRelay::Radius&&
    FMath::Abs(Here.Z-Site.Z)<190&&F.HP>0&&
    !F.GetWorld()->LineTraceTestByChannel(Here,Site+FVector(0,0,72),ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 const float Previous=Claim;
 if(In){
  Hold=.48f;Claim=FMath::Min(1.f,Claim+Dt/FluxRelay::Time);
 }else if((Hold-=Dt)<=0)Claim=FMath::Max(0.f,Claim-Dt*.21f);
 if(Pad.IsValid()){
  Galleria::RelayApproach(Pad.Get(),FVector::DistSquared2D(Here,Site));
  Pad->AddWorldRotation(FRotator(0,(In?22+Claim*73:7)*Dt,0));
  if(Lanterns)Lanterns->Pose(F,Claim,FVector::DistSquared(Here,Site));
  else for(int K=0;K<3;++K)if(Pylons.IsValidIndex(K*3+2)&&Pylons[K*3+2].IsValid()){
   auto* Cap=Pylons[K*3+2].Get();
   FVector At=Cap->GetComponentLocation();
   At.Z=Site.Z+43+Claim*69+5*FMath::Sin(F.Age*4+K*2.09);
   Cap->SetWorldLocation(At);
  }
 }
 if(FMath::FloorToInt(Previous*4)<FMath::FloorToInt(Claim*4)){
  F.Flare(Site+FVector(0,0,6),FLinearColor(.08f,1.8f,1.7f),116,.42f,1,4.65f,true);
  Feedback(F,.23f,.056f);
 }
 if(Claim<1.f)return;
 F.P->BeaconWave=F.P->Wave;
 F.P->BeaconCount=FMath::Clamp(F.P->BeaconCount,0,MAX_int32-1)+1;
 F.P->GrantAlloy(25);
 F.P->AwardMastery(100);
 const int Reward=F.P->RollLoot(true,VaultTrail::ESource::Relay);
 F.Relay=FMath::Max(10.f,F.Relay);
 Rewards=4.f;
 F.Prize(Reward,Site+FVector(0,0,127));
 F.Burst(Site+FVector(0,0,88),32,true);F.SavePending=true;
 FluxSound(F.GetWorld(),27);
 CloseSite(F);F.Courier.Offer(F);
}
void FBreakline::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const{
 using namespace FluxRelay;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f),W=Canvas->SizeX/U,H=Canvas->SizeY/U;
 auto Box=[&](float X,float Y,float Width,float Height,FLinearColor Tint){HUD->DrawRect(Tint,X*U,Y*U,Width*U,Height*U);};
 auto Label=[&](FString T,float X,float Y,float Size,FLinearColor Color,bool Center=false){FluxText(Canvas,T,X*U,Y*U,Size*U,Color,Center);};
 const float Y=float(CampaignHud::RelayTop(F.OutputCab.Applied.Compact!=0,F.Anomaly!=0,CampaignHud::EventCard(F)));
 if(Present){
  const auto Delta=(F.Guideway.Guided(Site)?F.Guideway.Path.Legs[1]:Site)-F.GetActorLocation();
  const float Dist=FVector::Dist2D(Site,F.GetActorLocation());
  const float Angle=FRotator::NormalizeAxis(Delta.Rotation().Yaw-F.GetControlRotation().Yaw);
  const TCHAR* Side=FMath::Abs(Angle)<17?TEXT("AHEAD"):FMath::Abs(Angle)>141?TEXT("BEHIND"):Angle>0?TEXT("RIGHT"):TEXT("LEFT");
  Box(30,Y,266,Claim>0?55:31,Ink);
  Label(Claim>0?FString::Printf(TEXT("RELAY     %d%%     %s"),FMath::FloorToInt(Claim*100),Hold>0?TEXT("LINKING"):TEXT("RETURN")):
     FString::Printf(TEXT("RELAY   /   %dm     %s"),FMath::CeilToInt32((F.Guideway.Guided(Site)?F.Guideway.Path.Length:double(Dist))*.01),Side),48,Y+6,16,Glow);
  if(Claim>0){
   Box(48,Y+35,225,6,FLinearColor(.09f,.16f,.2f));
   Box(48,Y+35,225*Claim,6,Hold>0?Glow:Amber);
  }
  if(Dist>410&&Dist<3200){
   const FVector Screen=HUD->Project(Site+FVector(0,0,250));
   if(Screen.Z>0&&Screen.X>95*U&&Screen.X<Canvas->SizeX-95*U&&Screen.Y>FMath::Max(244.f,Y+(Claim>0?72.f:48.f))*U&&Screen.Y<Canvas->SizeY-180*U&&FMath::Abs(Screen.X-Canvas->SizeX*.5f)>87*U){
    const float X=Screen.X/U,Q=Screen.Y/U;
    Box(X-65,Q-13,130,25,Ink);
    Label(TEXT("HOLD RELAY"),X,Q-9,14,Glow,true);
   }
  }
 }else if(Rewards>0){
  Box(30,Y,266,51,Ink);Label(TEXT("RELAY   /   SECURED"),48,Y+5,16,Glow);
  Label(TEXT("+25 ALLOY    +100 WEAPON XP"),48,Y+26,14,Amber);
 }
 const auto* P=F.P.Get();
 if(P->Gun().Model==24&&Charge>0){
  Box(W-342,H-120,312,4,FLinearColor(.12f,.18f,.23f));Box(W-342,H-120,312*Charge,4,Glow);
 }
 if(Hint>0&&P->Gun().Model>=22&&P->Gun().Model<26&&F.Magic.WolfTime<=0&&F.Magic.StormTime<=0){
  Box(W-342,H-187,312,31,Ink);
  Label(P->WeaponBehavior(P->Equipped),W-186,H-181,15,Glow,true);
 }
}
void FBreakline::DrawChart(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const{
 using namespace FluxRelay;
 if(F.Practice)return;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float C=.5f*Canvas->SizeX,M=.5f*Canvas->SizeY;
 if(Present){
  const float K=548.f/(FluxWorldHalf*2.f);
  const float X=C+(220+Site.Y*K)*U,Y=M-Site.X*K*U;
  if(Galleria::UseBreadcrumbs()){
   for(int Pass=0;Pass<2;++Pass){
    const auto Tint=Pass?Glow:FLinearColor(.003f,.009f,.02f);
    const float Stroke=(Pass?2.f:4.5f)*U;
    for(int A:{-1,1}){
     HUD->DrawLine(X+A*10*U,Y-5*U,X+A*10*U,Y+5*U,Tint,Stroke);
     for(int B:{-1,1})HUD->DrawLine(X+A*7*U,Y,X,Y+B*9*U,Tint,Stroke);
    }
   }
  }else for(int A:{-1,1})for(int B:{-1,1})HUD->DrawLine(X+A*10*U,Y,X,Y+B*10*U,Glow,2.5f*U);
  FluxText(Canvas,TEXT("Diamond    Hold relay for 3s to earn elite loot"),C-514*U,M+127*U,16*U,Glow,false);
 }else if(F.P->BeaconCount>0){
  FluxText(Canvas,FString::Printf(TEXT("RELAYS SECURED     /     %d"),F.P->BeaconCount),C-514*U,M+127*U,16*U,Dim,false);
 }
}
