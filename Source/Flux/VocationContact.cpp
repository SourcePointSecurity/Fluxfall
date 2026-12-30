#include "VocationCast.h"
#include "Field.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

int FPathCast::Pick(AField& F,FVector From,float Reach,FTarget Skip,bool AimOnly)const
{
 if(Reach<1)return -1;
 int Best=-1;double Score=4;
 const auto Facing=F.GetControlRotation().Vector();
 for(int I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];
  if(!B.Actor||B.Actor==Skip.Get()||B.HP<=0||B.Pos.Z< -1400.)continue;
  const auto End=Wildhunt::Body(B),Delta=End-From;
  if(Delta.SizeSquared()>double(Reach)*Reach)continue;
  const double Dot=Delta.GetSafeNormal()|Facing;
  if(AimOnly&&Dot<.69)continue;
  const double Distance=Delta.Size()/Reach;
  const double Rank=AimOnly?(1-Dot)*2+Distance*.17:Distance;
  if(Rank<Score&&F.Calling.Visible(F,From,End,B.Actor)){Best=I;Score=Rank;}
 }
 return Best;
}
FPathCast::FGrant FPathCast::Status()const
{
 FGrant G;
 switch(Tone()){
 case ETone::Steel:G.Stun=.11f;break;
 case ETone::Fire:G.Burn=1.64f;break;
 case ETone::Frost:G.Chill=1.81f;break;
 case ETone::Volt:G.Arc=1.67f;break;
 case ETone::Light:G.Stun=.18f;break;
 case ETone::Shadow:G.Chill=.55f;break;
 case ETone::Growth:G.Stun=.33f;break;
 case ETone::Gravity:G.Impulse=-.48f;break;
 case ETone::Water:G.Soak=3.2f;break;
 default:break;
 }
 return G;
}
bool FPathCast::Touch(AField& F,int Index,FVector From,float Scale,const FGrant& Buff,bool Ray)
{
 if(!F.Bots.IsValidIndex(Index)||F.Calling.Resolving||F.Calling.Work.Num()>=48)return false;
 const auto& B=F.Bots[Index];
 if(!B.Actor||B.HP<=0||B.Pos.Z< -1400.)return false;
 const auto To=Wildhunt::Body(B);
 if(!F.Calling.Visible(F,From,To,B.Actor))return false;
 F.Calling.Enqueue(B,From,Scale,Buff);
 if(Ray)Link(F,From,To,FMath::Clamp(Scale*1.5f,.72f,1.54f));
 if(!Auxiliary){
  Last=To;Prior=B.Actor;Target=To;
  if(Hits==0)++Landed;
  if(Scale>0&&Hits%3==0){
   if(Tone()==ETone::Light)F.Calling.Recover(F,0,.058f);
   if(Tone()==ETone::Shadow)F.Calling.Recover(F,.009f);
  }
  ++Hits;++HitsTotal;
 }else ++FocusHits;
 return true;
}
int FPathCast::Burst(AField& F,FVector Spot,float Radius,float Scale,const FGrant& Buff,float Cone,int Limit)
{
 int Done=0;
 const auto Now=F.GetControlRotation().Vector().GetSafeNormal2D();
 for(int I=0;I<F.Bots.Num()&&Done<Limit;++I){
  const auto& B=F.Bots[I];
  if(!B.Actor||B.HP<=0||B.Pos.Z< -1400.)continue;
  const auto D=Wildhunt::Body(B)-Spot;
  if(D.SizeSquared()>double(Radius)*Radius||(D.GetSafeNormal2D()|Now)<Cone)continue;
  if(Touch(F,I,Spot,Scale,Buff,false))++Done;
 }
 return Done;
}
void FPathCast::Beam(AField& F,FVector From,FVector To,float Scale,const FGrant& Buff,float Radius,int Limit)
{
 FHitResult Wall;
 FCollisionQueryParams Q(NAME_None,false,&F);
 if(F.GetWorld()->LineTraceSingleByChannel(Wall,From,To,ECC_Visibility,Q))To=Wall.ImpactPoint;
 FVector Dir=(To-From).GetSafeNormal();
 const int Obstacle=F.Squad.PanelHit(From,Dir,float(FVector::Distance(From,To)));
 if(Obstacle>=0)return;
 Link(F,From,To,1.52f);
 int Done=0;
 for(int I=0;I<F.Bots.Num()&&Done<Limit;++I){
  const auto& B=F.Bots[I];
  if(!B.Actor||B.HP<=0||B.Pos.Z< -1400.)continue;
  const auto P=Wildhunt::Body(B);
  if(FMath::PointDistToSegment(P,From,To)>Radius)continue;
  if(Touch(F,I,From,Scale,Buff,false))++Done;
 }
}
FVector FPathCast::Point(AField& F,ESite Where)const
{
 const auto Here=F.GetActorLocation();
 switch(Where){
 case ESite::Caster:return Here;
 case ESite::Origin:return Origin;
 case ESite::Aim:return Aim;
 case ESite::Last:return Last;
 case ESite::Pet:return F.Pets.Playing(F)?F.Pets.Source(F):Here;
 case ESite::Nearby:{
  const int I=Pick(F,Here,Art().Reach);
  return I>=0?Wildhunt::Body(F.Bots[I]):Aim;
 }
 case ESite::Left:case ESite::Right:{
  const FVector Edge=Aim+Side*(Where==ESite::Left?-236.:236.);
  return F.Calling.Visible(F,Aim,Edge)?Edge:Aim;
 }
 default:return Here;
 }
}
void FPathCast::Trigger(AField& F,EBeat Beat)
{
 const int Flag=1<<int(Beat);
 if(Stamps&Flag)return;
 Stamps|=Flag;
 // Impact is also called at the end of a miss to settle delayed effects.
 // A first-contact seal requires a real hit and this stamp spends it once.
 if(Beat==EBeat::Impact&&Hits>0&&FluxClasses::Extended(Plan.Id)){
  FGrant Seal;
  Seal.Award(FluxArts::Contact(Plan.Icon));
  F.Calling.Supply(F,Seal);
 }
 if(Plan.Main.At==Beat&&Plan.Main.Any())Resolve(F,Plan.Main,false);
 if(Plan.Focus.At==Beat&&Plan.Focus.Any())Resolve(F,Plan.Focus,true);
}
void FPathCast::Resolve(AField& F,const FluxArts::FEvent& Event,bool Focused,bool Encore)
{
 TGuardValue<bool> PreventChain(Auxiliary,true);
 using A=EAction;
 const float X=Event.Amount;
 const auto At=Point(F,Event.Site),Here=F.GetActorLocation();
 const float Radius=FMath::Clamp(Art().Radius,300.f,548.f);
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Ray=F.GetControlRotation().Vector();
 const auto Vertical=FVector::UpVector;
 FGrant G;
 if(Encore){Signal=.41f;Afterglow(F,Event.Action,At);}
 else if(Focused){
  ++Echoes;Applied|=2;Signal=.34f;LastBeat=int(Event.At);
  F.Arts.EchoSlot=Plan.Col;F.Arts.EchoTime=1.03f;
  Afterglow(F,Event.Action,At);
  if(Plan.FocusN>=0&&F.Proof.ClassLabActive())F.Proof.Talent(1u<<Plan.FocusN);
 }else{++Direct;Applied|=1;}
 // Each earned row gets its own timed follow-up. The sound and extra pulse
 // make support skills readable even when their recipient is already full.
 switch(Event.Action){
 case A::Burst:Burst(F,At,Radius,X,Status());Ring(F,At,Radius);break;
 case A::Fork:{
  FTarget Skip;
  for(int J=0;J<2;++J){
   const FVector End=At+Side*(J==0?-62.:62.);
   const auto Site=F.Calling.Visible(F,At,End)?End:At;
   const int I=Pick(F,Site,1510,Skip);
   if(I>=0&&Touch(F,I,Site,X,Status()))Skip=F.Bots[I].Actor;
   else Beam(F,Site,Site+Ray*1024+Side*(J==0?-336.:336.),X,Status(),85,1);
  }
  break;
 }
 case A::Return:{
  const FVector Back=FVector::DistSquared(At,Here)<125.*125.?Here+Ray*951.:At;
  Beam(F,Back,Here,X,Status(),210);
  Impact(F,Here+Forward*125.-Vertical*38.,.7f);break;
 }
 case A::Orbit:
  for(int J=0;J<2;++J){
   const auto Blade=At+Side*(J?-201.:201.);
   if(!F.Calling.Visible(F,At,Blade))continue;
   Ring(F,At,201,5,J*180,149);
   const int I=Pick(F,Blade,835);
   if(I>=0)Touch(F,I,Blade,X,Status());
   else Link(F,Blade,At+Forward*260.);
  }
  break;
 case A::Lance:{
  auto Dir=(At-Eye).GetSafeNormal();
  if(FVector::DistSquared(At,Eye)<130.*130.)Dir=Ray;
  const auto Start=At-Dir*420.;
  Beam(F,F.Calling.Visible(F,At,Start)?Start:At,At+Dir*1690.,X,Status(),128);
  break;
 }
 case A::Repel:G.Impulse=X;break;
 case A::Pull:G.Impulse=-X;break;
 case A::Freeze:G.Chill=X;break;
 case A::Burn:G.Burn=X;break;
 case A::Shock:G.Arc=X;break;
 case A::Stun:G.Stun=X;break;
 case A::Heal:G.HP=FMath::RoundToInt(X);break;
 case A::Guard:G.Guard=FMath::RoundToInt(X);break;
 case A::Ammo:G.Ammo=FMath::RoundToInt(X);break;
 case A::Mana:G.Mana=FMath::RoundToInt(X);break;
 case A::Spell:G.Spell=X;break;
 case A::HealCD:G.Heal=X;break;
 case A::Nova:G.Nova=X;break;
 case A::Evade:G.Dash=X;break;
 case A::Hero:G.Hero=X;break;
 case A::Pet:G.Pet=X;break;
 case A::Cape:G.Cape=X;break;
 case A::Bond:G.Bond=X;break;
 case A::Duet:G.Duet=X;break;
 default:break;
 }
 if(Event.Action>=A::Pull&&Event.Action<=A::Stun){
  Burst(F,At,Radius,0,G);
  Ring(F,At,Radius,8);
  if(Event.Action==A::Pull||Event.Action==A::Repel){
   for(int I=0;I<5;++I){
    const FVector Edge=At+Side.RotateAngleAxis(I*72.,Vertical)*Radius;
    if(F.Calling.Visible(F,At,Edge))Link(F,At,Edge,.68f);
   }
  }
 }else if(Event.Action>=A::Heal){
  F.Calling.Supply(F,G);
  const FVector ReturnTo=Eye+Forward*136.-Side*44.-Vertical*45.;
  const auto From=(Event.Action==A::Pet||Event.Action==A::Bond||Event.Action==A::Duet)&&F.Pets.Playing(F)?F.Pets.Source(F):Last;
  if(F.Calling.Visible(F,From,ReturnTo))Link(F,From,ReturnTo,.73f);
  for(int I=0;I<3;++I){
   const auto P=ReturnTo+Side.RotateAngleAxis(120.*I,Forward)*18.;
   F.Flare(P,Color*1.9f,9,.25f,2,1.45f);
  }
  return;
 }
 Impact(F,At,Focused?.93f:.81f);
}
