#include "AfterstormFire.h"
#include "SurfContact.h"
#include "Field.h"
#include "FluxWeakspot.h"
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
 return F.P&&(Gun(Item)||Highwater::Gun(Item)||Archipelago::Gun(Item)||Arsenal::Gun(Item))&&F.P->Equipped==Item&&F.P->Gun().Model==Highwater::Model(Item)&&F.Ready&&
        !F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0&&F.HP>0&&!F.Proof.Console;
}

// Resolve companions to a direct hit from the contact, never from the player.
// Freeze the closest two (arc) or three (blast) reachable actors before dealing
// damage. Kills can compact Bots or remove a shield during this same trigger.
static void Discharge(AField& F,int Id,const FVector& Site,const AActor* Direct,float Damage)
{
 using namespace Nightglass::Projectile;
 const bool Fork=Highwater::ModelFor(Id)==Highwater::Gannet;
 const int Limit=Fork?2:3;
 const double Radius=Highwater::ReachCm(Id);
 TWeakObjectPtr<AActor> Nearest[3];
 double Distance[3]={Radius,Radius,Radius};
 for(const auto& Other:F.Bots){
  if(Other.Actor==Direct||!IsValid(Other.Actor)||Other.HP<=0)continue;
  const auto Destination=FluxWeakspot::Center(Other,105);
  const double D=FVector::Distance(Site,Destination);
  if(D<.5||D>=Distance[Limit-1]||!Reach(F,Site,Destination))continue;
  int K=Limit-1;
  while(K>0&&Distance[K-1]>D){Distance[K]=Distance[K-1];Nearest[K]=Nearest[K-1];--K;}
  Distance[K]=D;Nearest[K]=Other.Actor;
 }
 for(int I=0;I<Limit&&Live(F,Id);++I){
  const int K=Find(F,Nearest[I].Get());
  if(!F.Bots.IsValidIndex(K))continue;
  const auto Destination=FluxWeakspot::Center(F.Bots[K],105);
  if(Fork){
   const auto Bend=FMath::Lerp(Site,Destination,.46)+FVector(0,0,FMath::Min(26.,Distance[I]*.10));
   F.TraceLight(Site,Bend,5,1.86f,.123f);
   F.TraceLight(Bend,Destination,5,1.86f,.123f);
  }else F.TraceLight(Site,Destination,0,2.f,.106f);
  F.Damage(K,Damage*Highwater::Secondary(Id),false,Id);
 }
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
 if(F.P&&Highwater::SharedRig(F.P->Gun().Model))Gun=F.P->Equipped;
}
void FAfterstormFire::Sample(AField& F,float Depth)
{
 if(!AfterstormBook::Gun(Gun)&&!Highwater::Gun(Gun)&&!Archipelago::Gun(Gun)&&!Arsenal::Gun(Gun))return;
 if(!AfterstormFrame::Live(F,Gun)||F.BlockTrigger||F.PadFeel.BlockRight||F.Swap>0){Cancel();return;}
 Cycle.Sample(Depth);
}
bool FAfterstormFire::Request(AField& F,float Dt)
{
 using namespace AfterstormFrame;
 if(!Live(F,Gun)||F.Swap>0){Cancel();return false;}
 Flash=FMath::Max(0.f,Flash-Dt);
 Clock=FMath::Max(0.f,Clock-Dt);
 GuideClock=FMath::Max(0.f,GuideClock-Dt);
 if(F.Reload>0||F.Ammo<=0)return false;
 if(Arsenal::Gun(Gun))return AtelierStep(F,Dt);
 if(Archipelago::Gun(Gun)){
  const int Type=Archipelago::ModelFor(Gun);
  if(Reef.Step(Gun,Dt,F.Aim,Cycle.Held)&&Clock<=0.f){
   FluxSoundAtGain(F.GetWorld(),Archipelago::Audio(Type,2),.43f);Clock=.33f;
  }
  if(!Reef.Life)Anchor.Reset();
  Cycle.Charged=Reef.Primed;Cycle.Energy=Reef.Focus;
  if(Type==Archipelago::Cutwater)
   Cycle.Angle=FMath::FInterpConstantTo(Cycle.Angle,Archipelago::Sight(F.Aim)?90.f:0.f,Dt,502.f);
  return Cycle.Held;
 }
 if(Highwater::Gun(Gun)){
  const int Type=Highwater::ModelFor(Gun);
  if(Tide.Step(Gun,Dt,F.Aim)&&Clock<=0.f){
   FluxSoundAtGain(F.GetWorld(),Highwater::Audio(Type,2),.43f);
   Clock=.42f;
  }
  if(!Tide.Primed)Anchor.Reset();
  Cycle.Charged=Tide.Primed;
  Cycle.Energy=Tide.Focus;
  if(Type==Highwater::Thresher){
   const float AimAngle=Tide.Primed?90.f:0.f;
   Cycle.Angle=FMath::FInterpConstantTo(Cycle.Angle,AimAngle,Dt,510.f);
  }
  return Cycle.Held;
 }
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
 Cycle.Reload();Tide.Reset();Reef.Reset();Atelier.Reset();++Stamp;Anchor.Reset();
 if(Arsenal::Gun(Gun)){
  FluxSoundAtGain(F.GetWorld(),Arsenal::Audio(Arsenal::ModelFor(Gun),1),.80f);
  return;
 }
 if(Archipelago::Gun(Gun)){FluxSoundAtGain(F.GetWorld(),Archipelago::Audio(Archipelago::ModelFor(Gun),1),.8f);return;}
 if(Highwater::Gun(Gun)){FluxSoundAtGain(F.GetWorld(),Highwater::Audio(Highwater::ModelFor(Gun),1),.81f);return;}
 FluxSoundAtGain(F.GetWorld(),AfterstormFrame::Audio(AfterstormBook::ModelFor(Gun),1),.81f);
}
void FAfterstormFire::Shoot(AField& F)
{
 using namespace AfterstormFrame;
 using namespace Nightglass::Projectile;
 if(!Live(F,Gun)||!Cycle.Held||F.Reload>0||F.Swap>0||F.Ammo<=0||F.Fire>0)return;
 if(Arsenal::Gun(Gun)){F.Atelier.Launch(F);return;}
 const int Id=Gun,M=Highwater::Model(Id);
 const bool Water=Highwater::Gun(Id),Isle=Archipelago::Gun(Id);
 const auto V=Isle?Reef.Plan(Id,F.Aim):Water?Tide.Plan(Id,F.Aim):Cycle.Plan(Id,F.Aim,F.Ammo,F.P->Magazine());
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
 F.LineOps.Recoil(F,V.Impulse*.68f,Highwater::Socket(M)==Palisade?.081f:.045f,Highwater::Socket(M)==Palisade&&V.Boost);
 #if !UE_BUILD_SHIPPING
 ++Shots;
 #endif
 const auto Q=F.GetControlRotation().Quaternion();
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Tip=F.AfterstormView.Tip(F);
 const bool Muzzle=F.AfterstormView.Active()&&!Tip.ContainsNaN()&&FVector::DistSquared(Eye,Tip)<285.*285.&&Reach(F,Eye,Tip);
 const float Spread=FMath::Max(0.f,F.P->SpreadFor(Id)*F.Prism.Spread());
 bool Connected=false,Special=false,CriticalHit=false;
 int Hits=0;
 for(int J=0;J<V.Rays&&Live(F,Id);++J)
 {
  const FPattern Pellet=Isle?Archipelago::Pattern(Id,V,J):Pattern(Id,V,J);
  const auto Aim=Q.GetAxisX()+Q.GetAxisY()*FMath::Tan(FMath::DegreesToRadians(Pellet.Right*Spread))
                         +Q.GetAxisZ()*FMath::Tan(FMath::DegreesToRadians(Pellet.Up*Spread));
  const float Size=FMath::DegreesToRadians(Pellet.Noise*Spread);
  const auto Dir=Aim.GetSafeNormal();
  const auto Ray=Size<=0?Dir:F.Proof.Active?F.Proof.Spread.VRandCone(Dir,Size):FMath::VRandCone(Dir,Size);
  FLine Line;
  Line.Cast(F,Eye,Ray,Isle?Archipelago::Range(M):Water?Highwater::Range(M):Range(M),V.Passes);
  if(Isle&&(J==0||J==V.Rays-1||J==V.Rays-2)){
   const int Ink=Archipelago::Lamp(M);
   F.TraceLight(Muzzle&&Reach(F,Tip,Line.End)?Tip:Eye,Line.End,Ink,
    J?1.f:V.Boost?2.5f:1.43f,V.Boost?.134f:.071f);
  }else if(Water&&(J==0||J==5||J==6)){
   const bool Cold=M==Highwater::Snowline||M==Highwater::Gannet;
   F.TraceLight(Muzzle&&Reach(F,Tip,Line.End)?Tip:Eye,Line.End,Cold?5:0,
        J?1.f:V.Boost?2.66f:1.49f,V.Boost?.132f:.064f);
  }
  else if(J==0||J==5||J==6)
   F.TraceLight(Muzzle&&Reach(F,Tip,Line.End)?Tip:Eye,Line.End,M==Crosstie?5:V.Boost?0:1,
                M==Crosstie?2.35f:J==0?1.34f:.69f,M==Crosstie?.117f:.064f);
  if(!Line.Count)
  {
   if(Line.Stop.Kind==EKind::Panel)F.PanelImpact(Line.End,Power);
   else if(Line.Stop.Kind==EKind::Supply)F.Trigger(Line.Stop.Index,Id);
   else if(Line.Stop.Kind==EKind::Surface&&!Line.Stop.Inside&&
           !Breakshore::Spray(F,Line.End,Line.Stop.Normal)&&J<2)F.Burst(Line.End,2,false);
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
   const bool Detonate=M==Highwater::Killick&&Tide.Primed&&Anchor.Get()==H.Actor.Get();
   const bool Transfer=M==Archipelago::Catspaw&&Reef.Primed&&Anchor.Get()!=H.Actor.Get();
   const bool Trait=Isle?Archipelago::Technique(Id,V,J,I,H.Critical,Transfer):Detonate||V.Boost||(M==Crosstie&&(I>0||(F.Aim>=.87f&&H.Critical)))||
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
   ++Hits;CriticalHit|=H.Critical;
   if(M==Archipelago::Catspaw)Anchor=H.Actor;
   if(Isle&&Trait){
    // Applying status after the shot credit prevents a self-triggering
    // stagger bonus. Only the first real contact spends the flash.
    if(!B.Boss()&&!F.Proof.Active)B.Stun=FMath::Max(B.Stun,Archipelago::Stagger(Id));
    const float Shine=FMath::Min(1.f,FluxOutput::Lamp(F.OutputCab.Applied.Flash));
    if(Shine>0.f&&F.Sparks.Num()<218&&(Hits==1||I>0||J==1))
     F.Flare(Site,FLinearColor::FromSRGBColor(FAfterstormRig::Tint(M))*(1.85f*Shine),
       Archipelago::Deep(Id)?132.f:88.f,.19f,1,1.75f,true);
   }
   if(M==Highwater::Killick&&!Detonate){
    Anchor=H.Actor;
    F.Flare(Site,FLinearColor(1.f,.28f,.045f),75,.21f,1,1.7f,true);
   }
   if(M==Highwater::Snowline&&V.Boost&&!B.Boss()&&!F.Proof.Active)
    B.Stun=FMath::Max(B.Stun,Highwater::FreezeTime(Id));
   #if !UE_BUILD_SHIPPING
   ++Contacts;if(I>0)++Passes;
   #endif
   const float Scale=Isle?Archipelago::Scale(Id,J,I,H.Critical,Trait):Detonate?(Highwater::Tune(Id)==0?1.92f:Highwater::Tune(Id)==3&&H.Critical?2.12f:1.64f):
     M==Highwater::Snowline?Highwater::RemoteScale(Id,I):Falloff(Tune(Id),I);
   if(Water&&Trait&&(Hits==1||M==Highwater::Snowline)){
    F.Flare(Site,M==Highwater::Snowline||M==Highwater::Gannet?FLinearColor(.12f,1.f,2.f):FLinearColor(2.f,.33f,.09f),
            Detonate?204.f:110.f,.22f,1,2.4f,true);
   }
   const FVector ChainFrom=Chain?FluxWeakspot::ChainOrigin(B,Site):Site;
   F.Damage(Index,Power*Mult*Scale,H.Critical,Id);
   if(Detonate||(M==Highwater::Gannet&&V.Boost))Discharge(F,Id,Site,H.Actor.Get(),Power);
   if(Chain)FFluxShotCredit::Chain(F,ChainFrom,Id,Power,Offensive.RelicGrade);
  }
 }
 #if !UE_BUILD_SHIPPING
 if(Special)++Tech;
 #endif
 if(Isle&&F.P&&F.P->Equipped==Id){
  if(Reef.EndShot(Id,Connected,F.Aim)&&Clock<=0.f){
   FluxSoundAtGain(F.GetWorld(),Archipelago::Audio(M,2),.38f);Clock=.29f;
  }
  if(Special)FluxSoundAtGain(F.GetWorld(),Archipelago::Audio(M,3),.58f);
 }
 if(Water&&F.P&&F.P->Equipped==Id){
  if(Tide.EndShot(Id,Hits,CriticalHit,F.Aim,Special)&&Clock<=0.f){
   FluxSoundAtGain(F.GetWorld(),Highwater::Audio(M,2),.43f);Clock=.26f;
  }
  if(!Tide.Primed)Anchor.Reset();
  if(Special)FluxSoundAtGain(F.GetWorld(),Highwater::Audio(M,3),.64f);
 }
 if(F.P&&F.P->Equipped==Id)F.AfterstormView.Shot(F,Delay,V.Boost||Special,Muzzle);
 F.BenchFX.Report(F,Isle?Archipelago::Audio(M,0):Water?Highwater::Audio(M,0):AfterstormFrame::Audio(M,0));
}

void FAfterstormFire::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
 using namespace AfterstormFrame;
 if(!HUD||!Canvas||!Live(F,Gun)||F.Reload>0||F.Swap>0)return;
 const int M=Highwater::Model(Gun);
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
 if(Arsenal::Gun(Gun)){
  Label=Atelier.Readout(Gun);
  Cells=Arsenal::Cells(Arsenal::Rule(Gun));
  if(Atelier.Steam>0)Cells=4;
 }
 if(Archipelago::Gun(Gun)){
  Label=Reef.Label(Gun,F.Aim);
  if(M==Archipelago::Fulmar)Cells=2;
  if(M==Archipelago::Helmsman)Cells=Reef.Primed?Archipelago::Steam(Gun):Archipelago::Heat(Gun);
 }
 if(M==Highwater::Gannet){
  Label=Tide.Primed?TEXT("FORK READY"):TEXT("BUILD ARC");
  Cells=Highwater::ForkCost(Gun);
 }
 if(M==Highwater::Killick)Label=Tide.Primed?TEXT("HIT MARK AGAIN"):TEXT("MARK TARGET");
 if(M==Highwater::Snowline)Label=Tide.Primed?TEXT("ICE LANCE"):TEXT("HOLD AIM");
 if(M==Highwater::Thresher)Label=Tide.Primed?TEXT("TIGHT SALVO"):Highwater::SalvoCost(Gun)==4?TEXT("LAND 4 PELLETS"):TEXT("LAND 5 PELLETS");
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
 for(int32 I=1;I<Cells;++I)Rect(-65+128.f*I/Cells,YBar,2,3,FLinearColor(.007f,.02f,.03f));
 if(Pattern)
 {
  const FString State=F.Patterns.Status();
  FluxText(Canvas,State,X,Y+20*U,(State.Len()>16?12.f:14.f)*U,FWeaponPatterns::Ink(F.Patterns.Press.Die),true);
 }
}
