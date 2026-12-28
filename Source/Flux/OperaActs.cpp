#include "OperaTravel.h"
#include "Field.h"
#include "AudioFX.h"
#include "TheatrePlan.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace SaltStage
{
 static FVector Foot(const AField& F){
  return F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 }
 static bool On(FVector Here,FVector There,double R){
  return FMath::Abs(Here.Z-There.Z)<125.&&FVector::DistSquared2D(Here,There)<R*R;
 }
 static FVector Seat(const TheatrePlan::FSite& S,int Act,int Index){
  if(Act==1&&Index<2)return S.Prelude[Index];
  if(Act==2&&!Index)return S.Prelude[2];
  return S.Goal[Act];
 }
 static bool Crossed(const TheatrePlan::FSite& S,FVector Feet,int Act){
  if(Act<1||Act>3||Feet.Z<S.Landing[Act].Z-137.)return false;
  if(Act==1)return Feet.X>430.&&Feet.Y<-1170.;
  if(Act==2)return Feet.Y>415.&&Feet.X>685.;
  return Feet.X< -420.&&Feet.Y>1190.;
 }
 static void Spark(AField& F,FVector At,bool Rare){
  const auto Ink=Rare?FLinearColor(3.8f,1.22f,.3f):FLinearColor(.19f,2.6f,2.f);
  F.Flare(At+FVector(0,0,12),Ink,182,.45f,0,1.76f,true);
  F.Burst(At+FVector(0,0,107),Rare?19:12,!Rare);
  FluxSound(F.GetWorld(),614);
 }
}

void FOperaTravel::Set(AField& F)
{
 TheatrePlan::Set(F.GetWorld(),Pass.Stage,F.P->OperaFound,Pass.Stage==Playbill::Chest);
}

void FOperaTravel::Place(AField& F,FHostile& B)
{
 const auto* Site=TheatrePlan::Read(F.GetWorld());
 if(!Site||House<0||House>3)return;
 if(B.Boss()){
  B.Pos=B.Prev=Site->Boss;B.Attack=2.f;return;
 }
 int Best=0;double Gap=-1;
 for(int K=0;K<6;++K){
  const int I=(SpawnKey+K)%6;
  const auto Candidate=Site->Spawn[House][I];
  double Dist=FMath::Min(4600.*4600.,FVector::DistSquared2D(F.GetActorLocation(),Candidate));
  for(const auto& Other:F.Bots)Dist=FMath::Min(Dist,1.3*FVector::DistSquared2D(Other.Pos,Candidate));
  if(Dist>Gap){Best=I;Gap=Dist;}
 }
 B.VaultGuard=Best;B.Pos=B.Prev=Site->Spawn[House][Best];
 B.Attack=FMath::Max(B.Attack,1.2f);
 if(Pass.Hard&&B.Type>1)B.HP=B.Max=B.Max*1.21f;
}

void FOperaTravel::StageFoe(AField& F,int Kind,int Where)
{
 SpawnKey=Where%6;
 F.AddBot(Kind);
 F.Left=0;F.Spawn=99999;F.BossPending=false;
 ++Sent;
}

void FOperaTravel::Pulse(AField& F)
{
 // Two house species lead each wave. Dressings rotate the support roles.
 // The final specialists arrive alone on Story or in a mixed Veteran wave.
 static constexpr int32 Guard[3][6]={{7,8,3,17,4,27},{2,16,10,9,15,28},{18,8,19,20,4,29}};
 const int Target=Playbill::Size(House,Pass.Hard);
 const int Batch=Hard()?5:4;
 const int Limit=FMath::Min(Sent+Batch,Target);
 const int Slot=F.Dice.RandRange(0,5);
 for(int I=0;Sent<Limit;++I){
  const int Kind=I<=1?((I+Wave+Pass.Show)%2):Sent==Target-1?
    Guard[Pass.Show][5]:Guard[Pass.Show][(I-2+Wave*2+House)%5];
  StageFoe(F,Kind,I+Slot);
 }
 ++Wave;Rest=2.35f;
}

void FOperaTravel::BeginAct(AField& F)
{
 House=FMath::Min(Pass.Stage,Playbill::Finale);
 F.HasBoss=Pass.Stage==Playbill::Finale;
 F.Left=0;F.BossPending=false;F.Spawn=99999;
 Passing=false;Ready=false;CastGate=false;
 Wave=Sent=Downed=Knots=Pulls=0;
 Clock=Rest=Hold=Marker=Flash=GateAge=PathAge=0;Grace=6.2f;
 Path.Reset();
 if(Pass.Stage==Playbill::Chest){
  Note(TEXT("Saved prize. Search all four rooms before taking it."),4);return;
 }
 if(House==Playbill::Finale){
  F.BossType=35;StageFoe(F,35,0);
  Note(TEXT("Choirmother   /   Break the gold batons, then shoot the heart."),3.3f);
 }else{
  Pulse(F);
  Note(House==0?TEXT("Clear the jetty, then fire at the brass chime."):
   House==1?TEXT("Stand on each lit mirror and hold aim to reflect the light."):
   TEXT("Shoot the chimes in sequence. Each hit stuns the guards."),3.8f);
 }
}

void FOperaTravel::Down(AField& F,const FHostile& B)
{
 if(!Signed(F)||F.Dead||F.Clear||F.HP<=0||Passing||Pass.Stage>=Playbill::Chest)return;
 if(B.Boss()&&House==3&&B.Type==35)Ready=true;
 else if(B.VaultGuard>=0)++Downed;
}

void FOperaTravel::Announce(AField& F)
{
 const auto* Site=TheatrePlan::Read(F.GetWorld());
 if(!Site||Knots>=Playbill::Knock(House))return;
 const auto At=SaltStage::Seat(*Site,House,Knots);
 SaltStage::Spark(F,At,false);
 ++Knots;Hold=0;PathAge=0;Flash=.55f;
 F.DashCD=0;
 if(House==1){
  F.HP=FMath::Min(float(F.P->MaxHP()),F.HP+F.P->MaxHP()*.12f);
  Note(TEXT("Mirror in tune   /   Dash ready and health restored."),1.9f);
 }else if(House==2){
  for(auto& B:F.Bots)if(!B.Boss()){B.Stun=FMath::Max(B.Stun,1.8f);B.Wind=0;}
  Note(TEXT("Overtone   /   Guards stunned. Dash ready."),1.6f);
 }
 if(House!=1)F.Burst(At+FVector(0,0,150),16,true);
}

void FOperaTravel::Channel(AField& F)
{
 if(!Signed(F)||Passing||F.Dead||F.Menu||!F.Eye||F.Wait>0||F.HP<=0||F.Clear||
    (House!=0&&House!=2)||Knots>=Playbill::Knock(House)||(House==0&&!Ready))return;
 const auto* Site=TheatrePlan::Read(F.GetWorld());if(!Site)return;
 const auto At=SaltStage::Seat(*Site,House,Knots)+FVector(0,0,150);
 const auto Eye=F.Eye->GetComponentLocation(),Ray=F.GetControlRotation().Vector(),Delta=At-Eye;
 const double Depth=Delta|Ray;
 const double Radius=FMath::Clamp(Depth*.023,62.,91.);
 if(Depth<=0||Depth>8900.||FMath::Abs(Delta.Z)>436.||(Delta-Ray*Depth).SizeSquared()>Radius*Radius)return;
 if(F.GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return;
 Announce(F);
}

void FOperaTravel::WinAct(AField& F)
{
 if(!F.Bots.IsEmpty()||!Playbill::Bank(*F.P,Pass,Clock))return;
 F.ClearHazards();F.DashCD=0;
 F.HP=FMath::Min(float(F.P->MaxHP()),F.HP+F.P->MaxHP()*.25f);
 Set(F);F.Store();GateAge=Hold=PathAge=0;Path.Reset();
 if(Pass.Stage==Playbill::Chest){
  BeginAct(F);Note(TEXT("Finale saved. Search for missing pearls or take your reward."),4);
 }else{
  Passing=true;
  const bool Fast=(F.P->OperaFast&Playbill::Flag(House))!=0;
  Note(F.SaveFail?TEXT("Save failed. Open the map and return to retry."):
    Fast?TEXT("Gate open   /   Pace bonus +210. Checkpoint saved."):TEXT("Gate open   /   Checkpoint saved."),2.7f);
 }
 AimPoint(F);
}

void FOperaTravel::AimPoint(const AField& F)
{
 const auto* Site=TheatrePlan::Read(F.GetWorld());if(!Site){Path.Reset();return;}
 const auto Here=SaltStage::Foot(F);
 const auto Old=Objective;
 Objective=Site->Goal[House];
 if(Pin>=0&&Pin<=Pass.Stage&&Pin<4&&!(F.P->OperaFound&Playbill::Flag(Pin)))Objective=Site->Secret[Pin];
 else{
  Pin=-1;
  if(Passing)Objective=Site->Landing[Pass.Stage];
  else if(Pass.Stage==Playbill::Chest)Objective=Site->Chest;
  else if(Knots<Playbill::Knock(House)&&(House!=0||Ready))Objective=SaltStage::Seat(*Site,House,Knots);
  else{
   double Near=1.e25;
   for(const auto& B:F.Bots){
    const double Dist=FVector::DistSquared(B.Pos,Here);
    if(!B.Cloaked&&B.HP>0&&Dist<Near){Objective=B.Pos;Near=Dist;}
   }
  }
 }
 Path.Build(F.Nav,Here,Objective,FVector::DistSquared(Old,Objective)<330.*330.);
}

void FOperaTravel::Step(AField& F,float Dt)
{
 if(!Active()||F.Menu||F.Dead||F.Clear)return;
 const auto* Site=TheatrePlan::Read(F.GetWorld());
 if(!Site||!Signed(F)){Abort(F);return;}
 auto& P=*F.P;
 const auto Here=SaltStage::Foot(F);
 Notice=FMath::Max(0.f,Notice-Dt);Flash=FMath::Max(0.f,Flash-Dt);
 if((PathAge-=Dt)<=0){AimPoint(F);PathAge=.23f;}
 for(int I=0;I<=Pass.Stage&&I<4;++I){
  if(!SaltStage::On(Here,Site->Secret[I],163.)||!Playbill::Collect(P,Pass,I))continue;
  SaltStage::Spark(F,Site->Secret[I],true);Set(F);F.Store();
  if(Pin==I)Pin=-1;
  AimPoint(F);
  Note(FString::Printf(TEXT("Pearl   %d / 4     +430 score    +40 weapon XP    +10 alloy"),Playbill::Number(P.OperaFound)),2.8f);
 }
 if(Passing){
  GateAge+=Dt;
  if(TheatrePlan::Open(F.GetWorld(),House)&&
    (SaltStage::On(Here,Site->Landing[Pass.Stage],340.)||SaltStage::Crossed(*Site,Here,Pass.Stage))){
   BeginAct(F);AimPoint(F);
  }
  return;
 }
 if(Pass.Stage==Playbill::Chest){
  if(F.Aim<.38f)CastGate=false;
  if(SaltStage::On(Here,Site->Chest,194.)&&!CastGate&&F.Aim>.78f){
   Hold+=Dt;
   if(Hold>=.54f){
    Hold=0;Confirm=false;Notice=0;Choosing=F.Menu=F.Chart=true;
    if(auto* PC=Cast<APlayerController>(F.Controller))Fence(F,*PC);
    FluxSound(F.GetWorld(),614);
   }
  }else Hold=0;
  return;
 }
 Clock+=Dt;
 if(House==3){
  if(Ready&&F.Bots.IsEmpty()){WinAct(F);return;}
  // A fresh duet answers each distinct boss phase. A burst crossing both
  // marks cannot cause an unbounded number of calls or stale phase adds.
  int Phase=0;
  for(const auto& B:F.Bots)if(B.Boss())Phase=B.CrownPhase;
  if(!Ready&&Pulls<Phase&&Pulls<2&&F.Bots.Num()<3&&(Rest-=Dt)<=0){
   ++Pulls;Rest=4.4f;
   StageFoe(F,(Pass.Show+Pulls)%2,Pulls*2);
   if(Hard())StageFoe(F,(Pass.Show+Pulls+1)%2,Pulls*2+1);
   Note(TEXT("Break the supporting chorus with critical hits."),2.6f);
  }
  return;
 }
 if(Sent<Playbill::Size(House,Pass.Hard)&&(Rest-=Dt)<=0&&F.Bots.Num()<=1)Pulse(F);
 Ready=Sent>=Playbill::Size(House,Pass.Hard)&&F.Bots.IsEmpty();
 if(Hard()&&!Ready&&(Grace-=Dt)<=0){
  // Veteran pressure at the player's previous position. Always leave a
  // clear opportunity to dodge instead of forcing a damage check.
  F.Zone(Here,214,11,1.65f);Grace=6.1f;
 }
 if(Knots<Playbill::Knock(House)&&(House!=0||Ready)){
  const auto Spot=SaltStage::Seat(*Site,House,Knots);
  if((Marker-=Dt)<=0){
   const bool Pad=House==1;
   F.Flare(Spot+FVector(0,0,Pad?10:150),FLinearColor(.24f,2.2f,1.6f),
     Pad?163.f:54.f,.53f,Pad?0:2,1.18f,Pad);
   Marker=.48f;
  }
  if(House==1){
   if(SaltStage::On(Here,Spot,181.)&&F.Aim>.75f)Hold+=Dt;
   else Hold=FMath::Max(0.f,Hold-Dt*.45f);
   if(Hold>=.85f)Announce(F);
  }
 }
 if(Ready&&Knots==Playbill::Knock(House))WinAct(F);
}
