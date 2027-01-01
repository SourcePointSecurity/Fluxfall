#include "VectorFire.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "AudioFX.h"
#include "ShotCredit.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

namespace VectorFlight {
 constexpr float FullTime=.65f;
 constexpr double DiscRadius=8., BoltRadius=1.75;
 constexpr double Budget=12000.;
 constexpr double ReleaseSpeed=11100.,DiscSpeed=5450.;
 static bool Reflect(const FVector& V,const FVector& N,FVector& Out){
  const double Hit=V|N;
  if(Hit>=-.02*V.Size()||N.SizeSquared()<.99)return false;
  Out=(V-N*(2.*Hit))*.91;
  return true;
 }
 static bool Sweep(AField& F,FVector Start,FVector Finish,double Radius,FHitResult& Result){
  return F.GetWorld()->SweepSingleByChannel(Result,Start,Finish,FQuat::Identity,ECC_Visibility,
   FCollisionShape::MakeSphere(float(Radius)),FCollisionQueryParams(NAME_None,false,&F));
 }
 // Entry distance on a continuous ray, including targets already inside the sweep.
 // Use square distances before sqrt to reject the vast majority of misses.
 static bool First(FVector A,FVector N,FVector Center,double Radius,double& Nearest){
  const FVector D=Center-A;
  const double Mid=D|N;
  if(Mid+Radius<0 || Mid-Radius>=Nearest)return false;
  const double H=Radius*Radius-(D.SizeSquared()-Mid*Mid);
  if(H<0)return false;
  const double Cap=FMath::Sqrt(H);
  if(Mid+Cap<0||Mid-Cap>=Nearest)return false;
  Nearest=FMath::Max(0.,Mid-Cap);return true;
 }
 static bool Visible(AField& F,FVector Here,FVector There){
  return !F.GetWorld()->LineTraceTestByChannel(Here,There,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
}
void FFluxVectorFire::Cancel(){
 Charging=false;Charge=0;
 if(auto* Audio=Rotor.Get())Audio->Stop();
 Rotor.Reset();
}
void FFluxVectorFire::Equip(AField& F){
 Cancel();Cycle=0;Draw=1;Pump=0;Roll=0;Preview=0;
 Feedback=LastCharge=0;Cue.Reset();
}
void FFluxVectorFire::Reset(AField& F){
 Equip(F);
 for(auto& R:Rounds)if(auto* M=R.Part.Get())M->DestroyComponent();
 for(auto& R:Spare)if(auto* M=R.Part.Get())M->DestroyComponent();
 Spare.Reset();Rounds.Reset();PinReady=false;PageHeld=0;PageDelay=0;
}
bool FFluxVectorFire::Pin(AField& F,float X,float Y,bool KeyPin,bool Up,bool Down,int32& Delta,float Dt){
 // A rightward flick can only toggle once, even after changing pages.
 if(FMath::Abs(X)<.29f&&FMath::Abs(Y)<.29f)PinReady=true;
 const bool Toggle=PinReady&&X>.76f&&FMath::Abs(Y)<.3f;
 if(FMath::Abs(X)>.57f||FMath::Abs(Y)>.57f)PinReady=false;
 const int32 Turn=Y>.60f?-1:Y<-.60f?1:0;
 if(Up!=Down)Delta=Up?-9:9;
 else if(Turn&&(!PageHeld||Turn!=PageHeld||(PageDelay-=Dt)<=0)){
  Delta=9*Turn;PageDelay=PageHeld==Turn?.16f:.36f;
 }
 PageHeld=Turn;
 return (KeyPin||Toggle)&&!Delta&&F.P->Owned.IsValidIndex(F.Cursor)&&F.P->Forge(F.P->Owned[F.Cursor],15);
}

bool FFluxVectorFire::Request(AField& F,bool Trigger,float Dt){
 if(F.P->Gun().Model!=28)return Trigger;
 if(F.Menu||F.Reload>0||!F.Ammo||F.Swap>0||F.Fire>0||F.HP<=0||F.Wait>0){
  if(Charging)Cancel();
  return false;
 }
 if(!Trigger&&!Charging)return false;
 if(!Charging){
  Charging=true;Charge=0;Rotor=FluxSound(F.GetWorld(),42);
 }
 if(Trigger)Charge=FMath::Min(1.f,Charge+Dt/VectorFlight::FullTime);
 if(!Trigger||Charge>=.9999f){
  LastCharge=Charge>.9999f?1.f:Charge;
  Cancel();
  // Charge duration has already elapsed. Full discharges still pay their shot interval.
  F.Fire=0;
  return true;
 }
 return false;
}
void FFluxVectorFire::Pose(AField& F,float ReloadT,float Dt){
 const int Model=F.P->Gun().Model;
 if(Model<26||Model>29)return;
 const float U=Cycle>0?1.f-Cycle/Duration:1.f;
 const float Restock=FMath::SmoothStep(.54f,.91f,ReloadT);
 Draw=ReloadT>0?Restock:!F.Ammo?0.f:Cycle>0?FMath::SmoothStep(.14f,.93f,U):1.f;
 Pump=FMath::Sin(PI*FMath::Clamp((U-.08f)/.8f,0.f,1.f));
 Roll=FMath::Fmod(Roll+Dt*((Model==29?415.f:118.f)+Charge*1750.f+F.Kick*1330.f),360.f);
 Cycle=FMath::Max(0.f,Cycle-Dt);Feedback-=Dt;
 if(Charging&&Charge>.03f&&Preview<=0){
  const FVector Tip=F.Outlands.FlashSocket(F,F.Weapon->GetComponentTransform().TransformPosition(FVector(60,0,2.5)));
  F.Flare(Tip,FLinearColor(.38f,1.28f,2.6f),7+Charge*12,.051f,2,1.f);
  if(Charge>.33f)F.LineOps.Feedback(F,.11f+.15f*Charge,.058f);
  Preview=.062f;
 }
 if(Model==29)Forecast(F,Dt);
 else Preview-=Dt;
}
float FFluxVectorFire::Instant(AField& F){
 if(F.P->Gun().Model==27)return F.Aim>=.7f?1.2f:1.f;
 if(F.P->Gun().Model!=28)return 1.f;
 // Very short pulls fire ordinary rounds. Deliberate holds lean into the full strike.
 const float V=FMath::Clamp((LastCharge-.12f)/.88f,0.f,1.f);
 return 1.f+1.80f*V*V;
}
void FFluxVectorFire::Report(AField& F,FVector Muzzle,float Interval){
 const int32 Type=F.P->Gun().Model;
 ++Launched[Type-26];Cycle=Duration=FMath::Max(Interval,.045f);
 if(Type==27){F.GunFX(Muzzle,F.GetControlRotation().Vector(),Type);return;}
 const bool Coil=Type==28;
 const bool Disc=Type==29;
 const float Force=Coil?.4f+1.3f*LastCharge:Disc?.57f:.62f;
 F.Rebound=Force;F.BankSpeed+=Force*27.f;
 const FLinearColor Color=Coil?FLinearColor(.27f,.72f,2.73f):Disc?FLinearColor(1.9f,.4f,1.65f):FLinearColor(.27f,1.49f,.83f);
 F.Flare(Muzzle,Color,Coil?22+28*LastCharge:15,.073f,2,1.37f);
 F.FlashLight->SetLightColor(Color);F.FlashLight->SetWorldLocation(Muzzle);
 F.Energy=.055f*Force;F.FlashLight->SetIntensity(F.Energy*27200*FluxOutput::Lamp(F.OutputCab.Applied.Flash));
 if(Coil&&LastCharge==1)F.LineOps.Feedback(F,.86f,.13f,true);
 const FVector Axis=F.GetControlRotation().Vector();
 for(int N=0;N<(Coil?12:5);N++){
  const FVector D=F.Eye->GetRightVector().RotateAngleAxis(N*(Coil?30:72),Axis);
  F.Particle(Muzzle+D*3,D*175+Axis*495,FVector(16,1.15,1.15),.10f,Coil||!Disc);
 }
}
void FFluxVectorFire::Success(int Type){
 if(Type<26||Type>29)return;
 static const TCHAR* Labels[]={TEXT("PIERCE"),TEXT("CHOKE"),TEXT("FULL CHARGE"),TEXT("BANK SHOT")};
 ++Tricks[Type-26];Cue=Labels[Type-26];Feedback=.62f;
}

void FFluxVectorFire::Forecast(AField& F,float Dt){
 if((Preview-=Dt)>0||F.Aim<.74f||F.Reload>0||F.Swap>0||!F.Ammo)return;
 Preview=.068f;
 FHitResult First,Second;
 const FVector Start=F.Eye->GetComponentLocation(),Dir=F.GetControlRotation().Vector();
 if(!VectorFlight::Sweep(F,Start,Start+Dir*4550.,VectorFlight::DiscRadius,First)||First.bStartPenetrating)return;
 FVector Reflected;
 if(!VectorFlight::Reflect(Dir,First.ImpactNormal,Reflected))return;
 const FVector Here=First.Location+First.ImpactNormal*1.4;
 const FVector Echo=Here+Reflected.GetSafeNormal()*985.;
 const FVector Finish=VectorFlight::Sweep(F,Here,Echo,VectorFlight::DiscRadius,Second)?Second.Location:Echo;
 if(FVector::DistSquared(Here,Finish)<144)return;
 // Dashes indicate the planned reflection. Projection is deliberately limited to visible surfaces.
 for(int I=0;I<7;I++){
  FVector A=FMath::Lerp(Here,Finish,double(I)/7.);
  if(!VectorFlight::Visible(F,Start,A))break;
  F.TraceLight(A,FMath::Lerp(Here,Finish,(double(I)+.53)/7.),3,2,.082f);
 }
 F.Flare(Here,FLinearColor(1.45f,.22f,1.35f),12,.082f,2,.58f);
}
void FFluxVectorFire::Launch(AField& F,FVector Origin,FVector Dir,FVector Muzzle){
 const bool Disc=F.P->Gun().Model==29;
 FRound R;
 R.Disc=Disc;R.At=Origin;R.Offset=Muzzle-Origin;
 R.V=Dir*(Disc?VectorFlight::DiscSpeed:VectorFlight::ReleaseSpeed);
 R.Id=F.P->Equipped;R.Ammo=F.Ammo;R.Aim=F.Aim;
 R.Shot=FFluxShotCredit::Capture(F);
 R.Power=F.P->Damage()*(F.Relay>0?1.35f:1.f);
 const int32 Idx=Spare.IndexOfByPredicate([&](const FShell& S){return S.Disc==Disc&&S.Part.IsValid();});
 if(Idx!=INDEX_NONE){R.Part=Spare[Idx].Part;Spare.RemoveAtSwap(Idx);}
 else if(Rounds.Num()+Spare.Num()<44){
  auto* M=NewObject<UProceduralMeshComponent>(&F);
  M->SetCanEverAffectNavigation(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetCastShadow(false);M->SetWorldLocation(Muzzle);FluxLoadMesh(M,Disc?TEXT("skipper_disc"):TEXT("recurve_bolt"));
  M->RegisterComponent();R.Part=M;
 }
 if(auto* M=R.Part.Get()){M->SetWorldLocationAndRotation(Muzzle,Dir.Rotation());M->SetVisibility(true);}
 Rounds.Add(MoveTemp(R));
}
void FFluxVectorFire::Release(FRound& R){
 if(auto* M=R.Part.Get()){
  M->SetVisibility(false);Spare.Add(FShell{R.Disc,M});
 }
 R.Part.Reset();
}
bool FFluxVectorFire::Advance(AField& F,FRound& R,float Dt){
 using namespace VectorFlight;
 const double Radius=R.Disc?DiscRadius:BoltRadius;
 const FVector Acceleration=R.Disc?FVector::ZeroVector:FVector(0,0,-570);
 const FVector Old=R.At;
 const FVector PreviousVisual=Old+R.Offset*FMath::Clamp(1.-double(R.Flight)/.058,0.,1.);
 float Remain=Dt;
 // Sweep whole segments. Cut on contact and spend the unused time in the new direction.
 for(int I=0;Remain>.0000001f&&I<10;I++){
  const double Step=FMath::Min(double(Remain),1./90.);
  const FVector Segment=(R.V+Acceleration*(Step*.5))*Step;
  const double Length=Segment.Size();
  if(Length<.00001)return false;
  const FVector N=Segment/Length;
  FHitResult Wall;
  const bool Obstructed=Sweep(F,R.At,R.At+Segment,Radius,Wall);
  double Nearest=Obstructed?Wall.Distance:Length+.00001;
  bool Critical=false;int BodySlot=-1;
  int32 Victim=INDEX_NONE,Container=INDEX_NONE;
  for(int K=0;K<F.Bots.Num();++K){
   auto& Bot=F.Bots[K];
   if(R.Past[0].Get()==Bot.Actor||R.Past[1].Get()==Bot.Actor)continue;
   if(FVector::DistSquared(Bot.At(100),R.At)>FMath::Square(Length+(Bot.Bloom?625.:Bot.Chimes?540.:310.)*Bot.Scale))continue;
   if(Bot.Maneuver.Custom()){
    const auto Tap=FluxWeakspot::Trace(F,Bot,R.At,N,Nearest,Radius);
    if(Tap.Slot>=0){Nearest=Tap.Travel;Victim=K;Critical=Tap.Critical;BodySlot=Tap.Slot;}
    continue;
   }
   for(int L=Wildhunt::SampleCount(Bot)-1;L>=0;--L){
    const auto Sample=Wildhunt::Sample(Bot,L);
    const FVector Center=Sample.Center;
    double Limit=Nearest;
    if(First(R.At,N,Center,Radius+Sample.Radius,Limit)&&
       Visible(F,R.At+N*Limit,Center)){
     Nearest=Limit;Victim=K;Critical=Sample.Critical;BodySlot=L;
    }
   }
  }
  for(int K=0;K<F.Supplies.Num();K++){
   const auto& C=F.Supplies[K];
   if(C.Type>=3)continue;
   const FVector Mid=C.Pos+FVector(0,0,C.Height());
   if(FVector::DistSquared(Mid,R.At)>FMath::Square(Length+240.))continue;
   for(int L=-1;L<=1;++L){
    const FVector P=Mid+FVector(0,0,L*FMath::Max(0.,double(C.Height())-42.));
    if(First(R.At,N,P,Radius+42.,Nearest)){Container=K;Victim=INDEX_NONE;}
   }
  }
  if(const float Barrier=F.Squad.PanelHit(R.At,N,float(Nearest),Radius);Barrier>=0){
   R.At+=N*Barrier;
   const float Strength=R.Disc?(R.Banked?1.4f:1.f):R.Hits==0?1.f:R.Hits==1?.8f:.64f;
   F.PanelImpact(R.At,R.Power*Strength);
   return false;
  }
  const float Elapsed=float(Step*FMath::Clamp(Nearest/Length,0.,1.));
  const FVector Start=R.At;
  R.At+=N*FMath::Min(Length,Nearest);R.V+=Acceleration*Elapsed;
  R.Flight+=Elapsed;Remain-=Elapsed;R.Range+=float(FVector::Dist(Start,R.At));
  if(Container>=0){
   ++Crates;F.Trigger(Container,R.Id);return false;
  }
  if(Victim>=0){
   auto& Bot=F.Bots[Victim];
   if(!Bot.Maneuver.Custom()&&Bot.Core&&Bot.Sight.Tier==INDEX_NONE){
    const FVector Rel=Bot.Core->GetComponentLocation()-Start;
    if((Rel-N*(Rel|N)).Size()<(Bot.Boss()?18:12)*Bot.Scale)Critical=true;
   }
   const bool Special=R.Disc?R.Banked:R.Hits>0;
   const int Type=R.Disc?29:26;
   const float Scale=R.Disc?(R.Banked?1.4f:1.f):R.Hits==0?1.f:R.Hits==1?.8f:.64f;
   FFluxShotCredit Credit;static_cast<FFluxShotMarks&>(Credit)=R.Used;
   Credit.BodySlot=BodySlot;Credit.Incoming=R.V;
   const float Mult=Credit.Multiplier(F,Bot,R.Id,Critical,R.Aim,R.Range,R.Ammo,R.Shot.S,&R.Shot,Special);
   R.Used=Credit;
   if(F.Proof.Active&&!R.Hits)F.Proof.Current.Contact(Critical);
   ++Hits[Type-26];R.Past[R.Hits++]=Bot.Actor;
   if(Special)Success(Type);
   const FVector Center=FluxWeakspot::Center(Bot,120);
   const bool Chain=R.Shot.Chain&&++F.Arc%4==0;
   F.TraceLight(R.At-N*24,R.At+N*12,R.Disc?3:4,4,.092f);
   F.Burst(R.At,R.Disc?11:6,true);
   F.Damage(Victim,R.Power*Mult*Scale,Critical,R.Id);
   if(Chain)FFluxShotCredit::Chain(F,Center,R.Id,R.Power,R.Shot.RelicGrade);
   if(R.Disc||R.Hits>=3)return false;
   // The pierced actor is ignored in all later sweeps, including removal by swap.
   continue;
  }
  if(Obstructed){
   ++Walls;
   FVector Out;
   if(!R.Disc||R.Banked||Wall.bStartPenetrating||!Reflect(R.V,Wall.ImpactNormal,Out)){
    if(!Wall.bStartPenetrating)F.ImpactFX(Wall.ImpactPoint,Wall.ImpactNormal,R.Disc?29:26);
    return false;
   }
   ++Banks;R.Banked=true;R.V=Out;
   F.TraceLight(PreviousVisual,R.At,3,3.2f,.12f);
   R.At=Wall.Location+Wall.ImpactNormal*1.4;
   R.Offset=FVector::ZeroVector;
   F.Flare(Wall.ImpactPoint,FLinearColor(2.2f,.27f,1.3f),111,.15f,2,1.5f);
   F.Burst(Wall.ImpactPoint,12,true);
   FluxSound(F.GetWorld(),43);
  }
 }
 if(R.Range>=Budget||R.Flight>=2.6f)return false;
 const FVector Place=R.At+R.Offset*FMath::Clamp(1.-double(R.Flight)/.058,0.,1.);
 if(auto* M=R.Part.Get()){
  const FQuat Alignment=R.V.Rotation().Quaternion();
  const FQuat Twirl(R.Disc?FVector::UpVector:FVector::ForwardVector,R.Flight*(R.Disc?58:10));
  M->SetWorldLocationAndRotation(Place,Alignment*Twirl);
 }
 if((R.Trail-=Dt)<=0){
  R.Trail=.014f;
  const FVector Tail=Place-R.V.GetSafeNormal()*FMath::Min(R.Range,R.Disc?105.f:145.f);
  F.TraceLight(Tail,Place,R.Disc?R.Banked?1:3:4,R.Disc?3.f:1.85f,.064f);
 }
 return true;
}
void FFluxVectorFire::Tick(AField& F,float Dt){
 for(int I=Rounds.Num()-1;I>=0;I--)if(!Advance(F,Rounds[I],Dt)){
  Release(Rounds[I]);Rounds.RemoveAtSwap(I);
 }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxVectorRay,"Flux.Vector.Ballistics",EAutomationTestFlags::ClientContext|EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FFluxVectorRay::RunTest(const FString& Parameters){
 using namespace VectorFlight;
 const FVector X=FVector::ForwardVector;
 for(int I=1;I<=64;I++){
  double D=I*100;
  TestTrue(TEXT("inclusive hit"),First(FVector::ZeroVector,X,FVector(D,0,0),5,D)&&FMath::Abs(D-(I*100-5))<.001);
  TestFalse(TEXT("no further hit"),First(FVector::ZeroVector,X,FVector(D+10,0,0),5,D));
  TestFalse(TEXT("behind"),First(FVector::ZeroVector,X,FVector(-17,0,0),5,D));
  TestFalse(TEXT("off ray"),First(FVector::ZeroVector,X,FVector(15,10,0),5,D));
  FVector Bounced;
  const FVector N=FVector(0,-1,0),V=FVector(I,1,0).GetSafeNormal();
  if(I<40)TestTrue(TEXT("bank at flat wall"),Reflect(V,N,Bounced)&&Bounced.Y<0&&FMath::Abs(Bounced.Size()-.91)<.00001);
 }
 return true;
}
#endif

