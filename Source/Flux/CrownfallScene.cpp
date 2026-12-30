#include "Crownfall.h"
#include "CrownfallPose.h"
#include "Field.h"
#include "RailArt.h"
#include "AudioFX.h"
#include "Wildcoast.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Scalability.h"

namespace Crownfall
{
namespace Backstage
{
bool Calm(const AField& F){return F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<100;}
struct FPiece
{
 TWeakObjectPtr<UProceduralMeshComponent> Mesh;
 TWeakObjectPtr<UMaterialInstanceDynamic> Lamp;
 bool Load(AField& F,const FString& Name,FLinearColor ColorValue){
  auto* M=NewObject<UProceduralMeshComponent>(&F);
  Mesh=M;
  M->SetupAttachment(F.GetRootComponent());
  M->SetMobility(EComponentMobility::Movable);
  M->SetAbsolute(true,true,true);
  M->SetCanEverAffectNavigation(false);
  M->SetGenerateOverlapEvents(false);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetReceivesDecals(false);
  M->SetVisibility(false);
  Lamp=RailArt::Load(M,FString(TEXT("cfall_"))+Name,ColorValue,0.f,true);
  M->SetCastShadow(false);
  if(!M->GetNumSections())return false;
  M->RegisterComponent();
  return true;
 }
 bool Ok()const{
  const auto* M=Mesh.Get();
  return M&&M->IsRegistered()&&M->GetNumSections()>0&&!M->GetComponentLocation().ContainsNaN()&&
   M->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!M->GetGenerateOverlapEvents();
 }
 void Drop(){if(auto* M=Mesh.Get())M->DestroyComponent();Mesh.Reset();Lamp.Reset();}
 void Shine(FLinearColor Light)const{if(auto* L=Lamp.Get())L->SetVectorParameterValue(TEXT("Color"),Light);}
 void Show(bool On)const{if(auto* M=Mesh.Get();M&&M->IsVisible()!=On)M->SetVisibility(On);}
 void Place(const FVector& Where,const FQuat& Facing,float Scale)const{
  if(auto* M=Mesh.Get())M->SetWorldTransform(FTransform(Facing,Where,FVector(Scale)));
 }
};
bool OffCourse(const Wildcoast::FStage* Coast,const FVector& At,int Pass)
{
 if(!Coast)return true;
 for(int I=0;I<Coast->SitesPlan.Built;++I)
  if(FVector::DistSquared2D(At,Coast->SitesPlan.Wells[I])<FMath::Square(Pass?512.:790.))return false;
 const auto& Route=Coast->Crossings.Course.Route;
 for(int I=0;I<Route.Built;++I){
  const auto& R=Route.Sites[I];
  if(FMath::Abs(R.Along(At.X,At.Y))<CoastRun::Stripe+218.&&
     FMath::Abs(R.Across(At.X,At.Y))<CoastRun::HalfWidth+218.)return false;
 }
 return true;
}
bool ClearFloor(AField& F,FVector Guess,FVector& Floor,float Scale){
 const auto Ground=F.Nav.OnFloor(Guess);
 if(!F.Nav.Connected(Ground)||FMath::Abs(Ground.Z)>35.)return false;
 FCollisionQueryParams Q(NAME_None,false,&F);
 FHitResult Hit;
 if(!F.GetWorld()->LineTraceSingleByChannel(Hit,Ground+FVector(0,0,125),Ground-FVector(0,0,32),ECC_Visibility,Q)||
  Hit.bStartPenetrating||Hit.ImpactNormal.Z<.98||FMath::Abs(Ground.Z-Hit.ImpactPoint.Z)>8.)return false;
 Floor=Hit.ImpactPoint+FVector(0,0,1.3);
 const FVector Along=Floor.GetSafeNormal2D();
 const FVector Across=FVector::CrossProduct(FVector::UpVector,Along);
 for(int I=0;I<8;++I){
  const FVector Point=Floor+Along.RotateAngleAxis(45.*I,FVector::UpVector)*(140.*Scale);
  if(!F.Nav.Walkable(Point)||FMath::Abs(Point.Z-F.Nav.OnFloor(Point).Z)>9.)return false;
 }
 // A tall clear aisle through the middle and two freestanding standards.
 // No play surface, pickups, movement traces or navigation data are added.
 const float Height=FMath::Max(284.f,Scale*293.f);
 const FVector High(0,0,Height),Up(0,0,32.);
 for(int I=-1;I<=1;++I){
  const auto P=Floor+Across*(I*Scale*144.);
  if(F.GetWorld()->SweepTestByChannel(P+Up,P+High,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(21.f),Q))return false;
 }
 return true;
}
bool Locate(AField& F,FRun& Run,int G)
{
 const auto* Coast=Wildcoast::Find(F.GetWorld());
 const auto Home=F.GetActorLocation();
 // The six courts initially search different sides and depths. If a site
 // is blocked use the connected occupancy flood, with a compact arch for
 // a narrow legacy site. The search never advances gameplay RNG.
 constexpr double Angles[Zones][3]={{-64,12,66},{36,-23,-91},{-38,38,0},{-92,62,-14},{-49,49,132},{75,-77,17}};
 constexpr double Reach[Zones][3]={{1190,1830,1310},{1100,2180,1570},{1150,1150,2220},
  {1470,1280,2110},{1230,1230,1620},{1610,1120,1350}};
 for(int Pass=0;Pass<3;++Pass){
  const float Scale=Pass==2?.8f:1.f;
  for(int I=0;I<(Pass==0?32:128);++I){
   const int Slot=I%32;
   const double Shift=(Slot%2?-1.:1.)*double((Slot+1)/2);
   const double Yaw=Angles[Run.Zone][G]+Shift*(Pass?11.25:6.);
   const double Radius=Pass?(920.+(I/32)*491.):Reach[Run.Zone][G];
   const auto Point=FVector(Radius,0,0).RotateAngleAxis(Yaw,FVector::UpVector);
   bool Spaced=OffCourse(Coast,Point,Pass);
   for(int J=0;J<G;++J)if(FVector::DistSquared2D(Point,Run.Site[J])<FMath::Square(Pass==2?780.:963.))Spaced=false;
   if(!Spaced||!F.Nav.Connected(Point))continue;
   if(!Pass&&F.Nav.Layered()&&!F.Nav.Line(Home,Point))continue;
   if(F.Supplies.ContainsByPredicate([&](const auto& S){return FVector::DistSquared2D(Point,S.Pos)<FMath::Square(245.);}))continue;
   FVector Here;
   if(!ClearFloor(F,Point,Here,Scale))continue;
   Run.Site[G]=Here;Run.Reach[G]=136.f*Scale;return true;
  }
 }
 return false;
}
struct FAnchor
{
 FVector At=FVector::ZeroVector;
 FQuat Facing=FQuat::Identity;
 float Scale=1.f;
 bool Set=false;
};
// Keep the giant off the Warden's own weak points. A clear socket can
// always be hit from the player camera. Close quarters and low interiors
// collapse the apparition, leaving the original Warden fully playable.
bool Uncovered(const AField& F,const FAnchor& Slot,FVector Eye,int K){
 const auto Front=Slot.Facing.GetForwardVector();
 const auto Center=Slot.At+Slot.Facing.RotateVector(FVector(119.,0.,-15.))*Slot.Scale;
 const auto Ray=Eye-Center;
 if(Ray.SizeSquared()<FMath::Square(411.)||((Ray.GetSafeNormal2D()|Front)<.24))return false;
 FCollisionQueryParams Q(NAME_None,false,&F);
 if(F.GetWorld()->LineTraceTestByChannel(Eye,Center,ECC_Visibility,Q))return false;
 // Bounds include the full animation and ten centimeters around every
 // fin, horn, gear and tassel. Verify against Art/CheckCrownfall.py.
 constexpr double Width[]={458.,198.,346.},Length[]={329.,341.,207.},Height[]={201.,166.,279.};
 constexpr double ShiftX[]={-104.,-146.,-38.},ShiftZ[]={32.,38.,-40.};
 const auto Extent=FVector(Length[K],Width[K],Height[K])*Slot.Scale;
 const auto Shift=Slot.At+Slot.Facing.RotateVector(FVector(ShiftX[K],0.,ShiftZ[K]))*Slot.Scale;
 return !F.GetWorld()->OverlapBlockingTestByChannel(Shift,Slot.Facing,ECC_Visibility,FCollisionShape::MakeBox(Extent),Q);
}
FAnchor Place(const AField& F,const FHostile& B,FVector Eye,int Z,int Act)
{
 const auto Distance=FVector::Dist2D(Eye,B.Pos);
 if(Distance<356.||Distance>5420.)return {};
 const auto Right=FVector::CrossProduct(FVector::UpVector,(B.Pos-Eye).GetSafeNormal2D());
 const int K=Kind(Z);
 const float Base=float(FMath::Clamp(Distance/1490.,.47,1.15));
 for(int I=0;I<6;++I){
  const float Size=Base*(I>=4?.56f:I>=2?.78f:1.f);
  const double Spread=(I>=4?363.:I>=2?306.:189.)*Size+45.;
  const double Height=(K==2?298.:204.)*Size*(I>=4?.65:1.);
  const double Side=(Z+I+Act)%2?-1.:1.;
  const FVector At=B.At(204)+FVector(0.,0.,Height)+Spread*Right*Side;
  const auto Rotation=(Eye-At).GetSafeNormal2D().Rotation().Quaternion();
  const FAnchor Slot{At,Rotation,Size,true};
  if(Uncovered(F,Slot,Eye,K))return Slot;
 }
 return {};
}
}

struct FStage
{
 Backstage::FPiece Site[Stations],Mark[Stations],Sky[2],Body[Art::Bones];
 TWeakObjectPtr<UPointLightComponent> Lamp;
 Backstage::FAnchor Home;
 FQuat Facing[Stations]{};
 FVector Glyph[Stations]{};
 float Next=0,Period=0,Light=-1,Recoil=0,Tick=0;
 int Phase=-1;
 bool Seen=false,Quiet=false,Bright=false;
 void Remove(){
  for(auto& P:Site)P.Drop();
  for(auto& P:Mark)P.Drop();
  for(auto& P:Sky)P.Drop();
  for(auto& P:Body)P.Drop();
  if(auto* L=Lamp.Get())L->DestroyComponent();
  Lamp.Reset();
 }
};

void FRun::Reset()
{
 if(auto* Sound=Voice.Get())Sound->Stop();
 if(Stage)Stage->Remove();
 *this=FRun{};
}

bool FRun::DrawSites(AField& F)
{
 if(!Active()||!F.GetWorld()||!F.GetRootComponent())return false;
 if(!F.Nav.Connected(F.GetActorLocation()))F.Nav.Update(F.GetActorLocation());
 for(int G=0;G<Stations;++G){
  if(!Backstage::Locate(F,*this,G)){
   UE_LOG(LogTemp,Warning,TEXT("Crownfall %d cannot place station %d"),Zone,G);
   return false;
  }
 }
 Stage=MakeShared<FStage>();
 auto& H=*Stage;
 const FString Word=ANSI_TO_TCHAR(Art::Site[Zone]);
 const auto Tone=Tint(Color[Zone]);
 for(int G=0;G<Stations;++G){
  const auto Facing=(-Site[G]).GetSafeNormal2D().Rotation().Quaternion();
  const auto Hue=Tint(Beacon[G]);const float Scale=Reach[G]/136.f;
  H.Facing[G]=Facing;H.Glyph[G]=Site[G]+FVector(0.,0.,220.+Scale*33.);
  if(!H.Site[G].Load(F,Word+TEXT("_gate"),Hue)||
   !H.Mark[G].Load(F,FString(TEXT("key_"))+ANSI_TO_TCHAR(Art::Glyph[G]),Hue))return false;
  H.Site[G].Place(Site[G],Facing,Scale);
  H.Mark[G].Place(H.Glyph[G],Facing,Scale);
 }
 for(int I=0;I<2;++I){
  auto& P=H.Sky[I];
  if(!P.Load(F,Word+TEXT("_sky"),Tone*.64f))return false;
  const FVector At(I? -13400.:13600.,((Zone+I)%2?1.:-1.)*(2800.+Zone*626.),1560.+441.*I);
  P.Place(At,(-At).GetSafeNormal2D().Rotation().Quaternion(),I?2.25f:3.05f);
  P.Show(true);
 }
 // Load only the current court's pieces, while the sector is still
 // preparing. No disk access or mesh builds on a live attack frame.
 const FString Prefix=FString(ANSI_TO_TCHAR(Art::Lord[Kind(Zone)]))+TEXT("_");
 for(int I=0;I<Art::Bones;++I){
  if(!H.Body[I].Load(F,Prefix+ANSI_TO_TCHAR(Art::Bone[I]),Tone))return false;
 }
 H.Bright=Scalability::GetQualityLevels().EffectsQuality>=2;
 if(H.Bright){
  auto* L=NewObject<UPointLightComponent>(&F);
  L->SetupAttachment(F.GetRootComponent());
  L->SetMobility(EComponentMobility::Movable);
  L->SetAbsolute(true,true,true);
  L->SetLightColor(Tone);
  L->SetCastShadows(false);
  L->SetVolumetricScatteringIntensity(0.f);
  L->SetAttenuationRadius(490.f);
  L->SetIntensity(0.f);
  L->RegisterComponent();
  H.Lamp=L;
 }
 Display(F);
 return true;
}

void FRun::Display(AField& F)
{
 if(!Stage)return;
 const float Factor=Backstage::Calm(F)?.76f:1.24f;
 Stage->Quiet=Backstage::Calm(F);
 for(int I=0;I<Stations;++I){
  const bool Chosen=Score.Selected()==I;
  const float Bright=Chosen?1.f:Score.Open()?.78f:.16f;
  const FLinearColor Hue=Tint(Beacon[I])*(Bright*Factor);
  Stage->Site[I].Show(!Defeated);Stage->Site[I].Shine(Hue);
  Stage->Mark[I].Show(!Defeated);Stage->Mark[I].Shine(Hue);
 }
}
void FRun::Wander(AField& F,float Dt)
{
 if(!Stage)return;
 auto& H=*Stage;
 if(H.Quiet!=Backstage::Calm(F))Display(F);
 H.Period-=Dt;
 if(H.Period<=0){
  H.Period=.52f;
  const bool Full=Scalability::GetQualityLevels().EffectsQuality>=2;
  if(H.Bright!=Full){H.Bright=Full;Display(F);}
 }
 H.Next-=Dt;
 if(H.Next>0.f)return;
 H.Next=H.Bright?.04f:.083f;
 const bool Quiet=Backstage::Calm(F);
 for(int I=0;I<Stations;++I){
  const double T=I*2.2+F.Age*1.4;
  const auto Offset=FVector(0.,0.,Quiet?0.:6.*FMath::Sin(T));
  const auto Swivel=FQuat(FVector::UpVector,Quiet?0.:.23*FMath::Cos(T));
  H.Mark[I].Place(H.Glyph[I]+Offset,H.Facing[I]*Swivel,Reach[I]/136.f);
 }
}

void FRun::Awaken(AField& F,FHostile& B)
{
 if(!Active()||!Stage||!F.P||F.P->Bench.Loan||Awake||B.Type!=F.BossType||
    B.CrownFight||B.Island||!B.Principal()||Here(*F.P)!=Zone)return;
 Awake=true;ViewUntil=F.Age+3.f;
 Animate(F,B,0.f);
 FluxWorldSound(F.GetWorld(),Audio(Zone,0),B.At(183),.5f,5300.f);
}

void FRun::Fade(AField& F)
{
 if(!Stage)return;
 auto& H=*Stage;
 if(H.Seen)for(auto& P:H.Body)P.Show(false);
 if(auto* L=H.Lamp.Get())L->SetIntensity(0.f);
 H.Seen=false;H.Light=-1.f;
 if(auto* B=F.Bots.FindByPredicate([&](const auto& E){return F.BossPact.Target.Get()==E.Actor;}))B->AstralLens.Reset();
}

void FRun::Animate(AField& F,FHostile& B,float Dt)
{
 if(!Stage||!Awake||Defeated||!F.Eye||B.HP<=0)return;
 auto& H=*Stage;
 const bool Entering=Score.Live&&H.Phase!=Score.Act;
 const bool Recover=!Score.Live&&H.Phase!=-1;
 const bool Quiet=Backstage::Calm(F);
 H.Tick-=Dt;H.Recoil=FMath::Max(0.f,H.Recoil-Dt*2.42f);
 if(Recover){H.Recoil=1.f;H.Phase=-1;}
 if(!Entering&&!Recover&&Dt>0.f&&H.Tick>0.f)return;
 H.Tick=H.Bright?.018f:.035f;
 const auto Eye=F.Eye->GetComponentLocation();
 const int K=Kind(Zone);
 bool Visible=true;
 if(!Score.Live||Entering){
  if(Entering)H.Phase=Score.Act;
  const auto Aim=Backstage::Place(F,B,Eye,Zone,Score.Act);
  if(!Aim.Set||B.Cloaked){Visible=false;H.Home.Set=false;}
  else if(!H.Home.Set||Entering||FVector::DistSquared(H.Home.At,Aim.At)>765.*765.){
   H.Home=Aim;
  }else{
   const double Step=Quiet?.2:.27;
   H.Home.At=FMath::Lerp(H.Home.At,Aim.At,Step);
   H.Home.Scale=FMath::Lerp(H.Home.Scale,Aim.Scale,float(Step));
   H.Home.Facing=FQuat::Slerp(H.Home.Facing,Aim.Facing,Step);
   if(!Backstage::Uncovered(F,H.Home,Eye,K))H.Home=Aim;
  }
 }else Visible=H.Home.Set&&!B.Cloaked&&Backstage::Uncovered(F,H.Home,Eye,K);
 if(!Visible){Fade(F);return;}
 const auto& Slot=H.Home;
 const float Pressure=Score.Live?FMath::Clamp(1.f-(F.BossPact.EndTime-F.Age)/BossPact::Delay(F.P->Wave,true),0.f,1.f):0.f;
 const auto Form=Art::Pose({K,F.Age,Pressure,H.Recoil,FMath::Min(1.,double(Score.Act)),Art::Unit(B.Flash*6.),Quiet});
 const float Level=Quiet?(Score.Live?.75f:.37f):Score.Live?1.15f+FMath::FloorToFloat(Pressure*7.f)*.093f:.51f;
 const auto Stylus=Score.Live?(F.BossPact.Electric?FLinearColor(.18f,.98f,1.f):FLinearColor(1.f,.37f,.12f)):Tint(Color[Zone]);
 for(int I=0;I<Art::Bones;++I){
  auto& Piece=H.Body[I];
  const auto& J=Form.Part[I];
  const auto P=Slot.At+Slot.Facing.RotateVector(FVector(J.X,J.Y,J.Z))*Slot.Scale;
  Piece.Place(P,Slot.Facing*FRotator(J.P,J.A,J.R).Quaternion(),Slot.Scale);
  if(H.Light!=Level)Piece.Shine(Stylus*(I==Art::Heart&&Score.Live?Level*1.18f:Level));
  if(!H.Seen)Piece.Show(true);
 }
 H.Light=Level;H.Seen=true;
 auto* Lens=H.Body[Art::Heart].Mesh.Get();
 if(!Lens){Fade(F);return;}
 if(Score.Live)B.AstralLens=Lens;
 else B.AstralLens.Reset();
 const auto Center=Lens->GetComponentLocation();
 if(auto* Light=H.Lamp.Get()){
  Light->SetWorldLocation(Center);
  Light->SetLightColor(Stylus);
  Light->SetIntensity(Quiet||!H.Bright?0.f:880.f*Level);
 }
 if(!Quiet&&H.Bright&&Entering&&FVector::DistSquared(Center,Eye)>550.*550.){
  const int Amount=K==0?6:K==1?5:8;
  for(int J=0;J<Amount;++J){
   const auto Radial=Slot.Facing.RotateVector(FVector::UpVector.RotateAngleAxis(360.*J/Amount,FVector::ForwardVector));
   const auto V=K==0?Radial*114.:K==1?FVector(0,0,137.)+Radial*78.:-Radial*124.;
   F.Particle(Center+Radial*(K==2?125.:44.),V,FVector(10.,2.,2.),.38f,F.BossPact.Electric);
  }
 }
}

bool FRun::Inspect(const AField& F)const
{
 if(!Stage||!Active())return false;
 const auto* Coast=Wildcoast::Find(F.GetWorld());
 for(int G=0;G<Stations;++G){
  if(!Stage->Site[G].Ok()||!Stage->Mark[G].Ok()||!F.Nav.Connected(Site[G])||
   !Backstage::OffCourse(Coast,Site[G],2)||Reach[G]<107.f)return false;
  for(int J=0;J<G;++J)if(FVector::DistSquared2D(Site[G],Site[J])<779.*779.)return false;
 }
 for(const auto& A:Stage->Sky)if(!A.Ok())return false;
 for(const auto& A:Stage->Body)if(!A.Ok())return false;
 if(auto* L=Stage->Lamp.Get();L&&Backstage::Calm(F)&&L->Intensity!=0.f)return false;
 return true;
}
}
