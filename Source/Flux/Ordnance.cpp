#include "Field.h"
#include "SurfContact.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Hero.h"

void AField::Recycle(UStaticMeshComponent* Part){
 if(!IsValid(Part))return;
 if(FXPool.Num()>=192){Part->DestroyComponent();return;}
 Part->SetVisibility(false);
 FXPool.Add(Part);
}
void AField::GunFX(FVector Muzzle,FVector Dir,int Model){
 // Only the camera-side jets get narrower. Preserve the recoil, timing,
 // world impacts, light source, particle counts and random shell velocity.
 const float Sight=FMath::SmoothStep(.18f,.92f,Aim);
 const float Width=1.f-.72f*Sight;
 const float Glow=1.f-.48f*Sight;
 if(Model==24){
  FlashLight->SetLightColor(FLinearColor(.15f,.77f,1));
  FlashLight->SetWorldLocation(Muzzle);
  Energy=.047f;Rebound=.14f;BankSpeed+=5;
  Flare(Muzzle,FLinearColor(.12f,1.8f,2.f)*Glow,(18+LineOps.Charge*10)*Width,.07f,2,1.36f);
  return;
 }
 const bool BeamGun=Model==9||Model==12||Model==13||Model==17||Model==18||Model==20;
 const bool ScatterGun=Model==27||Model==2||Model==8||Model==14||Model==19;
 const bool Big=Model==5||Model==20||Model==13||Model==16||Model==23||Model==25||ScatterGun;
 int Hue=BeamGun?(Model==17||Model==18?3:1):P->Hero==3&&PowerTime>0?2:0;
 FlashLight->SetLightColor(Hue==0?FLinearColor(1,.44f,.14f):Hue==1?FLinearColor(.22f,.88f,1):Hue==2?FLinearColor(1,.09f,.03f):FLinearColor(.65f,.24f,1));
 Flare(Muzzle,FlashLight->GetLightColor()*(2.4f*Glow),(Big?51.f:31.f)*Width,.076f,BeamGun?1:0,1.46f);
 FlashLight->SetWorldLocation(Muzzle+Dir*8);Energy=Big?.089f:.064f;FlashLight->SetIntensity(Energy*38500*Glow*FluxOutput::Lamp(OutputCab.Applied.Flash));
 Rebound=Big?2.7f:BeamGun?1.5f:.78f;
 BankSpeed=FMath::Clamp(BankSpeed+(Big?117.f:BeamGun?49.f:76.f)*((Ammo%3)==1?-.8f:1.f)*(1-.65f*Aim),-180.f,180.f);
 const FVector Up=Eye->GetUpVector(),Right=Eye->GetRightVector();
 int N=Big?13:8;
 for(int I=0;I<N&&Sparks.Num()<265;I++){
  float Angle=(I+Clock*.3f)*2*PI/N;
  FVector Radial=Up*FMath::Sin(Angle)+Right*FMath::Cos(Angle);
  // Redirect upward tongues to the sides instead of across the sight.
  const double Lift=Radial|Up;
  if(Lift>0&&Sight>0){
   const double Wing=(Radial|Right)>=0.?1.:-1.;
   Radial=(Radial+Right*(Wing*Sight*.9*Lift)-Up*(Sight*1.36*Lift)).GetSafeNormal();
  }
  FVector Jet=(Dir*(BeamGun?.28:1)+Radial*(ScatterGun?.8:.45)).GetSafeNormal();
  float Size=(Big?19.f:11.f)*(I%2==0?1.f:.57f)*Width;
  FVector At=Muzzle+(BeamGun?Radial*7:Jet*Size*.42);
  auto* S=Sprite(Hue,At,FVector(BeamGun?6*Width:Size,1.65*Glow,1.65*Glow));
  S->SetWorldRotation(Jet.Rotation());
  Sparks.Add({S,Jet*(BeamGun?154:346),BeamGun?.085f:.067f});
 }
 auto* Streak=Sprite(Hue,Muzzle+Dir*19,FVector((Big?44:28)*Width,2.6*Width,2.6*Width));
 Streak->SetWorldRotation(Dir.Rotation());Sparks.Add({Streak,Dir*508,.066f});
 if(Service.Family()!=2&&!BeamGun&&Model!=23&&Model!=25&&Sparks.Num()<278){
  FVector Port=Eye->GetComponentLocation()+Dir*45+Right*(Aim>.4f?5:17)-Up*8;
  auto* Shell=Sprite(5,Port,FVector(4.5,1.42,1.42));
  FVector V=GetVelocity()*.68+Right*FMath::RandRange(160,256)+Up*142-Dir*33;
  Sparks.Add({Shell,V,.95f,775});
  // Keep this particle's budget reservation, lifetime and RNG advances intact.
  if(RivetFX.Replaces(Model))Shell->SetVisibility(false);
 }
}
void AField::ImpactFX(FVector At,FVector Normal,int Model){
 if(Breakshore::Spray(*this,At,Normal,Model==19||Model==20?2.f:1.f))return;
 if(At.Z>=-7&&At.Z<20&&Normal.Z>.65)if(auto* Tide=Rainfront::Find(GetWorld()))Tide->Splash(*this,At,true);
 FluxWorldImpact(GetWorld(),At,Normal,Model==19||Model==20?2.f:1.f);
 Motes.Emit(*this,AetherFX::ECue::Skip,At+Normal*5,Normal);
 const bool Electric=Model==28||Model==29||Model==24||Model==9||Model==12||Model==13||Model==17||Model==18||Model==20;
 Flare(At+Normal*6,Electric?FLinearColor(.2f,2,3):FLinearColor(3,.45f,.12f),130,.17f,0,1.45f);
 const int Count=Electric?13:7;
 for(int I=0;I<Count;I++){
  const FVector V=(Normal+FMath::VRand()).GetSafeNormal()*FMath::RandRange(125,642);
  Particle(At+Normal*2,V,FVector(15,1.44,1.44),.16f+.018f*I,Electric);
 }
 if(!Electric&&Sparks.Num()<275)for(int I=0;I<3;I++){
  auto* Chip=Sprite(6,At+Normal*6,FVector(3,2,2.8));
  Sparks.Add({Chip,Normal*190+FMath::VRand()*163,.53f,352});
 }
}
