#include "AuroraFire.h"
#include "SurfContact.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "ShotCredit.h"
#include "AudioFX.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"

namespace AuroraBook
{
static bool Live(const AField& F)
{
 return F.P&&F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0&&F.HP>0&&!F.Proof.Console;
}
}

void FAuroraFire::Equip(AField& F)
{
 Cancel();
 Gun=F.P->Equipped;
}

void FAuroraFire::Reload(bool Empty)
{
 ResetAction(!Empty);
 Prior.Reset();
 Flash=0;
}

void FAuroraFire::Sample(AField& F,float Depth)
{
 if(!AuroraBook::Handles(F.P->Gun().Model))return;
 if(!AuroraBook::Live(F)||Gun!=F.P->Equipped||F.Swap>0||F.BlockTrigger||F.PadFeel.BlockRight){Cancel();return;}
 AuroraBook::FAction::Sample(Depth);
}

bool FAuroraFire::Request(AField& F,float Dt)
{
 using namespace AuroraBook;
 if(!Live(F)||F.Swap>0||F.P->Equipped!=Gun){Cancel();return false;}
 if(F.Reload>0||F.Ammo<1)return false;
 const int M=F.P->Gun().Model;
 const bool Previously=Ready;
 Prepare(M,Dt,F.Fire,F.Aim,Gun==Counterflow);
 if(Cue<=0&&Ready&&!Previously&&M!=Tine){
  FluxSoundAtGain(F.GetWorld(),456+3*(M-Fanlight),.36f);
  Cue=.30f;
 }
 return FAction::Request();
}

// Secondary damage is fixed at launch. Trace each leg from the actual impact,
// reacquire by actor after kills and never recursively issue contact credit.
int FAuroraFire::Echo(AField& F,const FSplit& E,int Maximum,float Radius)
{
 using namespace Nightglass::Projectile;
 TWeakObjectPtr<AActor> Used[2];
 int Count=0;
 const int Family=AuroraBook::Family(E.Source);
 if(Family<0)return 0;
 for(int Leg=E.Solar?-1:0;Leg<Maximum&&Leg<2;++Leg){
  if(!AuroraBook::Live(F))break;
  int Best=INDEX_NONE;
  double Cost=double(Radius)*Radius;
  FVector TraceEnd{};
  for(int J=0;J<F.Bots.Num();++J){
   const auto& B=F.Bots[J];
   if(!IsValid(B.Actor)||B.HP<=0||(B.Actor==E.Origin.Get())!=(Leg<0))continue;
   if(Leg==1&&Used[0].Get()==B.Actor)continue;
   const auto Point=Wildhunt::Body(B);
   const double D=FVector::DistSquared(E.Point,Point);
   if(D>Cost||!Reach(F,E.Point,Point))continue;
   Cost=D;Best=J;TraceEnd=Point;
  }
  if(Best==INDEX_NONE){if(Leg<0)continue;break;}
  if(Leg>=0)Used[Leg]=F.Bots[Best].Actor;
  F.TraceLight(E.Point,TraceEnd,Family==4?0:5,1.6f,.136f);
  F.Burst(TraceEnd,3,Family!=4);
  ++Count;++Secondary[Family];
  F.Damage(Best,E.Power,false,E.Source);
 }
 return Count;
}
void FAuroraFire::Tick(AField& F,float Dt)
{
 if(!AuroraBook::Live(F)||Dt<=0)return;
 Cue=FMath::Max(0.f,Cue-Dt);
 Flash=FMath::Max(0.f,Flash-Dt);
 for(int I=Splits.Num()-1;I>=0;--I){
  if((Splits[I].Time-=Dt)>0)continue;
  const auto Pulse=Splits[I];
  Splits.RemoveAtSwap(I);
  Echo(F,Pulse,2,780.f);
 }
}

void FAuroraFire::Shoot(AField& F)
{
 using namespace AuroraBook;
 using namespace Nightglass::Projectile;
 if(!Live(F)||F.P->Equipped!=Gun||F.Ammo<=0||F.Reload>0||F.Swap>0||!FAction::Request())return;
 const auto& G=F.P->Gun();
 const int M=G.Model,Id=Gun,Index=M-Fanlight;
 if(!Handles(M))return;
 const bool Tail=M==Tine&&Pending;
 const bool Pair=M==Tine&&!Tail&&F.Ammo>=2;
 const bool Pellet=M==Tapper;
 const int Z=Zone(Id);
 const int Stage=Z>=0?F.P->DungeonStage(Z):0;
 if(F.Proof.Active){F.Proof.Start(F);F.Proof.Current.Round();}
 F.Prism.Launch(F);
 FFluxShotCredit Credit;
 const auto O=FFluxShotCredit::Capture(F);
 const float Power=F.P->Damage()*(F.Relay>0?1.35f:1.f);
 const float Interval=F.P->IntervalFor(Id)*(F.P->Hero==0&&F.PowerTime>0?F.ActiveCrew.ShotInterval:1.f);
 F.Fire=Delay(M,Interval,Tail,Pair)+FMath::Clamp(F.Fire,-.05f,0.f);
 const int Ammo=--F.Ammo;
 F.Mags.Add(Id,Ammo);
 F.RivetFX.Press(M,Interval);
 ++Fired[Index];
 if(Tail&&First)FluxSoundAtGain(F.GetWorld(),471,.34f);
 static constexpr float Impulse[]={.53f,.78f,.135f,.64f,.265f,.37f};
 const float Kick=Impulse[Index];
 F.Kick=F.Rebound=Kick;F.BankSpeed+=Kick*((Fired[Index]&1)?-16.f:16.f);
 F.LineOps.Recoil(F,Kick*.68f,Pellet?.086f:.045f,Pellet&&Pressure);
 const auto Q=F.GetControlRotation().Quaternion();
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Tip=F.AuroraView.Tip(F);
 const bool Clean=!Tip.ContainsNaN()&&FVector::DistSquared(Eye,Tip)<285.*285.&&Reach(F,Eye,Tip);
 const float Cone=F.P->SpreadFor(Id)*F.Prism.Spread()*(1.f-F.Aim*(Pellet?.5f:.77f));
 bool Any=false,Special=false,Same=false,Air=false;
 const bool Active=Ready;
 for(int I=0;I<(Pellet?8:1)&&Live(F);++I){
  FVector Ray=Q.GetAxisX();
  if(Pellet&&I>0)Ray=Ray.RotateAngleAxis(Cone*.65,Q.GetAxisY().RotateAngleAxis((I-1)*360./7.,Q.GetAxisX()));
  const float Size=FMath::DegreesToRadians(Cone*(Pellet?.12f:1.f));
  Ray=F.Proof.Active?F.Proof.Spread.VRandCone(Ray,Size):FMath::VRandCone(Ray,Size);
  const auto C=Query(F,Eye,Eye+Ray*Span(M),0.);
  const auto TraceEnd=Eye+Ray*C.Travel;
  if(I%2==0)F.TraceLight(Clean&&Reach(F,Tip,TraceEnd)?Tip:Eye,TraceEnd,M==Stoker?0:M==Longspur?1:5,
                         M==Stoker?3.f:Active?2.f:1.1f,M==Stoker?.096f:.072f);
  if(C.Kind!=EKind::Enemy){
   if(C.Kind==EKind::Panel)F.PanelImpact(TraceEnd,Power);
   else if(C.Kind==EKind::Supply)F.Trigger(C.Index,Id);
   else if(C.Kind==EKind::Surface&&!C.Inside&&
           !Breakshore::Spray(F,TraceEnd,C.Normal)&&I<=1)F.Burst(TraceEnd,2,M==Stoker);
   continue;
  }
  if(!F.Bots.IsValidIndex(C.Index))continue;
  auto& B=F.Bots[C.Index];
  if(B.HP<=0||!IsValid(B.Actor)||C.Slot<0||C.Slot>=Wildhunt::SampleCount(B))continue;
  const TWeakObjectPtr<AActor> Target=B.Actor;
  const FVector Point=Wildhunt::Sample(B,C.Slot).Center;
  Same=Target==Prior;Air=B.Flying();
  const bool TechHit=Contact(M,Same,Air,Tail);
  Credit.Incoming=Ray;Credit.BodySlot=C.Slot;
  const float Mult=Credit.Multiplier(F,B,Id,C.Critical,F.Aim,float(C.Travel),Ammo,O.S,&O,TechHit);
  if(Mult<=0)continue;
  const bool Chain=!Any&&O.Chain&&++F.Arc%4==0;
  if(!Any){
   ++Landed[Index];
   if(F.Proof.Active)F.Proof.Current.Contact(C.Critical);
   if(TechHit){++Tech[Index];Special=true;Flash=.28f;F.Lantern.Technique(F,Id,Point);}
  }
  Any=true;Prior=Target;
  const FVector ChainFrom=Chain?FluxWeakspot::ChainOrigin(B,Point):Point;
  F.Damage(C.Index,Power*Mult*(TechHit?Boost(M):1.f),C.Critical,Id);
  if(Chain)FFluxShotCredit::Chain(F,ChainFrom,Id,Power,O.RelicGrade);
  if(M==Fanlight){
   if(TechHit)Splits.Add(FSplit{Target,Point,Id,Power*.35f,.20f,false});
   if(Stage&&C.Critical){
    Splits.Add(FSplit{Target,Point,Id,Power*.35f,.39f,Stage==2});
    ++Perks[0];FluxSoundAtGain(F.GetWorld(),472,.68f);
   }
  }else if(TechHit&&M==Stoker){
   Echo(F,{Target,Point,Id,Power*.62f},2,440.f);
   if(Stage){
    ++Perks[1];FluxSoundAtGain(F.GetWorld(),473,.56f);
    if(Stage==2&&Gun==Id)F.Magic.Mana+=FMath::Clamp(F.Magic.MaxMana-F.Magic.Mana,0.f,8.f);
   }
  }else if(TechHit&&M==Tine){
   Echo(F,{Target,Point,Id,Power*.47f},1,690.f);
  }else if(TechHit&&M==Cicada&&Stage){
   const int Flak=Echo(F,{Target,Point,Id,Power*.38f},2,480.f);
   if(Flak){
    ++Perks[2];FluxSoundAtGain(F.GetWorld(),474,.56f);
    if(Stage==2&&Gun==Id){
     const float Max=F.P->MaxHP();
     F.Shield+=FMath::Clamp(Max*.25f-F.Shield,0.f,Max*.04f);
    }
   }
  }
 }
 if(!Any)Prior.Reset();
 F.AuroraView.Shot(F,Kick,Special||Active,Clean);
 F.BenchFX.Report(F,454+3*Index+int(Special||Active));
 if(M==Stoker&&Heat<.62f&&Heat+.084f>=.62f&&!Pulses)FluxSoundAtGain(F.GetWorld(),462,.5f);
 Finish(M,Interval,Any,Special,Pair,Same,Air);
}

void FAuroraFire::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 using namespace AuroraBook;
 if(!HUD||!Canvas||!Live(F)||F.Reload>0||F.Swap>0||F.P->Equipped!=Gun)return;
 const int M=F.P->Gun().Model;
 if(!Handles(M))return;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
 const FLinearColor Dim(.065f,.12f,.2f),Honey(1.f,.60f,.17f),Frost(.41f,1.f,.93f),Ivory(.95f,.96f,1.f);
 auto Box=[&](float A,float B,float W,float H,FLinearColor Tint){HUD->DrawRect(Tint,X+A*U,Y+B*U,W*U,H*U);};
 Box(-76,46,152,27,FLinearColor(.004f,.01f,.027f,.9f));
 Box(-69,49,138,3,Dim);
 float Fill=Charge;
 const TCHAR* Label=TEXT("");
 if(M==Stoker){
  Fill=Heat;
  Label=Pulses>1?TEXT("SURGE   x2"):Pulses?TEXT("SURGE READY"):Amber(Heat)?(Held?TEXT("RELEASE NOW"):TEXT("FIRE TO BUILD")):
   Heat>.92f?TEXT("LET COOL"):TEXT("BUILD HEAT");
 }else if(M==Fanlight)Label=Flash>0?TEXT("SPLIT"):Ready?TEXT("NOCKED"):TEXT("AIM TO DRAW");
 else if(M==Longspur)Label=Flash>0?TEXT("RETURN HIT"):Ready?TEXT("LEVER READY"):Levering?TEXT("HOLD AIM"):TEXT("HIT THEN AIM");
 else if(M==Tapper)Label=Ready?TEXT("PRESSURIZED"):Flash>0?TEXT("PUMP HIT"):Recovery>0&&F.Fire>0?TEXT("TAP AGAIN"):TEXT("FIRE TO PUMP");
 else if(M==Cicada){Label=Flash>0?TEXT("TRACK LOCK"):TEXT("TRACK   /   4 HITS");Fill=float(Notes)*.25f;}
 else Label=Flash>0?TEXT("FORK"):Pending?TEXT("FOLLOW"):F.Ammo<2?TEXT("SINGLE"):TEXT("LAND PAIR");
 if(Fill>0)Box(-69,49,138*Clamp(Fill),3,Ready||Flash>0?Frost:Ivory);
 if(M==Stoker)Box(-69+138*.62f,48,138*.30f,5,Honey);
 if(M==Cicada)for(int I=1;I<4;++I)Box(-69+I*34.5f,48,2,5,Dim);
 FluxText(Canvas,Label,X,Y+55*U,13.f*U,Ready||Flash>0?Frost:M==Stoker&&Amber(Heat)?Honey:Ivory,true);
}
