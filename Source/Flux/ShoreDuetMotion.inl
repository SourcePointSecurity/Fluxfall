  case P::Nacre:{
   // Overlapping pearly plates open into a low dome. The two waves
   // expand from the inner guard to the collision radius of the outer one.
   const double Fly=Ease(Tm,0,.25),Open=Ease(Tm,.2,.73);
   const auto Hub=Route(Fly,86,22,.5);
   const double Size=39.+(R-39.)*Open;
   for(int I=0;I<8;++I){
    const auto Edge=Radial((I*.125+Tm*.063)*Tau);
    Curve(10,7.,I%2?Tint:Fur,.83,[&](double V){
     return Hub+(Edge*std::sin(V*1.57)+Up*(.61*std::cos(V*1.57)))*Size;
    });
   }
   Curve(28,5.,White,.82,[&](double U){return Hub+Radial(Tau*U)*Size+Up*(5.*std::cos(U*Tau*8.));});
   if(Open>0.)Scatter(At,Open,12,R*.84);
   break;
  }
  case P::Ora:{
   // A breathing bell descends over three staggered curtains of light.
   const double Fly=Ease(Tm,0,.21),Bloom=Ease(Tm,.15,.81);
   const auto Hub=Route(Fly,148,35,.7)+Up*(43.+63.*Bloom);
   const double Beat=1.+.17*std::sin(Tm*22.);
   for(int I=0;I<6;++I){
    const auto Axis=Radial(I*Tau/6.);
    Curve(8,6.,Fur,.91,[&](double V){
     return Hub+Axis*(V*Beat*(42.+89.*Bloom))+Up*((1.-V*V)*73.);
    });
    Curve(11,5.,I%2?Tint:White,.89,[&](double V){
     return Hub+Axis*(Beat*(42.+89.*Bloom)+V*(R*.61*Bloom)+13.*std::sin(12.*V+Tm*13.))-Up*(V*(108.+67.*Bloom));
    });
   }
   Curve(24,5.9,Tint,.91,[&](double V){return Hub+Radial(Tau*V)*(Beat*(42.+89.*Bloom));});
   break;
  }
  case P::Skip:{
   // Three skips across the lane then a hooked line returns to the gun.
   const double Go=Unit(Tm,.0,.31),Back=Ease(Tm,.45,.99);
   for(int Side:{-1,1}){
    Curve(32,5.2,Side==1?Fur:Tint,.93,[&](double V){
     const double U=Go*V;
     return At*U+Right*(Side*19.+36.*std::sin(Tau*U))-Up*(36.-104.*std::abs(std::sin(Tau*U*1.5)));
    });
   }
   const auto Hub=At*Go+Up*8.;
   Front(Hub,187.,Ease(Tm,.31,.86));
   if(Back>0.)Curve(24,5.9,White,.92,[&](double V){
    const double U=V*Back;
    return Mix(At,Scene.Home,U)+Up*(147.*Wing(U))+Right*(83.*std::sin(Tau*U));
   });
   break;
  }
  case P::Rasp:{
   const double Bite=Ease(Tm,.14,.32)-Ease(Tm,.33,.5)+Ease(Tm,.53,.67);
   const double Turn=Ease(Tm,.32,.67)*Tau*.5;
   const auto Hub=Route(Ease(Tm,0,.32),-56.,26.,.6);
   const auto Axis=Radial(Turn);
   // Both sides of the hammerhead sweep shut, reverse and bite again.
   for(int Side:{-1,1}){
    auto Rim=[&](double V){return Hub+Axis*((V-.5)*231.)+
     (Right*std::cos(Turn)-Ahead*std::sin(Turn))*(Side*(32.+129.*Wing(V)))+Up*(Side*(92.-68.*Bite));};
    Curve(18,9.,Fur,.87,Rim);
    for(int I=0;I<8;++I){
     const double U=(I+.5)/8.;
     const auto Jaw=Rim(U);
     Line(Jaw,Mix(Jaw,Hub,.42)+Axis*13.,8.,.22,White);
    }
   }
   Scatter(Hub,Ease(Tm,.35,.91),18,R);
   break;
  }
  case P::Chit:{
   const double Grab=Ease(Tm,.19,.46),Spread=Unit(Tm,.56,.88);
   const auto Hub=Route(Ease(Tm,0,.28),23.,13.,1.);
   for(int Side:{-1,1}){
    const auto Tip=Hub+Right*(Side*(R*(1.-Grab)+45.+Spread*81.));
    Curve(15,5.3,Tint,.92,[&](double V){return Tip*V+Right*(Side*116.*Wing(V));});
    for(int Finger:{-1,1}){
     Curve(13,11.,Finger==1?Fur:White,.9,[&](double V){
      return Tip+Up*((V-.5)*163.)+Right*(Side*((Finger==1?38.:12.)*Wing(V)+Finger*25.*(1.-Grab)));
     });
    }
   }
   if(Spread>0.)Scatter(Hub,Spread,18,R*.78);
   break;
  }
  case P::Flit:{
   // Banking wings follow the three moving hit windows from left to right.
   const double Fly=Ease(Tm,0,.17),Cross=Ease(Tm,.17,.68),Away=Ease(Tm,.68,1.02);
   const auto Hub=At*Fly+Right*((Cross-.5)*R*1.08)+Up*(114.*Wing(Fly)+184.*Away);
   for(int Side:{-1,1}){
    const auto Axis=Right*Side;
    for(int I=0;I<4;++I){
     Curve(12,7.-I*.84,I==0?White:I==1?Tint:Fur,.99-I*.08,[&](double V){
      return Hub+Axis*(V*(148.-13.*I))+Up*(Wing(V)*52.+V*std::cos(Tm*23.+I*.18)*86.)-
       Ahead*(V*(37.+I*31.));
     });
    }
    Curve(14,4.,Fur,.77,[&](double V){return Hub*V+Axis*(31.*V)+Up*(159.*Wing(V));});
   }
   break;
  }
  case P::Pogo:{
   // The spring compresses and releases a short ring on each punch.
   const auto Hub=Route(Ease(Tm,0,.23),21.,17.,.8);
   for(int I=0;I<3;++I){
    const double Fire=Cast.Move().Hit[I],Hit=Unit(Tm,Fire,Fire+.37);
    const double Coil=1.-Wing(Hit);
    Curve(11,6.,I==1?White:Fur,.84,[&](double V){
     return Hub-Ahead*((1.-V)*157.)+Hoop((I/3.+V*1.25+Tm*.7)*Tau)*(20.+29.*Coil);
    });
    if(Hit>0.&&Hit<1.)Curve(22,7.3,Tint,1.-Hit,[&](double V){
     return Hub+Hoop(Tau*V)*((.48+I*.25)*R*Hit)+Ahead*(45.*Hit);
    });
   }
   Scatter(Hub,Ease(Tm,.44,1.11),22,R*.74);
   break;
  }
  case P::Coil:{
   const double Fly=Ease(Tm,0,.35),Pull=Ease(Tm,.5,1.11);
   const auto Hub=Route(Fly,84.,27.,1.);
   for(int I=0;I<3;++I)Curve(26,7.,I==0?White:I==1?Fur:Tint,.92,[&](double V){
    const double Sweep=(I/3.+1.7*V-Tm*.71)*Tau;
    return Hub+Hoop(Sweep)*((1.-V)*(R*.62-74.*Pull))+Ahead*(V*84.);
   });
   if(Pull>0.)for(int Side:{-1,1})Curve(18,5.,Tint,.87,[&](double V){
    const double U=Pull*V;
    return Mix(Hub,Scene.Home,U)+Hoop((U*2.-Tm)*Tau)*(Side*52.*Wing(U));
   });
   break;
  }
  case P::Burr:{
   const double Flow=Unit(Tm,0,.71),Ash=Ease(Tm,.67,1.13);
   // Glowing dorsal spines follow the moving edge of the heated lane.
   for(int Side:{-1,1}){
    Curve(19,6.3,Tint,.92,[&](double V){
     return At*(V*Flow)+Right*(Side*(25.+63.*Wing(V)))+Up*(32.*std::sin(6.*V+Tm*12.));
    });
    for(int I=0;I<12;++I){
     const double U=Flow*I/12.;
     const auto Root=At*U+Right*(Side*39.);
     const auto Tip=Root+Up*(38.+74.*std::abs(std::sin(U*7.+Tm*10.)))+Right*(Side*59.)-Ahead*52.;
     Line(Root,Tip,9.,.24,I%2?Fur:White,.67+.28*U);
    }
   }
   Scatter(At*Flow,Ash,21,R);
   break;
  }
  case P::Silt:{
   // Twin paths ripple together before splitting into a three-way fork.
   const double Flow=Ease(Tm,0,.18),Fork=Ease(Tm,.14,.61);
   for(int Side:{-1,1})Curve(27,5.5,Side<0?Fur:White,.92,[&](double V){
    const double U=Flow*V;
    return At*U+Hoop((1.73*U-Tm)*Tau)*(Side*(19.+54.*Wing(U)));
   });
   for(int I=0;I<3;++I){
    const auto Ray=Hoop(Tau*(I/3.+Tm*.19));
    Curve(15,6.3,Tint,.97,[&](double V){
     return At*Flow+Ray*(R*Fork*V)+Ahead*(24.*std::sin(57.*V+11.*Tm));
    });
   }
   break;
  }
