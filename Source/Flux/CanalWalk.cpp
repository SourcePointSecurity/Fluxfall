#include "EstuaryTravel.h"
#include "Field.h"
#include "AudioFX.h"
#include "BasinPlan.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

namespace CanalWalk
{
 static FVector Feet(const AField& F){
  return F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 }
 static bool Touch(FVector At,FVector Object,double Rad){
  return FMath::Abs(At.Z-Object.Z)<123.&&FVector::DistSquared2D(At,Object)<Rad*Rad;
 }
 static void Chime(AField& F,FVector At,int Sound,bool Rare=false){
  FluxSound(F.GetWorld(),Sound);
  F.Flare(At+FVector(0,0,14),Rare?FLinearColor(3.1f,.43f,1.53f):FLinearColor(.18f,2.8f,1.88f),124,.48f,0,2.4f,true);
  F.Burst(At+FVector(0,0,89),Rare?24:12,!Rare);
 }
}

void FEstuaryTravel::SignalWorld(AField& F)
{
 const auto& P=*F.P;
 BasinPlan::Set(F.GetWorld(),Area,Done,Boosted?2:(Area>=0&&!Guardian&&!Chest&&Done<3?1:0),
   P.EstuaryPaid,P.EstuaryFinds,P.EstuaryViews,Chest);
}

void FEstuaryTravel::Place(AField& F,FHostile& B)
{
 if(!EstuaryBook::Ward(Area)||!Active())return;
 const auto* Site=BasinPlan::Read(F.GetWorld());
 if(!Site)return;
 const auto& W=Site->Ward[Area];
 if(Guardian&&B.Type==33+Area){
  B.Pos=B.Prev=W.Elite;B.Attack=2.f;return;
 }
 // Start as far from the player as practicable. Use a different perch for
 // each guard in a wave, even when the player waits at a spawn.
 int Best=0;double Distance=-1.;
 for(int K=0;K<4;++K){
  const int I=(Slot+K)%4;
  double Fit=FVector::DistSquared2D(F.GetActorLocation(),W.Spawn[I]);
  for(const auto& Other:F.Bots)Fit=FMath::Min(Fit,1.35*FVector::DistSquared2D(Other.Pos,W.Spawn[I]));
  if(Fit>Distance){Distance=Fit;Best=I;}
 }
 B.Pos=B.Prev=W.Spawn[Best];Slot=(Best+1)%4;
 B.Attack=FMath::Max(B.Attack,1.2f);B.VaultGuard=Count;
 if(Boosted)B.HP=B.Max=B.Max*1.14f;
}

void FEstuaryTravel::Down(AField& F,const FHostile& B)
{
 if(!Legal(F)||!EstuaryBook::Ward(Area)||F.Clear||F.Dead||F.HP<=0||Chest)return;
 if(Guardian&&B.Type==33+Area){
  if(!EstuaryBook::Lock(*F.P,Ticket,Boosted)){Empty(F);return;}
  Guardian=false;Chest=true;SignalWorld(F);
  F.Store();Note(TEXT("Ward clear. Your chest is saved until collection."),3);
  FluxSound(F.GetWorld(),588);
 }else if(!Guardian&&B.VaultGuard>=0&&B.VaultGuard<Count)++Defeated;
}

void FEstuaryTravel::Escort(AField& F)
{
 static constexpr int Guard[3][6]={{0,1,3,2,4,7},{1,8,4,10,18,9},{3,7,8,17,1,15}};
 const int Front=F.Dice.RandRange(0,1);
 for(int I=0;I<2;++I){
  F.AddBot(Guard[Area][Done*2+(Front+I)%2]);++Count;
 }
 if(Boosted){F.AddBot(Area==0?27:Area==1?28:29);++Count;}
 F.Left=0;F.Spawn=99999;F.BossPending=false;
}

void FEstuaryTravel::Escalate(AField& F)
{
 if(Boosted||Done==3||Area<0)return;
 Boosted=true;Pressure=2.5f;SignalWorld(F);
 F.AddBot(Area==0?27:Area==1?28:29);++Count;
 F.Left=0;F.Spawn=99999;
 Note(TEXT("HEROIC   /   Extra guard. Dodge the red circles."),3.5f);
 CanalWalk::Chime(F,CanalWalk::Feet(F),586,true);
}

void FEstuaryTravel::Channel(AField& F)
{
 if(Area!=2||Done>=3||Hit||!Legal(F)||F.Dead||F.Menu||F.Wait>0||F.HP<=0||!F.Eye||F.Clear)return;
 const auto* Site=BasinPlan::Read(F.GetWorld());
 if(!Site)return;
 const FVector At=Site->Ward[2].Goal[Done]+FVector(0,0,170);
 const FVector Eye=F.Eye->GetComponentLocation(),Ray=F.GetControlRotation().Vector(),Delta=At-Eye;
 const double Along=Delta|Ray;
 if(Along<=0||Along>2800.||FMath::Abs(Delta.Z)>267.||(Delta-Ray*Along).SizeSquared()>64.*64.)return;
 if(F.GetWorld()->LineTraceTestByChannel(Eye,At,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return;
 Hit=true;++Signal;
 F.Flare(At,FLinearColor(4,2,.35f),155,.3f,0,1.7f);F.Burst(At,16,true);
}

void FEstuaryTravel::Complete(AField& F)
{
 ++Done;Hit=false;Charge=0;Cargo=false;
 CanalWalk::Chime(F,CanalWalk::Feet(F),587);
 SignalWorld(F);
 if(Done<3)Escort(F);
 else if(Defeated<Count)Note(TEXT("All three stations lit. Finish the remaining guards."),2.5f);
}

void FEstuaryTravel::Tip(AField& F)
{
 const auto TraceSlip=Confluence::Observe(*F.P,Confluence::Basin);
 if(!Pay(*F.P,Ticket,Last)){Empty(F);return;}
 F.Trek.BonusCard.Deposit(F,TraceSlip);
 F.Store();F.SavePending=false;CanalWalk::Chime(F,CanalWalk::Feet(F),588,Last.Hard);
 // No result screen in the gardens. Share the existing chest notice.
 const auto& Badge=F.Trek.BonusCard;
 if(Badge.Kind==Confluence::Basin&&Badge.Issued==F.Clock){
  Note(FString::Printf(TEXT("%s %s  +%d XP  +%d Alloy    /    Confluence %d/2"),
   Last.Owned?TEXT("Improved"):TEXT("New"),F.P->Gun(Last.Gun).Name,Last.WeaponXP,Last.Alloy,Badge.Bonus?2:1),5.f);
 }else{
  Note(FString::Printf(TEXT("%s   /   %s    +%d weapon XP    +%d alloy"),
  Last.Owned?TEXT("Improved"):TEXT("Acquired"),F.P->Gun(Last.Gun).Name,Last.WeaponXP,Last.Alloy),5.f);
 }
 Ticket={};Area=-1;Done=Slot=Count=Defeated=Signal=0;
 Guardian=Boosted=Chest=Cargo=Hit=false;Combo=Charge=Gust=Pressure=0;
 F.HP=F.P->MaxHP();Offers(*F.P);SignalWorld(F);
}

int FEstuaryTravel::Track(const AField& F)const
{
 if(Area>=0)return Area;
 const auto* Site=BasinPlan::Read(F.GetWorld());
 if(Site)for(int I=0;I<3;++I){
  if(!(F.P->EstuaryPaid&EstuaryBook::Bit(I))&&CanalWalk::Touch(CanalWalk::Feet(F),Site->Ward[I].Start,222.))return I;
 }
 return Select;
}

void FEstuaryTravel::Route(const AField& F)
{
 const auto* Site=BasinPlan::Read(F.GetWorld());
 if(!Site||!Active()){Path.Reset();return;}
 const int I=Track(F);
 const auto& W=Site->Ward[I];
 const auto Here=CanalWalk::Feet(F);
 Destination=W.Start;
 TargetText=BasinPlan::Name(I);
 if(Area<0){
  if(F.P->EstuaryPaid&EstuaryBook::Bit(I)){
   if(!(F.P->EstuaryViews&EstuaryBook::Bit(I))){Destination=Site->Vista[I];TargetText=TEXT("Overlook");}
   else{Destination=Site->Departure;TargetText=TEXT("Ferry");}
  }
 }else if(Chest){Destination=W.Chest;TargetText=TEXT("Chest");}
 else if(Done<3){
  Destination=W.Goal[Done];
  TargetText=FString::Printf(TEXT("%s %d"),I==0?TEXT("Rain"):I==1?TEXT("Relay"):TEXT("Coil"),1+Done);
 }else{
  TargetText=Guardian?FString(I==0?TEXT("Tiller"):I==1?TEXT("Nectarion"):TEXT("Thundersilk")):FString(TEXT("Guard"));
  Destination=W.Elite;
  double Best=1.e18;
  for(const auto& B:F.Bots){
   if(B.HP<=0||B.Cloaked)continue;
   const double R=FVector::DistSquared(Here,B.Pos);
   if(R<Best){Destination=B.Pos;Best=R;}
  }
 }
 Path.Build(F.Nav,Here,Destination,true);
}

void FEstuaryTravel::Step(AField& F,float Dt)
{
 if(!Active()||F.Dead||F.Clear)return;
 const auto* Site=BasinPlan::Read(F.GetWorld());
 if(!Site||!Legal(F)){Empty(F);return;}
 auto& P=*F.P;
 const auto Here=CanalWalk::Feet(F);
 if((Quiet-=Dt)<=0){Route(F);Quiet=.21f;}
 Notice=FMath::Max(0.f,Notice-Dt);Gust=FMath::Max(0.f,Gust-Dt);Combo=FMath::Max(0.f,Combo-Dt);
 if(CanalWalk::Touch(Here,Site->Departure,154.)){
  if(F.Aim>.79f){
   Rest+=Dt;
   if(Rest>=.72f){
    if(auto* PC=Cast<APlayerController>(F.Controller))Leave(F,*PC);
    return;
   }
  }else Rest=0;
 }else Rest=0;
 for(int I=0;I<9;++I){
  const bool Vista=I>=6;
  const int SlotId=Vista?I-6:I;
  const auto& Spot=Vista?Site->Vista[SlotId]:Site->Secret[SlotId];
  if(!CanalWalk::Touch(Here,Spot,Vista?211.:161.)||!EstuaryBook::Find(P,SlotId,Vista))continue;
  const int Ward=Vista?SlotId:I/2;
  CanalWalk::Chime(F,Spot,585);SignalWorld(F);
  F.Store();
  Note(EstuaryBook::Album(P,Ward)?FString::Printf(TEXT("Survey complete   /   %s chests gain bonus XP and alloy."),BasinPlan::Name(Ward)):
   FString::Printf(TEXT("%s   /   %d of 6 specimens    %d of 3 overlooks"),Vista?TEXT("Overlook logged"):TEXT("Specimen found"),
    EstuaryBook::Taken(P.EstuaryFinds),EstuaryBook::Total(P.EstuaryViews)),3.f);
 }
 if(Area<0){
  int Pad=-1;
  for(int I=0;I<3;++I)if(CanalWalk::Touch(Here,Site->Ward[I].Start,202.)){Pad=I;break;}
  if(Pad<0||F.Aim<.8f||(P.EstuaryPaid&EstuaryBook::Bit(Pad))){Charge=0;return;}
  if((Charge+=Dt)<.55f)return;
  Ticket=EstuaryBook::Enter(P,Pad);Charge=0;
  if(!Ticket.Match(P)){Note(TEXT("No eligible gift. Return to the junction and try again."));return;}
  Select=Area=Pad;Offer[Area]=Ticket.Id;
  CanalWalk::Chime(F,Here,584);SignalWorld(F);Escort(F);
  Note(TEXT("Step on the rose platform before station three to go Heroic."),3.6f);
  return;
 }
 const auto& W=Site->Ward[Area];
 if(Chest){
  if(CanalWalk::Touch(Here,W.Chest,183.))Tip(F);
  return;
 }
 if(Guardian)return;
 if(!Boosted&&Done<3&&CanalWalk::Touch(Here,W.Risk,152.))Escalate(F);
 if(Boosted&&FMath::Abs(Here.Z-W.Elite.Z)<148.&&(Pressure-=Dt)<=0){
  F.Zone(Here,232,12,1.55f);Pressure=5.2f;
 }
 if(Done<3){
  const auto& Goal=W.Goal[Done];
  if(Area==0){
   if(CanalWalk::Touch(Here,Goal,175.))Charge+=Dt;
   else Charge=FMath::Max(0.f,Charge-.28f*Dt);
   if(Charge>=1.65f)Complete(F);
  }else if(Area==1){
   // Carry pollen from one station to the next. Fast handoffs grant a small
   // heal and every delivery refreshes the dash. No timer can fail a run.
   if(CanalWalk::Touch(Here,Goal,169.)){
    const bool Quick=Done>0&&Combo>0;
    if(Quick)F.HP=FMath::Min(float(P.MaxHP()),F.HP+P.MaxHP()*.12f);
    F.DashCD=0;Gust=.8f;Combo=8;
    Complete(F);
    Cargo=Done<3;
    if(Cargo)Note(Quick?TEXT("Fast delivery   /   Health restored. Dash refreshed."):TEXT("Pollen secured   /   Deliver within 8s for health."),2.2f);
   }
  }else if(Hit)Complete(F);
 }
 if(Done==3&&Defeated>=Count&&F.Bots.IsEmpty()){
  Guardian=true;F.BossType=33+Area;F.AddBot(F.BossType);
  F.Left=0;F.Spawn=99999;F.BossPending=false;
  SignalWorld(F);
  Note(Area==0?TEXT("Tiller   /   Jump the low water wave."):Area==1?
   TEXT("Nectarion   /   Stay between the blossoms."):TEXT("Thundersilk   /   Leave the bright lanes."),3.6f);
 }
}
