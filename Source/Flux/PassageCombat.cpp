#include "PassageTravel.h"
#include "Field.h"
#include "AudioFX.h"
#include "PassagePlan.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace HighRoad
{
 static FVector Foot(const AField& F){
  return F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 }
 static bool On(FVector Here,FVector There,double R){
  return FMath::Abs(Here.Z-There.Z)<125.&&FVector::DistSquared2D(Here,There)<R*R;
 }
 static bool Crossed(const PassagePlan::FSite& S,const FVector& Feet){
  const FVector To=S.Landing-S.Gate;
  return Feet.Z>S.Landing.Z-143.&&FVector::DotProduct(Feet-S.Gate,To)>.36*To.SizeSquared2D();
 }
 static int32 Casts(const AField& F){
  int32 N=0;for(auto V:F.Magic.Casts)N+=V;return N;
 }
 static FLinearColor Ink(int32 D){
  return D==0?FLinearColor(.22f,2.3f,2.f):D==1?FLinearColor(3.3f,1.9f,.22f):FLinearColor(1.7f,.47f,3.3f);
 }
}

void FPassageTravel::Set(AField& F)
{
 PassagePlan::Set(F.GetWorld(),Mask,Heroic(),Ticket.Room>=2,Ticket.Room==3);
}

void FPassageTravel::Place(AField& F,FHostile& B)
{
 const auto* Site=PassagePlan::Read(F.GetWorld());
 if(!Site||!Active())return;
 if(B.Boss()){
  B.Pos=B.Prev=Site->Boss;B.Attack=2.f;return;
 }
 const auto* Spots=Ticket.Room==1?Site->Spawn:Site->FinalSpawn;
 int Best=0;double Gap=-1;
 for(int K=0;K<6;++K){
  const int I=(SpawnKey+K)%6;
  const auto Candidate=Spots[I];
  double Dist=FMath::Min(4450.*4450.,FVector::DistSquared2D(F.GetActorLocation(),Candidate));
  for(const auto& Other:F.Bots)Dist=FMath::Min(Dist,1.3*FVector::DistSquared2D(Other.Pos,Candidate));
  if(Dist>Gap){Best=I;Gap=Dist;}
 }
 B.VaultGuard=Best;B.Pos=B.Prev=Spots[Best];
 B.Attack=FMath::Max(B.Attack,1.25f);
 if(Heroic()&&B.Type>1)B.HP=B.Max=B.Max*1.2f;
}

void FPassageTravel::StageFoe(AField& F,int Kind,int Where)
{
 SpawnKey=Where%6;F.AddBot(Kind);
 F.Left=0;F.Spawn=99999;F.BossPending=false;++Sent;
}

void FPassageTravel::Pulse(AField& F)
{
 static constexpr int32 Guards[3][6]={{7,4,8,17,9,27},{2,15,16,19,10,28},{18,20,3,4,9,29}};
 const int Turn=PassageBook::Order(Sent);
 const int Size=PassageBook::Team(Turn);
 const int Start=F.Dice.RandRange(0,5);
 for(int I=0;I<Size;++I){
  const int Role=I==0?(Turn+Cut)%2:I==Size-1&&Turn==2?Guards[Area][5]:
   Guards[Area][(I+Cut%3+2*Turn)%5];
  StageFoe(F,Role,(Start+I)%6);
 }
 Rest=2.15f;
}

void FPassageTravel::Begin(AField& F)
{
 Passing=Ready=CastGate=Pin=false;
 F.HasBoss=Ticket.Room==2;F.BossPending=false;F.Spawn=99999;F.Left=0;
 Rest=Hold=Marker=Clock=PathAge=Flash=0;Grace=6.f;
 Path.Reset();Thrown=HighRoad::Casts(F);Stops=0;
 if(Ticket.Room==3){Note(TEXT("Order saved. Hold aim near the marked chest."),3.3f);return;}
 if(Ticket.Room==2){
  F.BossType=33+Area;StageFoe(F,F.BossType,0);
  Note(Area==0?TEXT("Ridgehook    /    Jump the cables. Move outside the diving wings."):
   Area==1?TEXT("The Gnomon    /    Move to the small hub on the floor."):
   TEXT("Raincut    /    Dodge the blades and watch for the echo."),3.8f);
  return;
 }
 Pulse(F);Note(TEXT("Shoot the first relay. Find the secret before the third for Heroic."),4.1f);
}

void FPassageTravel::Down(AField& F,const FHostile& B)
{
 if(!Signed(F)||F.Dead||F.Clear||F.HP<=0||Passing||Ticket.Room>2)return;
 if(B.Boss()&&Ticket.Room==2&&B.Type==33+Area)Ready=true;
 else if(B.VaultGuard>=0)++Dropped;
}

void FPassageTravel::Announce(AField& F)
{
 const auto* Site=PassagePlan::Read(F.GetWorld());
 const int I=PassageBook::Switch(Cut,Done);
 if(!Site||I<0||Ticket.Room!=1)return;
 const FVector At=Site->Switch[I];
 F.Flare(At+FVector(0,0,12),HighRoad::Ink(Area),197,.48f,0,1.82f,true);
 F.Burst(At+FVector(0,0,117),14,true);
 Mask|=1<<I;++Done;Hold=0;PathAge=0;Flash=.56f;Pin=false;
 F.DashCD=0;Set(F);
 if(!Area){
  F.HP=FMath::Min(float(F.P->MaxHP()),F.HP+F.P->MaxHP()*.12f);
  Note(TEXT("Cable charged   /   Dash ready and health restored."),1.8f);
 }else if(Area==1){
  for(auto& B:F.Bots)if(!B.Boss()){B.Stun=FMath::Max(B.Stun,1.65f);B.Wind=0;}
  Note(TEXT("Lens aligned   /   Guards stunned. Dash ready."),1.65f);
 }else{
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+27.f);
  Note(TEXT("Relay live   /   Mana restored. Dash ready."),1.8f);
 }
 Rest=1.32f;
}

void FPassageTravel::Channel(AField& F)
{
 if(!Signed(F)||Ticket.Room!=1||F.Dead||F.Menu||!F.Eye||F.Wait>0||F.HP<=0||F.Clear||
    (Done&&Area!=1)||Done>=3)return;
 const auto* Site=PassagePlan::Read(F.GetWorld());if(!Site)return;
 const auto At=Site->Switch[PassageBook::Switch(Cut,Done)]+FVector(0,0,150);
 const auto Eye=F.Eye->GetComponentLocation(),Ray=F.GetControlRotation().Vector(),Delta=At-Eye;
 const double Depth=Delta|Ray;
 const double Radius=FMath::Clamp(Depth*.023,60.,96.);
 if(Depth<=0||Depth>9400.||FMath::Abs(Delta.Z)>488.||(Delta-Ray*Depth).SizeSquared()>Radius*Radius)return;
 if(F.GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return;
 ++TriggerCount;Announce(F);
}

int32 FPassageTravel::Elapsed()const
{
 return PassageBook::Time(Ticket.TimeMs+FMath::RoundToInt(FMath::Min(86400.f,Clock)*1000.f));
}

float FPassageTravel::Ratio()const
{
 return Ticket.Room==3?1.f:Ticket.Room==2?.68f:Done*.205f;
}

void FPassageTravel::Win(AField& F)
{
 if(!F.Bots.IsEmpty()||Ticket.Room>2||!PassageBook::Stamp(*F.P,Ticket,
    FMath::Max(1,Elapsed()-Ticket.TimeMs),Found,Found))return;
 F.ClearHazards();F.DashCD=0;
 F.HP=FMath::Min(float(F.P->MaxHP()),F.HP+F.P->MaxHP()*.3f);
 Set(F);F.Store();Clock=Hold=PathAge=0;Path.Reset();
 if(Ticket.Room==3){
  Begin(F);
 }else{
  Passing=true;Pin=false;
  Note(F.SaveFail?TEXT("Save failed. Open the map and return to retry."):
    Heroic()?TEXT("Heroic gate open   /   Checkpoint saved."):TEXT("Gate open   /   Checkpoint saved."),2.7f);
 }
 AimPoint(F);
}

void FPassageTravel::AimPoint(const AField& F)
{
 const auto* Site=PassagePlan::Read(F.GetWorld());if(!Site){Path.Reset();return;}
 const auto Here=HighRoad::Foot(F),Old=Objective;
 if(Passing)Objective=Site->Landing;
 else if(Ticket.Room==3)Objective=Site->Chest;
 else if(Ticket.Room==1&&Done<3){
  Objective=Pin&&!Found?Site->Secret:Site->Switch[PassageBook::Switch(Cut,Done)];
 }else{
  Objective=Ticket.Room==1?Site->Gate:Site->Boss;
  double Near=1.e25;
  for(const auto& B:F.Bots)if(!B.Cloaked&&B.HP>0){
   const double Dist=B.Boss()?0.:FVector::DistSquared(B.Pos,Here);
   if(Dist<Near){Objective=B.Pos;Near=Dist;}
  }
 }
 Path.Build(F.Nav,Here,Objective,FVector::DistSquared(Old,Objective)<330.*330.);
}

void FPassageTravel::Step(AField& F,float Dt)
{
 if(!Active()||F.Menu||F.Dead||F.Clear)return;
 const auto* Site=PassagePlan::Read(F.GetWorld());
 if(!Signed(F)||!Site){Abort(F);return;}
 const auto Here=HighRoad::Foot(F);
 Notice=FMath::Max(0.f,Notice-Dt);Flash=FMath::Max(0.f,Flash-Dt);
 if((PathAge-=Dt)<=0){AimPoint(F);PathAge=.23f;}
 if(Passing){
  if(PassagePlan::Open(F.GetWorld())&&
    (HighRoad::On(Here,Site->Landing,326.)||HighRoad::Crossed(*Site,Here))){
   Begin(F);AimPoint(F);
  }
  return;
 }
 if(Ticket.Room==3){
  if(F.Aim<.38f)CastGate=false;
  if(HighRoad::On(Here,Site->Chest,206.)&&!CastGate&&F.Aim>.78f){
   Hold+=Dt;
   if(Hold>=.54f){
    Hold=0;Confirm=false;Notice=0;Choosing=F.Menu=F.Chart=true;
    if(auto* PC=Cast<APlayerController>(F.Controller))Fence(F,*PC);
    FluxSound(F.GetWorld(),614);
   }
  }else Hold=0;
  return;
 }
 Clock=FMath::Min(86400.f,Clock+Dt);
 if(Ticket.Room==2){
  if(Ready&&F.Bots.IsEmpty()){Win(F);return;}
  int Phase=0;for(const auto& B:F.Bots)if(B.Boss())Phase=B.CrownPhase;
  if(!Ready&&Pulls<Phase&&Pulls<2&&F.Bots.Num()<3&&(Rest-=Dt)<=0){
   ++Pulls;Rest=4.6f;
   StageFoe(F,(Area+Pulls)%2,Pulls*2);
   if(Heroic())StageFoe(F,Area==1?7:Area==0?8:4,Pulls*2+1);
  }
  return;
 }
 // The count of issued guards is monotone. Activating multiple relays
 // quickly can neither skip a squad nor drop more than six at a time.
 if(PassageBook::Reinforce(Sent,Done,F.Bots.Num())&&(Rest-=Dt)<=0)Pulse(F);
 if(PassageBook::Exit(Sent,Done,F.Bots.Num())){Win(F);return;}
 const bool Pressed=HighRoad::Casts(F)>Thrown;
 Thrown=HighRoad::Casts(F);
 if(Heroic()&&F.Bots.Num()&&(Grace-=Dt)<=0){
  F.Zone(Here,202,11,1.72f);Grace=6.15f;
 }
 if(Done>=3)return;
 const auto At=Site->Switch[PassageBook::Switch(Cut,Done)];
 const bool Secret=!Found&&HighRoad::On(Here,Site->Secret,190.);
 if(Secret){
  if(F.Aim>.77f)Hold+=Dt;else Hold=0;
  if(Hold>=.78f){
   Found=true;Hold=0;Pin=false;
   F.Burst(Site->Secret+FVector(0,0,119),23,false);
   F.Flare(Here+FVector(0,0,14),FLinearColor(4.f,1.4f,.16f),224,.56f,0,1.83f,true);
   Set(F);AimPoint(F);
   Note(TEXT("Heroic engaged    /    Evade pressure strikes. Win to unlock a weapon finish."),3.1f);
  }else Note(TEXT("Hold LT / right mouse to enter Heroic."),.29f);
  return;
 }
 const bool Ground=Done>0&&Area!=1;
 if((Marker-=Dt)<=0){
  F.Flare(At+FVector(0,0,Ground?10:150),HighRoad::Ink(Area),Ground?171.f:54.f,
   .54f,Ground?0:2,1.17f,Ground);
  Marker=.5f;
 }
 if(!Ground){Hold=0;return;}
 const bool Near=HighRoad::On(Here,At,202.);
 if(Near){
  if((!Area&&F.Slide>0)||(Area==2&&Pressed)){
   ++Stops;Announce(F);return;
  }
  Hold=F.Aim>.75f?Hold+Dt:0.f;
  if(Hold>=1.05f)Announce(F);
 }else Hold=0;
}
