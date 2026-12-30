#include "GuardianHeart.h"
#include "Field.h"
#include "Wildhunt.h"
#include "AudioFX.h"
#include "RailArt.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"

namespace GuardianHeart
{
 namespace Circuit
 {
  static FLinearColor Tint(int K){
   return K==0?FLinearColor(.05f,1,.64f):K==1?FLinearColor(1,.238f,.033f):FLinearColor(.16f,.627f,1);
  }
  static void Glint(AField& F,FVector At,int K,float Radius,int Count){
   if(F.Tune[6]>.5f)F.Burst(At,Count,K!=1);
   const float Gain=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
   if(Gain>.04f)F.Flare(At,Tint(K)*Gain*1.64f,Radius,.185f,1,1.8f);
  }
  static void Line(AField& F,FVector Start,FVector End,int K){
   const int Hue=K==1?0:1;
   if(K!=2||F.Tune[6]<=.5f){
    F.TraceLight(Start,End,Hue,3.64f,.111f);
   }else{
    // Fixed offsets give the arc a short branching fork without touching
    // the enemy/director or weapon spread random streams.
    const FVector A=Start+(End-Start)*.36+FVector(11,5,27);
    const FVector B=Start+(End-Start)*.66+FVector(1,-14,-21);
    F.TraceLight(Start,A,Hue,3.45f,.135f);
    F.TraceLight(A,B,Hue,3.12f,.129f);
    F.TraceLight(B,End,Hue,3.11f,.112f);
    F.TraceLight(A,B+FVector(29,58,35),Hue,1.63f,.085f);
   }
  }
  static bool Candidate(AField& F,const FHostile& B,const FVector& Center,
                        const FVector& Axis,float Radius,float Threshold)
  {
   if(!IsValid(B.Actor)||B.HP<=0||B.Cloaked||B.Moon.Active||B.Pos.Z < -1400||
      (B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave))return false;
   const FVector Point=Wildhunt::Body(B),Delta=Point-Center;
   if(Delta.SizeSquared()>FMath::Square(double(Radius)))return false;
   if(Threshold>-1.f&&(Delta.GetSafeNormal2D()|Axis)<Threshold)return false;
   return F.Calling.Visible(F,F.Eye->GetComponentLocation(),Point,B.Actor)&&F.Calling.Visible(F,Center,Point,B.Actor);
  }
  static bool Accept(const AField& F){
   return F.P&&F.Trek.Mode(F)&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.Vigil.Active&&
     !F.Summit.Active()&&!F.Dungeon.Active()&&!F.Lantern.Active()&&!F.Estuary.Active()&&
     !F.Opera.Active()&&!F.Passage.Active()&&!F.Redoubt.Active()&&!F.Aviary.Active();
  }
 }

 void FAction::Unseat()
 {
  for(auto& Part:Parts){
   if(Part.Mesh.IsValid())Part.Mesh->DestroyComponent();
   Part=FBuckle{};
  }
  Seated=-1;
 }
 void FAction::Bind(AField& F)
 {
  Unseat();
  *this=FAction{};
  if(!Circuit::Accept(F))return;
  const auto& P=F.P->Isles;
  if(!P.Heart||!Allowed(P.Tokens,P.Heart))return;
  Code=P.Heart;Tier=Level(Marks(P.Tokens,Beast(Code)));
 }
 bool FAction::Eligible(const AField& F)const
 {
  return Code>0&&Code<=6&&Tier>0&&F.Ready&&!F.Clear&&!F.Dead&&!F.Menu&&F.Wait<=0&&F.HP>0&&
    Circuit::Accept(F)&&!F.Trek.Pending&&F.P->Isles.Heart==Code;
 }
 void FAction::Wear(AField& F)
 {
  if(!Eligible(F))return;
  const int K=Beast(Code);
  auto* Arm=F.HandParts[FFluxHandRig::LeftSleeve].Get();
  if(!IsValid(Arm))return;
  if(K!=Seated){
   Unseat();
   Seated=K;
   static const TCHAR* Elements[]={TEXT("rim"),TEXT("face"),TEXT("halo")};
   for(int I=0;I<3;++I){
    auto* Part=NewObject<UProceduralMeshComponent>(&F);
    Part->SetupAttachment(Arm);Part->SetAbsolute(false,false,true);
    Part->SetCanEverAffectNavigation(false);
    Part->SetGenerateOverlapEvents(false);
    Part->SetReceivesDecals(false);
    if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicDepth")))
     Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCastShadow(false);
    const auto Key=FString::Printf(TEXT("heart_%s_%s"),ANSI_TO_TCHAR(Token[K]),Elements[I]);
    auto* Lamp=RailArt::Load(Part,Key,Circuit::Tint(K),0,true);
    Part->RegisterComponent();
    Parts[I]={Part,Lamp};
   }
  }
  const bool See=Arm->IsVisible()&&F.Weapon->IsVisible();
  const float Signal=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
  const float Charge=Glow>0&&F.Tune[6]>.5f?FMath::Sin(PI*(1.f-FMath::Clamp(Glow/.85f,0.f,1.f))):0.f;
  for(int I=0;I<3;++I)if(auto* Part=Parts[I].Mesh.Get()){
   const float Yaw=I==2?F.Age*13+Charge*63:I==0?-Charge*75:0;
   Part->SetRelativeRotation(FRotator(0,0,-22).Quaternion()*FRotator(0,Yaw,0).Quaternion());
   Part->SetRelativeLocation(FVector(-3.02,1.34,5.19+(I==1?.89*Charge:0)));
   Part->SetWorldScale3D(FVector(.039*(1+(I==2?.14*Charge:0))));
   Part->SetVisibility(See);
   if(auto* Light=Parts[I].Light.Get())Light->SetVectorParameterValue(TEXT("Color"),Circuit::Tint(K)*(.67f+Signal*(.53f+2.49f*Charge)));
  }
 }
 void FAction::Use(AField& F,bool Mend)
 {
  if(!Eligible(F)||Healing(Code)!=Mend||Working||F.Age-Last<.77f)return;
  ++Triggers;Last=F.Age;Clock=0;Glow=.85f;
  Hit.Reset();Next=Guards=0;
  Source=F.Eye->GetComponentLocation();
  Axis=F.GetControlRotation().Vector().GetSafeNormal2D();
  if(Axis.IsNearlyZero())Axis=FVector::ForwardVector;
  FluxWorldSound(F.GetWorld(),1528+Code-1,Source,.56f,2800);
  switch(Code){
   case 1:Pulse(F,1900,Limit(Code,Tier),Source,.883f);Clock=-1;break;
   case 2:Pulse(F,Enhanced(Tier)?1300:900,5,Source);Clock=-1;break;
   case 3:Spend(F);break;
   case 4:Circuit::Glint(F,Source+Axis*225,1,97,6);break;
   case 5:Discharge(F,Limit(Code,Tier),Source);Clock=-1;break;
   case 6:
    F.DashCD=FMath::Min(F.DashCD,.15f);
    Circuit::Glint(F,Source+Axis*225,2,103,7);
    break;
  }
 }
 void FAction::Pulse(AField& F,float Radius,int TargetCap,const FVector& Point,float Threshold)
 {
  if(!Eligible(F)||Working||TargetCap<=0)return;
  TGuardValue<bool> Fence(Working,true);
  struct FChoice { TWeakObjectPtr<AActor> Key; double Dist; };
  TArray<FChoice,TInlineAllocator<20>> Targets;
  auto Can=[&](const FHostile& B){
   if(Hit.ContainsByPredicate([&](const auto& Previous){return Previous.Get()==B.Actor;}))return false;
   return Circuit::Candidate(F,B,Point,Axis,Radius,Threshold);
  };
  for(const auto& B:F.Bots)if(Can(B))Targets.Add(FChoice{B.Actor,FVector::DistSquared(Wildhunt::Body(B),Point)});
  Targets.StableSort([](const FChoice& Left,const FChoice& Right){return Left.Dist<Right.Dist;});
  const int K=Beast(Code);
  int Struck=0;
  for(const auto& T:Targets){
   if(!Eligible(F)||Struck>=TargetCap||Hit.Num()>=Limit(Code,Tier))break;
   const int I=F.Calling.Find(T.Key,F);
   if(!F.Bots.IsValidIndex(I)||!Can(F.Bots[I]))continue;
   auto& B=F.Bots[I];
   const FVector End=Wildhunt::Body(B);
   const float Base=GuardianHeart::Pulse(Code,Tier,F.P->Level);
   const float Before=B.HP;
   if(Code<=2){
    B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+2.82f);
    if(!B.Boss())B.Stun=FMath::Max(B.Stun,Code==2?.78f:.47f);
   }
   if(Code>=5)B.ArcUntil=FMath::Max(B.ArcUntil,F.Age+2.21f);
   if(Code==4||(Code==3&&Tier==4)){
    if(B.Burn<=0||B.HeatDamage<=Base*.179f){
     B.HeatSource=-1;B.HeatDamage=Base*.179f;B.Burn=FMath::Max(B.Burn,3.f);
    }
   }
   F.Damage(I,Base);
   // Damage can remove a victim and swap the last one into its slot.
   const int Found=F.Calling.Find(T.Key,F);
   if(Found!=INDEX_NONE&&F.Bots[Found].HP>=Before)continue;
   Hit.Add(T.Key);LastPoint=End;++Struck;++Contacts;
   if(Code==2||(Code==1&&Tier==4))F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+(Code==2?3.f:2.f));
   if(Code==2&&Tier==4)F.Shield=FMath::Max(F.Shield,FMath::Min(F.P->MaxHP()*.16f,F.Shield+F.P->MaxHP()*.032f));
   Circuit::Line(F,Point,End,K);Circuit::Glint(F,End,K,75,4);
  }
  if(Struck>0)FluxWorldSound(F.GetWorld(),1534+K,Point,.33f,2600);
 }
 void FAction::Discharge(AField& F,int Cap,const FVector& Center)
 {
  FVector Anchor=Center;
  for(int I=0;I<Cap;++I){
   const int Old=Hit.Num();
   Pulse(F,!I?1600:800,1,Anchor);
   if(Hit.Num()==Old)break;
   // A killing blow can still bounce from the last contact position.
   Anchor=LastPoint;
  }
  if(Tier==4&&Hit.Num()==Cap)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+6.f);
 }
 void FAction::Spend(AField& F)
 {
  if(!Eligible(F)||Code!=3||Clock<0)return;
  const int Count=Enhanced(Tier)?3:2;
  while(Next<Count&&Clock>=.32f*Next){
   ++Next;
   FVector Point=Source+Axis*(600.*Next);
   Point=F.Nav.OnFloor(Point)+FVector(0,0,72);
   if(!F.Nav.Walkable(Point)||!F.Calling.Visible(F,Source,Point)||!F.Calling.Visible(F,F.Eye->GetComponentLocation(),Point))continue;
   Circuit::Line(F,Source,Point,1);Circuit::Glint(F,Point,1,252,15);
   Pulse(F,419.f,3,Point);
  }
  if(Next==Count)Clock=-1;
 }
 void FAction::Dash(AField& F)
 {
  if(Code!=6||Clock<0||Clock>=5||!Eligible(F))return;
  Clock=-1;Glow=.85f;
  Pulse(F,1400,Limit(Code,Tier),F.Eye->GetComponentLocation());
  if(Tier==4)F.DashCD*=.5f;
 }
 bool FAction::Catch(AField& F,const FVolley& Shot,const FVector& End)
 {
  if(Code!=4||Clock<0||Clock>=3||Guards>=Limit(Code,Tier)||Shot.BossStrike||Shot.Thunder||!Eligible(F))return false;
  ++Guards;Glow=.85f;
  if(Tier==4)F.Pulse=FMath::Max(0.f,F.Pulse-1.1f);
  Circuit::Glint(F,End,1,118,7);
  return true;
 }
 void FAction::Tick(AField& F,float Dt)
 {
  if(!Code||F.Menu)return;
  if(!Eligible(F)){Clock=-1;Glow=0;return;}
  Glow=FMath::Max(0.f,Glow-Dt);
  if(Clock<0)return;
  Clock+=Dt;
  if(Code==3)Spend(F);
  else if(Code==4){
   // Resolve retaliation outside projectile iteration and only once per block.
   while(Next<Guards){
    ++Next;Pulse(F,1850,1,F.Eye->GetComponentLocation());
   }
   if(Guards>=Limit(Code,Tier)||Clock>=3.f)Clock=-1;
  }else if(Code==6&&Clock>=5.f)Clock=-1;
 }
}
