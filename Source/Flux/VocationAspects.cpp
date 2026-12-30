#include "VocationAspects.h"
#include "VocationAction.h"
#include "Field.h"
#include "AudioFX.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Misc/App.h"

namespace CallingSequence
{
 using T=FluxAspects::T;
 using P=FluxAspects::P;
 static bool Printed(const AField& F){
  return FApp::CanEverRender()&&F.OutputCab.Applied.Flash>0;
 }
 static bool Detail(const AField& F){
  return Printed(F)&&F.OutputCab.Applied.Flash>25&&F.Tune[6]>.5f&&!F.OutputCab.Applied.Compact;
 }
 static int Hue(T Tone){return FluxArts::TraceTint(Tone);}
 static bool Eligible(const AField& F,const FHostile& B){
  return IsValid(B.Actor)&&B.HP>0&&B.Pos.Z>-1400.&&!B.Cloaked&&!B.StitchProtected&&
   !(B.Caravan.Kind&&!B.Caravan.Earned&&B.HP<=1&&F.P->CaravanPaid<F.P->Wave);
 }
 static void Ring(AField& F,FVector At,const FVector& Right,double Radius,int Tint,int N=9){
  const FVector Up=FVector::UpVector;
  const FVector Axis=Right.GetSafeNormal2D();
  const FVector Forward=FVector::CrossProduct(Axis,Up).GetSafeNormal2D();
  FVector Start=At+Axis*Radius;
  for(int I=1;I<=N;++I){
   const auto Angle=2.*PI*I/N;
   const auto End=At+(Axis*FMath::Cos(Angle)+Forward*FMath::Sin(Angle))*Radius;
   F.TraceLight(Start,End,Tint,2.1f,.21f);
   Start=End;
  }
 }
 static void Strike(AField& F,FVector A,FVector B,T Tone,bool Full){
  if(!Printed(F))return;
  const double Gap=FVector::Dist(A,B);
  if(Gap<12.)return;
  const auto Eye=F.Eye->GetComponentLocation();
  const auto Right=F.Eye->GetRightVector();
  const auto Up=FVector::UpVector;
  if(FVector::DistSquared(Eye,A)<42.*42.)A+=F.Eye->GetForwardVector()*64.-Right*24.-Up*19.;
  if(!Detail(F)){
   F.TraceLight(A,B,Hue(Tone),1.36f,.095f);return;
  }
  using Q=AetherFX::ECue;
  static constexpr Q Motes[]={Q::Crit,Q::Coal,Q::Ice,Q::Spark,Q::Sun,Q::Mote,Q::Thorn,Q::Bloom,Q::Brine};
  static_assert(UE_ARRAY_COUNT(Motes)==int(T::Count));
  F.Motes.Emit(F,Motes[int(Tone)],B);
  if(Tone==T::Volt){
   F.Pyro.Arc(F,A,B,Full?1.09f:.71f,false);return;
  }
  if(Tone==T::Water){
   // Consecutive parabolic arcs form a crest. Droplets use the shared
   // ballistic pool, so increased class count does not increase capacity.
   const double Lift=FMath::Min(117.,Gap*.13);
   FVector Last=A;
   for(int J=1;J<=7;++J){
    const double U=J/7.;
    const auto Next=FMath::Lerp(A,B,U)+Up*(4.*U*(1.-U)*Lift)+Right*(FMath::Sin(2.*PI*U)*12.);
    F.TraceLight(Last,Next,J%2?4:1,Full?2.65f:1.75f,.13f+J*.009f);
    Last=Next;
   }
   for(int J=-2;J<=2;++J){
    const auto Pos=B+Right*(J*8.);
    F.Particle(Pos,Up*(175.+28.*(2-FMath::Abs(J)))+Right*(J*79.),FVector(4,3,7),.32f,true);
   }
   if(Full)Ring(F,B-Up*31.,Right,78.,1);
   return;
  }
  F.TraceLight(A,B,Hue(Tone),Full?2.52f:1.47f,.16f);
  if(Tone==T::Fire)F.Pyro.Fire(F,B,Full?70.f:44.f,Up,false);
  if(Tone==T::Frost||Tone==T::Steel){
   for(int J=-1;J<=1;++J){
    const auto Tip=B+Right*(J*22.)+Up*(J==0?68.:39.);
    F.TraceLight(B-Up*22.,Tip,Hue(Tone),J?2.f:3.f,.24f);
   }
  }
  if(Tone==T::Gravity||Tone==T::Shadow)Ring(F,B,Right,62.,Hue(Tone),6);
  if(Tone==T::Growth||Tone==T::Light){
   for(int S:{-1,1}){
    const auto Elbow=B+Up*28.+Right*(S*27.);
    F.TraceLight(B-Up*21.,Elbow,Hue(Tone),1.9f,.16f);
    F.TraceLight(Elbow,B+Up*56.+Right*(S*12.),Hue(Tone),1.8f,.22f);
   }
  }
 }
 static int Scout(AField& F,const FCallingCombat& D,const FVector& Eye,const FVector& Aim){
  int IBest=INDEX_NONE;double Score=4.;
  for(int I=0;I<F.Bots.Num();++I){
   const auto& B=F.Bots[I];
   if(!Eligible(F,B))continue;
   const auto Target=Wildhunt::Body(B);
   const auto Delta=Target-Eye;
   const double Range=Delta.Size();
   if(Range>3180.)continue;
   const double Dot=Delta.GetSafeNormal()|Aim;
   if(Dot<.31)continue;
   const double Cost=(1.-Dot)*3.+Range*.000079;
   if(Cost<Score&&D.Visible(F,Eye,Target,B.Actor)){IBest=I;Score=Cost;}
  }
  return IBest;
 }
 static void Crest(AField& F,const FCallingCombat& D,FVector Eye,FVector At,FVector Right,FVector Axis,int Beat){
  // A small cross-section moves with each of the five damage bands. The
  // rays stop at cover even when the player aims into a narrow corridor.
  const auto Up=FVector::UpVector;
  const auto Surface=F.Nav.OnFloor(At);
  if(FMath::Abs(Surface.Z-At.Z)>315.||FVector::DistSquared(Eye,At)<185.*185.)return;
  FVector Prior{};
  bool Linked=false;
  const double HalfWidth=246.+33.*Beat;
  for(int N=-3;N<=3;++N){
   const auto Q=N/3.;
   const auto Base=Surface+Right*(Q*HalfWidth)-Axis*(Q*Q*61.)+Up*14.;
   const auto Arc=Base+Up*(117.+22.*FMath::Cos(1.81*N+Beat)-31.*Q*Q);
   const auto Tip=Arc+Axis*46.-Up*18.;
   if(!D.Visible(F,Eye,Arc)||!D.Visible(F,Arc,Tip)){Linked=false;continue;}
   if(Linked&&D.Visible(F,Prior,Arc))F.TraceLight(Prior,Arc,1,3.5f,.19f);
   if(N%2==0&&D.Visible(F,Arc,Base)){
    F.TraceLight(Base,Arc,4,2.4f,.18f);
    F.TraceLight(Arc,Tip,1,2.8f,.15f);
    F.Particle(Tip,Up*(116.+20.*N)+Axis*178.+Right*(42.*Q),FVector(4,3,6),.29f,true);
   }
   Prior=Arc;Linked=true;
  }
 }
 static bool Axial(P Shape){
  return Shape==P::Fan||Shape==P::Wave||Shape==P::Claw||Shape==P::Beam||Shape==P::Torus||Shape==P::Javelin;
 }
}

void FCallingCombat::BeginAspect(AField& F)
{
 Sequence.Start(Id());AspectHits=0;
 if(!Sequence.Attached())return;
 const auto Eye=F.Eye->GetComponentLocation();
 const int Lead=CallingSequence::Scout(F,*this,Eye,F.GetControlRotation().Vector());
 if(Lead<0)return;
 const auto& B=F.Bots[Lead];
 const auto Tone=FluxAspects::Rule(Id()).Tone;
 const auto EndAt=Wildhunt::Body(B);
 // A small opening shot establishes the class element. No input is
 // fabricated. Only the player's two named actions can release the shape.
 Enqueue(B,Eye,.21f,FluxAspects::Element(Tone,false));
 CallingSequence::Strike(F,Eye,EndAt,Tone,false);
}

void FCallingCombat::AdvanceAspect(AField& F,EWhen Event)
{
 if(!Sequence.Attached()||Sequence.Role!=Id()||Resolving)return;
 const auto Answer=Sequence.Offer(Event);
 if(Answer==FluxAspects::EAnswer::None)return;
 if(Answer==FluxAspects::EAnswer::Prime){
  FluxSoundAtGain(F.GetWorld(),FluxAspects::Cue(Id(),1),.34f);
  return;
 }
 ++Transformations;
 const auto& R=FluxAspects::Rule(Id());
 const auto& Profile=FluxAspects::Pattern(R.Shape);
 // A late second action still receives the complete animation. The extra
 // time is bounded by one short release and cannot be chained.
 Span=FMath::Max(Span,Elapsed+.41f+float(Profile.Beats-1)*Profile.Gap);
 Time=Span-Elapsed;
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Aim=F.GetControlRotation().Vector();
 const int Lead=CallingSequence::Scout(F,*this,Eye,Aim);
 AspectEye=Eye;
 AspectAxis=Aim.GetSafeNormal2D();
 if(AspectAxis.IsNearlyZero())AspectAxis=Forward;
 AspectAim=Lead>=0?Wildhunt::Body(F.Bots[Lead]):Place(F,Eye+AspectAxis*930.)+FVector(0,0,90);
 AspectLast=Eye;
 AspectTargets.Reset();
 FGrant BonusGrant;
 BonusGrant.Award({R.Gift,R.Amount});
 Supply(F,BonusGrant);Aegis=FMath::Max(Aegis,BonusGrant.Barrier);
 FluxSoundAtGain(F.GetWorld(),FluxAspects::Cue(Id(),2),.57f);
 if(CallingSequence::Printed(F))Light(F,AspectAim,67,.21f);
}

void FCallingCombat::TickAspect(AField& F,float Dt)
{
 if(!Sequence.Released()||Sequence.Role!=Id()||Dt<=0)return;
 Sequence.Advance(Dt);
 for(int Pulse=Sequence.Take();Pulse>=0;Pulse=Sequence.Take())StrikeAspect(F,Pulse);
 if(Sequence.Finished()||!CallingSequence::Detail(F)){AspectPlate.Hide();return;}
 const int Apex=FluxClasses::Apex(Tree.Build);
 const int Column=Apex>=0&&Apex<3?Apex:(Id()-FluxClasses::Original)%3;
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Dir=(Eye-AspectAim).GetSafeNormal();
 if(Dir.IsNearlyZero()||!Visible(F,Eye,AspectAim)||FVector::DistSquared(Eye,AspectAim)<210.*210.){
  AspectPlate.Hide();return;
 }
 const double Age=Sequence.Age;
 const auto& Profile=FluxAspects::Pattern(FluxAspects::Rule(Id()).Shape);
 const double SpanLeft=Profile.Gap*(Profile.Beats-1)+.34-Age;
 const double Envelope=FMath::Clamp(FMath::Min(Age*7.,SpanLeft*8.),0.,1.);
 const float Scale=float(Envelope*FMath::Clamp(FVector::Distance(Eye,AspectAim)*.0011,.45,1.78));
 const auto At=AspectAim+FVector::UpVector*(126.+34.*Age);
 AspectPlate.Pose(F,FluxArts::Icon(Id(),Column),At,Dir,float(Age*173.),Scale,float(Envelope));
}

void FCallingCombat::StrikeAspect(AField& F,int Index)
{
 using P=FluxAspects::P;
 const auto& R=FluxAspects::Rule(Id());
 const auto Shape=R.Shape;
 const auto& Spec=FluxAspects::Pattern(Shape);
 if(Index<0||Index>=Spec.Beats||AspectTargets.Num()>=Spec.MaxHits)return;
 const auto Eye=F.Eye->GetComponentLocation();
 const auto Right=FVector::CrossProduct(FVector::UpVector,AspectAxis);
 const auto Up=FVector::UpVector;
 const double Q=Index/double(FMath::Max(1,Spec.Beats-1));
 const double Phase=2.*PI*Q;
 const double Radius=Spec.Radius;
 FVector At=AspectAim,From=AspectEye;
 switch(Shape){
  case P::Wave:At=AspectEye+AspectAxis*(Radius*(Index+.5)/Spec.Beats);break;
  case P::Fan:At=AspectEye+(AspectAxis+Right*((Index-1)*.42))*1110.;break;
  case P::Anvil:At=AspectAim+Right*((Index==1?-1.:Index==2?1.:0.)*211.);break;
  case P::Net:At=Index?AspectLast:AspectAim;From=AspectLast;break;
  case P::Reef:At=AspectAim+Right*((Index-2)*266.);break;
  case P::Claw:At=AspectEye+AspectAxis*402.+Right*(Index?-186.:186.);break;
  case P::Fountain:At=AspectAim+AspectAxis*((Index-1)*133.);break;
  case P::Beam:At=AspectAim;break;
  case P::Torus:At=AspectEye-Up*72.;break;
  case P::Javelin:At=AspectEye+AspectAxis*(Radius*(Index+.5)/Spec.Beats);break;
  case P::Bastion:At=Eye-Up*58.;From=Eye;Recover(F,0,.074f+.024f*Index);break;
  case P::Falcon:At=AspectAim+AspectAxis*(Index*223.);break;
  case P::Helix:At=AspectAim+(Right*FMath::Cos(Phase)+AspectAxis*FMath::Sin(Phase))*(65.+Q*321.);break;
  case P::Sentry:At=Eye+AspectAxis*85.+Right*119.+Up*35.;From=Visible(F,Eye,At)?At:Eye;break;
  default:return;
 }
 const bool Axial=CallingSequence::Axial(Shape);
 // Never place ground effects or a turret beyond solid scenery. A chain
 // checks each link from the last contact as well as from the player.
 if(!Axial&&Shape!=P::Sentry&&Shape!=P::Net&&(!Visible(F,AspectEye,At)||!Visible(F,Eye,At)))return;
 if(CallingSequence::Detail(F)&&Visible(F,Eye,At)){
  const int Tone=CallingSequence::Hue(R.Tone);
  if(Shape==P::Anvil||Shape==P::Falcon){
   const auto Top=At+Up*253.-AspectAxis*78.;
   if(Visible(F,At,Top)){
    F.TraceLight(Top,At,Tone,3.4f,.2f);
    if(R.Tone==FluxAspects::T::Fire){
     const auto Tail=FMath::Lerp(Top,At,.69);
     F.Flare(Tail,FLinearColor(1.8f,.21f,.031f),42,.17f,2,1.09f);
     for(int J=-1;J<=1;++J){
      const auto Cinder=Tail+Right*(J*14.);
      F.Particle(Cinder,AspectAxis*162.-Up*475.+Right*(J*91.),FVector(7,6,11),.185f,false);
     }
    }
   }
  }else if(Shape==P::Reef||Shape==P::Fountain){
   const auto Ground=F.Nav.OnFloor(At)+Up*9.;
   F.TraceLight(Ground,Ground+Up*(Index%2?206.:155.),Tone,4.5f,.31f);
   F.Motes.Emit(F,Shape==P::Reef?AetherFX::ECue::Ice:AetherFX::ECue::Brine,Ground);
  }else if(Shape==P::Wave||Shape==P::Fan||Shape==P::Javelin){
   if(Shape==P::Wave&&R.Tone==FluxAspects::T::Water)
    CallingSequence::Crest(F,*this,Eye,At,Right,AspectAxis,Index);
   else F.TraceLight(At-Right*79.,At+Right*79.,Tone,2.8f,.17f);
  }else if(Shape==P::Torus||Shape==P::Bastion){
   CallingSequence::Ring(F,At,Right,Radius*(Index+1)/Spec.Beats,Tone,10);
  }else if(Shape==P::Helix||Shape==P::Sentry||Shape==P::Claw){
   CallingSequence::Ring(F,At,Right,Shape==P::Sentry?44.:125.,Tone,6);
  }
 }
 struct FChoice{int Slot;double Score;};
 TArray<FChoice,TInlineAllocator<32>> Choices;
 for(int I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];
  if(!CallingSequence::Eligible(F,B)||(Shape!=P::Sentry&&AspectTargets.Contains(B.Actor)))continue;
  const auto Target=Wildhunt::Body(B);
  const auto Relative=Target-(Axial?AspectEye:At);
  if(!FluxAspects::Band(Shape,Index,Relative|AspectAxis,Relative|Right,Relative.Z))continue;
  if(FVector::DistSquared(Target,Eye)>3650.*3650.)continue;
  if(Shape==P::Sentry&&(Relative|AspectAxis)<-340.)continue;
  Choices.Add(FChoice{I,Relative.SizeSquared()});
 }
 Choices.Sort([](const FChoice& A,const FChoice& B){return A.Score==B.Score?A.Slot<B.Slot:A.Score<B.Score;});
 int Placed=0;
 for(const auto& Candidate:Choices){
  if(AspectTargets.Num()>=Spec.MaxHits||Work.Num()>=48)break;
  const auto& B=F.Bots[Candidate.Slot];
  const auto Target=Wildhunt::Body(B);
  if(!Visible(F,Eye,Target,B.Actor)||!Visible(F,From,Target,B.Actor))continue;
  if(!Axial&&Shape!=P::Sentry&&!Visible(F,At,Target,B.Actor))continue;
  auto Grant=FluxAspects::Element(R.Tone,true);
  if(Shape==P::Net)Grant.Impulse=-.64f;
  if(Shape==P::Anvil||Shape==P::Claw)Grant.Stun=FMath::Max(Grant.Stun,.34f);
  if(Shape==P::Wave||Shape==P::Fan)Grant.Impulse=.62f;
  Enqueue(B,From,Spec.Power,Grant);
  ++AspectHits;++Placed;
  AspectTargets.Add(B.Actor);
  if(Placed<=2)CallingSequence::Strike(F,From,Target,R.Tone,true);
  AspectLast=Target;
  if(Shape==P::Net||Shape==P::Sentry)break;
 }
}
