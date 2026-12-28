#include "Field.h"
#include "AudioFX.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void AField::PanelImpact(FVector Point,float Amount)
{
 const bool Broken=Squad.HitPanel(Amount);
 const auto& Shell=Squad.Panel;
 // The ward takes no direct damage, debuffs, kill credit or mastery through a panel.
 if(Broken){
  FluxSound(GetWorld(),45);
  LineOps.Feedback(*this,.48f,.08f);
  for(int I=0;I<22;++I){
   const FVector E=Shell.Right*FMath::FRandRange(-1.f,1.f)+FVector::UpVector*FMath::FRandRange(-1.f,1.f);
   Particle(Shell.Center+76*E,E*296+Shell.Normal*57,FVector(FMath::FRandRange(7.f,31.f),4,2),FMath::FRandRange(.13f,.34f),true);
  }
  Flare(Point,FLinearColor(.35f,2.1f,3.9f),142,.21f,1,1.3f);
 }else{
  Burst(Point,3,true);
  if(HuntImpact<=0){
   Flare(Point,FLinearColor(.35f,1.1f,2.9f),74,.082f,1,.38f);
   FluxSound(GetWorld(),7);HuntImpact=.079f;
  }
 }
}

// Reuse the world's unlit, nonblocking effect pool. The important attack
// warnings are independent of the cosmetic spark budget or a particle burst.
void AField::PaintHunt()
{
 int32 Used=0;
 auto Strip=[&](FVector A,FVector B,int Color,double Gauge){
  const FVector Span=B-A;
  const double Length=Span.Size();
  if(Length<.09 || Used>=96)return;
  const FVector Mid=(A+B)*.5,Size(Length,Gauge,Gauge);
  if(Used==HuntLines.Num())HuntLines.AddDefaulted();
  auto& Slot=HuntLines[Used++];
  if(!Slot.IsValid())Slot=Sprite(Color,Mid,Size);
  UStaticMeshComponent* M=Slot.Get();
  M->SetWorldTransform(FTransform(Span.Rotation(),Mid,Size*.01));
  if(M->GetMaterial(0)!=Paints[Color].Get())M->SetMaterial(0,Paints[Color].Get());
 };
 for(const auto& B:Bots)if(B.CrownFight)SummitCombat::Telegraph(*this,B,Strip);
 for(const auto& B:Bots)if(B.Mael)Maelstrom::Show(*this,B,Strip);
 for(const auto& B:Bots)if(B.Beacon)TitanBeam::Show(*this,B,Strip);
 for(const auto& B:Bots)if(B.Bloom)Rootwake::Telegraph(*this,B,Strip);
 for(const auto& B:Bots)if(B.Chimes)Carillon::Telegraph(*this,B,Strip);
 const auto& Pnl=Squad.Panel;
 const FVector Up=FVector::UpVector;
 const FVector EyeAt=GetPawnViewLocation();
 const auto& O=Squad.Orb;
 if(Pnl.Active()){
  // Only a chamfered rim, a sliver of light on the seams and a capacity
  // gauge. The target behind the barrier remains easy to track.
  const FVector M=Pnl.Center,X=Pnl.Right*Pnl.HalfWidth,Y=Up*Pnl.HalfHeight;
  const int Hue=Pnl.Life<.47f?0:1;
  for(double S:{-1.,1.}){
   Strip(M+X*S-Y*.78,M+X*S+Y*.78,Hue,2.3);
   Strip(M+Y*S-X*.78,M+Y*S+X*.78,Hue,2.3);
   for(double T:{-1.,1.}){
    Strip(M+Y*T+X*(.78*S),M+Y*(.78*T)+X*S,Hue,2.3);
    Strip(M+Y*(.90*T)+X*(.64*S),M+Y*(.64*T)+X*(.90*S),Hue,1.2);
    Strip(M+Y*(.18*T)+X*S,M+Y*(.12*T)+X*(.86*S),Hue,1.4);
   }
  }
  Strip(M+Y*1.08-X*.69,M+Y*1.08+X*.69,6,5.);
  Strip(M+Y*1.08-X*.69+Pnl.Normal*3,M+Y*1.08+X*(1.38*Pnl.HP/FMath::Max(Pnl.Max,1.f)-.69)+Pnl.Normal*3,4,3.7);
  for(const auto& B:Bots)if(B.Actor==Pnl.Owner.Get()){
   const FVector A=WildhuntVisual::Projector(B);
   const FVector End=M+X*((X|(A-M))>0?1.:-1.);
   const FVector Bow=(End+A)*.5+Up*39;
   auto RimPoint=[&](double T){return FMath::Lerp(FMath::Lerp(A,Bow,T),FMath::Lerp(Bow,End,T),T);};
   for(int I=0;I<9;I++){
    const double T=(I+FMath::Frac(Age*7.f))/9;
    Strip(RimPoint(T),RimPoint(FMath::Min(T+.075,1.)),1,1.6);
   }
   break;
  }
 }
 if(O.Flying()){
  const double U=O.Age/O.Flight;
  const FVector N=(O.To-O.From+Up*(4*O.Arc*(1-2*U))).GetSafeNormal();
  Strip(O.At-N*17,O.At+N*9,0,14);
  Strip(O.At-N*45,O.At-N*16,2,6);
  for(int I=0;I<3;I++){
   const FVector Rim=FVector::CrossProduct(N,Up).GetSafeNormal().RotateAngleAxis(I*120+Age*1130,N)*12;
   Strip(O.At+Rim-N*6,O.At+Rim-N*29,0,2.1);
  }
 }
 for(const auto& B:Bots){
  if(!Wildhunt::New(B.Type)||B.Stun>0||B.Disrupt>0||(B.Wind<=0&&B.Strike<=0))continue;
  const auto& H=B.Hunt;
  const double Charge=1.-FMath::Clamp(B.Wind/B.WindMax,0.f,1.f);
  if(B.Type==Wildhunt::Prism&&H.Linked&&B.Wind>0&&H.Ally.IsValid()){
   const FVector A=WildhuntVisual::Projector(B);
   for(int I=0;I<7;++I){
    const double U=(I+FMath::Frac(Age*8.f))/7;
    Strip(FMath::Lerp(A,H.LineEnd,U),FMath::Lerp(A,H.LineEnd,FMath::Min(1.,U+.09)),1,1.5+Charge*1.1);
   }
  }
  if(B.Type==Wildhunt::Weevil&&B.Wind>0){
   // A contracting cross warns where the shell will land. Zone owns the
   // separate, floor-clipped hit circles after impact.
   for(int I=0;I<4;I++){
    const FVector D=FVector::ForwardVector.RotateAngleAxis(I*90+Charge*88,Up);
    const FVector T=FVector::CrossProduct(Up,D);
    const FVector A=H.LineEnd+D*(130-62*Charge);
    Strip(A-T*27,A+D*27,0,4);Strip(A+T*27,A+D*27,0,4);
   }
  }
  if(B.Type==Wildhunt::Sentry){
   const bool Live=B.Wind<=0;
   if(Live&&(!H.Locked||B.Strike<.246f))continue;
   const FVector Delta=H.LineEnd-H.Origin;
   const FVector N=Delta.GetSafeNormal(),X=FVector::CrossProduct(N,Up).GetSafeNormal(),Y=FVector::CrossProduct(X,N);
   if(Delta.SizeSquared()<9)continue;
   const double R=58-29*Charge;
   for(int I=0;I<4;++I){
    const FVector D=I==0?X:I==1?Y:I==2?-X:-Y;
    Strip(H.Origin+D*R,H.Origin+D*(R+17),H.Locked?2:0,Live?5.:2.8);
   }
   // Prevent an incoming near-vertical streak from filling the camera.
   const double Trim=FMath::Clamp(195.-FVector::Dist(EyeAt,H.LineEnd),0.,Delta.Size()*.78);
   const FVector End=H.LineEnd-N*Trim;
   if(H.Locked) Strip(H.Origin,End,Live?0:2,Live?4.:1.65);
   else for(int I=0;I<10;++I){
    const double U=(I+FMath::Frac(Age*9.f))*.1;
    Strip(FMath::Lerp(H.Origin,End,U),FMath::Lerp(H.Origin,End,FMath::Min(1.,U+.051)),0,1.62);
   }
  }
 }
 // Orrery's horizon fan and the active line share the same clipped end
 // points as the combat test. Foreground sight blockers remain authoritative.
 if(Meridian.Phase!=FMeridian::EPhase::Rest){
  for(const auto& B:Bots)if(B.Actor==Meridian.Pilot.Get()&&B.Type==DriftOrrery::Type&&B.Stun<=0){
   const FVector Iris=DriftOrrery::Eye(B);
   const FVector Side=FVector::CrossProduct(Up,Meridian.Axis);
   const float Phase=1-FMath::Clamp(B.Wind/B.WindMax,0.f,1.f);
   if(FMeridian::Glint(B)){
    // Four tight brackets converge on the animated lens.
    for(FVector V:{Side,-Side,Up,-Up}){
     const FVector At=Iris+V*((26.+(1.-Phase)*52.)*B.Scale);
     Strip(At,At+V*25,1,5.);
    }
   }
   if(Meridian.Sweeping(B)||(B.Wind>0&&B.Pattern%3==1)){
    const bool Active=Meridian.Sweeping(B);
    const float T=Active?1.f-Meridian.Remaining/FMeridian::SweepTime:0.f;
    const double A=Meridian.Bearing*FMeridian::Angle*(2*T-1.);
    const FVector End=Meridian.Edge(*this,A);
    for(int I:{-1,1}){
     Strip(DriftOrrery::Muzzle(B,I),Meridian.Origin,Active?2:0,Active?5.:2.);
    }
    if(!Active){
     for(int I=0;I<12;I++){
      const double U=I/12.;
      Strip(FMath::Lerp(Meridian.Origin,End,U),FMath::Lerp(Meridian.Origin,End,U+.056),0,3.);
     }
     const FVector Final=Meridian.Edge(*this,-A);
     for(int I=0;I<7;I++){
      const double U=I/7.;
      Strip(FMath::Lerp(Meridian.Origin,Final,U),FMath::Lerp(Meridian.Origin,Final,U+.05),0,2.1);
     }
     // A moving chevron gives the direction of travel before the blast.
     const float U=FMath::Frac(Phase*1.96f);
     const FVector D=Meridian.Along(FMath::Lerp(A,-A,double(U)));
     FVector Point=Meridian.Origin+D*FMath::Min(750.,FVector::Dist(Meridian.Edge(*this,FMath::Lerp(A,-A,double(U))),Meridian.Origin)*.66);
     const FVector Stroke=FVector::CrossProduct(Up,D)*Meridian.Bearing;
     for(int I:{-1,1})Strip(Point-D*I*37.,Point+Stroke*52.,0,4.5);
    }else{
     Strip(Meridian.Origin,End,2,8.);
     Strip(Meridian.Origin+Up*6,End+Up*6,0,3.);
     const FVector Wake=Meridian.Edge(*this,A-3.6*Meridian.Bearing);
     for(int I=0;I<7;I++){
      const double U=(I+FMath::Frac(Age*5.f))/7.;
      Strip(FMath::Lerp(Meridian.Origin,Wake,U),FMath::Lerp(Meridian.Origin,Wake,FMath::Min(1.,U+.07)),0,2.);
     }
    }
   }else if(B.Wind>0){
    if(B.Pattern%3==0){
     for(int I:{-1,1}){
      const FVector A=DriftOrrery::Muzzle(B,I);
      const FVector N=(B.Lock-A).GetSafeNormal();
      for(int K=0;K<4;++K){
       const FVector E=A+N*(30+K*42.);
       Strip(E,E+N*29.,0,2.5+Phase*3.);
      }
     }
    }else{
     for(int I=0;I<3;++I){
      const FVector S=DriftOrrery::Satellite(B,I);
      Strip(S,DriftOrrery::Satellite(B,(I+1)%3),3,1.7+2*Phase);
      Strip(S,Iris,3,1.2+Phase);
     }
    }
   }
   break;
  }
 }
 SupportLine.Draw(*this,Strip);
 if(Used<=88)Packs.Show(*this,Strip);
 while(HuntLines.Num()>Used){
  auto Line=HuntLines.Pop(EAllowShrinking::No);if(Line.IsValid())Recycle(Line.Get());
 }
}

