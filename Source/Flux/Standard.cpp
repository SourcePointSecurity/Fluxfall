#include "Standard.h"
#include "Field.h"
#include "AudioFX.h"
#include "RailArt.h"
#include "Wildhunt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace FluxStandards
{
bool Enabled(const AField& F)
{
 return F.P&&F.EnemyMotion.Active&&F.Opening.Siege.Enabled&&!F.Practice&&!F.Proof.Active&&
  (F.Swarm.District>0||F.Opening.Siege.Total>0)&&!F.Dungeon.Active()&&!F.Summit.Active()&&
  !F.Vigil.Active&&!F.Lantern.Active()&&!F.Estuary.Active()&&!F.Opera.Active()&&
  !F.Passage.Active()&&!F.Redoubt.Active()&&!F.Foundry.Heat.Work();
}
int Round(const AField& F){return F.Swarm.District>0?1+F.Swarm.Clock.Surge:F.Opening.Siege.Round;}
FLinearColor Light(ERole Role){
 return Role==ERole::Pyre?FLinearColor(1.f,.28f,.09f):
   Role==ERole::Coil?FLinearColor(.16f,.84f,1.f):FLinearColor(.17f,1.f,.54f);
}
const TCHAR* Name(const FHostile& B){
 if(!B.Maneuver.Standard)return TEXT("");
 const auto& S=*B.Maneuver.Standard;
 if(S.Open>0)return TEXT("EXPOSED");
 if(S.Wind>0)return S.Role==ERole::Pyre?TEXT("CRIT / CHILL"):S.Role==ERole::Coil?TEXT("CRIT / BURN"):TEXT("CRIT / SHOCK");
 return S.Role==ERole::Pyre?TEXT("PYRE CAPTAIN"):S.Role==ERole::Coil?TEXT("COIL CAPTAIN"):TEXT("WARD CAPTAIN");
}
bool Charging(const FHostile& B){return B.Maneuver.Standard&&B.Maneuver.Standard->Wind>0;}
void Admit(AField& F,FHostile& B,int Seat)
{
 if(!Enabled(F)||B.Maneuver.Standard||!IsValid(B.Actor))return;
 const bool Swarm=F.Swarm.District>0;
 const int R=Round(F);
 if(!B.Principal()&&!B.Maneuver.Enabled)return;
 B.HP=B.Max=B.Max*Defense(F.P->Wave,R,Swarm,B.Principal());
 // Select one ordinary infantry seat per scheduled wave. Encounters
 // keep every original actor, species, objective and spawn counter.
 if(Seat>=0||B.Boss()||B.Flying()||B.Maneuver.Custom()||B.Maneuver.Rear||R<1||R>15||
    (Swarm?(!F.Swarm.Issuing||F.Swarm.Chief||F.Swarm.Clock.Finale):!F.BossPending))return;
 const auto Role=Rank(unsigned(F.Seed),F.P->Wave,R,Swarm);
 const unsigned Bit=1u<<R;
 if(Role==ERole::None||(F.EnemyMotion.StandardMask&Bit))return;
 F.EnemyMotion.StandardMask|=Bit;++F.EnemyMotion.Officers;
 B.Maneuver.Standard=MakeShared<FBanner>();
 auto& S=*B.Maneuver.Standard;
 S.Role=Role;
 S.Delay=ArrivalDelay(Role,B.Maneuver.Grace);
 B.HP=B.Max=B.Max*Grit(R,Swarm);
 if(!FApp::CanEverRender())return;
 for(int J=0;J<2;++J){
  auto* Part=NewObject<UProceduralMeshComponent>(B.Actor);
  Part->SetupAttachment(B.Actor->GetRootComponent());
  Part->SetCastShadow(true);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetCanEverAffectNavigation(false);
  const FString Model=FString::Printf(TEXT("standard_%d_%s"),int(Role)-1,J?TEXT("starboard"):TEXT("port"));
  RailArt::Load(Part,Model,Light(Role)*2.4f,6000,true);
  Part->SetRelativeLocation(FVector(-23,J?23.:-23.,53));
  Part->RegisterComponent();
  S.Wing[J]=Part;
 }
}
static void Stop(AField& F,FHostile& B,FBanner& S)
{
 S.Wind=0;S.Open=Exposed;S.Delay=Silence;S.Flash=.52f;
 ++S.Breaks;++F.EnemyMotion.Broken;
 B.Stun=FMath::Max(B.Stun,.72f);B.Wind=0;B.Dash=0;
 F.Flare(B.At(156),Light(S.Role)*2.85f,124,.31f,2,1.65f);
 F.Burst(B.At(157),8,true);
 FluxWorldSound(F.GetWorld(),842,B.At(147),.53f,3500);
}
float Hit(AField& F,FHostile& B,float Damage,bool Crit)
{
 if(Damage<=0)return Damage;
 if(B.Maneuver.ShelteredUntil>F.Age&&!Crit)Damage*=.72f;
 if(!B.Maneuver.Standard)return Damage;
 auto& S=*B.Maneuver.Standard;
 if(S.Wind>0&&Counter(S.Role,Crit,B.ChilledUntil>F.Age,B.Burn>0,B.ArcUntil>F.Age,B.Stun>0||B.Disrupt>0))Stop(F,B,S);
 return S.Open>0?Damage*1.31f:Damage;
}
static bool Eligible(AField& F,const FHostile& B,const FHostile& O)
{
 return O.Actor&&O.Actor!=B.Actor&&O.HP>0&&!O.Boss()&&O.Maneuver.Enabled&&!O.Maneuver.Standard&&
  FVector::DistSquared2D(B.Pos,O.Pos)<885.*885.&&F.Calling.Visible(F,B.At(157),Wildhunt::Body(O),O.Actor);
}
static void Release(AField& F,FHostile& B,FBanner& S)
{
 const auto From=Wildhunt::Muzzle(B);
 const auto Side=FVector::CrossProduct(FVector::UpVector,S.Forward);
 if(S.Role==ERole::Pyre){
  for(int J=-1;J<=1;++J){
   const auto Point=S.Aim+Side*J*305.;
   const auto Ground=F.Nav.OnFloor(Point);
   if(!F.Nav.Walkable(Ground)||!F.Calling.Visible(F,From,Ground+FVector(0,0,89)))continue;
   F.Zone(Point,147,14,1.13f);
   F.TraceLight(From,Ground+FVector(0,0,36),0,3,.16f);
  }
 }else if(S.Role==ERole::Coil){
  if(F.Calling.Visible(F,From,S.Aim)){
   for(int J=-2;J<=2;++J){
    const auto End=S.Aim+Side*(J*135.);
    F.Bolt(From,End,1190.f+64.f*FMath::Abs(J),13.5f);
    F.Pyro.Arc(F,From,From+(End-From).GetSafeNormal()*181.,.57f,true);
   }
  }
 }else{
  int Placed=0;
  for(auto& O:F.Bots){
   if(!Eligible(F,B,O))continue;
   O.Maneuver.ShelteredUntil=F.Age+4.2f;
   F.TraceLight(B.At(157),Wildhunt::Body(O),2,4,.26f);
   F.Flare(Wildhunt::Body(O),Light(S.Role),121,.41f,2,1.64f);
   if(++Placed==4)break;
  }
  // A lone captain still offers a counter. If the last ally dies or moves
  // behind cover during this warning, the protection folds back inwards.
  if(!Placed){
   B.Maneuver.ShelteredUntil=F.Age+4.2f;
   F.Flare(B.At(119),Light(S.Role),169,.48f,2,1.64f);
   F.Flare(B.Pos+FVector(0,0,9),Light(S.Role)*1.5f,209,.55f,2,1.55f,true);
  }
 }
 ++S.Casts;++F.EnemyMotion.Signals;S.Delay=6.2f;S.Wind=0;S.Flash=.75f;
 F.Flare(B.At(168),Light(S.Role)*2,84,.33f,2,1.29f);
 FluxWorldSound(F.GetWorld(),832,B.At(158),.46f,3400);
}
void Step(AField& F,FHostile& B,float Dt)
{
 if(!B.Actor||!B.Maneuver.Standard||B.HP<=0||Dt<=0)return;
 auto& S=*B.Maneuver.Standard;
 S.Beat+=Dt;
 S.Open=FMath::Max(0.f,S.Open-Dt);S.Flash=FMath::Max(0.f,S.Flash-Dt);
 S.Delay=FMath::Max(0.f,S.Delay-Dt);S.Relay-=Dt;
 const auto Here=F.GetActorLocation(),From=B.At(165);
 const auto Vector=Here-From;
 const double Meters=Vector.Size();
 const bool Clear=!F.Calling.Hidden()&&!F.Dead&&!F.Clear&&!F.Menu&&F.HP>0&&F.Wait<=0;
 if(S.Wind>0){
  if(!Clear){S.Wind=0;S.Delay=1.6f;++S.Cancelled;}
  else if(Counter(S.Role,false,B.ChilledUntil>F.Age,B.Burn>0,B.ArcUntil>F.Age,B.Stun>0||B.Disrupt>0))Stop(F,B,S);
  else{
   S.Wind-=Dt;
   B.Attack=FMath::Max(B.Attack,S.Wind+.64f);
   if(S.Wind<=0)Release(F,B,S);
   else if(S.Relay<=0){
    S.Relay=F.Tune[6]>.5f?.19f:.32f;
    const auto Signal=Light(S.Role);
    if(S.Role==ERole::Shelter)F.Flare(B.Pos+FVector(0,0,11),Signal,325,.27f,2,1.55f,true);
    else if(F.Calling.Visible(F,From,S.Aim)){
     const auto Mark=F.Nav.OnFloor(S.Aim)+FVector(0,0,22);
     F.Flare(Mark,Signal,122,.23f,2,1.15f,true);
     F.TraceLight(From,Mark,S.Role==ERole::Pyre?0:2,1.76f,.169f);
    }
   }
  }
 }else if(Clear&&S.Delay<=0&&B.Wind<=0&&B.Dash<=0&&B.Stun<=0&&B.Disrupt<=0&&!B.Maneuver.Busy()&&
   !B.Maneuver.Rear&&B.Maneuver.Grace+.18f<=Warning(S.Role)&&
   Bearing(float(-Vector.GetSafeNormal()|F.GetControlRotation().Vector()),float(Meters),S.Warnings==0)&&
   F.Calling.Visible(F,From,Here)){
  S.Delay=.23f;
  ++S.Warnings;S.Relay=0;S.Aim=Here;S.Forward=Vector.GetSafeNormal2D();S.Wind=Warning(S.Role);
  B.Attack=FMath::Max(B.Attack,S.Wind+.63f);
  FluxWorldSound(F.GetWorld(),1138,From,.48f,3200);
 }
 const float T=S.Wind>0?1.f-S.Wind/Warning(S.Role):0.f;
 for(int J=0;J<2;++J)if(auto* Wing=S.Wing[J].Get()){
  const float Side=J?1.f:-1.f;
  const float Wave=F.Tune[6]>.5f?FMath::Sin(3.4f*S.Beat+J*.25f):0.f;
  const float Peak=S.Open>0?-36.f:S.Wind>0?16.f+27.f*T:
    B.Maneuver.ShelteredUntil>F.Age?-22.f:S.Flash>0?24.f*S.Flash:0.f;
  Wing->SetRelativeRotation(FRotator(3+Wave*3+Peak*.23f,Side*(12+4*Wave),Side*(7+Wave*3+Peak)));
  Wing->SetRelativeLocation(FVector(-23,Side*(23+T*6),53+Wave*2+9*T));
 }
}
bool Down(AField& F,FHostile& B)
{
 if(!B.Maneuver.Standard)return false;
 ++F.EnemyMotion.Defeated;
#if !UE_BUILD_SHIPPING
 if(F.TrialMode&&FParse::Param(FCommandLine::Get(),TEXT("FluxHarborRun"))){
  const auto& S=*B.Maneuver.Standard;
  UE_LOG(LogTemp,Display,TEXT("HarborRun captain role=%d life=%.3f warnings=%d signals=%d interrupted=%d cancelled=%d winding=%d rear=%d distance=%.1f"),
    int(S.Role),S.Beat,S.Warnings,S.Casts,S.Breaks,S.Cancelled,S.Wind>0?1:0,B.Maneuver.Rear?1:0,FVector::Dist(B.Pos,F.GetActorLocation()));
 }
#endif
 FluxWorldSound(F.GetWorld(),1128,B.At(101),.42f,3000);
 F.Flare(B.At(152),Light(B.Maneuver.Standard->Role),130,.42f,2,2.42f);
 return true;
}
}
