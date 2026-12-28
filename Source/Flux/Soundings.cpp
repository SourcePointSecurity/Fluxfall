#include "Soundings.h"
#include "Field.h"
#include "Arena.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SurveyRuntime
{
 static void Cue(AField& F,int Sound,float Gain){
  FluxSoundAtGain(F.GetWorld(),Sound,Gain);
 }
}
void FSoundings::Reset()
{
 for(auto& A:Rig)if(A.IsValid())A->Destroy();
 *this=FSoundings{};
}
void FSoundings::Build(AField& F)
{
 if(!F.P||F.Practice||F.Proof.Active||F.P->Wave<Sounding::FirstWave)return;
 Wave=F.P->Wave;
 if(F.P->SurveyLog().Paid)return;
 for(const auto& Point:FluxSurveySites(F.GetWorld())){
  if(Count>=3)break;
  if(Point.ContainsNaN()||Point.SizeSquared2D()<900.*900.)continue;
  bool Duplicate=false;
  for(int I=0;I<Count;I++)if(FVector::DistSquared2D(Site[I],Point)<300.*300.)Duplicate=true;
  if(Duplicate)continue;
  auto* A=F.GetWorld()->SpawnActor<AActor>();
  if(!A)continue;
  const int I=Count++;
  Site[I]=Point;Rig[I]=A;
  auto* Mesh=NewObject<UProceduralMeshComponent>(A);
  A->SetRootComponent(Mesh);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetGenerateOverlapEvents(false);Mesh->SetCanEverAffectNavigation(false);Mesh->SetCastShadow(false);
  Lamp[I]=Carillon::Load(Mesh,TEXT("white_instrument"));
  Mesh->RegisterComponent();
  auto* Scope=NewObject<UProceduralMeshComponent>(A);
  Scope->SetupAttachment(Mesh);
  Scope->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Scope->SetGenerateOverlapEvents(false);Scope->SetCanEverAffectNavigation(false);Scope->SetCastShadow(false);
  Scope->SetRelativeLocation(FVector(0,0,73));
  Lens[I]=Carillon::Load(Scope,TEXT("white_theodolite"));
  Scope->RegisterComponent();Head[I]=Scope;
  A->SetActorLocationAndRotation(Point,FRotator(0,(-Point).Rotation().Yaw,0));
 }
 Guide(F);Swing(F,0);Paint(F);
}
void FSoundings::Swing(AField& F,float Dt)
{
 const auto Log=F.P->SurveyLog();
 for(int I=0;I<Count;++I){
  auto* Rotor=Head[I].Get();
  if(!Rotor||!Rig[I].IsValid())continue;
  const bool Done=Log.Paid||(Log.Mask&Sounding::Bit(I));
  const bool Turning=Hold.Nearby==I&&!Done;
  const FVector To=F.GetActorLocation()-Site[I];
  // Home, scan, and park use the same local pivot on top of the tripod.
  // Track a nearby player in yaw only, avoiding a flip when standing over the sight.
  const double Face=To.SizeSquared2D()>43.*43.?To.Rotation().Yaw-Rig[I]->GetActorRotation().Yaw:Bearing[I];
  const double Scan=FMath::SmoothStep(0.,1.,Hold.Elapsed/Sounding::Duration);
  double Wanted=Done?180.:Turning?Face+165.*Scan:66.*FMath::Sin(F.Age*.79+I*1.74);
  if(!Turning&&!Done&&I==Next&&To.SizeSquared2D()<525.*525.)Wanted=Face;
  const double Prev=Bearing[I];
  Bearing[I]=Dt<=0?FRotator::NormalizeAxis(Wanted):FMath::FixedTurn(Prev,Wanted,double(Dt)*(Turning?484.:Done?280.:145.));
  if(FMath::Abs(FMath::FindDeltaAngleDegrees(Rotor->GetRelativeRotation().Yaw,Bearing[I]))>.07)
   Rotor->SetRelativeRotation(FRotator(0,Bearing[I],0));
 }
}
bool FSoundings::Valid(const AField& F)const
{
 return F.P&&F.Ready&&!F.Practice&&!F.Proof.Active&&Wave>=Sounding::FirstWave&&
        Wave==F.P->Wave&&!F.Clear&&!F.Dead&&F.HP>0&&F.Wait<=0;
}
bool FSoundings::Visible(AField& F,int I)const
{
 return !F.GetWorld()->LineTraceTestByChannel(F.Eye->GetComponentLocation(),Site[I]+FVector(0,0,84),
  ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
void FSoundings::Guide(AField& F)
{
 Next=-1;LineOfSight=false;
 const auto Log=F.P->SurveyLog();
 if(Log.Paid)return;
 double Best=1.e24;
 for(int I=0;I<Count;I++){
  if(!Rig[I].IsValid()||(Log.Mask&Sounding::Bit(I)))continue;
  const double D=FVector::DistSquared(F.GetActorLocation(),Site[I]);
  if(D<Best){Best=D;Next=I;}
 }
}
void FSoundings::Paint(AField& F)
{
 const auto Log=F.P->SurveyLog();
 const int Beat=FMath::RoundToInt(2.f*FMath::Sin(4.f*F.Age));
 for(int I=0;I<Count;I++){
  const bool Visited=(Log.Mask&Sounding::Bit(I))!=0;
  const int S=Log.Paid?0:Visited?1:I==Hold.Nearby?12:Track&&I==Next?8+Beat:4;
  if(Light[I]==S)continue;
  Light[I]=S;
  for(auto* M:{Lamp[I].Get(),Lens[I].Get()})if(M){
   const FLinearColor Ink=S<=1?FLinearColor(.04f,.18f,.12f):S==12?FLinearColor(1,.58f,.15f):FLinearColor(.10f,.84f,1);
   M->SetVectorParameterValue(TEXT("Color"),Ink*(S*.35f));
  }
 }
}
void FSoundings::Tick(AField& F,float Dt)
{
 if(!Valid(F)||F.Menu||!Count||F.P->SurveyLog().Paid)return;
 if(F.Age>=NextLight){
  NextLight=F.Age+.10f;
  Guide(F);
  LineOfSight=Next>=0&&FVector::DistSquared(F.GetActorLocation(),Site[Next])<1400.*1400.&&Visible(F,Next);
  Paint(F);
 }
 int SiteNow=-1;
 const auto Log=F.P->SurveyLog();
 const FVector At=F.GetActorLocation();
 if(!F.Slip.Traveling()&&F.GetCharacterMovement()->IsMovingOnGround()){
  for(int I=0;I<Count;I++){
   if(!Rig[I].IsValid()||(Log.Mask&Sounding::Bit(I)))continue;
   if(FVector::DistSquared2D(At,Site[I])>Sounding::Radius*Sounding::Radius)continue;
   if(At.Z-Site[I].Z<30||At.Z-Site[I].Z>170||!Visible(F,I))continue;
   SiteNow=I;break;
  }
 }
 if(SiteNow>=0&&SiteNow!=Hold.Nearby){
  Next=SiteNow;LineOfSight=true;
  if(F.Age>=NextPing){SurveyRuntime::Cue(F,195,.31f);NextPing=F.Age+2;}
 }
 const bool Scanned=Hold.Sample(SiteNow,Dt);
 Swing(F,Dt);
 if(!Scanned)return;
 Hold={};
 if(!F.P->SurveyScan(Wave,SiteNow,F.Practice||F.Proof.Active))return;
 const int Tier=Sounding::Bits(F.P->SurveyLog().Mask);
 F.SavePending=true;
 Guide(F);Paint(F);
 F.Burst(Site[SiteNow]+FVector(0,0,99),12,true);
 SurveyRuntime::Cue(F,Next<0?197:196,.5f);
 ShowUntil=F.Age+3.8f;
 Receipt=FString::Printf(TEXT("SURVEY  %d/%d    /    MAP  >  LB or Q    Claim"),Tier,Count);
}
bool FSoundings::Redeem(AField& F,const Sounding::FOffer& Offer,bool End)
{
 if(!F.P||F.P->Wave!=Wave||F.Practice||F.Proof.Active||F.Dead||F.HP<=0||F.Clear!=End)return false;
 auto& P=*F.P;
 const float Reload=P.ReloadTime(),Interval=P.IntervalFor(P.Equipped);
 if(!P.SurveyGrant(Offer,F.Practice||F.Proof.Active))return false;
 // A permanent improvement never refills rounds or resets the weapon clock.
 if(F.Reload>0&&Reload>0)F.Reload*=P.ReloadTime()/Reload;
 if(F.Fire>0&&Interval>0)F.Fire*=P.IntervalFor(P.Equipped)/Interval;
 const int K=Offer.Kind;
 if(K==Sounding::Alloy||K==Sounding::Mastery){
  Receipt=FString::Printf(TEXT("SURVEY    /    +%d %s"),Offer.Gain(),K==Sounding::Alloy?TEXT("ALLOY"):TEXT("WEAPON XP"));
 }else Receipt=FString(TEXT("SURVEY    /    "))+P.AffixText(P.Equipped,K==Sounding::Secondary);
 ShowUntil=F.Age+3.1f;
 Confirm=Track=false;Note.Reset();Hold={};Guide(F);Swing(F,0);Paint(F);
 if(!End)F.Store(); // sector victory already performs one combined checkpoint
 SurveyRuntime::Cue(F,198,.46f);
 return true;
}
void FSoundings::Finish(AField& F)
{
 if(!F.P||F.P->Wave!=Wave||F.Practice||F.Proof.Active||!F.Clear||F.Dead)return;
 Receipt.Reset();
 if(!F.P->SurveyLog().Open(Wave))return;
 Redeem(F,F.P->SurveyOffer(Sounding::Alloy),true);
}
bool FSoundings::Input(AField& F,APlayerController& PC,bool Accept,bool Close)
{
 if(!F.Chart||!F.Menu||!Valid(F)||F.TrailHunt.Details||F.Foundry.Panel){Panel=Confirm=false;return false;}
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 const bool Open=Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q);
 auto& P=*F.P;
 const auto Log=P.SurveyLog();
 auto Toggle=[&](){
  if(Next<0||Log.Paid)return;
  Track=!Track;
  if(Track)Guide(F);
  Paint(F);SurveyRuntime::Cue(F,195,.32f);
 };
 if(!Panel){
  if(!Open||Close)return false;
  if(Accept||Tap(EKeys::Gamepad_FaceButton_Top,EKeys::C)||Tap(EKeys::Gamepad_RightShoulder,EKeys::K))return true;
  if(Log.Paid||!Count)return true;
  if(!Log.Mask){Toggle();return true;}
  Panel=true;Confirm=false;Note.Reset();Cursor=Sounding::Mastery;
  for(int I=0;I<4;I++)if(P.SurveyOffer(I).Gain()){Cursor=I;break;}
  return true;
 }
 if(Close||Open||PC.WasInputKeyJustPressed(EKeys::RightMouseButton)){
  if(Confirm){Confirm=false;Note.Reset();return true;}
  Panel=false;Note.Reset();return true;
 }
 if(Log.Paid)return true;
 const int D=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up));
 if(D){Cursor=(Cursor+D+4)%4;Confirm=false;Note.Reset();return true;}
 if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R)){Confirm=false;Note.Reset();Toggle();return true;}
 if(!Accept&&!Tap(EKeys::Enter,EKeys::LeftMouseButton))return true;
 const auto Offer=P.SurveyOffer(Cursor);
 if(!Offer.Gain()){Confirm=false;Note=TEXT("Unavailable. Select another reward.");return true;}
 if(!Confirm){Pending=Offer;Confirm=true;Note.Reset();return true;}
 if(!Redeem(F,Pending,false)){Confirm=false;Note=TEXT("Offer changed. Check it and try again.");}
 return true;
}
