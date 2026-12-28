#include "StormWarden.h"
#include "Field.h"
#include "AudioFX.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "Tactics.h"

namespace StormWarden {
namespace {
 const FLinearColor Hot(3.1f,.45f,.07f), Arc(.31f,1.21f,3.6f), Core(1.6f,.2f,2.7f);
 bool Visible(AField& F,FVector Start,FVector End){
  return !F.GetWorld()->LineTraceTestByChannel(Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 void Quake(AField& F,FVector At,float Delay){
  F.Zone(At,880,20,Delay);
  auto& Wave=F.Zones.Last();Wave.Wave=true;
  Wave.Ring->SetWorldScale3D(FVector(.114,.114,1));
 }
}

void Silence(FHostile& B){
 if(B.WarningVoice.IsValid())B.WarningVoice->FadeOut(.06f,0);
 B.WarningVoice.Reset();
}
void Mount(int32 Type,int32 Slot,USceneComponent& Part){
 if(Slot>=4)return;
 if(Type==25){
  const double Side=Slot%2?1.:-1.;
  Part.SetRelativeLocation(Slot<2?FVector(0,Side*42,-31):FVector(-44,Side*24,31));
  Part.SetRelativeScale3D(FVector(1,Side,1));
 }else if(Type==26)Part.SetRelativeLocation(FVector(0,0,45));
}

bool Pose(AField& F,FHostile& B,float Dt,float Windup,float Recoil,float Travel,float Bank){
 if(B.Type<25||B.Type>26)return false;
 const float Open=(B.Exposure>0||B.Stun>0)?1.f:0.f;
 const FVector Center=B.At(85);
 if(B.Type==25){
  // Roll the tire by the signed distance traveled, including a charge.
  const FVector Shift=Center-B.Actor->GetActorLocation();
  if(Shift.Size2D()<=FMath::Max(1.f,Dt*2100)){
   B.Wheel=FRotator::NormalizeAxis(B.Wheel-float((Shift|FRotator(0,B.Turn,0).Vector())*57.29578/(54*B.Scale)));
  }
  B.Actor->SetActorLocationAndRotation(Center,FRotator(0,B.Turn,0));
  B.Panel=FMath::FInterpConstantTo(B.Panel,Open,Dt,Open>0?4.6f:2.9f);
  const float Yaw=38*FluxTactics::Smooth(B.Panel);
  for(int I=0;I<2;I++){
   B.Limb[I]->SetRelativeRotation(FRotator(B.Wheel,0,0));
   B.Limb[I+2]->SetRelativeRotation(FRotator(0,I?Yaw:-Yaw,0));
  }
  if(B.Core)B.Core->SetRelativeScale3D(FVector(1.f+.16f*B.Panel));
  if(Travel>.7f&&int(F.Age*16)!=int((F.Age-Dt)*16)){
   FVector Rear=FRotator(0,B.Turn,0).Vector()*(-52.*B.Scale);
   for(int Side=-1;Side<=1;Side+=2){
    const FVector Dust=B.At(7)+Rear+FRotator(0,B.Turn+90,0).Vector()*(Side*36*B.Scale);
    F.Particle(Dust,Rear*2+FVector(0,0,141),FVector(15,4,4),.14f,false);
   }
  }
 }else{
  // Reverse the two concentric mechanisms. Interruption arrests their spin.
  B.Panel=FMath::FInterpTo(B.Panel,Open,Dt,9);
  B.Turbine=FRotator::NormalizeAxis(B.Turbine+Dt*(1-B.Panel)*(B.Enraged?100+245*Windup:57+205*Windup));
  B.Lift=FMath::Max(12.f,B.Lift-37.f*B.Panel);
  B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(7*Windup-12*Recoil-13*B.Panel,B.Turn,Bank));
  for(int I=0;I<3;I++)B.Limb[I]->SetRelativeRotation(FRotator(0,0,B.Turbine+120*I));
  B.Limb[3]->SetRelativeRotation(FRotator(0,0,-B.Turbine*2));
  if(B.Core)B.Core->SetRelativeRotation(FRotator(0,0,B.Turbine*3));
  if(B.Wind>0&&int(F.Age*18)!=int((F.Age-Dt)*18)){
   const FVector Hub=B.Core?B.Core->GetComponentLocation():B.At(130);
   const FQuat PoseQ=B.Actor->GetActorQuat();
   for(int I=0;I<3;I++){
    const FVector Aim=FVector(0,0,76).RotateAngleAxis(B.Turbine+120*I,FVector::ForwardVector);
    const FVector Tip=Hub+PoseQ.RotateVector(Aim*B.Scale);
    F.TraceLight(Tip,Hub,3,2+Windup*3,.07f);
    F.Flare(Tip,Arc,24+13*Windup,.12f,2,.8f);
   }
  }
 }
 return true;
}

float Impact(AField& F,FHostile& B,bool Crit,bool& Counted,const FVector& Incoming){
 if(B.Type==25){
  if(B.Stun>0||B.Exposure>0)return 1.4f;
  // Shell covers the frontal core only. Flank the ram for an unarmored hit.
  const FVector Approach=Incoming.IsNearlyZero()?F.GetActorLocation()-B.Pos:-Incoming;
  return (Approach.GetSafeNormal2D()|FRotator(0,B.Turn,0).Vector())>.18?.68f:1.f;
 }
 if(B.Type!=26)return 1;
 if(Crit&&!Counted&&B.Wind>0&&B.Stun<=0){
  // A shotgun blast is one interrupt hit, no matter how many pellets land.
  Counted=true;
  B.Discharges++;
  if(B.Discharges==1){
   F.Flare(B.At(130),Arc,164,.25f,1,1.52f);
   FluxSound(F.GetWorld(),32);
  }else{
   Silence(B);B.Wind=0;B.Stun=1.25f;B.Exposure=2.45f;B.Attack=2.57f;B.Pattern++;
   F.Flare(B.At(130),Core,209,.31f,1,3.1f);
   F.Message(TEXT("NIMBUS    /    STORM INTERRUPTED"),31);
  }
 }
 return (B.Stun>0||B.Exposure>0)?1.30f:1.f;
}

void Attack(AField& F,FHostile& B){
 const int Pattern=B.Pattern++%3;
 const int Side=((B.Pattern-1)/3)%2?1:-1;
 const bool Rage=B.Enraged;
 const FVector Origin=B.At(125),Aim=B.Lock;
 FVector Forward=(Aim-B.Pos).GetSafeNormal2D();
 if(Forward.IsNearlyZero())Forward=FRotator(0,B.Turn,0).Vector();
 const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
 B.Attack=Rage?1.57f:2.03f;
 if(B.Type==25){
  if(Pattern==0){
   // Dash to the committed location. Only the end of the ram opens the shell.
   B.Dash=FMath::Clamp(float(FVector::Dist2D(B.Pos,Aim)/1950.),.12f,.86f);
   B.Attack=B.Dash+2.48f;
   F.Flare(Origin,Hot,201,.26f,2,1.24f);
  }else if(Pattern==1){
   // Twin flanking salvos leave a clear route along the centerline.
   for(int N=-1;N<=1;N+=2){
    for(int I=0;I<(Rage?4:3);I++){
     const FVector Mark=Aim+Right*N*307+Forward*((I-1)*359);
     F.Zone(Mark,210,18,.87f+I*.24f);
    }
   }
   F.Message(TEXT("CROSSCUT    /    STAY IN THE CENTER"),16);
  }else{
   Quake(F,B.Pos,3.18f);
   if(Rage)Quake(F,B.Pos,4.1f);
   F.Message(TEXT("AXLE SLAM    /    JUMP THE WAVE"),16);
  }
 }else{
  if(Pattern==0){
   // Three prongs converge where the warning first appeared. Movement counters it.
   for(int I=0;I<3;I++){
    const FVector Tip=Origin+Right*((I-1)*172)+FVector(0,0,I==1?126:-66);
    const FVector Start=Visible(F,Origin,Tip)?Tip:Origin;
    F.Flare(Start,Arc,145,.35f,2,.8f);
    F.Bolt(Start,Aim,940,15);
    F.Bolt(Start,Aim+Right*(I-1)*328,715,12);
   }
   F.Message(TEXT("CROSS BLAST    /    STRAFE OUT"),16);
  }else if(Pattern==1){
   // One straight safe passage in a rotating crown.
   for(int I=-3;I<=4;I++){
    if(I==Side||I==Side*2)continue;
    F.Zone(Aim+Forward.RotateAngleAxis(I*45.,FVector::UpVector)*560,216,20,1.43f);
   }
   F.Zone(Aim,260,21,1.29f);
   F.Message(TEXT("STORM EYE    /    ESCAPE THROUGH THE GAP"),16);
  }else{
   // Crosswise curtain advances down the announced lane.
   for(int Row=0;Row<(Rage?4:3);Row++){
    const int Hole=(Row==1?0:Side);
    for(int I=-2;I<=2;I++)if(I!=Hole){
     const FVector Spot=Aim+Forward*((Row-1)*365)+Right*(I*348);
     F.Zone(Spot,187,18,1.14f+Row*.53f);
    }
   }
   F.Message(TEXT("THUNDERHEAD    /    CROSS THE OPEN LANE"),16);
  }
 }
}
}

