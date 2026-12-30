#include "Fieldcraft.h"
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"

namespace FluxFieldcraft
{
 namespace Follow
 {
  static bool Can(const AField& F,const FHostile& B){
   return B.HP>0&&B.Max>0&&IsValid(B.Actor)&&B.Pos.Z> -1400&&!B.Cloaked&&!B.Moon.Active&&
       !(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave);
  }
  static bool Major(const FHostile& B){
   return B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind;
  }
  static bool Foreign(const AField& F){
   return F.GunTrack.Resolving||F.Pets.Releasing||F.Calling.Resolving||F.Blades.Applying||
     F.Duets.Issuing||F.InNova||F.Proof.SpellContact;
  }
 }
 void FTraining::Clear()
 {
  if(Halo.IsValid())Halo->DestroyComponent();
  const unsigned Previous=Timer.Serial;
  *this=FTraining{};
  Timer.Serial=Previous+1u;
 }
 bool FTraining::Bound(const AField& F)const
 {
  return F.P&&F.P.Get()==Save.Get()&&Stage==F.P->Wave&&Simulated==F.Proof.Active&&
   Weapon==F.P->Equipped&&Word>0&&Word==F.P->FieldStudy.Word(F.P->Bench.Loan);
 }
 bool FTraining::Allowed(const AField& F)const
 {
  if(!F.P||!F.Ready||!F.Eye||F.Menu||F.Dead||F.HP<=0||F.Clear||F.Wait>0||F.Showcase||
     F.AirGate.Open||F.Trek.Choosing(F)||F.Swarm.Resting(F)||F.Proof.Leaving)return false;
  if(!F.Proof.Active)return !F.Practice;
  return F.P!=F.Story&&!F.Proof.Console&&!F.Proof.Pending&&
   (F.Proof.GardenActive()||F.Proof.Exercise.Enabled||(!F.Proof.Current.Interrupted&&!F.Proof.Current.Done));
 }
 void FTraining::Begin(AField& F)
 {
  if(!Allowed(F)||F.Reload<=0||F.Ammo>=F.P->Magazine())return;
  auto& P=*F.P;
  const int Chosen=P.FieldStudy.Word(P.Bench.Loan);
  if(Chosen<=0||P.Equipped<0||P.Equipped>=P.GunCount()||!P.Owned.Contains(P.Equipped))return;
  if(!Bound(F)){
   const float Remaining=Timer.RestLeft;
   Clear();Save=&P;Stage=P.Wave;Simulated=F.Proof.Active;
   Word=Chosen;Weapon=P.Equipped;Timer.RestLeft=Remaining;
  }
  if(!Cast.Live()&&Timer.Begin(F.Reload,P.FieldStudy.Steady)){
   ++Windows;
   Flash=0;Notice.Reset();
  }
 }
 void FTraining::Press(AField& F,APlayerController& PC,bool Mask)
 {
  if(Timer.Stage!=Loading||!Bound(F)||!Allowed(F)||!(F.Reload>0))return;
  if(Mask||F.Rejoin.BlockPad||F.Quick.Blocked(EKeys::Gamepad_FaceButton_Left)){
   Timer.Released=false;return;
  }
  const bool Held=PC.IsInputKeyDown(EKeys::R)||PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
  const bool Tap=PC.WasInputKeyJustPressed(EKeys::R)||PC.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left);
  // Match the filled portion displayed on the last frame. Tuning never
  // resets, advances or cancels the actual weapon reload animation.
  const float T=1.f-F.Reload/FMath::Max(.001f,F.P->ReloadTime());
  if(Timer.Input(FMath::Clamp(T,0.f,1.f),Held,Tap)){
   if(Timer.Score)FluxSoundAtGain(F.GetWorld(),1600+Timer.Score-1,.55f);
   else {Notice=T<Timer.Band.Lo?TEXT("Early   /   Normal reload"):TEXT("Late   /   Normal reload");Flash=.98f;}
  }
 }
 void FTraining::Finish(AField& F,bool Refilled)
 {
  if(!Bound(F)||!Allowed(F))return;
  if(Timer.Finish(Refilled)){
   ++Hits;
   Mark.Reset();Tagged=-1;
   Focus=Timer.Serial;
   FluxSoundAtGain(F.GetWorld(),1602+PageOf(Word),.56f);
  }
 }
 unsigned FTraining::Token(const AField& F,int Page)const
 {
  return Timer.Stage==Primed&&PageOf(Word)==Page&&Bound(F)&&Allowed(F)&&
     !Resolving&&!Cast.Live()?Timer.Serial:0u;
 }
 void FTraining::Gun(AField& F,const FHostile& B,const FFluxOffense& Offense)
 {
  if(!Offense.CraftTag||Offense.Id!=Weapon||Offense.CraftTag!=Token(F,Gunnery)||
     !Follow::Can(F,B)||Follow::Foreign(F))return;
  Mark=B.Actor;Spot=Wildhunt::Body(B);Tagged=F.Clock;
 }
 void FTraining::Hurt(AField& F,const FHostile& B,float Before,float Amount)
 {
  if(Tagged<0)return;
  const bool Match=Tagged==F.Clock&&Mark.IsValid()&&Mark.Get()==B.Actor;
  Mark.Reset();Tagged=-1;
  if(!Match||Resolving||!(Amount>0&&Before>0)||Follow::Foreign(F)||!FMath::IsFinite(Amount))return;
  const float Loss=F.Proof.Active&&F.Proof.Exercise.Enabled?F.Proof.Exercise.LastLoss:FMath::Min(Before,Before-B.HP);
  if(Loss>0&&FMath::IsFinite(Loss))Land(F,Gunnery,Focus,Weapon,Spot);
 }
 void FTraining::Land(AField& F,int Page,unsigned Key,int Source,const FVector& Point)
 {
  if(!Key||Key!=Token(F,Page)||Point.ContainsNaN())return;
  auto& P=*F.P;
  if((Page==Gunnery&&(Source!=Weapon||!P.GunXP.IsValidIndex(Source)))||
     (Page==Bladework&&(Source<0||Source!=P.Edges.Worn()))||
     (Page==Spellwork&&(Source<0||Source>=P.SchoolCount||(Source!=P.SpellSlot(0)&&Source!=P.SpellSlot(1)))))return;
  const int Score=Timer.Use(Key);
  if(!Score)return;
  ++Clears;
  auto& Sheet=P.FieldStudy;
  const int Original=Sheet.Marks(Page,P.Bench.Loan),Rank=Tier(Original);
  Cast=FCircuit{};
  Cast.Route={Page,BitsOf(Word),Rank};
  Cast.Origin=F.Eye->GetComponentLocation();Cast.Point=Point;
  Cast.Axis=(Point-Cast.Origin).GetSafeNormal2D();
  if(Cast.Axis.IsNearlyZero())Cast.Axis=F.GetControlRotation().Vector().GetSafeNormal2D();
  if(Cast.Axis.IsNearlyZero())Cast.Axis=FVector::ForwardVector;
  Cast.Elapsed=0;Cast.Power=Score;
  const bool Earn=!F.Proof.Active&&!F.Practice&&!P.Bench.Loan&&!P.ReadOnly();
  const int Credit=Earn?Sheet.Earn(Page,Score):0;
  Lessons+=Credit;
  // Only the weapon, family or school that made the hit receives
  // training. Never grant operator XP for pressing the reload button.
  if(Earn){
   if(Page==Gunnery){
    int32& XP=P.GunXP[Weapon];
    XP+=FMath::Min(6+4*Score,MAX_int32-FMath::Max(0,XP));
   }else if(Page==Bladework)P.Edges.Gain(Source,1+Score);
   else P.AwardSpellXP(Source,3+2*Score);
   F.SavePending=true;
  }
  if(Rank>=4){
   const bool Right=Cast.Route.Alt(3);
   if((Right&&Page==Gunnery)||(!Right&&Page==Bladework))F.DashCD=FMath::Max(0.f,F.DashCD-1.5f);
   else if(Page==Gunnery){
    F.Ammo=FMath::Min(P.Magazine(),F.Ammo+FMath::Max(1,P.Magazine()/10));F.Mags.Add(Weapon,F.Ammo);
   }else if(Page==Bladework)F.Shield=FMath::Max(F.Shield,P.MaxHP()*.07f);
   else if(!Right)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+8.f);
   else{
    const int Other=P.SpellSlot(P.SpellSlot(0)==Source?1:0);
    if(Other>=0&&Other<P.SchoolCount&&Other!=Source)
     F.Magic.Cooldown[Other]=FMath::Max(0.f,F.Magic.Cooldown[Other]-2.f);
   }
  }
  const FString Name=ANSI_TO_TCHAR(Choices[Page][Pick(Cast.Route.Bits,0)].Title);
  const int Advanced=Tier(Sheet.Marks(Page,P.Bench.Loan));
  Notice=Advanced>Rank?FString::Printf(TEXT("%s   /   %s open"),ANSI_TO_TCHAR(Names[Page]),ANSI_TO_TCHAR(Row[Advanced-1])):
     Credit?FString::Printf(TEXT("%s   +%d   /   %d of %d"),*Name,Credit,Original+Credit,Next(Original)):Name;
  Flash=Advanced>Rank?3.4f:1.85f;
  if(Advanced>Rank)FluxSoundAtGain(F.GetWorld(),1611,.45f);
 }
 void FTraining::Resolve(AField& F)
 {
  if(Resolving||!Cast.Live()||!Bound(F)||!Allowed(F))return;
  const auto Plan=Cast.Route;
  TGuardValue<bool> Hold(Resolving,true);
  while(Cast.Next<Plan.Count()&&Cast.Elapsed>=Plan.Time(Cast.Next)&&Bound(F)&&Allowed(F)){
   const int N=Cast.Next++;
   ++Events;
   const auto Pivot=Cast.Pivot(N);
   const FVector Side(-Cast.Axis.Y,Cast.Axis.X,0);
   const float Span=FVector::Dist2D(Cast.Point,Cast.Origin);
   auto Can=[&](const FHostile& B){
    if(!Follow::Can(F,B))return false;
    if(!Plan.CanRepeat(N)&&Cast.Victims.ContainsByPredicate([&](const auto& Tag){return Tag.Get()==B.Actor;}))return false;
    const auto At=Wildhunt::Body(B),Delta=At-Pivot;
    if(FMath::Abs(Delta.Z)>280||!Plan.Hits(N,float(Delta|Cast.Axis),float(Delta|Side),Span))return false;
    return F.Calling.Visible(F,F.Eye->GetComponentLocation(),At,B.Actor)&&F.Calling.Visible(F,Pivot,At,B.Actor);
   };
   struct FPick {TWeakObjectPtr<AActor> Target;double Length;};
   TArray<FPick,TInlineAllocator<16>> List;
   for(const auto& B:F.Bots)if(Can(B))List.Add({B.Actor,FVector::DistSquared(Pivot,Wildhunt::Body(B))});
   List.StableSort([](const FPick& A,const FPick& B){return A.Length<B.Length;});
   int Paid=0;
   Paint(F,N);
   FluxWorldSound(F.GetWorld(),1605+2*Plan.Page+int(Plan.Alt(0)),Pivot,N==0?.45f:.24f,3600);
   for(const auto& Picked:List){
    if(Paid>=Plan.Slots(N)||!Bound(F)||!Allowed(F))break;
    const int Index=F.Calling.Find(Picked.Target,F);
    if(!F.Bots.IsValidIndex(Index)||!Can(F.Bots[Index]))continue;
    auto& B=F.Bots[Index];
    const FVector At=Wildhunt::Body(B);
    const float Prior=B.HP;
    const bool Major=Follow::Major(B),Second=Plan.Alt(1);
    float Amount=(28.f+2.1f*FMath::Min(1400,F.P->Level))*Plan.Ratio(N)*(Cast.Power==2?1.16f:1.f);
    if(Major)Amount=FMath::Min(Amount,.012f*B.Max);
    // Defer all hits until the original sweep/cast has finished. Never
    // mutate its target list, and take a new index after every death.
    F.Damage(Index,Amount);
    const int After=F.Calling.Find(Picked.Target,F);
    if(After!=INDEX_NONE&&!F.Proof.Active&&F.Bots[After].HP>=Prior)continue;
    Cast.Victims.Add(Picked.Target);++Cast.Made;++Paid;++Marks;
    if(After!=INDEX_NONE&&!F.Proof.Active&&Plan.Level>=2){
     auto& Live=F.Bots[After];
     if((Plan.Page==Gunnery&&!Second)||(Plan.Page==Spellwork&&(Second||(N==2&&Plan.Alt(4)))))
      Live.ChilledUntil=FMath::Max(Live.ChilledUntil,F.Age+2.6f);
     if(Plan.Page==Spellwork&&!Second)Live.ArcUntil=FMath::Max(Live.ArcUntil,F.Age+3);
     if(Plan.Page==Bladework&&!Second&&!Major)Live.Stun=FMath::Max(Live.Stun,.8f);
     if(((Plan.Page==Gunnery&&Second)||(Plan.Page==Spellwork&&N==1&&Plan.Alt(2)))&&
       (!Live.Burn||Live.HeatDamage<.128f*Amount)){
      Live.Burn=FMath::Max(Live.Burn,3.f);Live.HeatSource=-1;Live.HeatDamage=.128f*Amount;
     }
    }
    if(Plan.Level>=2&&Plan.Page==Bladework&&Second)F.HP=FMath::Min(F.P->MaxHP(),F.HP+.01f*F.P->MaxHP());
    if(F.Tune[6]>.5f)F.Burst(At,4,Plan.Page!=Bladework);
    F.TraceLight(Pivot,At,Plan.Page==Bladework?0:1,1.7f,.114f);
   }
  }
  if(Cast.Next>=Plan.Count())Cast.Elapsed=-1;
 }
 void FTraining::Update(AField& F,float Dt)
 {
  if(F.Menu||Resolving||!(Dt>0&&FMath::IsFinite(Dt)))return;
  if(Weapon<0)return;
  if(!Bound(F)||!Allowed(F)){
   const bool Same=Save.Get()==F.P.Get()&&Save.IsValid()&&Stage==F.P->Wave;
   const float Resting=Timer.RestLeft;
   Clear();
   if(Same){
    Timer.RestLeft=FMath::Max(0.f,Resting-Dt);
    if(Timer.RestLeft>0){Save=F.P.Get();Stage=F.P->Wave;Weapon=F.P->Equipped;Word=F.P->FieldStudy.Word(F.P->Bench.Loan);Simulated=F.Proof.Active;}
   }
   return;
  }
  if(F.Reload<=0&&Timer.Stage!=Primed&&Timer.Stage!=Rest)Timer.Clear();
  Timer.Tick(Dt);
  Flash=FMath::Max(0.f,Flash-Dt);
  Life-=Dt;
  if(Life<=0&&Halo.IsValid()&&Halo->IsVisible())Halo->SetVisibility(false);
  if(Cast.Live()){
   Cast.Elapsed+=Dt;
   Resolve(F);
  }
 }
}
