#pragma once
#include "SpellVerseRules.h"
#include <cmath>

// All coordinates use Unreal centimetres. A projected gallery and the
// arena ask this same solver for the warning footprint and the live hit.
namespace FluxVerses
{
 constexpr double Circle=6.283185307179586;
 struct FPoint {
  double X=0,Y=0,Z=0;
  constexpr FPoint operator+(FPoint P)const{return {X+P.X,Y+P.Y,Z+P.Z};}
  constexpr FPoint operator-(FPoint P)const{return {X-P.X,Y-P.Y,Z-P.Z};}
  constexpr FPoint operator*(double D)const{return {X*D,Y*D,Z*D};}
  constexpr double Dot(FPoint P)const{return X*P.X+Y*P.Y+Z*P.Z;}
  constexpr double Size2()const{return Dot(*this);}
  constexpr FPoint Flat()const{return {X,Y,0};}
  constexpr FPoint Side()const{return {-Y,X,0};}
  constexpr FPoint Rise(double D)const{return {X,Y,Z+D};}
  constexpr bool Sane()const{return Size2()<1.e18;}
  FPoint Unit()const{
   const double D=Size2();
   return D>1.e-8&&Sane()?*this*(1./std::sqrt(D)):FPoint{1.,0.,0.};
  }
  FPoint Limit(double Length)const{
   return Size2()<=Length*Length?*this:Unit()*Length;
  }
 };
 constexpr FPoint Mix(FPoint A,FPoint B,double D){return A+(B-A)*Clamp(D);}
 inline FPoint Arc(double Turns,double R=1.){return {std::cos(Turns*Circle)*R,std::sin(Turns*Circle)*R,0.};}
 inline FPoint Turn(FPoint A,double Turns){
  const auto V=Arc(Turns);
  return A.Flat()*V.X+A.Side()*V.Y;
 }
 constexpr double Smooth(double D){const auto U=Clamp(D);return U*U*(3.-2.*U);}
 enum class EShape:unsigned char {Disk,Ring,Line,Fan};
 struct FArea {
  EShape Type=EShape::Disk;
  FPoint A,B;
  double Outer=0,Inner=0;
  static constexpr FArea Disk(FPoint P,double W){return {EShape::Disk,P,P,W,0};}
  static constexpr FArea Ring(FPoint P,double W,double I){return {EShape::Ring,P,P,W,I};}
  static constexpr FArea Line(FPoint P,FPoint Q,double W){return {EShape::Line,P,Q,W,0.};}
  static constexpr FArea Fan(FPoint P,FPoint Q,double W){return {EShape::Fan,P,Q,W,0.};}
  constexpr bool Sane()const{
   return Outer>0&&Outer<4000.&&Inner>=0&&Inner<Outer&&A.Sane()&&B.Sane()&&
      (Type!=EShape::Fan||(A-B).Size2()>1.);
  }
  constexpr FPoint Along(FPoint Point)const{
   const auto Link=B-A;
   return Link.Size2()>.0001?Mix(A,B,(Point-A).Dot(Link)/Link.Size2()):A;
  }
  constexpr bool Touch(FPoint Where)const{
   if(!Sane()||!Where.Sane())return false;
   if(Type==EShape::Fan){
    const auto Span=B-A;
    const double U=(Where-A).Dot(Span)/Span.Size2();
    if(U<0.||U>1.)return false;
    const double R=Outer*U+48.*(1.-U);
    return (Where-Mix(A,B,U)).Size2()<=R*R;
   }
   const auto Delta=Where-Along(Where);
   // Ground patterns have enough vertical reach for the visible body
   // of a hovering foe, but cannot hit across an entire upper storey.
   const auto Z=Delta.Z<0?-Delta.Z:Delta.Z;
   if(Z>Clamp(Outer*.61+129.,181.,315.))return false;
   const double D=Delta.Flat().Size2();
   return D<=Outer*Outer&&D>=Inner*Inner;
  }
 };
 struct FMap {
  FArea Shape[2];
  FPoint Center,From,Aim;
  int Used=0,Index=0,Limit=0;
  bool Final=false,Counter=false;
  constexpr void Add(FArea Zone){if(Used<2&&Zone.Sane())Shape[Used++]=Zone;}
  constexpr int Region(FPoint P)const{
   for(int I=0;I<Used;++I)if(Shape[I].Touch(P))return I;
   return -1;
  }
  constexpr double Weight(const FPlan& Plan,int Zone)const{
   if(Zone<0||Zone>=Used)return 0.;
   if(Zone&&Plan.Kind()==EKind::Seed&&Plan.Cast.Mode==1)return .50;
   if(Zone&&Plan.Kind()==EKind::Sun&&!Index&&Plan.Cast.Mode==2)return .60;
   return 1.;
  }
 };
 struct FSample {
  FPoint Player,Forward,Target;
  bool Found=false,Fresh=false,Wind=false,Unpaid=false;
  constexpr bool Sane()const{
   return Player.Sane()&&Forward.Sane()&&Forward.Size2()>.0001&&(!Found||Target.Sane());
  }
 };
 struct FTrack {
  FPlan Plan;
  FPoint Start,Heading,Anchor,Player,Look,Host,Focus,Previous,Velocity;
  FPoint Ice[Steps]{};
  int Painted=0,NextBeat=0;
  double Age=0,Distance2=0;
  bool Locked=false,Counter=false,NewHost=false;
  FMap Latest;
  FLedger Book;
  constexpr bool Active()const{return Plan.Ready()&&Age<Plan.Life();}
  constexpr bool Pending()const{return Active()&&NextBeat<Plan.Count();}
  constexpr bool Due()const{return Pending()&&Age+.000001>=Plan.At(NextBeat);}
  constexpr double Remaining()const{return Pending()?Clamp(Plan.At(NextBeat)-Age,0.,Plan.Life()):0.;}
  constexpr double Phase()const{
   return Pending()?1.-Clamp(Remaining()/(NextBeat?Plan.Interval():Plan.First())):1.;
  }
  bool Begin(FPlan P,FSample State,FPoint Point){
   *this=FTrack{};
   if(!P.Ready()||!State.Sane()||!Point.Sane()||(P.LockOn()&&!State.Found))return false;
   Plan=P;Player=Start=State.Player;Heading=Look=State.Forward.Unit();
   Anchor=Point;Host=Focus=Previous=State.Found?State.Target:Point;
   if(P.Kind()==EKind::Ice){Ice[0]=Anchor;Painted=1;}
   Counter=State.Wind&&State.Found;NewHost=State.Unpaid&&State.Found;
   return true;
  }
  // Call advance up to the next boundary, then invoke Beat and resolve
  // contacts before stepping farther. Distinct hosts can be selected
  // even when a slow frame crosses several beats.
  bool Advance(double Dt,FSample State){
   if(!Active()||!(Dt>=0&&Dt<1.e5)||!State.Sane())return false;
   const auto OldPlayer=Player;
   const double Until=Pending()?Plan.At(NextBeat):Plan.Life();
   const double To=Clamp(Age+Dt,Age,Until);
   Counter=State.Wind&&State.Found;NewHost=State.Unpaid&&State.Found;
   Player=State.Player;Look=State.Forward.Unit();
   Distance2=Clamp((Player-Start).Flat().Size2(),Distance2,1.e18);
   if(Plan.Kind()==EKind::Ice&&Painted<Plan.Count()){
    const double Period=Plan.First()/Plan.Count();
    while(Painted<Plan.Count()&&Painted*Period<=To+.000001){
     const double U=To>Age?(Painted*Period-Age)/(To-Age):1.;
     const auto Shift=(Mix(OldPlayer,Player,U)-Start).Flat()*(Plan.B()?1.55:1.);
     Ice[Painted++]=Anchor+Shift.Limit(950.);
    }
   }
   if(State.Found&&!Locked){
    const auto Motion=State.Target-Host;
    if(!State.Fresh&&To>Age+.00001)Velocity=(Motion*(1./(To-Age))).Limit(940.);
    else if(State.Fresh)Velocity={};
    Host=State.Target;
    if(Plan.Tracks()||State.Fresh)Focus=Host;
    if(Plan.Kind()==EKind::Moon&&Plan.B())Focus=Host+Velocity.Flat()*.24;
   }
   if(Plan.Kind()==EKind::Moon&&To+.000001>=Plan.First()-.195)Locked=true;
   Age=To;return true;
  }
  FMap Forecast()const{
   FMap Out;
   if(!Pending())return Out;
   const auto& Rule=Plan;
   const auto R=Rule.Spread();
   const int I=NextBeat;
   const bool Last=I+1==Rule.Count();
   Out.Index=I;Out.Center=Focus;Out.From=Player;
   Out.Aim=Look;Out.Limit=Rule.Limit();Out.Counter=Counter;
   const bool Group=Book.Unique>=2;
   switch(Rule.Kind()){
   case EKind::Storm:
    Out.Final=Rule.Full()&&Last&&Group;
    Out.Limit=Out.Final?2:1;
    Out.From=Focus.Rise(469.);
    Out.Add(FArea::Disk(Focus,Out.Final?R*1.85:R));
    break;
   case EKind::Jet:
    Out.Final=Rule.Full()&&Last&&Group;
    Out.Center=Player+Look*(Rule.Reach()*(Out.Final?1.27:1.));
    Out.Add(FArea::Fan(Player,Out.Center,R*(Out.Final?1.38:1.)));
    break;
   case EKind::Ice:{
    const int At=Min(Max(Painted-1,0),Rule.B()?I:Rule.Count()-1-I);
    Out.Final=Rule.Full()&&Last&&Distance2>=40000.;
    Out.From=I?Previous:Ice[At];Out.Center=Ice[At];
    Out.Add(FArea::Disk(Out.Center,R*(Out.Final?1.53:1.)));
    if(Rule.Plus()&&I)Out.Add(FArea::Line(Previous,Out.Center,R*.48));
    break;
   }
   case EKind::Wolf:
    Out.From=Rule.B()?Anchor:Player;
    Out.Final=Rule.Full()&&Counter&&!Book.Reward;
    Out.Aim=(Focus-Out.From).Unit();
    Out.Add(FArea::Disk(Focus,R));
    break;
   case EKind::Thread:{
    Out.Final=Rule.Full()&&Last&&Distance2>=40000.;
    Out.Center=Anchor;Out.Aim=(Anchor-Player).Unit();
    const auto Width=Out.Final?R*1.59:R;
    Out.Add(FArea::Line(Player,Anchor,Width));
    if(Rule.Plus())Out.Add(FArea::Disk(Anchor,Width*1.62));
    break;
   }
   case EKind::Moon:
    Out.From=Focus.Rise(610.);
    Out.Final=Rule.Full()&&Last&&Book.FirstPaid;
    if(!I||Out.Final)Out.Add(FArea::Disk(Focus,I?R*.93:R));
    else if(!Last||!Rule.Full())Out.Add(FArea::Ring(Focus,R*(Rule.Plus()?1.78:1.47),R*.73));
    break;
   case EKind::Seed:
    Out.Final=Rule.Full()&&Last&&(Book.Unique>=3||(NewHost&&Book.Unique==2));
    Out.From=I?Previous:Player;
    Out.Add(FArea::Disk(Focus,R*(Out.Final?1.46:1.)));
    if(I&&Rule.Cast.Mode==1)Out.Add(FArea::Disk(Previous,R*.72));
    break;
   case EKind::Sun:{
    const double U=double(I)/Max(1,Rule.Count()-1);
    const double A=Rule.B()?Clamp(Heading.Flat().Unit().Side().Dot(Look.Flat().Unit()),-1.,1.)*.40:U*.50;
    const auto Axis=Turn(Heading.Flat().Unit(),A);
    const auto Length=Rule.Beam()*(1.+(Rule.Plus()?.32*U:0.));
    Out.From=Out.Center=Anchor;Out.Aim=Axis;
    Out.Final=Rule.Full()&&Last&&Group;
    Out.Add(FArea::Line(Anchor-Axis*Length,Anchor+Axis*Length,R));
    if(Out.Final)Out.Add(FArea::Ring(Anchor,Length*.82,Length*.23));
    else if(Rule.Cast.Mode==2&&!I)Out.Add(FArea::Disk(Anchor,R*2.85));
    break;
   }}
   return Out;
  }
  bool Beat(){
   if(!Due())return false;
   Latest=Forecast();Previous=Latest.Center;++NextBeat;return true;
  }
  // This must run only after the native hit applied positive damage.
  // A whiff, protected actor or second overlap of a line costs nothing.
  constexpr double Ward(const FMap& Map,bool LiveWind){
   if(!Book.Hits||Book.Hits<=Book.WardCursor)return 0.;
   Book.WardCursor=Book.Hits;
   if(Plan.Kind()==EKind::Wolf&&Map.Final&&LiveWind&&!Book.Reward){
    Book.Reward=true;return .05;
   }
   if(Plan.Kind()==EKind::Seed&&Plan.Cast.Mode==2&&Book.Hits==1)return .04;
   if(Plan.Kind()==EKind::Moon&&Plan.Cast.Mode==2&&Book.Hits<=2)return .05;
   return 0.;
  }
 };
 // Independent from wall time. A coarse update visits the same time
 // boundaries and never loses a strike or pays a repeated one.
 template<class T,class U>
 inline bool Step(FTrack& Track,double Dt,T&& Input,U&& Invoke)
 {
  if(!Track.Active()||!(Dt>0&&Dt<1.e5))return false;
  const double End=Clamp(Track.Age+Dt,0.,Track.Plan.Life());
  for(int Guard=0;Guard<=Steps+1&&Track.Active();++Guard){
   auto NextTime=Track.Pending()?Clamp(Track.Plan.At(Track.NextBeat),Track.Age,End):End;
   // The moving mark freezes before impact. Enforce this boundary even
   // on machines that cross it and the first impact in one frame.
   if(!Track.Locked&&Track.Plan.Kind()==EKind::Moon)
    NextTime=Clamp(Track.Plan.First()-.195,Track.Age,NextTime);
   if(!Track.Advance(NextTime-Track.Age,Input(Track,NextTime)))return false;
   if(Track.Due()){
    if(!Track.Beat()||!Invoke(Track,Track.Latest))return false;
   }
   if(Track.Age+.0000001>=End)return true;
  }
  return !Track.Active();
 }
}
