#include "AfterstormFire.h"
#include "Field.h"
#include "ShotCredit.h"
#include "ShotSweep.h"
#include "AudioFX.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"

namespace AfterstormFrame
{
static bool Live(const AField& F,int32 Item)
{
 return F.P&&Gun(Item)&&F.P->Equipped==Item&&F.P->Gun().Model==ModelFor(Item)&&F.Ready&&
        !F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0&&F.HP>0&&!F.Proof.Console;
}

// Freeze a maximum of three contacts before applying damage. Keep the entry
// ray authoritative across kills, panel breaks, actor swaps and loot effects.
struct FLine
{
 struct FTarget
 {
  TWeakObjectPtr<AActor> Actor;
  int32 Slot=INDEX_NONE;
  double Distance=0;
  bool Critical=false;
 };
 FTarget Hit[3];
 int32 Count=0;
 Nightglass::Projectile::FContact Stop;
 FVector End=FVector::ZeroVector;
 void Cast(AField& F,const FVector& Eye,const FVector& Ray,float Span,int32 MaxHits)
 {
  using namespace Nightglass::Projectile;
  const auto Far=Eye+Ray*Span;
  End=Eye;
  for(int I=0;I<MaxHits&&I<3;++I)
  {
   const AActor* Ignore=Count?Hit[Count-1].Actor.Get():nullptr;
   Stop=QueryIgnoring(F,End,Far,0.,Ignore);
   End+=Ray*Stop.Travel;
   if(Stop.Kind!=EKind::Enemy||!F.Bots.IsValidIndex(Stop.Index))break;
   const auto& B=F.Bots[Stop.Index];
   if(!IsValid(B.Actor)||B.HP<=0||Stop.Slot<0||Stop.Slot>=Wildhunt::SampleCount(B))break;
   for(int J=0;J<Count;++J)if(Hit[J].Actor.Get()==B.Actor)return;
   auto& Target=Hit[Count++];
   Target.Actor=B.Actor;
   Target.Slot=Stop.Slot;
   Target.Distance=FVector::Distance(Eye,End);
   Target.Critical=Stop.Critical;
  }
 }
};
}

void FAfterstormFire::Equip(AField& F)
{
 Reset();
 if(F.P&&AfterstormBook::Handles(F.P->Gun().Model))Gun=F.P->Equipped;
}
void FAfterstormFire::Sample(AField& F,float Depth)
{
 if(!AfterstormBook::Gun(Gun))return;
 if(!AfterstormFrame::Live(F,Gun)||F.BlockTrigger||F.PadFeel.BlockRight||F.Swap>0){Cancel();return;}
 Cycle.Sample(Depth);
}
bool FAfterstormFire::Request(AField& F,float Dt)
{
 using namespace AfterstormFrame;
 if(!Live(F,Gun)||F.Swap>0){Cancel();return false;}
 Flash=FMath::Max(0.f,Flash-Dt);
 Clock=FMath::Max(0.f,Clock-Dt);
 if(F.Reload>0||F.Ammo<=0)return false;
 // Resolve lateral travel in the view plane. Looking around in place or
 // pushing the stick into a wall does not wind the flywheel.
 const float Speed=float(F.GetVelocity()|F.GetControlRotation().Quaternion().GetAxisY());
 const int Model=ModelFor(Gun);
 const bool Cue=Cycle.Advance(Gun,Dt,F.Aim,Speed,F.Ammo,F.P->Magazine());
 if(Cue&&Clock<=0.f)
 {
  FluxSoundAtGain(F.GetWorld(),AfterstormFrame::Audio(Model,2),.32f);
  Clock=.42f;
 }
 return Cycle.Held;
}
void FAfterstormFire::Reload(AField& F)
{
 if(!AfterstormFrame::Live(F,Gun))return;
 Cycle.Reload();
 FluxSoundAtGain(F.GetWorld(),AfterstormFrame::Audio(AfterstormBook::ModelFor(Gun),1),.81f);
}
void FAfterstormFire::Shoot(AField& F)
{
 using namespace AfterstormFrame;
 using namespace Nightglass::Projectile;
 if(!Live(F,Gun)||!Cycle.Held||F.Reload>0||F.Swap>0||F.Ammo<=0||F.Fire>0)return;
 const int Id=Gun,M=ModelFor(Id);
 const auto V=Cycle.Plan(Id,F.Aim,F.Ammo,F.P->Magazine());
 if(F.Proof.Active){F.Proof.Start(F);F.Proof.Current.Round();}
 F.Prism.Launch(F);
 FFluxShotCredit Credit;
 const auto Offensive=FFluxShotCredit::Capture(F);
 const float Power=F.P->Damage()*(F.Relay>0?1.35f:1.f)*V.Damage;
 const float BaseDelay=F.P->IntervalFor(Id)*(F.P->Hero==0&&F.PowerTime>0?F.ActiveCrew.ShotInterval:1.f);
 const float Delay=FMath::Max(.011f,BaseDelay*V.Delay);
 F.Fire=Delay;
 const int Left=--F.Ammo;
 F.Mags.Add(Id,Left);
 Cycle.Consume(Id);
 F.RivetFX.Press(M,Delay);
 Phase=(Phase+1)%6;
 F.Kick=F.Rebound=V.Impulse;
 F.BankSpeed+=V.Impulse*((Phase&1)?-14.f:14.f);
 F.LineOps.Feedback(F,V.Impulse*.68f,M==Palisade?.081f:.045f,M==Palisade&&V.Boost);
 #if !UE_BUILD_SHIPPING
 ++Shots;
 #endif
 const auto Q=F.GetControlRotation().Quaternion();
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Tip=F.AfterstormView.Tip(F);
 const bool Muzzle=F.AfterstormView.Active()&&!Tip.ContainsNaN()&&FVector::DistSquared(Eye,Tip)<285.*285.&&Reach(F,Eye,Tip);
 const float Spread=FMath::Max(0.f,F.P->SpreadFor(Id)*F.Prism.Spread());
 bool Connected=false,Special=false;
 for(int J=0;J<V.Rays&&Live(F,Id);++J)
 {
  const FPattern Pellet=Pattern(Id,V,J);
  const auto Aim=Q.GetAxisX()+Q.GetAxisY()*FMath::Tan(FMath::DegreesToRadians(Pellet.Right*Spread))
                         +Q.GetAxisZ()*FMath::Tan(FMath::DegreesToRadians(Pellet.Up*Spread));
  const float Size=FMath::DegreesToRadians(Pellet.Noise*Spread);
  const auto Dir=Aim.GetSafeNormal();
  const auto Ray=Size<=0?Dir:F.Proof.Active?F.Proof.Spread.VRandCone(Dir,Size):FMath::VRandCone(Dir,Size);
  FLine Line;
  Line.Cast(F,Eye,Ray,Range(M),V.Passes);
  if(J==0||J==5||J==6)
   F.TraceLight(Muzzle&&Reach(F,Tip,Line.End)?Tip:Eye,Line.End,M==Crosstie?5:V.Boost?0:1,
                M==Crosstie?2.35f:J==0?1.34f:.69f,M==Crosstie?.117f:.064f);
  if(!Line.Count)
  {
   if(Line.Stop.Kind==EKind::Panel)F.PanelImpact(Line.End,Power);
   else if(Line.Stop.Kind==EKind::Supply)F.Trigger(Line.Stop.Index,Id);
   else if(Line.Stop.Kind==EKind::Surface&&J<2)F.Burst(Line.End,2,false);
   continue;
  }
  for(int I=0;I<Line.Count&&Live(F,Id);++I)
  {
   const auto& H=Line.Hit[I];
   const int Index=Find(F,H.Actor.Get());
   if(!F.Bots.IsValidIndex(Index))continue;
   auto& B=F.Bots[Index];
   if(H.Slot<0||H.Slot>=Wildhunt::SampleCount(B))continue;
   const FVector Site=Wildhunt::Sample(B,H.Slot).Center;
   const bool Trait=V.Boost||(M==Crosstie&&(I>0||(F.Aim>=.87f&&H.Critical)))||
                    (M==Palisade&&((Cycle.Orientation==1&&F.Aim>.89f&&J==0)||(Cycle.Orientation==-1&&J>=5)));
   Credit.Incoming=Ray;Credit.BodySlot=H.Slot;
   const float Mult=Credit.Multiplier(F,B,Id,H.Critical,F.Aim,float(H.Distance),Left,Offensive.S,&Offensive,Trait);
   if(Mult<=0)continue;
   const bool Chain=!Connected&&Offensive.Chain&&++F.Arc%4==0;
   if(!Connected&&F.Proof.Active)F.Proof.Current.Contact(H.Critical);
   if(Trait&&!Special)
   {
    Special=true;Flash=.28f;
    F.Lantern.Technique(F,Id,Site);
   }
   Connected=true;
   #if !UE_BUILD_SHIPPING
   ++Contacts;if(I>0)++Passes;
   #endif
   F.Damage(Index,Power*Mult*Falloff(Tune(Id),I),H.Critical,Id);
   if(Chain)FFluxShotCredit::Chain(F,Site,Id,Power,Offensive.RelicGrade);
  }
 }
 #if !UE_BUILD_SHIPPING
 if(Special)++Tech;
 #endif
 if(F.P&&F.P->Equipped==Id)F.AfterstormView.Shot(F,Delay,V.Boost||Special,Muzzle);
 FluxSound(F.GetWorld(),AfterstormFrame::Audio(M,0));
}

void FAfterstormFire::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 using namespace AfterstormFrame;
 if(!HUD||!Canvas||!Live(F,Gun)||F.Reload>0||F.Swap>0)return;
 const int M=ModelFor(Gun);
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 // A dedicated instrument at the right of the ammo number leaves the
 // optical centerline unobstructed in both magnifications and all aspects.
 const bool Pattern=F.Patterns.Live(F);
 const float X=Canvas->SizeX-121*U,Y=Canvas->SizeY-(Pattern?85.f:79.f)*U;
 const bool Ready=Cycle.Charged||Flash>0;
 const auto Color=Ready?FLinearColor(.52f,1.f,.88f):FLinearColor(1,.81f,.5f);
 const TCHAR* Label=TEXT("");
 int Cells=0;
 float Fill=Cycle.Energy;
 if(M==Mainspring)Label=Cycle.Charged?TEXT("SPRING LOADED"):TEXT("STRAFE TO WIND");
 if(M==Turnstile)
 {
  Label=Cycle.Charged?TEXT("GOLD CHAMBER"):F.Aim>.68f?TEXT("COCKED"):TEXT("FAN FIRE");
  Cells=6;Fill=(1+5*Fill)/6;
 }
 if(M==Crosstie)
 {
  Label=Flash>0?TEXT("RAIL HIT"):TEXT("LINE UP FOES");
  Fill=Flash>0?1.f:Fill;
 }
 if(M==Palisade)Label=Tune(Gun)==3&&Cycle.Window>0?TEXT("FOLD PRIMED"):Cycle.Angle>45?TEXT("COLUMN"):TEXT("WIDE FAN");
 auto Rect=[&](float A,float B,float W,float H,FLinearColor C){HUD->DrawRect(C,X+A*U,Y+B*U,W*U,H*U);};
 Rect(-77,1,1,Pattern?35:25,FLinearColor(.054f,.107f,.154f));
 FluxText(Canvas,Label,X,Y,15*U,Color,true);
 const float YBar=Pattern?16.f:19.f;
 Rect(-64,YBar,128,3,FLinearColor(.057f,.11f,.18f));
 if(Fill>0)Rect(-64,YBar,128*FMath::Clamp(Fill,0.f,1.f),3,Color);
 for(int32 I=1;I<Cells;++I)Rect(-65+128.f*I/6.f,YBar,2,3,FLinearColor(.007f,.02f,.03f));
 if(Pattern)
 {
  const FString State=F.Patterns.Status();
  FluxText(Canvas,State,X,Y+20*U,(State.Len()>16?12.f:14.f)*U,FWeaponPatterns::Ink(F.Patterns.Press.Die),true);
 }
}
