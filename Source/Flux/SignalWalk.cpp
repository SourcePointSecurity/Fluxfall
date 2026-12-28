#include "Lightkeeper.h"
#include "Field.h"
#include "AudioFX.h"
#include "SignalPlan.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SignalWalk
{
 static bool Near(const AField& F,FVector At,double Radius)
 {
  const auto Feet=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
  return F.GetCharacterMovement()->IsMovingOnGround()&&!F.Slip.Traveling()&&
   FVector::DistSquared2D(Feet,At)<=Radius*Radius&&FMath::Abs(At.Z-Feet.Z)<46.&&
   !F.GetWorld()->LineTraceTestByChannel(Feet+FVector(0,0,84),At+FVector(0,0,67),
       ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 static FVector Receiver(const SignalPlan::FSite& Site,int Deck,int Pos)
 {
  return Site.Goal[Deck]+FVector(0,125*(Pos-1),144+(Pos==1?44:0));
 }
 static FLinearColor Dye(int Icon)
 {
  return Icon==0?FLinearColor(2.75f,.74f,.12f):Icon==1?FLinearColor(.08f,2.59f,1.73f):FLinearColor(.54f,.68f,3.55f);
 }
}

void FLightkeeper::Clear()
{
 for(auto& Part:Targets){
  if(Part.IsValid())Part->DestroyComponent();
  Part.Reset();
 }
 for(auto& Light:Lamps)Light.Reset();
}

void FLightkeeper::Clock(float Dt)
{
 for(float& Time:Rest)Time=FMath::Max(0.f,Time-Dt);
}

void FLightkeeper::Set(AField& F,bool Reload)
{
 Clear();Arrived=false;Launched=Sent=Secured=FloorHits=0;LastSound=-1;
 const int Deck=Ticket.Stage;
 Delay=Reload?.76f:1.48f;Pause=0;Trace=0;
 Puzzle.Tune(Deck,Ticket.Seed,Ticket.Epoch,Ticket.Frame,Hard());
 F.HasBoss=Deck==3;F.Spawn=99999;F.BossPending=false;F.Left=0;
 const auto* Site=SignalPlan::Read(F.GetWorld());
 if(!Site||!Signed(F)){Error(F);return;}
 SignalPlan::Set(F.GetWorld(),Deck,F.P->BeaconSecrets,false);
 if(!Reload){
  // Restore some health between floors. Keep ammunition, enemy drops and cooldowns.
  F.HP=FMath::Min(F.P->MaxHP(),F.HP+.27f*F.P->MaxHP());
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+32.f);
 }
 if(Deck==3){
  Arrived=true;
  MessageFor(TEXT("The keeper has heard you. Break his bells."),2.8f);
  return;
 }
 static const TCHAR* Names[]={TEXT("signal_bell"),TEXT("signal_needle"),TEXT("signal_wings")};
 for(int I=0;I<3;++I){
  const int Icon=Puzzle.Sockets[I];
  auto* Part=NewObject<UProceduralMeshComponent>(&F);
  Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);
  Part->SetCastShadow(false);
  Targets[I]=Part;Lamps[I]=Carillon::Load(Part,Names[Icon]);
  Part->SetWorldLocation(SignalWalk::Receiver(*Site,Deck,I));
  Part->RegisterComponent();
 }
 Show(F,0);
}

void FLightkeeper::Place(AField& F,FHostile& B)
{
 if(!Signed(F))return;
 const auto* Site=SignalPlan::Read(F.GetWorld());
 if(!Site)return;
 if(Ticket.Stage==3&&B.Type==33){
  B.Pos=B.Prev=Site->Boss;
  B.Attack=2.f;
 }else if(Ticket.Stage>=0&&Ticket.Stage<3){
  const int Base=2*Ticket.Stage;
  int Slot=Sent%2;
  auto Space=[&](int Index){
   const auto& At=Site->Spawn[Base+Index];
   double Value=FVector::DistSquared2D(At,F.GetActorLocation());
   for(const auto& Other:F.Bots)Value=FMath::Min(Value,FVector::DistSquared2D(Other.Pos,At));
   return Value;
  };
  if(Space(Slot)<780.*780.&&Space(1-Slot)>Space(Slot))Slot=1-Slot;
  B.Pos=B.Prev=Site->Spawn[Base+Slot];
  B.VaultGuard=Sent;B.Attack=FMath::Max(B.Attack,1.1f);
  if(Hard())B.Max*=1.20f;
  B.HP=B.Max;
 }
}

void FLightkeeper::Down(AField& F,const FHostile& B)
{
 if(!Signed(F)||F.Clear||F.Dead||F.HP<=0)return;
 if(Ticket.Stage==3){
  if(B.Type==33&&Sent==1&&B.CrownFight.IsValid()&&B.CrownFight->Keeper&&B.CrownFight->Verses>=3){
   Secured=1;SignalPlan::Set(F.GetWorld(),3,F.P->BeaconSecrets,true);
   F.Message(TEXT("Keeper down   /   Step into the light to claim your frame"),550);
  }
 }else if(B.VaultGuard>=0&&B.VaultGuard<Sent&&B.Type==SignalRiddle::Role(Ticket.Stage,B.VaultGuard,Hard())){
  ++Secured;
  if(Secured==SignalRiddle::Forces(Ticket.Stage,Hard())){
   MessageFor(TEXT("Resonators open. Shoot the lit symbol."),2.1f);
   Puzzle.Clock=Puzzle.Period()-.83f;
   FluxSound(F.GetWorld(),548);
  }
 }
}

void FLightkeeper::Show(AField& F,float Dt)
{
 if(!Puzzle.Live())return;
 Puzzle.Tick(Dt);
 const bool Open=Secured==SignalRiddle::Forces(Ticket.Stage,Hard());
 const int Playing=Open&&Puzzle.Listening()?Puzzle.Cursor:-1;
 for(int I=0;I<3;++I){
  const int Icon=Puzzle.Sockets[I];
  const bool Lit=Icon==Puzzle.Target()&&Open;
  if(auto* Lamp=Lamps[I].Get()){
   const float Gain=Lit?(Playing>=0?1.16f:.242f):Open?.079f:.021f;
   Lamp->SetVectorParameterValue(TEXT("Color"),SignalWalk::Dye(Icon)*Gain);
  }
  if(auto* Target=Targets[I].Get()){
   const float Size=Lit&&Playing>=0?1.08f:1.f;
   Target->SetWorldScale3D(FVector(Size));
  }
 }
 if(LastSound!=Playing&&Playing>=0&&Ticket.Stage>0){
  FluxSoundAtGain(F.GetWorld(),551+Puzzle.Target(),.31f);
 }
 LastSound=Playing;
}

void FLightkeeper::Channel(AField& F)
{
 if(!Puzzle.Live()||!Signed(F)||!F.Ready||F.Menu||F.Dead||F.Clear||F.Wait>0||F.HP<=0||
    !F.Eye||Secured!=SignalRiddle::Forces(Ticket.Stage,Hard()))return;
 const auto* Site=SignalPlan::Read(F.GetWorld());
 if(!Site)return;
 const auto Eye=F.Eye->GetComponentLocation(),Ray=F.GetControlRotation().Vector();
 if(FMath::Abs(F.GetActorLocation().Z-Site->Goal[Ticket.Stage].Z)>302.)return;
 int Slot=-1;double Best=1e12;
 for(int Index=0;Index<3;++Index){
  const auto At=SignalWalk::Receiver(*Site,Ticket.Stage,Index);
  const auto Delta=At-Eye;
  const double Along=Delta|Ray;
  const double R2=(Delta-Ray*Along).SizeSquared();
  if(R2>=Best||!SignalRiddle::Acquire(Along,R2,3770.))continue;
  if(F.GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
  Slot=Index;Best=R2;
 }
 if(Slot<0)return;
 const int Icon=Puzzle.Sockets[Slot];
 using E=SignalRiddle::EReply;
 const auto Answer=Puzzle.Fire(Icon);
 if(Answer==E::Ignore)return;
 ++Launched;
 if(Answer==E::OffBeat||Answer==E::Different){
  if(Trace<=0)FluxSoundAtGain(F.GetWorld(),554,.64f);
  Trace=.31f;
  MessageFor(Answer==E::Different?TEXT("Match the lit symbol. Notes kept."):TEXT("Wait for the bright sweep. Notes kept."),.86f);
  return;
 }
 const auto Target=SignalWalk::Receiver(*Site,Ticket.Stage,Slot);
 ++FloorHits;Notice=0;
 F.Flare(Target,SignalWalk::Dye(Icon),64.f,.29f,1,2.f,true);
 F.Burst(Target,7,true);
 FluxSound(F.GetWorld(),551+Icon);
 if(Answer==E::Solved){
  // Commit after the volley is resolved so a rejected or multi-pellet
  // trigger can never skip ahead into the next floor.
  Pause=.46f;
 }
}

bool FLightkeeper::Scribe(AField& F)
{
 const auto TraceSlip=Confluence::Observe(*F.P,Confluence::Beacon);
 if(!Signed(F)||Won||Secured!=1||!Pay(*F.P,Ticket,Reward))return false;
 F.Trek.BonusCard.Deposit(F,TraceSlip);
 Won=true;Travel=false;F.Clear=true;F.Wait=5.75f;F.ToastTime=0;
 F.Magic.EndPack();F.Left=0;F.BossPending=false;
 if(Reward.Gun==F.P->Equipped)F.RefreshSkin();
 F.Store();F.SavePending=false;FluxSound(F.GetWorld(),557);
 return true;
}

void FLightkeeper::Step(AField& F,float Dt)
{
 if(Won||Unbound)return;
 if(!Signed(F)){Error(F);return;}
 const auto* Site=SignalPlan::Read(F.GetWorld());
 if(!Site){Error(F);return;}
 const int Deck=Ticket.Stage;
 Trace-=Dt;Notice-=Dt;Hint+=Dt;
 for(int I=0;I<=Deck&&I<3;++I){
  if((F.P->BeaconSecrets&(1<<I))||!SignalWalk::Near(F,Site->Secret[I],145.))continue;
  if(BeaconBook::Collect(*F.P,Ticket,I)){
   F.SavePending=true;
   SignalPlan::Set(F.GetWorld(),Deck,F.P->BeaconSecrets,Deck==3&&Secured==1);
   F.Burst(Site->Secret[I]+FVector(0,0,56),21,true);
   MessageFor(FString::Printf(TEXT("Chart %d / 3   +60 weapon XP on return"),BeaconBook::Bits(F.P->BeaconSecrets)),2.4f);
   FluxSound(F.GetWorld(),556);
  }
 }
 if(Deck==3&&Secured){
  if(SignalWalk::Near(F,Site->Escape,199.)&&!Scribe(F))Error(F);
  return;
 }
 if(Deck<3){
  if(Puzzle.Reply==SignalRiddle::EReply::Solved){
   Pause-=Dt;
   if(Pause<=0){
    if(FloorHits!=Puzzle.Size||!BeaconBook::Advance(*F.P,Ticket)){Error(F);return;}
    F.Store();F.SavePending=false;
    Set(F,false);FluxSound(F.GetWorld(),555);
    if(F.SaveFail)MessageFor(TEXT("Checkpoint in memory only. Check free space."),3.4f);
    else if(Ticket.Stage<3)MessageFor(TEXT("Checkpoint saved   /   Follow the brass ramp marks."),2.7f);
   }
   return;
  }
  const auto& Goal=Site->Goal[Deck];
  const auto At=F.GetActorLocation();
  Arrived|=FMath::Abs(At.Z-Goal.Z)<181.&&FVector::DistSquared2D(At,Goal)<3450.*3450.;
  Show(F,Dt);
 }
 if(!Arrived)return;
 Delay-=Dt;
 const int Total=Deck==3?1:SignalRiddle::Forces(Deck,Hard());
 if(Sent<Total&&Delay<=0&&F.Bots.Num()<(Deck==3?1:Hard()?3:2)){
  const int Type=Deck==3?33:SignalRiddle::Role(Deck,Sent,Hard());
  if(Type<0){Error(F);return;}
  F.Left=1;F.AddBot(Type);++Sent;F.Left=0;
  Delay=Sent==1?.95f:1.7f;
 }
 if(Sent==Total&&F.Bots.IsEmpty()&&Secured!=Total){Error(F);return;}
}

void FLightkeeper::Technique(AField& F,int32 Gun,const FVector& Point)
{
 if(!F.P||!BeaconBook::Worn(*F.P,Gun)||F.P->Equipped!=Gun||F.Dead||F.HP<=0||F.Clear||F.Menu||((F.Proof.Active||F.Practice)&&!F.Proof.Exercise.Isolated(F)))return;
 const int Frame=BeaconBook::FrameFor(Gun);
 if(Rest[Frame]>0)return;
 const bool Prime=BeaconBook::Mastered(*F.P,Frame);
 if(Frame==0){
  bool Staggered=false;
  const double Radius=Prime?520.:411.;
  for(auto& B:F.Bots){
   if(B.Boss()||B.HP<=0||FVector::DistSquared(Point,B.At(90))>Radius*Radius)continue;
   if(F.GetWorld()->LineTraceTestByChannel(Point,B.At(90),ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
   Staggered=true;
   B.Stun=FMath::Max(B.Stun,Prime?1.20f:.83f);
   B.Wind=B.Dash=0;
   F.TraceLight(Point,B.At(87),5,4,.18f);
  }
  if(!Staggered)return;
  Rest[0]=Prime?4.f:5.f;
 }else if(Frame==1){
  if(F.DashCD<=0)return;
  F.DashCD=0;Rest[1]=Prime?5.f:7.f;
 }else{
  const int School=F.P->SpellSlot(0);
  if(School<0||School>=FArcCombat::Schools||
    (F.Magic.Mana>=F.Magic.MaxMana&&F.Magic.Cooldown[School]<=0.f))return;
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+(Prime?18.f:12.f));
  F.Magic.Cooldown[School]=FMath::Max(0.f,F.Magic.Cooldown[School]-(Prime?1.5f:1.f));
  Rest[2]=Prime?4.f:5.f;
 }
 if(F.Proof.Exercise.Enabled&&F.Proof.Current.Live())++F.Proof.Exercise.Run.FrameUses;
 F.Flare(Point,SignalWalk::Dye(Frame),Frame?87.f:286.f,.30f,2,1.9f,true);
 FluxSoundAtGain(F.GetWorld(),558+Frame,.79f);
}
