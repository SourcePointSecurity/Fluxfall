#pragma once
#include "WildDuetRules.h"
#include <cmath>

// Local-space flight choreography shared by the draw path and motion probes.
// Positions are in cm. +X runs from the partner to the tagged impact, +Y
// crosses the firing lane, +Z stays vertical. None of this drives collision.
namespace WildDuet::Motion
{
 constexpr double Tau=6.283185307179586;
 constexpr int Capacity=216;
 struct FPoint
 {
  double X=0,Y=0,Z=0;
  constexpr FPoint operator+(FPoint B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
  constexpr FPoint operator-(FPoint B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
  constexpr FPoint operator*(double S)const{return {X*S,Y*S,Z*S};}
  constexpr double Length2()const{return X*X+Y*Y+Z*Z;}
 };
 constexpr FPoint Up{0,0,1},Right{0,1,0},Ahead{1,0,0};
 constexpr FPoint Mix(FPoint A,FPoint B,double U){return A+(B-A)*U;}
 constexpr double Clamp(double V){return V<0?0:V>1?1:V;}
 constexpr double Unit(double T,double Begin,double End){return Clamp((T-Begin)/(End-Begin));}
 constexpr double Ease(double T,double Begin,double End){const double A=Unit(T,Begin,End);return A*A*(3.-2.*A);}
 inline FPoint Radial(double Rads){return {std::cos(Rads),std::sin(Rads),0};}
 inline FPoint Hoop(double Rads){return {0,std::cos(Rads),std::sin(Rads)};}
 inline double Wing(double U){return std::sin(.5*Tau*Clamp(U));}
 enum class EInk:unsigned char {Fur,Element,Core};
 struct FStroke
 {
  FPoint A,B;
  double WidthA,WidthB,Light;
  EInk Ink;
 };
 struct FScene
 {
  FPlan Plan;
  FPoint Goal,Home;
  double Time=0;
  bool Strong=false,Confirmed=false;
 };

 template<class T> inline int Weave(const FScene& Scene,T&& Emit){
  const auto& Cast=Scene.Plan;
  if(!Cast.Valid()||!(Scene.Time>0&&Scene.Time<Cast.Move().Life))return 0;
  const auto At=Scene.Goal;
  const double Tm=Scene.Time,R=Cast.Radius();
  const double Fade=Ease(Tm,0,.065)*(1.-Ease(Tm,Cast.Move().Life-.22,Cast.Move().Life));
  int Count=0;
  constexpr auto Fur=EInk::Fur,Tint=EInk::Element,White=EInk::Core;
  auto Line=[&](FPoint A,FPoint B,double W,double Tail,EInk Ink,double Intensity=1.){
   const double Light=Clamp(Intensity*Fade);
   if(Light<.035||(A-B).Length2()<.25||W+Tail<.5)return;
   Emit(FStroke{A,B,W,Tail,Light,Ink});++Count;
  };
  // A sine taper keeps highlights inside both ends of a strand.
  auto Curve=[&](int N,double Width,EInk Ink,double Light,auto Path){
   FPoint Last=Path(0.);
   double Prior=.12*Width;
   for(int I=1;I<=N;++I){
    const double T0=double(I)/N;
    const FPoint Pos=Path(T0);
    const double W=Width*(.12+.88*Wing(T0));
    Line(Last,Pos,Prior,W,Ink,Light);
    Last=Pos;Prior=W;
   }
  };
  // The stroke starts narrow at the companion, crests, then splits into
  // the shape of the attack. Heights smoothly return to the confirmed hit.
  auto Route=[&](double T0,double Lift,double Spread,double Turns){
   const double A=T0*Turns*Tau;
   return At*T0+(Up*Lift+Hoop(A)*Spread)*Wing(T0);
  };
  auto Scatter=[&](FPoint Hub,double Phase,int Steps,double Span){
   for(int I=0;I<Steps;++I){
    const double A=Tau*I/Steps+(I%2?.07:-.052);
    const auto Dir=Radial(A)*(.55+.09*(I%5))+Up*(.13+.17*(I%4));
    const auto Head=Hub+(Dir-Up*(.4*Phase))*(Span*Phase);
    Line(Head-Dir*(Span*(.12+.02*(I%3))*Phase),Head,2.7,.21,I%3?Tint:White,1.-Phase*.63);
   }
  };
  auto Front=[&](FPoint Center,double Size,double Progress){
   const double Radius=Size*(.27+.73*Progress);
   for(int Side:{-1,1}){
    Curve(9,4.1,Tint,1.-.45*Progress,[&](double V){
     return Center+Radial((.135+V*.37)*Tau*Side)*Radius+Up*(8*Wing(V));
    });
   }
  };
  switch(Cast.Pet){
  case P::Faro:{
   // Two ram horns curl out of a moving wedge. Hoof scrapes travel back
   // against its direction of motion, then a short split shock front opens.
   const double A=Unit(Tm,0,.46),B=Ease(Tm,.46,.75);
   const double Scale=.53+.47*Ease(Tm,0,.15)+.59*B;
   const auto Ram=At*A+Up*(12*Wing(A));
   for(int Side:{-1,1}){
    const FPoint Across=Right*Side;
    const FPoint Face=Ram+Across*(42.*Scale)+Up*(17.+32.*B);
    Curve(25,13.5,Fur,1.,[&](double V){
     const double Angle=Tau*(1.03*V-.12)+.5*A;
     return Face+((Across*std::cos(Angle)+Up*std::sin(Angle))*(45.-34.*V)+
       Ahead*(-46.+65.*V))*Scale;
    });
    Curve(14,6.,Tint,.95,[&](double V){
     const double X=Unit(A-.55+.55*V,0,1);
     return At*X+Across*(64+28*Wing(V))*Scale-Up*(40+17*Wing(V));
    });
    const FPoint Jaw=Ram+Across*(27*Scale)-Up*25.;
    Line(Face+Across*(35*Scale),Jaw,5,12,Tint);
    Line(Jaw,Ram+Ahead*18.-Up*7.,12,3,White);
    for(int I=0;I<5;++I){
     const double Offset=std::fmod(3.*Tm+.2*I,1.);
     const auto Toe=Ram+Across*(50.+68.*Offset)-Up*53.-Ahead*(42.+138.*Offset);
     Line(Toe,Toe-Ahead*23.+Up*(26.*Offset),3,.1,Fur,1.-Offset);
    }
   }
   if(Tm>.46){Front(At-Up*45.,R,B);Scatter(At-Up*42.,B,12,157.);}
   break;
  }
  case P::Gasket:{
   // Ballistic capsule. Serrated wings index into the latch, count down
   // around the fuse, and open into radial fragments at the paid blast.
   const double A=Unit(Tm,0,.32),B=Unit(Tm,.32,.74),C0=Ease(Tm,.74,1.03);
   const auto Seed=Route(A,131.,0.,0.);
   const double Radius=13.+52.*B+117.*C0;
   if(A<1)Curve(14,8.,Tint,.85,[&](double V){return Route(A*(.15+.85*V),131.,0.,0.);});
   for(int I=0;I<8;++I){
    const double A0=(I*.125+.36*A+.42*B-.14*C0)*Tau;
    const auto D=Hoop(A0),Tangent=Hoop(A0+Tau*.25);
    const auto Root=Seed+D*Radius;
    const auto Spur=Root+(D*.36+Tangent*.12)*Radius;
    Line(Root-Tangent*(Radius*.29),Spur,5,8,Fur);
    Line(Spur,Root+Tangent*(Radius*.43),8,2,Fur);
    Line(Seed+D*(Radius*.24),Root,6,2,I<8*B?White:Tint);
    Line(Spur,Spur+Ahead*(18.+44.*C0),5,.2,Tint);
   }
   if(Tm>.74){
    Front(At-Up*47.,R,C0);
    Scatter(At,C0,19,R*.97);
    for(int Side:{-1,1})Curve(12,10.,White,.92,[&](double V){
     return At+Hoop((V*.415+.04)*Tau*Side)*(R*.41*C0);
    });
   }
   break;
  }
  case P::Nori:{
   // The outgoing strand is thin. Only an acknowledged strike blossoms
   // into gills and carries its luminous bead home along the inside curve.
   const bool Back=Scene.Confirmed&&Tm>=.34;
   const double A=Unit(Tm,0,.34),B=Unit(Tm,.34,.89);
   const double Open=.35+.65*Wing(B);
   for(int Side:{-1,1}){
    Curve(24,7.,Fur,Back?1.:1.-B,[&](double V){
     const double Pos=Back?B*V:A*V;
     const auto Head=Back?Mix(At,Scene.Home,Pos):At*Pos;
     return Head+(Up*(Back?84.:-37.)+Hoop(Pos*Tau*1.4+3.*Tm)*(Side*32.))*Wing(Pos);
    });
    if(Back){
     for(int I=0;I<3;++I)Curve(9,7.,I==1?Tint:Fur,.93,[&](double V){
      const double Angle=Side*(.41+.58*I);
      return At+(Right*(std::sin(Angle)*V*124.+Side*21.*Wing(V))+
       Up*(116.*std::cos(Angle)*V+37.*Wing(V))+Ahead*(-29.*Wing(V)))*Open;
     });
    }
   }
   const auto Bead=Back?Mix(At,Scene.Home,B)+Up*(84.*Wing(B)):At*A-Up*(37.*Wing(A));
   for(int I=0;I<8;++I){
    const double Angle=Tau*(I/8.+.54*Tm);
    const auto D=Hoop(Angle);
    Line(Bead+D*8.,Bead+D*24.,6,.3,I%2?White:Tint);
   }
   if(Back)Front(At-Up*28.,R,B);
   break;
  }
  case P::Cirrus:{
   // Two banks of swept pinions. The two cutting edges cross the target
   // a quarter second apart, then break into a pair of narrowing commas.
   for(int Side:{-1,1}){
    const auto Across=Right*Side;
    const double Beat=Side<0?.39:.63;
    const double A=Ease(Tm,0,Beat*.65);
    const double B=Ease(Tm,Beat*.55,Beat+.09),C0=Ease(Tm,Beat,Beat+.32);
    const double Scale=.23+.77*A;
    const auto WingBase=At*A+Across*((R*.55+37.)*A*(1.-B)-90.*C0)+
       Up*(142.*Wing(A)+A*(112.-135.*B)+56.*C0);
    auto Bend=[&](double V){
     return WingBase+(Across*(V*198.)+Up*(68.*Wing(V)-85.*V+104.*V*B)+
       Ahead*(48.*Wing(V)-135.*V))*Scale;
    };
    Curve(17,8.,White,.96,Bend);
    for(int I=0;I<8;++I){
     const double Root=.09+.107*I;
     const auto A0=Bend(Root);
     const auto Tip=A0+(Ahead*(-119.+4.*I)+Across*(26.+10.*I)-Up*(49.+47.*Wing(Root)))*Scale;
     Curve(5,10.,I%3?Fur:Tint,1.,[&](double V){return Mix(A0,Tip,V)+Up*(14*Scale*Wing(V));});
    }
    Curve(18,5.2,Tint,.88,[&](double V){
     return WingBase-Across*(R*.61*V)+Up*(64.*V+57.*Wing(V))-Ahead*(182.*V);
    });
   }
   break;
  }
  case P::Tock:{
   // Twin lightning filaments wind into a snare. The six uprights lean
   // inward and collapse on the impact instead of arcing to another foe.
   const double A=Unit(Tm,0,.24),B=Ease(Tm,.24,.58),C0=Ease(Tm,.58,.93);
   if(Tm<.41){
    for(int Side:{-1,1})Curve(11,5.,Fur,1.-B,[&](double V){
     return Route(A*V,62.,Side*32.,2.6);
    });
   }
   const double Size=A*(.96-.84*B);
   const auto Hub=At*A;
   for(int J=0;J<6;++J){
    const double Angle=Tau*(J/6.+.13*B+.08*C0);
    const auto Ray=Radial(Angle),Rightward=Radial(Angle+Tau*.25);
    const auto Toe=Hub+Ray*(R*Size)-Up*66.;
    const auto Peak=Hub+Ray*(R*Size*.74)+Up*(97.+45.*B);
    Curve(6,5.1,Tint,A,[&](double V){
     return Mix(Toe,Peak,V)+(Rightward*(26.*std::sin(V*15.+J*3.))+Ray*15.)*Wing(V);
    });
    Curve(5,6.,Fur,A,[&](double V){
     return Hub+Radial(Angle+V*Tau/6.)*(R*Size)-Up*(66.-14.*Wing(V));
    });
    if(J%3==0){
     Line(Peak,Peak+Ray*21.+Up*58.,10,2,White,A);
     Line(Peak+Ray*21.+Up*58.,Peak+Ray*9.+Up*95.,5,.2,Fur,A);
    }
   }
   if(Tm>.58){Front(At-Up*43.,R,C0);Scatter(At,C0,15,R*.81);}
   break;
  }
  case P::Rime:{
   // Two parallel pounces become three sets of claw marks, then shed ice.
   const double Leap=Ease(Tm,0,.40),Crack=Unit(Tm,.40,.87);
   for(int Side:{-1,1}){
    Curve(18,7.7,Fur,1.-.54*Crack,[&](double V){
     const double U=V*Leap;
     return At*U+Up*(207.*Wing(U))+Right*(Side*(17.+Wing(U)*52.));
    });
    for(int I=-1;I<=1;++I){
     const auto Root=At*Leap+Right*(Side*(30.+18.*I))+Up*(195.*Wing(Leap));
     Line(Root+Up*(61.-10.*I),Root+Right*(21.*Side)+Up*7.,4.,9.,White);
     Line(Root+Right*(21.*Side)+Up*7.,Root-Up*34.+Ahead*38.,9.,.5,Tint);
    }
   }
   if(Crack>0.){
    for(int I=0;I<8;++I){
     const auto Tip=At+Radial(I*Tau/8.)*(R*Crack);
     const double H=(I%2?82.:132.)*Wing(Crack);
     Line(Tip-Up*49.,Tip+Up*H,10.,.5,Tint);
     Line(Tip+Up*H,Tip+Right*17.-Up*26.,.5,4.,Fur);
    }
    Scatter(At,Crack,14,R*.73);
   }
   break;
  }
  case P::Brim:{
   // Alternating flame tongues follow a twisting salamander tail.
   const double Run=Unit(Tm,0,.62),Burst=Ease(Tm,.60,1.03);
   for(int Side:{-1,1}){
    Curve(28,9.,Fur,.97,[&](double V){
     const double U=V*Run;
     return At*U+Right*(Side*33.+38.*std::sin(15.*U-Tm*9.))+Up*(-44.*Wing(U));
    });
   }
   for(int I=0;I<11;++I){
    const double U=I/10.;
    if(U>Run)break;
    const auto Root=At*U+Right*(I%2?-48.:48.)-Up*(46.*Wing(U));
    const double H=46.+53.*(.5+.5*std::sin(I*.87-Tm*12.));
    Curve(6,11.2,I%2?Tint:White,1.-.4*Burst,[&](double V){
     return Root+Up*(H*V)+Right*(19.*std::sin(V*7.))*Wing(V)-Ahead*(V*23.);
    });
   }
   if(Burst>0.){Front(At,R,Burst);Scatter(At,Burst,15,R);}
   break;
  }
  case P::Fin:{
   // A skating ray sweeps one fin at a time across the impact line.
   const double Glide=Ease(Tm,0,.34),Ripple=Unit(Tm,.30,.95);
   const auto Hub=At*Glide+Up*(93.*Wing(Glide));
   Curve(22,5.,Fur,1.,[&](double V){return Route(V*Glide,93.,38.,2.);});
   for(int Side:{-1,1}){
    const double Reach=Ease(Tm,Side>0?.05:.33,Side>0?.32:.64);
    for(int K=0;K<3;++K){
     Curve(15,6.8-K,Fur,.94-.15*K,[&](double V){
      const double U=Reach*V;
      return Hub+Right*(U*R*Side)-Ahead*((46.+K*31.)*Wing(U))+
       Up*(std::sin(7.*U-Tm*9.+K*.43)*39.*Wing(U));
     });
    }
    Curve(15,4.6,Tint,1.,[&](double V){
     const double U=V*Reach;
     return Hub+Right*(U*R*Side)+Ahead*(15.*Wing(U))+Up*(17.*std::sin(31.*U+Tm*7.));
    });
   }
   if(Ripple>0.)Scatter(At,Ripple,17,R*.67);
   break;
  }
  case P::Mica:{
   // A rolling wheel of armor plates dives below the sight line and
   // bursts apart in the surface normal at the last instant.
   const double Roll=Ease(Tm,0,.55),Split=Ease(Tm,.52,.97);
   const auto Hub=At*Roll-Up*(69.*Wing(Roll));
   for(int Side:{-1,1}){
    Curve(18,5.4,Tint,.86,[&](double V){
     const double U=Roll*V;
     return At*U+Right*(Side*37.)-Up*(69.*Wing(U)+10.*std::sin(U*30.));
    });
   }
   for(int I=0;I<10;++I){
    const double A=Tm*10.+I*Tau*.1;
    const auto Face=Ahead*std::cos(A)+Up*std::sin(A),Axis=Up*std::cos(A)-Ahead*std::sin(A);
    const auto Plate=Hub+Face*(65.+99.*Split);
    for(int Side:{-1,1}){
     Line(Plate-Axis*17.+Right*(Side*30.),Plate+Face*15.,4.,12.,Fur);
     Line(Plate+Face*15.,Plate+Axis*22.+Right*(Side*26.),12.,1.,I%2?Tint:White);
    }
   }
   if(Split>0.){Front(At-Up*19.,R,Split);Scatter(At,Split,16,R*.8);}
   break;
  }
  case P::Lux:{
   // Four independent wings unfurl, followed by a thread back to the
   // operator. The return is visual and cannot pay another reward.
   const double Rise=Ease(Tm,0,.38),Bloom=Unit(Tm,.38,1.07);
   const auto Hub=At*Rise+Up*(111.*Wing(Rise));
   for(int Side:{-1,1}){
    Curve(15,5.2,Tint,.90,[&](double V){
     const double U=Rise*V;
     return At*U+Up*(111.*Wing(U))+Right*(Side*32.*std::sin(8.*U)*Wing(U));
    });
    for(int Pair=0;Pair<2;++Pair){
     const double Phase=Tm*20.+Pair*.7;
     const double Span=(Pair?102.:167.)*(.81+.18*std::cos(Phase));
     Curve(19,8.5,Pair?Fur:Tint,1.,[&](double V){
      return Hub+Right*(Side*Span*Wing(V))+Up*((Pair?-78.:104.)*Wing(V)+43.*std::sin(Tau*V))+
       Ahead*(58.*Wing(V)*std::sin(Phase));
     });
    }
   }
   if(Bloom>0.){
    Scatter(At,Bloom,21,R);
    Curve(22,4.2,White,1.,[&](double V){
     const double U=Bloom*V;
     return Mix(At,Scene.Home,U)+Hoop(U*Tau*2.)*(58.*Wing(U));
    });
   }
   break;
  }
#include "ShoreDuetMotion.inl"
  default:break;
  }
  if(Scene.Strong){
   for(int I=0;I<4;++I){
    const double Angle=(I*.25+.126+Tm*.14)*Tau;
    const auto In=Hoop(Angle),Edge=Hoop(Angle+Tau*.25);
    const auto Center=At+In*96.;
    Line(Center+Edge*12.,Center+In*17.,1,4,White,.84);
    Line(Center+In*17.,Center-Edge*12.,4,1,White,.84);
   }
  }
  // A landed class challenge signs the impact above the target. All
  // nine silhouettes reuse the same small depth-tested ribbon section.
  if(Scene.Confirmed&&Scene.Strong&&Cast.Col==Signature&&C::Extended(Cast.Role)){
   const double Life=Unit(Tm,Cast.Move().Hit[0],Cast.Move().Life);
   const double Drift=std::sin(int(FluxAspects::Rule(Cast.Role).Shape)*.54)*.28;
   const auto Hub=At+Up*(118.+54.*Life)+Right*(Drift*67.);
   const double Scale=29.+14.*Wing(Life),Turn=Life*1.08+Drift;
   switch(Cast.Hue){
    case Tone::Water:
     for(int I=0;I<2;++I)Curve(16,5.4,Tint,.97,[&](double U){
      const double Lift=std::sin((U*1.47-Life*.89+.18*I)*Tau)*.32;
      return Hub+Right*((U-.5)*3.4*Scale)+Up*((Lift+.52*I-.28)*Scale);
     });
     break;
    case Tone::Fire:
     for(int I=-1;I<=1;++I)Curve(9,I?5.1:7.6,I?Tint:White,.91,[&](double U){
      const double Curl=Wing(U)*std::sin(U*5.-Life*4.+I*.56);
      return Hub+Right*((I*.58+.32*Curl)*Scale)+Up*((U*(I?1.62:2.23)-.83)*Scale);
     });
     break;
    case Tone::Volt:
     for(int I:{-1,1}){
      const auto A=Hub+Right*(I*Scale*.58);
      const auto B=A-Right*(Scale*.52)+Up*(Scale*.04);
      const auto D=A+Right*(Scale*.33)+Up*(Scale*.16);
      Line(A+Up*Scale,B,1.4,5.6,Tint);
      Line(B,D,5.6,4.3,White);
      Line(D,A-Right*(Scale*.29)-Up*(Scale*1.07),4.3,1.1,Tint);
     }
     break;
    case Tone::Frost:
     for(int I=0;I<6;++I){
      const auto Ray=Hoop(I*Tau/6.+Turn*.33);
      Line(Hub,Hub+Ray*Scale,3.7,1.1,Tint);
      for(int J:{-1,1})Line(Hub+Ray*(Scale*.49),Hub+Hoop(I*Tau/6.+Turn*.33+J*.35)*(Scale*.82),2.9,.61,Tint);
     }
     break;
    case Tone::Light:
     for(int I=0;I<12;++I){
      const auto Ray=Hoop(I*Tau/12.+Turn);
      Line(Hub+Ray*(Scale*.35),Hub+Ray*((I%2?.76:1.3)*Scale),4.3,.35,I%2?White:Tint);
     }
     break;
    case Tone::Shadow:
     for(int I=0;I<2;++I)Curve(14,5.9,Tint,.94,[&](double U){
      const double Arc=Tau*(.18+.68*U)+Drift;
      return Hub+Hoop(Arc)*Scale+Right*(I*.63*Scale*Wing(U));
     });
     break;
    case Tone::Growth:
     for(int I:{-1,1})for(int J:{-1,1})Curve(8,3.9,Tint,.93,[&](double U){
      const double Angle=I*(.73+Life*.31);
      return Hub-Up*(.69*Scale)+Hoop(Tau*.25+Angle)*(U*1.65*Scale)+Hoop(Angle)*(J*Wing(U)*Scale*.32);
     });
     break;
    case Tone::Gravity:
     for(int I:{-1,1})Curve(17,5.3,Tint,1.,[&](double U){
      return Hub+Hoop(Turn*2.7+U*Tau*.79)*(Scale*I*(1.24-U));
     });
     break;
    case Tone::Steel:
     for(int I:{-1,1}){
      const auto Ray=Hoop(Tau*.25+I*(.72-Life*.19));
      const auto Hilt=Hub-Ray*(Scale*.56);
      const auto Quillon=Hoop(I*(.72-Life*.19))*(Scale*.37);
      Line(Hilt-Ray*(Scale*.49),Hilt,1.6,3.4,Tint);
      Line(Hilt-Quillon,Hilt+Quillon,3.2,3.2,White);
      Line(Hilt,Hub+Ray*(Scale*1.24),5.2,.64,Tint);
     }
     break;
    default:break;
   }
  }
  return Count;
 }
}
