#pragma once
#include "SpellVerseMotion.h"
#include <initializer_list>

// The forecast and the impact use the very same maps as the resolver.
// XY is the floor plane. Strokes have height even on the preview board.
namespace FluxVerses::Art
{
 constexpr int MaxLines=480;
 enum class EInk:unsigned char {Core,White,Edge,Warning,Low};
 struct FStroke {FPoint A,B;double Width,Alpha;EInk Ink;};
 template<class T>inline int Draw(const FTrack& Run,bool Quiet,T&& Emit){
  if(!Run.Active())return 0;
  const auto& Rule=Run.Plan;
  const auto Kind=Rule.Kind();
  const auto Next=Run.Forecast();
  const auto& Hit=Run.Latest;
  const bool Moving=Run.Pending(),Struck=Run.NextBeat>0;
  const auto& Key=Moving?Next:Hit;
  if(!Key.Used&&!Hit.Used)return 0;
  const double Age=Quiet?0.:Run.Age;
  const double Phase=Quiet?.5:Run.Phase();
  const double Progress=Struck?Clamp((Run.Age-Rule.At(Run.NextBeat-1))/.31):1.;
  const double Shock=Quiet?.72:Progress;
  const double Fade=Moving?1.:1.-Smooth(Progress);
  const auto Up=FPoint{0,0,1};
  const auto Light=Key.Final?EInk::Warning:EInk::White;
  int Lines=0;
  auto Trace=[&](FPoint A,FPoint B,double Size,EInk Ink,double Alpha=1.){
   if((A-B).Size2()<.001||Alpha*Fade<.008)return;
   Emit(FStroke{A,B,Size,Clamp(Alpha*Fade),Ink});++Lines;
  };
  auto Hoop=[&](FPoint C,FPoint I,FPoint J,double R,double Begin,double Span,int N,double Width,EInk Hue,double Gain){
   auto At=[&](int K){
    const auto W=Arc(Begin+Span*K/N,R);return C+I*W.X+J*W.Y;
   };
   for(int K=0;K<N;++K)Trace(At(K),At(K+1),Width,Hue,Gain);
  };
  auto Ring=[&](FPoint C,double R,double W,EInk Hue,double Gain,int N=24){
   Hoop(C,{1,0,0},{0,1,0},R,0.,1.,N,W,Hue,Gain);
  };
  auto Jag=[&](FPoint From,FPoint To,double Width,double Jitter,EInk Hue,double Gain){
   const auto Side=(To-From).Flat().Unit().Side();
   FPoint Last=From;
   for(int J=1;J<=10;++J){
    const double Amount=J<10?Jitter*(.55+.45*std::sin((J*.643+Age*3.)*Circle)):0.;
    const auto End=Mix(From,To,J*.1)+Side*((J%2?1.:-1.)*Amount)+
     Run.Heading.Flat().Unit()*(Amount*std::sin(J*19.));
    Trace(Last,End,Width,Hue,Gain);
    Last=End;
   }
  };
  auto Border=[&](const FArea& Shape,double Power,EInk Hue){
   const auto A=Shape.A.Rise(-66.),B=Shape.B.Rise(-66.);
   if(Shape.Type==EShape::Ring||Shape.Type==EShape::Disk){
    Ring(A,Shape.Outer,3.9,Hue,Power);
    if(Shape.Inner>0)Ring(A,Shape.Inner,2.8,Hue,Power*.74,18);
    return;
   }
   const auto D=(B-A).Flat().Unit(),S=D.Side();
   const double W=Shape.Outer;
   const double Narrow=Shape.Type==EShape::Line?W:48.;
   for(int I:{-1,1})Trace(A+S*(Narrow*I),B+S*(W*I),3.5,Hue,Power);
   if(Shape.Type==EShape::Fan)Trace(B-S*W,B+S*W,3.6,Hue,Power);
   else{
    Hoop(A,D,S,W,.25,.5,9,3.5,Hue,Power);
    Hoop(B,D,S,W,-.25,.5,9,3.5,Hue,Power);
   }
  };
  if(Moving){
   for(int J=0;J<Next.Used;++J)Border(Next.Shape[J],.31+.32*Phase,EInk::Warning);
   if(Kind!=EKind::Jet&&Kind!=EKind::Thread&&Kind!=EKind::Sun){
    const auto C=Next.Center.Rise(-56.);
    for(int K=0;K<4;++K){
     const auto Axis=Arc(.25*K+Age*.065);
     const auto P=C+Axis*(95.-36.*Phase);
     Trace(P,P+Axis*29.,4.7,EInk::White,.84);
     Trace(P,P.Rise(18.),3.8,EInk::Core,.79);
    }
   }
  }
  if(Struck&&Progress<1.){
   for(int J=0;J<Hit.Used;++J)Border(Hit.Shape[J],1.-.8*Shock,EInk::Core);
  }
  const auto C=Key.Center;
  switch(Kind){
  case EKind::Storm:{
   const auto Kite=C+FPoint{0,0,338.}+Arc(Age*.59,61.);
   const auto Span=Run.Heading.Flat().Unit().Side();
   const auto Nose=Kite.Rise(79.),Tail=Kite.Rise(-65.);
   for(int S:{-1,1}){
    const auto Wing=Kite+Span*(S*(121.+17.*std::sin(Age*Circle*2.)));
    const auto Bend=Wing.Rise(-49.)-Span*(S*28.);
    Trace(Nose,Wing,8.,EInk::Core);Trace(Wing,Bend,5.7,EInk::White);
    Trace(Bend,Tail,7.2,EInk::Core);Trace(Wing,Kite,4.,EInk::Edge);
    Trace(Bend,Kite,3.7,EInk::White,.84);
    for(int K=0;K<3;++K){
     const auto Root=Mix(Bend,Tail,.29*K);
     Trace(Root,Root+Span*(S*15.)-Up*(33.-6.*K),4.,EInk::Core,.8);
    }
   }
   Trace(Nose,Tail,6.,Light);
   Ring(Kite,144.,3.,EInk::Core,.73);
   if(Moving)Jag(Tail,C,3.3,17.,EInk::Core,.26+.5*Phase);
   if(Struck&&Progress<1.){
    const auto Impact=Hit.Center;
    Jag(Kite,Impact,8.,44.,EInk::White,1.-Shock);
    Jag(Kite,Impact,12.,26.,EInk::Core,.87-.6*Shock);
    for(int J=0;J<3;++J)Jag(Impact,Impact+Arc(J/3.,97.+114.*Shock),3.7,16.,EInk::Core,.89-Shock*.73);
   }
   break;
  }
  case EKind::Jet:{
   const auto Forward=Key.Aim,Right=Forward.Flat().Unit().Side();
   const auto Mouth=Key.From+Forward*113.+Right*31.-Up*7.;
   for(int J=0;J<7;++J){
    FPoint Prior=Mouth;
    for(int I=1;I<=15;++I){
     const double U=I/15.;
     const double Curl=.15*J+U*.62-Age*1.31;
     const double Scale=Rule.Spread()*U*(J==0?.05:.28+.31*(J%3));
     const auto Twist=Arc(Curl,Scale);
     const auto P=Mix(Mouth,Key.Center,U)+Right*Twist.X+Up*(Twist.Y*.31+U*U*74.);
     const double W=(1.17-U)*18.;
     Trace(Prior,P,W,J==0?EInk::White:J%3?EInk::Core:EInk::Warning,.89-.56*U);
     Prior=P;
    }
   }
   for(int J=0;J<19;++J){
    const auto U=std::fmod(Age*2.18+J*.618,1.);
    const auto P=Mix(Mouth,Key.Center,U)+Right*(std::sin(49.*J)*U*Rule.Spread())+Up*(U*(J%5)*24.);
    Trace(P,P+Forward*(38.+U*39.)+Up*19.,4.,EInk::Warning,.85-U*.54);
   }
   break;
  }
  case EKind::Ice:{
   for(int J=0;J<Run.Painted;++J){
    const auto P=Run.Ice[J].Rise(-55.);
    if(J)Trace(Run.Ice[J-1].Rise(-55.),P,4.6,EInk::Core,.78);
    const auto Depth=(P-C.Rise(-55.)).Size2();
    const bool NextShard=Depth<100.;
    const double R=NextShard?74.:43.;
    for(int I=0;I<6;++I){
     const auto V=Arc(I/6.+J*.21,R);
     Trace(P,P+V,3.6,NextShard?Light:EInk::Core,.74);
     for(int K:{-1,1})Trace(P+V*.55,P+V*.82+V.Side()*(K*.18),2.9,EInk::Core,.67);
    }
   }
   if(Struck&&Progress<1.){
    const auto P=Hit.Center.Rise(-55.);
    for(int J=0;J<9;++J){
     const auto Axis=Arc(.618*J),Right=Axis.Side();
     const auto Root=P+Axis*(43.+J%3*65.);
     const auto End=Root+Axis*(31.+57.*Shock)+Up*((94.+48.*(J%4))*Smooth(Shock*3.));
     Trace(Root-Right*16.,End,6.8,EInk::Core,.97-Shock*.66);
     Trace(Root+Right*16.,End,3.5,EInk::White,.92-Shock*.53);
     Trace(Root-Right*16.,Root+Right*16.,4.2,Light);
    }
   }
   break;
  }
  case EKind::Wolf:{
   // The mask's ears lift when the guard catches an attack windup.
   const auto Axis=(C-Key.From).Flat().Unit(),Side=Axis.Side();
   const auto Face=Rule.B()?Key.From.Rise(148.):Key.From+Axis*247.+Side*157.+Up*96.;
   const auto Jaw=Face.Rise(-58.);
   const auto Nose=Face+Axis*43.-Up*17.;
   for(int I:{-1,1}){
    const auto S=Side*I;
    const auto Ear=Face+S*83.+Up*(Key.Counter?131.:91.);
    const auto Brow=Face+S*34.+Up*61.;
    const auto Eye=Face+S*44.+Up*17.;
    const auto Cheek=Face+S*89.-Up*8.;
    const auto Fang=Jaw+S*27.;
    Trace(Face.Rise(48.),Brow,6.,EInk::Core);
    Trace(Brow,Ear,6.,EInk::Core);Trace(Ear,Cheek,6.,EInk::Core);
    Trace(Cheek,Fang,5.,Light);Trace(Fang,Jaw,5.,EInk::Core);
    Trace(Cheek,Eye,4.,EInk::Core);Trace(Eye,Nose,3.8,EInk::Edge);
    Trace(Eye+S*21.+Up*6.,Eye-S*13.-Up*5.,6.,Key.Counter?EInk::Warning:EInk::White);
    Trace(Fang,Nose,4.,Light);Trace(Fang,Fang+Axis*8.-Up*23.,4.3,EInk::White);
    Trace(Brow,Eye,4.,EInk::Core);Trace(Ear,Eye,3.,EInk::Edge);
   }
   if(Moving)Trace(Face,C,2.7,EInk::Warning,.39);
   if(Struck&&Progress<1.)for(int J=0;J<3;++J){
    const double U=Clamp(Shock*1.45-J*.17);
    Hoop(Mix(Face,Hit.Center,U),Side,Up,42.+132.*U,.0,1.,16,6.-J,EInk::Core,.96-.6*U);
   }
   break;
  }
  case EKind::Thread:{
   const auto Side=Key.Aim.Flat().Unit().Side();
   const auto Buoy=C.Rise(43.+19.*std::sin(Age*Circle*2.));
   for(int J=0;J<3;++J)Ring(Buoy.Rise(27.-24.*J),J==1?65.:40.,5.,J==1?Light:EInk::Core,.92,16);
   for(int I=0;I<4;++I){
    const auto V=Arc(.25*I+Age*.43,40.);
    Trace(Buoy+V+Up*27.,Buoy+V-Up*20.,6.,EInk::Core);
    Trace(Buoy+V-Up*20.,C.Rise(-38.),4.,EInk::Core);
   }
   for(int J=0;J<3;++J){
    FPoint Prior=Key.From;
    for(int I=1;I<=27;++I){
     const double U=I/27.;
     const auto Twist=Arc(2.9*U+J/3.+(Rule.B()?1.7:-1.7)*Age,Rule.Spread()*.65);
     const auto P=Mix(Key.From,C,U)+Side*Twist.X+Up*(Twist.Y*.47);
     Trace(Prior,P,6.,J?EInk::Core:EInk::White,.78);
     Prior=P;
    }
   }
   break;
  }
  case EKind::Moon:{
   const auto Side=Run.Heading.Flat().Unit().Side();
   const auto Center=C.Rise(106.+505.*(Struck?0.:1.-Smooth((Phase-.68)/.32)));
   const double R=146.-61.*Phase;
   if(!Struck){
    Hoop(Center,Side,Up,R,0.,1.,36,8.,EInk::Core,.98);
    Hoop(Center+Side*(R*.38),Side,Up,R*.83,.24,.52,18,5.,Light,.93);
    for(int J=0;J<12;++J){
     const auto P=Arc(J/12.+Age*.26,R+24.);
     Trace(Center+Side*P.X+Up*P.Y,Center+Side*(P.X*1.21)+Up*(P.Y*1.21),3.,EInk::White,.69);
    }
    for(int I:{-1,1})Trace(Center+Side*(I*R),C+Side*(I*Rule.Spread()),3.3,EInk::Core,.55);
    if(Rule.B())Trace(Run.Host,C,4.,EInk::Warning,.85);
    Ring(C.Rise(-48.),Run.Locked?65.:96.,5.,Run.Locked?EInk::White:EInk::Core,.86);
   }else if(Progress<1.){
    for(int J=0;J<4;++J){
     const double Width=Rule.Spread()*Clamp(Shock*1.26-J*.12);
     Ring(Hit.Center.Rise(-50.+21.*J),Width,9.-J,EInk::Core,.99-Shock*.48);
    }
    for(int I=0;I<12;++I){
     const auto Axis=Arc(I/12.);
     Trace(C+Axis*(45.+Shock*99.),C+Axis*(125.+Shock*216.)+Up*(58.+I%4*20.),4.,Light,.83-.69*Shock);
    }
   }
   break;
  }
  case EKind::Seed:{
   const auto Axis=(C-Key.From).Flat().Unit(),Side=Axis.Side();
   auto Path=[&](double U){return Mix(Key.From,C,U)+Up*(std::sin(Circle*.5*U)*214.);};
   const auto Pod=Path(Phase);
   for(int J=0;J<15;++J)Trace(Path(J/15.),Path((J+1)/15.),3.8,J/15.<Phase?EInk::Core:EInk::Low,.78);
   Hoop(Pod,Side,Up,38.,0.,1.,12,5.,Light,.86);
   for(int I=0;I<5;++I){
    const auto V=Arc(I/5.+Age*.39,133.-48.*Phase);
    const auto Root=C.Rise(-55.),Tip=C+V+Up*45.;
    Trace(Root,Tip,5.2,EInk::Core,.76);
    Trace(Tip,C+V.Side()*.44,4.,EInk::Core,.85);
    Trace(Root,C+V.Side()*.44,3.,EInk::White,.55);
   }
   if(Struck&&Progress<1.)for(int J=0;J<15;++J){
    const auto Axis2=Arc(J*.618);
    const auto Base=Hit.Center+Axis2*(Shock*Rule.Spread());
    Trace(Base,Base+Axis2*52.+Up*(79.+J%4*26.),6.,EInk::Core,.97-.71*Shock);
   }
   break;
  }
  case EKind::Sun:{
   const auto Axis=Key.Aim,Side=Axis.Side(),Hub=C.Rise(146.);
   for(int J=0;J<12;++J){
    const auto V=Arc(J/12.+Age*.22);
    Trace(Hub+V*64.,Hub+V*(J%2?96.:122.),7.,J%2?EInk::Core:Light,.96);
   }
   Ring(Hub,64.,7.,EInk::Core,.93);
   Hoop(Hub,Side,Up,64.,0.,1.,20,4.,Light,.98);
   for(int I:{-1,1}){
    const auto V=Axis*I;
    Trace(Hub,Hub+V*127.-Up*88.,7.8,EInk::Core,.97);
   }
   if(Struck&&Progress<1.&&Hit.Used){
    for(const auto Tip:{Hit.Shape[0].A,Hit.Shape[0].B}){
     Trace(Hub,Tip,10.,EInk::Core,1.-Shock*.42);
     Trace(Hub.Rise(12.),Tip.Rise(12.),4.7,EInk::White,1.-Shock*.76);
     Trace(Tip.Rise(27.),Tip.Rise(-57.),6.,Light,.94);
    }
   }
   break;
  }}
  return Lines;
 }
}
