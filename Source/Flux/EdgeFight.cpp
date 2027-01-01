#include "EdgeFight.h"
#include "EdgeArtsTargets.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "WakeEngines.h"
#include "Camera/CameraComponent.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void FFluxEdgeFight::Reset(AField& F)
{
 Arts.Rune.Clear();Arts.Reply.Clear();
 F.BladeView.Tick(F,0,Id,1,Combo,Heavy,false);
 *this=FFluxEdgeFight{};
}
float FFluxEdgeFight::Ranged(const AField& F) const
{
 return Boost>0&&!Applying&&F.P->Edges.Worn()==Source ? 1.f+BoostPower : 1.f;
}

void FFluxEdgeFight::Credit(AField& F,bool Major)
{
 if(F.Practice||F.Proof.Active||!F.Ready||F.Dead||F.Clear||F.HP<=0)return;
 auto& Save=*F.P;
 if(Applying){
  ++Downs;
  if(Save.Edges.Gain(Id,Major?12:3)){ActionTime=3.f;FluxSoundAtGain(F.GetWorld(),1126,.47f);}
 }
 const int Pick=Save.Edges.Award(Save.Kills,Save.Level,F.Seed,Major);
 if(Pick>=0)Note(F,Pick);
}
void FFluxEdgeFight::Note(AField& F,int Item)
{
 LastFind=Item;Found=F.P->Edges.Copies(Item)==1;DropTime=Found?4.f:2.5f;F.SavePending=true;
 FluxSoundAtGain(F.GetWorld(),1124,.49f);
}
void FFluxEdgeFight::Cue(AField& F)
{
 F.LineOps.Cancel();F.Vector.Cancel();F.Kiln.Cancel();F.Glass.Cancel();F.Lode.Cancel();
 F.Brass.Cancel();F.Aurora.Cancel();F.Afterstorm.Cancel();F.Firing=false;
 F.PadFeel.TriggerHeld=false;
 if(F.Proof.Active)F.Proof.Start(F);
 const int Kind=EdgeLaw::Family(Id);
 const bool Layered=EdgeLaw::Mechanical(Kind)&&Arts.Flow.Swing.Live();
 FluxSoundAtGain(F.GetWorld(),EdgeLaw::Sound(Kind,false)+int(Heavy&&!Layered),Arts.Flow.Swing.Live()?.26f:Heavy?.67f:.48f);
}
void FFluxEdgeFight::Step(AField& F,APlayerController& PC,float Dt,EdgeLaw::EKey Intent,bool Held)
{
 Arts.Tick(F,Dt);
 if(!F.Ready||F.Menu||F.Dead||F.Clear||F.Wait>0||F.HP<=0)return;
 auto Dec=[Dt](float& T){T=FMath::Max(0.f,T-Dt);};
 if(F.SpellNoteTime<=0&&F.Insignia.Flash<=0&&!F.Insignia.Prime.Live(F.Age)&&F.Aim<=.55f)Dec(DropTime);
 Dec(Flash);Dec(ChainTime);Dec(ActionTime);Dec(DashTime);Dec(Buffered);Dec(Boost);
 if(WaitRelease&&!Held)WaitRelease=false;
 if(!Held)Repeating=false;
 if(!WaitRelease&&Intent==EdgeLaw::Strike){Buffered=.21f;Repeating=true;}
 if(Active()){
  Playback=FMath::Min(1.f,Playback+Dt/Length);
  if(!Contacted&&Playback>=FFluxBladeView::Contact(Heavy)){
   Contacted=true;Hit(F);
  }
  if(Active()||F.Dead||F.Clear||F.HP<=0||F.Wait>0)return;
 }
 const auto& Save=F.P->Edges;
 if(!(Buffered>0||(Repeating&&Held&&Save.Repeat))||WaitRelease||F.Swap>0)return;
 const int Item=Save.Worn();
 Combo=Item==Id&&ChainTime>0?(Combo+1)%3:0;
 const bool Technique=Arts.Start(F,Item,Buffered>0);
 Heavy=Technique||Combo==2||DashTime>0;
 if(Heavy)Combo=2;
 DashTime=0;
 Id=Item;LiveSkill=Save.Skill(EdgeLaw::Family(Id));
 Length=Save.Stats(Id,F.P->Level).Seconds*(Heavy?1.28f:1.f)*Arts.Flow.Swing.Length();
 Playback=0;Buffered=0;Contacted=WallContact=false;ChainTime=Length+.78f;++Serial;
 Cue(F);
}
void FFluxEdgeFight::Recover(AField& F,int Count,bool Crit)
{
 if(!Count)return;
 const int Kind=EdgeLaw::Family(Id),Trait=EdgeLaw::Perk(Id);
 auto Skill=[&](int N){return EdgeLaw::Rank(LiveSkill,N);};
 auto& Save=*F.P;
 // One payout per swing. Whiffing and immune targets never trigger sustain.
 float Mana=2.f*Skill(8)+(Trait==1?4:0)+(Kind==EdgeLaw::Baton&&Heavy?12:0)+(Kind==EdgeLaw::Dawnwheel&&Count>=2?6:0)+Armature::Mana(Kind,Count);
 F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Mana);
 const float Recovery=.2f*Skill(9)+(Heavy&&Trait==10?2.f:0)+(Heavy&&Kind==EdgeLaw::Censer?.8f:0.f);
 for(float& Timer:F.Magic.Cooldown)Timer=FMath::Max(0.f,Timer-Recovery);
 F.Pets.Cooldown=FMath::Max(0.f,F.Pets.Cooldown-.25f*Skill(10)-(Trait==6?.6f:0.f));
 if(Kind==EdgeLaw::Tonfa&&Heavy)F.DashCD=FMath::Max(0.f,F.DashCD-1.25f);
 if(Kind==EdgeLaw::Trident&&Count>=3)F.Shield=FMath::Max(F.Shield,.10f*Save.MaxHP());
 if(Kind==EdgeLaw::Vise&&Count==1)F.Pets.Cooldown=FMath::Max(0.f,F.Pets.Cooldown-1.f);
 if(Kind==EdgeLaw::Foil&&Crit&&F.Reload>0.f)F.Reload=FMath::Min(F.Reload,FMath::Max(.001f,F.Reload-.8f));
 if(Kind==EdgeLaw::Harrow&&Count>=3)F.Pulse=FMath::Max(0.f,F.Pulse-1.8f);
 if(Kind==EdgeLaw::Orrery&&Crit)for(float& Timer:F.Magic.Cooldown)Timer=FMath::Max(0.f,Timer-.65f);
 if(Kind==EdgeLaw::Rotor&&Count>1)F.DashCD=FMath::Max(0.f,F.DashCD-.45f*(Count-1));
 if(Crit&&Trait==5)F.DashCD=FMath::Max(0.f,F.DashCD-1);
 if(Trait==8){F.Heal=FMath::Max(0.f,F.Heal-.35f);F.Pulse=FMath::Max(0.f,F.Pulse-.35f);}
 if(Heavy){
  const float Barrier=.05f*Skill(6)+(Trait==3?.12f:0)+(Kind==EdgeLaw::Rook?.06f:0.f);
  F.Shield=FMath::Max(F.Shield,Barrier*Save.MaxHP());
  if(Skill(7))F.DashCD=0;
  if(F.HP>0)F.HP=FMath::Min(Save.MaxHP(),F.HP+Save.MaxHP()*(.08f*Skill(7)+(Kind==EdgeLaw::Sickle?.06f:0)));
  if(Trait==2&&F.Ammo<Save.Magazine()){
   F.Ammo=FMath::Min(Save.Magazine(),F.Ammo+(Save.Magazine()*18+99)/100);
   F.Mags.Add(Save.Equipped,F.Ammo);
   if(F.Ammo==Save.Magazine())F.Reload=0;
  }
  const bool Prism=Kind==EdgeLaw::Greatsword;
  if(Prism||Trait==7||Skill(11)){
   Boost=Skill(11)?5.f:Trait==7?4.f:3.f;
   BoostPower=(Prism?.2f:0.f)+(Trait==7?.15f:0.f)+Skill(11)*.25f;
   Source=Id;
  }
 }
 if(!F.Practice&&!F.Proof.Active){
  if(Save.Edges.Gain(Id,Heavy?3:1)){ActionTime=3.f;FluxSoundAtGain(F.GetWorld(),1126,.5f);}
  F.SavePending=true;
 }
}
void FFluxEdgeFight::Hit(AField& F)
{
 const auto Stats=F.P->Edges.Stats(Id,F.P->Level);
 const auto Kind=EdgeLaw::Family(Id);
 const int Trait=EdgeLaw::Perk(Id);
 const FVector Origin=F.Eye->GetComponentLocation(),Dir=F.Eye->GetForwardVector();
 const double Threshold=FMath::Cos(FMath::DegreesToRadians(Stats.Degrees));
 const auto Strike=Arts.Flow.Swing;
 if(Strike.Live()&&(Strike.Item!=Id||F.P->Edges.Worn()!=Id||!FFluxEdgeArts::Eligible(F)))return;
 EdgeArts::FQueue Candidates(F,Strike,Stats,Origin,Dir,Kind);
 EdgeArts::FCandidate Target;
 EdgeArts::FResult Result;
 RuneArms::FHitList Landed;
 FVector First=FVector::ZeroVector,HitAt=FVector::ZeroVector;
 TWeakObjectPtr<AActor> HitActor;
 bool Critical=false;
 int Count=0;
 while(Candidates.Next(F,Count,Target)){
  if(!Target.Actor.IsValid())continue;
  auto Match=[&](const FHostile& H){return H.Actor==Target.Actor.Get();};
  const int Index=F.Bots.IndexOfByPredicate(Match);
  if(Index<0)continue;
  auto& Victim=F.Bots[Index];
  const bool Elite=Victim.Boss()||Victim.Variant>0;
  const bool Protected=Victim.Armor>0||Victim.Boss();
  const float Before=Victim.HP;
  float Power=Stats.Power*F.P->ClassEdgePower(Id)*(Heavy?1.7f:1.f);
  if(Heavy&&EdgeLaw::Rank(LiveSkill,3))Power*=1.65f;
  if((Kind==EdgeLaw::Cutlass))Power*=1.f+.12f*Combo;
  if(Kind==EdgeLaw::Hammer&&Protected)Power*=1.32f;
  if(Kind==EdgeLaw::Axe&&Before<Victim.Max*.5f)Power*=1.38f;
  if(Kind==EdgeLaw::Spear&&Target.Dist>=250)Power*=1.42f;
  if(Kind==EdgeLaw::Fist&&Target.Dist<170)Power*=1.45f;
  if(Kind==EdgeLaw::Lash&&Target.Dist>=300)Power*=1.30f;
  Power*=Armature::Punch(Kind,Combo,Count,Target.Dist,Protected,Victim.Stun>0.f,Before,Victim.Max);
  if(Trait==0&&Before>.8f*Victim.Max)Power*=1.35f;
  if(Trait==9&&(F.GetVelocity().Size2D()>670||F.Evade>0))Power*=1.28f;
  if(Trait==11&&Elite)Power*=1.36f;
  const int PriorKills=F.P->Kills;
  const bool Wounded=Strike.Wounded(Before,Victim.Max,Victim.Boss());
  Power*=Strike.Force(Count,Before,Victim.Max,Target.Dist,Protected,Victim.Boss());
  const int CriticalRate=FMath::Min(95,Stats.Crit+Armature::Critical(Kind,Heavy,Protected)+(Trait==4&&Heavy?18:0)+(Strike.Live()?Strike.CritBonus():0));
  const bool Crit=EdgeLaw::Roll(F.Seed,Serial,Id*31+Count)%100<CriticalRate;
  {
   TGuardValue<bool> Cause(Applying,true);
   Power*=F.Calling.Melee(F,Victim,Count==0);
   F.Ward.Kit.Weave.Touch(F,Victim,true);
   F.Damage(Index,Power*(Crit?1.75f:1.f),Crit);
  }
  // Damage may remove an actor, swap two indices, advance a boss phase, or refill a target.
  FHostile* After=F.Bots.FindByPredicate(Match);
  if(After&&After->HP>=Before&&!F.Proof.Active)continue;
  // A cleave pays once. Remember the first confirmed contact before
  // other hits can invalidate the underlying hostile array.
  if(!Count){HitActor=Target.Actor;HitAt=Target.At;}
  if(!Count)F.Craft.Land(F,FluxFieldcraft::Bladework,F.Craft.Token(F,FluxFieldcraft::Bladework),Id,Target.At);
  if(After&&!After->Boss()&&!F.Proof.Active&&!After->Pursuit.Kind)
   After->Stun=FMath::Max3(After->Stun,Stats.Stagger*(Heavy?1.3f:1.f)+Armature::Stagger(Kind,Heavy),Strike.FloorStagger());
  Result.Record(Wounded,F.P->Kills>PriorKills&&(!After||After->HP<=0),Target.Dist,Target.Side);
  if(Strike.Live()&&(RuneArms::Valid(Strike.Mode())||Armature::Echo(Strike.Mode()))){
   if(!Count)First=Target.At;
   Landed.Add(Target.Actor);
  }
  Arts.Impact(F,Target.At,Candidates.Anchor,Wounded,Count);
  Candidates.Confirm(Target,Count);
  if(!Count)FluxWorldSound(F.GetWorld(),EdgeLaw::Sound(Kind,false)+2+int(Heavy),Target.At,Strike.Live()?.37f:Heavy?.91f:.77f);
  ++Count;++Hits;Critical|=Crit;
  const FVector At=Target.At+(Origin-Target.At).GetSafeNormal()*22;
  F.Burst(At,Heavy?9:4,(Kind%2)==0);
  F.Flare(At,EdgeText::Color(Id)*2.7f,Heavy?61.f:32.f,.19f,2,1.9f);
  if(Heavy)F.TraceLight(At-Dir*58,At+FVector(0,0,66),Kind%5,3,.16f);
 }
 // A missed swing can flick a machine. Never redirect a strike that
 // found a hostile or pay melee sustain for hitting an object.
 const bool Parry=WakeEngines::Deflect(F,Origin,Dir,Stats.Reach);
 const bool Mechanism=!Parry&&!Candidates.HasFront&&!Count&&F.Opening.Pressure.Swing(F,Origin,Dir,Stats.Reach,Threshold,Id,Heavy);
 if(!Parry&&!Mechanism&&!Count)WallContact=Armature::TapCover(F,Id,Origin,Dir,Heavy);
 // Resolve the single contact after the full sweep, not once per victim.
 using EAnswer=ArsenalFeel::EContact;
 const EAnswer Answer=Count?EAnswer::Hit:Parry?EAnswer::Parry:Mechanism?EAnswer::Machine:
    WallContact?EAnswer::Cover:EAnswer::Miss;
 F.LineOps.Motors(F,ArsenalFeel::Blade(Id,Answer,Heavy,Strike.Live(),Strike.Counter(),Critical),true);
 if(!Count)Arts.Miss(F);
 if(Count){
  F.Calling.Signal(F,FluxTalents::EWhen::Melee);
  F.Pets.Strike(F,HitActor.Get(),HitAt);
  Flash=.32f;Chained=Count;F.BenchFX.CutUntil=F.Age+3.f;
  F.Shock=FMath::Max(F.Shock,Heavy?.37f:.16f);
  Recover(F,Count,Critical);
  Arts.Pay(F,*this,Result);
  if(Landed.Num()&&Arts.Flow.Swing.Paid&&!Strike.Paid){
   if(Armature::Echo(Strike.Mode()))Arts.Reply.Start(F,Arts.Flow.Swing,Stats,First,Dir,Landed[0]);
   else Arts.Rune.Start(F,Arts.Flow.Swing,Stats,First,Dir,Landed);
  }
 }
}
