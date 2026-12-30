#pragma once

// Cosmetic geometry only. A trace from the eye belongs to shot resolution,
// but a solid visual ribbon through the eye projects across the whole screen.
namespace SignatureLens
{
 struct FRange {
  double First=0,Last=1;
  constexpr bool Visible()const{return Last>First;}
 };
 // Clip in view space and allow the camera to advance while the beam fades.
 // A segment running parallel to the near plane must never be divided by zero.
 constexpr FRange Clip(double From,double To,double Near){
  if(From<Near&&To<Near)return {0,0};
  if(From<Near)return {(Near-From)/(To-From),1.};
  if(To<Near)return {0.,(From-Near)/(From-To)};
  return {};
 }
 constexpr double Front(double Width,double Fov,double Speed,double Duration){
  const double Multiple=Fov<54.?26.:Fov<72.?20.:13.;
  const double Cross=Width*Multiple;
  const double Shift=Speed*Duration;
  return (Cross>41.?Cross:41.)+(Shift<=0.?0.:Shift>=94.?94.:Shift);
 }
 constexpr float ClipSize(float Width,float Distance,float Fov){
  const float Bound=Distance*(Fov<54.f?.29f:Fov<72.f?.46f:.72f);
  return Width<Bound?Width:Bound;
 }
 template<class TField,class TVec>
 bool Fit(TField& F,TVec& A,TVec& B,double Width,double Duration){
  const auto Eye=F.Eye->GetComponentLocation();
  const auto View=F.Eye->GetForwardVector();
  const double Stop=Front(Width,F.Eye->FieldOfView,F.GetVelocity()|View,Duration);
  const auto Span=Clip((A-Eye)|View,(B-Eye)|View,Stop);
  if(!Span.Visible())return false;
  const auto Path=B-A;
  B=A+Path*Span.Last;
  A+=Path*Span.First;
  return (B-A).SizeSquared()>16.;
 }
 static_assert(!Clip(0,0,42).Visible()&&Clip(0,100,50).First==.5&&Clip(100,0,50).Last==.5);
}
