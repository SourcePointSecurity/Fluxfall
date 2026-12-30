#include "Stronghold.h"
#include "WardenCrest.h"
#include "Field.h"
#include "Campaign.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

static_assert(FluxRun::BossCount==Driftbound::Cards);

bool FStronghold::Mode(const AField& F)const
{
 return F.P&&F.P->JourneyId==1&&!F.Practice&&!F.Proof.Active;
}

int32 FStronghold::Boss(int32 Route)const
{
 return FluxRun::BossOrder[Plan.Warden(Route)];
}

int32 FStronghold::Target(const UFluxSave& P,int32 Route)const
{
 if(Route==Driftbound::Collection)return Find>=0?Find:P.Equipped;
 return P.Owned.IsValidIndex(Chosen)?P.Owned[Chosen]:P.Equipped;
}

int32 FStronghold::Objective(const UFluxSave& P)const
{
 return Plan.Task(Driftbound::Signed(P)?P.TrekLane:Lane);
}

void FStronghold::Bind(AField& F)
{
 Arch.Reset();
 Crown.Reset();
 *this=FStronghold{};
 if(!Mode(F))return;
 auto& P=*F.P;
 Driftbound::Repair(P);ReserveStudy::Repair(P);
 Crownfall::Repair(P);
 Confluence::Repair(P);
 Wakecraft::Repair(P);Wake.Bind(P);
 Room=P.Wave;
 Pending=!Driftbound::Signed(P);
 Plan.Deal(P.CampaignSeed,Room,Driftbound::FreshDeck(P));
 if(Pending){
  Find=Driftbound::Scout(P);Reserve.Deal(P,Find);
  Chosen=P.Owned.IndexOfByKey(P.Equipped);
 }else Lane=P.TrekLane;
 F.NextBoss=Driftbound::End(Room);
 F.HasBoss=Plan.Room==3;
 F.BossPending=!F.HasBoss;
 F.BossType=FluxRun::BossOrder[Plan.Foe(Lane)];
}

bool FStronghold::Choosing(const AField& F)const
{
 return Pending&&Mode(F)&&F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0;
}

bool FStronghold::Live(const AField& F)const
{
 return !F.Aviary.Active()&&Room>0&&!Pending&&Mode(F)&&Room==F.P->Wave&&F.Ready&&!F.Menu&&
  !F.Dead&&!F.Clear&&F.Wait<=0&&F.HP>0;
}

void FStronghold::Leave(AField& F,APlayerController& PC)
{
 F.Quick.Fence(F,PC);
 F.PadFeel.Exit(F,PC);
 F.Stick=F.Drift=FVector2D::ZeroVector;
 F.PadFeel.TriggerHeld=F.Firing=false;
 F.LineOps.Cancel();F.Vector.Cancel();F.Kiln.Cancel();
 F.Glass.Cancel();F.Lode.Cancel();F.Brass.Cancel();F.Aurora.Cancel();
 F.GetCharacterMovement()->StopMovementImmediately();
}

bool FStronghold::Input(AField& F,APlayerController& PC,float Dt)
{
 if(!Choosing(F))return false;
 auto& P=*F.P;
 if(Lane!=Driftbound::Collection||Find>=0)Reserve.Close();
 if(Reserve.Changed(P,Find)){
  if(Reserve.Open)Neutral=false;
  Reserve.Deal(P,Find);
 }
 auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 auto Held=[&](FKey Pad,FKey Key){return PC.IsInputKeyDown(Pad)||PC.IsInputKeyDown(Key);};
 // A held deploy/start input is never consent to a prize. The two stages
 // also isolate a button edge shared with controller reconnection.
 if(!Neutral){
  Hunts.Pull={};
  Wake.Pointer.Fence();
  Neutral=!Held(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)&&!PC.IsInputKeyDown(EKeys::Enter)&&
    !Held(EKeys::Gamepad_FaceButton_Right,EKeys::Escape);
  return true;
 }
 if(Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)){
  if(Reserve.Open){
   Reserve.Close();Neutral=false;Repeat=0;FluxSound(F.GetWorld(),13);return true;
  }
  F.ReturnHome();
  Leave(F,PC);
  return true;
 }
 if(F.IsleRun.Board(F,PC))return true;
 const bool MouseDesk=F.IsleRun.Offer(F);
 if(MouseDesk&&(F.Pointer.Hit(65,162,562,337)||F.Pointer.Hit(653,162,562,337))){
  Lane=F.Pointer.X<640?Driftbound::Collection:Driftbound::Temper;
  FluxSoundAtGain(F.GetWorld(),13,.48f);return true;
 }
 if(MouseDesk&&F.Pointer.Hit(920,652,306,46)){
  F.ReturnHome();Leave(F,PC);return true;
 }
 if(Hunts.FromBoard(F,PC))return true;
 if(Wake.Input(F,PC,Dt)){Repeat=0;RepeatTime=0;return true;}
 const float Move=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 if(FMath::Abs(Move)<.35f)StickReady=true;
 const bool Flick=StickReady&&FMath::Abs(Move)>.7f;
 const bool Left=Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||PC.WasInputKeyJustPressed(EKeys::A);
 const bool Right=Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||PC.WasInputKeyJustPressed(EKeys::D);
 if(Left||Right||Flick){
  StickReady=false;Repeat=0;RepeatTime=0;
  if(!Left||!Right){
   const int Requested=(Left||(!Right&&Move<0))?Driftbound::Collection:Driftbound::Temper;
   if(Requested==Driftbound::Collection&&Lane==Requested&&Find<0)Reserve.Toggle();
   else Reserve.Close();
   Lane=Requested;
  }
  FluxSound(F.GetWorld(),13);return true;
 }
 const bool Prev=Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q);
 const bool Next=Tap(EKeys::Gamepad_RightShoulder,EKeys::E);
 const bool Pin=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::F);
 const bool PageUp=Tap(EKeys::Gamepad_DPad_Up,EKeys::Up);
 const bool PageDown=Tap(EKeys::Gamepad_DPad_Down,EKeys::Down);
 if(Reserve.Open&&(Prev||Next||Pin||PageUp||PageDown)){
  const bool Back=Prev||PageUp,Forward=Next||PageDown;
  if(Pin&&!Back&&!Forward)Reserve.NextPin(P);
  else if(!Pin&&Back!=Forward)Reserve.Step(Back?-1:1);
  Repeat=0;RepeatTime=0;FluxSound(F.GetWorld(),13);return true;
 }
 if(PageUp||PageDown){
  Lane=Driftbound::Temper;
  const int N=P.Owned.Num();
  if(N>0&&PageUp!=PageDown)Chosen=(FMath::Max(0,Chosen)+N*10+(PageDown?10:-10))%N;
  Repeat=0;FluxSound(F.GetWorld(),13);return true;
 }
 const int HeldStep=int(Held(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Held(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 // Only the edge knows Prev. On a later repeat use the signed held
 // direction. Opposing inputs cancel, including a second shoulder edge.
 if((Prev&&Next)||((Prev||Next)&&!HeldStep&&
    Held(EKeys::Gamepad_LeftShoulder,EKeys::Q)&&Held(EKeys::Gamepad_RightShoulder,EKeys::E))){
  Repeat=0;RepeatTime=0;return true;
 }
 if(Repeat!=HeldStep){Repeat=0;RepeatTime=0;}
 RepeatTime-=Dt;
 if(Prev||Next||Pin||(Repeat&&RepeatTime<=0)){
  Lane=Driftbound::Temper;
  const int N=P.Owned.Num();
  const int Delta=Pin?1:Prev?-1:Next?1:Repeat;
  if(N>0){
   for(int I=1;I<=N;I++){
    const int Idx=(FMath::Max(0,Chosen)+N+I*Delta)%N;
    if(!Pin||P.Roll(P.Owned[Idx]).Favorite){Chosen=Idx;break;}
    if(I==N)Chosen=P.Owned.IndexOfByKey(P.Equipped);
   }
  }
  if(Prev||Next||Pin){Repeat=Pin?0:HeldStep;RepeatTime=.38f;FluxSound(F.GetWorld(),13);}
  else RepeatTime=.085f;
  return true;
 }
 if(!HeldStep&&(Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::SpaceBar)||PC.WasInputKeyJustPressed(EKeys::Enter)||(MouseDesk&&F.Pointer.Hit(60,652,422,46)))){
  if(Reserve.Open){
   if(!ReserveStudy::Sign(P,Reserve.Pick())){
    Find=Driftbound::Scout(P);Reserve.Deal(P,Find);Neutral=false;return true;
   }
   Reserve.Close();
  }else if(!Driftbound::Book(P,Lane,Target(P,Lane)))return true;
  P.WakeTrack=Wake.Pick;
  Pending=false;
  F.BossType=FluxRun::BossOrder[Plan.Foe(Lane)];
  const bool Scored=F.Vigil.Sign(F);
  F.IsleRun.Sign(F,Scored);
  Crownfall::Sign(P,Scored);
  Leave(F,PC);F.Store();
  if(Scored){F.Sector();F.Trek.Leave(F,PC);}
  F.Message(Aim(F),17);
 }
 return true;
}

float FStronghold::Health()const
{
 return Room>0&&Plan.Room==3?1.f+.01f*Driftbound::Extra(Room):1.f;
}

bool FStronghold::RegularWarden(const AField& F)const
{
 return !F.Aviary.Active()&&F.HasBoss&&Plan.Room==3&&Mode(F)&&Room==F.P->Wave&&!Pending&&Driftbound::Signed(*F.P)&&
  !F.Vigil.Active&&!F.Summit.Active()&&!F.Dungeon.Active()&&!F.Lantern.Active()&&!F.Estuary.Active()&&
  !F.Opera.Active()&&!F.Passage.Active()&&!F.Redoubt.Active()&&F.BossType==Boss(F.P->TrekLane);
}

void FStronghold::PrimeEncore(const AField& F,WardenEncore::EAction Action,bool OpenedByThisCast)
{
 if(Encore.Read(F.Age)!=WardenEncore::EStage::Ready||!Live(F)||!RegularWarden(F))return;
 if(!F.Bots.ContainsByPredicate([&](const FHostile& B){return B.Type==F.BossType&&B.Boss()&&!B.CrownFight&&B.HP>0;}))return;
 Encore.Commit(F.Age,Action,true,true,OpenedByThisCast);
}

void FStronghold::ManualNova(const AField& F)
{
 PrimeEncore(F,WardenEncore::EAction::ManualNova,false);
}

void FStronghold::Mark(AField& F)
{
 if(!Progress.Try(Objective(*F.P),F.HasBoss,Driftbound::Count(F.P->TrekSeals),F.Age))return;
 if(RegularWarden(F))Encore.Opened(F.Age,true);
 // Use a distinct one-time completion cue. The HUD displays the timed opening.
 if(F.HasBoss&&F.Vigil.Active)F.Vigil.OpenWard();
 if(!F.HasBoss)FluxSound(F.GetWorld(),17);
 else FluxSound(F.GetWorld(),13);
}

void FStronghold::Contact(AField& F,const FHostile& Enemy,float& Amount,bool Crit)
{
 if(!Live(F)||Amount<=0||Enemy.HP<=0||(F.HasBoss&&!Enemy.Boss()))return;
 if(Arch.Visible)Arch.Hit(F,Enemy,Amount);
 const int Goal=Objective(*F.P);
 const float Range=Goal==Driftbound::Close||Goal==Driftbound::Distance?
  float(FVector::Dist(F.GetActorLocation(),Enemy.Pos)):0.f;
 if(Driftbound::Match(Goal,Range,Crit,false))Mark(F);
 if(F.HasBoss)Amount*=Progress.Scale(F.Age);
 if(Crown.Awake)Amount*=Crown.Scale(F,Enemy,Crit);
 if(Encore.Loaded&&Enemy.Type==F.BossType&&!Enemy.CrownFight&&RegularWarden(F)){
  // Mirror the half-health gate. AField::Damage still applies the final clamp.
  const float Floor=!Enemy.Enraged&&Room>=24&&Enemy.HP>Enemy.Max*.5f?Enemy.Max*.5f:0.f;
  const float Bonus=Encore.Spend(F.Age,true,Progress.OpenUntil,Driftbound::Count(F.P->TrekSeals),
   F.ChallengeTier,Enemy.HP,Enemy.Max,Floor,Amount);
  Amount+=Bonus;
  if(Bonus>0)FluxSoundAtGain(F.GetWorld(),743,.47f);
 }
}

void FStronghold::Spell(AField& F)
{
 F.Summit.Spell(F);
 if(F.Vigil.Active)F.Vigil.Spell(F);
 if(!Live(F))return;
 if(Crown.Awake)Crown.Cast(F);
 if(Objective(*F.P)!=Driftbound::Arcana){
  PrimeEncore(F,WardenEncore::EAction::Spell,false);
  return;
 }
 if(F.HasBoss&&!F.Bots.ContainsByPredicate([](const FHostile& B){return B.Boss()&&B.HP>0;}))return;
 const float Before=Progress.OpenUntil;
 Mark(F);
 PrimeEncore(F,WardenEncore::EAction::Spell,Progress.OpenUntil>Before);
}

void FStronghold::Finish(AField& F)
{
 if(!Mode(F)||!Room||Room!=F.P->Wave||Pending||F.HP<=0||F.Dead||!F.Clear||!F.Ready)return;
 auto& P=*F.P;
 if(!Driftbound::Signed(P))return;
 const int Trainee=ReserveStudy::Read(P);
 if(!F.HasBoss){
  Arch.Finish(F);
  if(Driftbound::Record(P,Progress.Score>=Driftbound::Need(Objective(P))))
   Receipt=FString::Printf(TEXT("Seal earned   /   %d of 3   /   Warden opening now %ds"),Driftbound::Count(P.TrekSeals),Driftbound::Seconds(Driftbound::Count(P.TrekSeals)));
  else Receipt=FString::Printf(TEXT("%s next   /   %d seals banked"),Plan.Room==2?FluxRun::Name(Boss(P.TrekLane)):TEXT("New district"),Driftbound::Count(P.TrekSeals));
  if(Trainee>=0)Receipt+=FString::Printf(TEXT("   /   Reserve   %s   +%d XP on victory"),
   P.Gun(Trainee).Name,ReserveStudy::XP(Driftbound::Count(P.TrekSeals)));
  F.Vigil.Finish(F);
  return;
 }
 int32 Gain=0,Metal=0;
 const auto Weave=Wakecraft::Offer(P,P.WakeTrack,Driftbound::Count(P.TrekSeals));
 const int Before=Trainee>=0?P.GunXP[Trainee]:0;
 const int Points=Trainee>=0?ReserveStudy::Budget(P.GunLevel(Trainee)):0;
 // Claim only on a full, ordinary, signed Keep clear. A kill followed
 // by a death among the escorts has not yet paid for this contract.
 const bool Eligible=RegularWarden(F)&&F.BossPact.Defeated&&F.BossPact.Warden;
 const int Id=P.TrekPay(Gain,Metal,Fresh);
 if(Id<0)return;
 if(Eligible&&Crown.Active())Crown.Finish(F);
 Wake.Reward(F,Weave);
 F.Vigil.Finish(F,Id);
 Receipt=FString::Printf(TEXT("%s  /  %s %s  /  +%d XP   +%d Alloy"),
  Fresh?TEXT("Found"):TEXT("Trained"),P.RarityName(Id),P.Gun(Id).Name,Gain,Metal);
 if(P.TrekLane==Driftbound::Collection&&!Fresh)Receipt+=TEXT("   /   Spell study");
 if(Trainee>=0){
  const int Bonus=P.GunXP[Trainee]-Before;
  const int Mk=P.GunLevel(Trainee);
  const int Earned=ReserveStudy::Budget(Mk)-Points;
  ReserveReceipt=FString::Printf(TEXT("%s   +%d XP   /   MK %d"),P.Gun(Trainee).Name,Bonus,Mk);
  if(Earned>0)ReserveReceipt+=FString::Printf(TEXT("   /   +%d talent %s"),Earned,Earned==1?TEXT("point"):TEXT("points"));
  if(F.Vigil.Active)Receipt=FString::Printf(TEXT("%s +%d XP   +%d Alloy   /   Reserve   %s +%d XP"),
   P.Gun(Id).Name,Gain,Metal,P.Gun(Trainee).Name,Bonus);
 }
 if(Eligible){
  const auto& Score=F.BossPact.Score;
  const auto R=WardenCrest::Collect(P,FluxRelic::Core(F.BossType),Id,Encore.SpentOnce,
    Score.Clean()&&Score.Goal==2,Score.Cancelled);
  if(R.Repeat||R.Gain){
   const FString Head=R.Repeat?TEXT("Reprise"):R.Finish?TEXT("Complete"):
      FString::Printf(TEXT("%d of 6"),WardenCrest::Count(R.After));
   CrestReceipt=FString::Printf(TEXT("%s  /  %s    +%d XP    +%d Alloy"),*Head,P.Gun(Id).Name,R.Training,R.Metal);
   if(R.Sparks)CrestReceipt+=FString::Printf(TEXT("    +%d %s"),R.Sparks,R.Sparks==1?TEXT("spark"):TEXT("sparks"));
  }
 }
}
