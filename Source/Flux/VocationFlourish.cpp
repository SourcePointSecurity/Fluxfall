#include "VocationCast.h"
#include "Field.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"

namespace FluxSigil
{
 static bool Quiet(const AField& F){return F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;}
 static int Tint(FluxArts::ETone Tone)
 {
  return FluxArts::TraceTint(Tone);
 }
 static AetherFX::ECue Sparks(FluxArts::ETone Tone)
 {
  using C=AetherFX::ECue;
  constexpr C Names[]={C::Crit,C::Coal,C::Ice,C::Spark,C::Sun,C::Mote,C::Thorn,C::Bloom,C::Brine};
  return Names[int(Tone)];
 }
}
void FPathCast::Link(AField& F,FVector From,FVector To,float Width)const
{
 // Targeting rays start at the eye. Render them from the casting hand.
 // An emissive cylinder intersecting the near plane would cover the sights.
 if(F.Eye){
  const auto Eye=F.Eye->GetComponentLocation();
  auto Clear=[&](FVector& P){
   if(FVector::DistSquared(P,Eye)<49.*49.)
    P=Eye+F.Eye->GetForwardVector()*113.-F.Eye->GetRightVector()*37.-F.Eye->GetUpVector()*32.;
  };
  Clear(From);Clear(To);
 }
 const auto Gap=FVector::DistSquared(From,To);
 if(Gap<9.||Gap>5500.*5500.)return;
 if(Tone()==ETone::Volt&&Gap>130.*130.&&!FluxSigil::Quiet(F))F.Pyro.Arc(F,From,To,Width*.84f);
 else F.TraceLight(From,To,FluxSigil::Tint(Tone()),2.38f*Width,.148f);
}
void FPathCast::Impact(AField& F,FVector PointHit,float Width)const
{
 const bool Quiet=FluxSigil::Quiet(F);
 const bool Near=FVector::DistSquared(PointHit,F.Eye->GetComponentLocation())<150.*150.;
 const float Radius=(Near?25.f:91.f)*Width;
 F.Flare(PointHit,Color*(Quiet?.78f:1.76f),Radius,.26f,2,1.5f);
 if(!Near&&!Quiet&&F.OutputCab.Applied.Compact==0){
  F.Motes.Emit(F,FluxSigil::Sparks(Tone()),PointHit);
  if(Tone()==ETone::Fire)F.Pyro.Fire(F,PointHit,Radius*.61f,FVector::UpVector,false);
  if(Tone()==ETone::Water){
   for(int Part=0;Part<5;++Part){
    const auto Dir=Side.RotateAngleAxis(Part*72.+Plan.Icon*9,FVector::UpVector);
    const FVector Crest=PointHit+Dir*Radius*.57+FVector::UpVector*(Radius*(.82+.18*(Part%2)));
    const FVector Tip=PointHit+Dir*Radius+FVector::UpVector*(Radius*.45);
    F.TraceLight(PointHit,Crest,4,2.1f,.12f);
    F.TraceLight(Crest,Tip,1,1.26f,.19f);
   }
  }
  if(Tone()==ETone::Frost||Tone()==ETone::Steel){
   for(int Part=0;Part<4;++Part){
    const auto Dir=Forward.RotateAngleAxis(Part*90.+Plan.Icon*8,FVector::UpVector);
    const FVector End=PointHit+Dir*Radius*.59+FVector(0,0,Part*21+23);
    F.TraceLight(PointHit,End,FluxSigil::Tint(Tone()),1.64f,.164f);
   }
  }
 }
}
void FPathCast::Ring(AField& F,FVector PointHit,float Radius,int Sides,float Start,float Angle)const
{
 const bool Sparse=FluxSigil::Quiet(F)||F.OutputCab.Applied.Compact!=0;
 const bool Ground=Form()!=EForm::Blade&&Form()!=EForm::Orbit&&Form()!=EForm::Recall;
 int Sections=FMath::Min(Sides,Sparse?5:10);
 const float Step=Angle/Sections;
 if(Sections<=0)return;
 const FVector Axis=FVector::UpVector;
 for(int I=0;I<Sections;++I){
  const auto D=Forward.RotateAngleAxis(Start+I*Step,Axis);
  FVector A=PointHit+D*Radius;
  FVector B=PointHit+D.RotateAngleAxis(.84f*Step,Axis)*Radius;
  if(Ground){
   A=F.Nav.OnFloor(A)+Axis*13.;B=F.Nav.OnFloor(B)+Axis*13.;
   if(FMath::Abs(A.Z-PointHit.Z)>181.||FMath::Abs(B.Z-A.Z)>53.)continue;
  }
  if(!F.Calling.Visible(F,PointHit+Axis*37.,A+Axis*9.))continue;
  F.TraceLight(A,B,FluxSigil::Tint(Tone()),Sparse?1.61f:3.42f,.207f);
  if(!Sparse&&I%3==0)F.Flare(A,Color*1.7f,20,.21f,1,1.13f);
 }
}
void FPathCast::Glyph(AField& F)
{
 const bool Quiet=FluxSigil::Quiet(F);
 const auto UpAxis=FVector::UpVector;
 const auto Eye=F.Eye->GetComponentLocation();
 const auto AimDir=F.Eye->GetForwardVector(),AimSide=F.Eye->GetRightVector();
 const float Beat=Quiet?0.f:Elapsed;
 const float Growth=FMath::Clamp(FMath::Min(Elapsed*6.9f,(Art().Span-Elapsed)*6.9f),.09f,1.f);
 const float Bloom=FMath::Clamp(.52f+Signal*1.89f,.4f,1.f);
 const float Angle=Quiet?0.f:Elapsed*(Plan.Col==2?-78.f:63.f);
 const double Y=Plan.Col==0?-1.:Plan.Col==2?1.:-.63;
 const bool Near=Elapsed<.36f;
 FVector Place=Eye+AimDir*122.+AimSide*(46.*Y)-F.Eye->GetUpVector()*31.;
 FVector Normal=-AimDir;
 float Size=.54f;
 if(!Near){
  switch(Form()){
  case EForm::Volley:case EForm::Ricochet:case EForm::Tether:
   Place+=UpAxis*(2.+FMath::Sin(Beat*6.)*2.7);Size=.4f;break;
  case EForm::Summon:case EForm::Turret:{
   const bool Fly=Plan.Icon==5||Plan.Icon==31;
   const bool Rifle=Plan.Icon==27;
   Place=Post+UpAxis*(Fly?15.:Rifle?197.:128.);
   Size=Fly?1.3f:.89f;Normal=(Eye-Place).GetSafeNormal();
   break;
  }
  case EForm::Orbit:Place=Post;Normal=(Eye-Place).GetSafeNormal();Size=.82f;break;
  case EForm::Blade:
   Place=Eye+AimDir*156.+AimSide*(Y*91.+FMath::Sin(Beat*8.)*51.)-UpAxis*62.;Size=.69f;break;
  case EForm::Retaliate:
   Place=Eye+AimDir*178.-AimSide*104.-UpAxis*33.;Size=Signal>0?1.23f:.91f;break;
  case EForm::Evade:case EForm::Recall:case EForm::Ward:
   Place=Origin+Forward*(Form()==EForm::Ward?201.:100.)+Side*(Y*99.)+UpAxis*(14.+FMath::Sin(Beat*3.)*12.);
   Normal=(Eye-Place).GetSafeNormal();Size=1.38f;break;
  case EForm::Spiral:case EForm::Gate:case EForm::Bombard:
   Place=Seat+UpAxis*(212.+FMath::Sin(Beat*4.)*18.);
   if(Form()==EForm::Spiral)Place+=Side.RotateAngleAxis(Angle*2.,UpAxis)*88.;
   Normal=(Eye-Place).GetSafeNormal();Size=1.74f;break;
  case EForm::Shatter:
   Place=Seat+UpAxis*(201.-FMath::Clamp(Elapsed/.51f,0.f,1.f)*135.);
   Normal=(Eye-Place).GetSafeNormal();Size=1.68f;break;
  default:
   Place=Seat+UpAxis*11.;Normal=UpAxis;Size=3.08f;break;
  }
 }
 if(Normal.IsNearlyZero()||FVector::DistSquared(Eye,Place)<70.*70.)Plate.Hide();
 else Plate.Pose(F,Plan.Icon,Place,Normal,Angle,Size*Growth,Quiet?.41f:Bloom);
 if(Form()==EForm::Summon||Form()==EForm::Turret){
  const int ID=Plan.Icon;
  const int Variant=ID==5?5:ID==25?6:ID==31?7:ID==27?0:Form()==EForm::Turret?3:4;
  if(Variant<CallingKinematics::Variants){
   const auto AimRotation=(Target-Post-UpAxis*73.).Rotation();
   Body.Pose(F,Variant,Post-UpAxis*8.,AimRotation.Yaw,AimRotation.Pitch,Elapsed,Stride,
    FMath::Clamp(Wind*5.1f,0.f,1.f),Growth);
  }
 }
}
void FPathCast::UpdateArt(AField& F)
{
 Glyph(F);
 if(Paint>0)return;
 const auto& D=Art();
 const bool Quiet=FluxSigil::Quiet(F);
 const bool Sparse=Quiet||F.OutputCab.Applied.Compact!=0;
 Paint=Sparse?.28f:.19f;
 const auto Here=F.GetActorLocation(),Axis=FVector::UpVector;
 const int Hue=FluxSigil::Tint(Tone());
 const float Turn=Quiet?0.f:Elapsed*43.f;
 auto Trace=[&](FVector A,FVector B,float Width=2.4f){F.TraceLight(A,B,Hue,Width,Paint+.014f);};
 auto Glow=[&](FVector At,float Radius){F.Flare(At,Color*1.55f,Radius,Paint+.018f,1,1.21f);};
 switch(Form()){
 case EForm::Mines:
  for(int I=Count;I<D.Count&&I<5;++I){
   const auto At=Spots[I];
   Glow(At+Axis*18.,49);
   if(!Sparse)Ring(F,At,53,4,Turn);
   Trace(At,At+Axis*58.);
  }break;
 case EForm::Bombard:
  if(Count<D.Count&&Count<5){
   const auto At=Spots[Count];
   Trace(At+Axis*27.,At+Axis*369.,1.38f);Ring(F,At,D.Radius*.49f,6,Turn);
  }break;
 case EForm::Ward:case EForm::Trap:case EForm::Field:
  Ring(F,Seat,D.Radius,10,Turn);
  if(!Sparse){
   for(int I=0;I<3;++I){
    const auto Base=Seat+Forward.RotateAngleAxis(Turn+I*120.,Axis)*D.Radius*.85;
    if(!F.Calling.Visible(F,Seat+Axis*73.,Base+Axis*53.))continue;
    if(Form()==EForm::Ward)Trace(Base,Base+Axis*(143.+30.*FMath::Sin(Elapsed*6.+I)));
    Glow(Base+Axis*51.,39);
   }
  }break;
 case EForm::Gate:{
  const auto L=Seat-Side*D.Radius*.71,R=Seat+Side*D.Radius*.71;
  Trace(L,L+Axis*253.,4.1f);Trace(R,R+Axis*253.,4.1f);
  Trace(L+Axis*253.,R+Axis*253.,3.8f);
  Glow(L,54);Glow(R,54);
  break;
 }
 case EForm::Tether:{
  const auto Index=F.Calling.Find(Lock,F);
  if(Index>=0){
   const auto To=Wildhunt::Body(F.Bots[Index]);
   if(FVector::DistSquared(Here,To)<FMath::Square(double(D.Reach))&&F.Calling.Visible(F,Here,To,F.Bots[Index].Actor))
    Trace(Here+Forward*94.-Side*57.,To,3.4f);
  }
  break;
 }
 case EForm::Summon:
  if(Plan.Icon==31||Plan.Icon==5){
   const auto Cross=Side.RotateAngleAxis(Turn*1.9,Axis);
   const auto Tip=Post+Axis*(Quiet?9.:41.*FMath::Sin(Elapsed*15.));
   Trace(Post,Tip-Cross*72.);Trace(Post,Tip+Cross*72.);Glow(Post,31);
  }
  break;
 case EForm::Orbit:
  for(int J=0;J<3;++J)Glow(Here+Side.RotateAngleAxis(Elapsed*227.+J*120.,Axis)*182.,29);
  break;
 case EForm::Evade:
  if(Elapsed<.72f)Trace(Origin-Axis*47.,Here-Axis*47.,5.7f);
  break;
 case EForm::Recall:
  if(F.Calling.Visible(F,Here,Origin))Trace(Origin-Axis*47.,Here-Axis*47.);
  Ring(F,Origin-Axis*65.,103,7,Turn);break;
 case EForm::Spiral:
  if(!Sparse)Ring(F,Seat,D.Radius*(.45f+Progress()*.51f),7,Turn*3,225);
  break;
 default:break;
 }
}
