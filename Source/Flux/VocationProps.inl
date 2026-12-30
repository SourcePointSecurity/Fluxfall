// The drills use one articulated suit. Silhouettes stay legible from the
// side of the deck, even when the full replay is reduced to a card.
void Crest(V Head,V Side,V Facing,Ink Shade,float K)
{
 const int Id=Take.Id;
 const Ink Pale=Blend(Armor,Ice,.64f);
 const V Crown=Head+Up*.164f,Back=Crown-Facing*.136f;
 if(Id==C::Corsair||Id==C::Musketeer||Id==C::Outrider||Id==C::Reaver||Id==C::Shipwright){
  const float Pitch=Id==C::Outrider?-.17f:Id==C::Reaver?.23f:.04f;
  const V Tilt=Up+East*Pitch;
  Tube(Crown,Crown+Tilt*.039f,.34f,.37f,Shade,Id==C::Corsair?3:9);
  Tube(Crown+Tilt*.039f,Crown+Tilt*.132f,.223f,.175f,Navy);
  Loop(Crown+Tilt*.066f,Side,Side.Cross(Tilt),.228f,.021f,Gold,10);
  if(Id==C::Musketeer||Id==C::Corsair){
   const auto Base=Crown-Side*.193f;
   const auto Tip=Base+V{-.353f,0,.22f+.049f*std::sin(Drift*2)};
   Tube(Base,Tip,.068f,.003f,Id==C::Corsair?Pale:Red,5);
   Cut(Base,Tip,.012f,Gold);
  }
  return;
 }
 if(Id==C::Chaplain||Id==C::Oracle||Id==C::Dreamcaller||Id==C::Sunweaver||Id==C::Aurorist||Id==C::Astronomer){
  const auto HaloSpot=Head+Up*(.342f+.048f*std::sin(Drift));
  Loop(HaloSpot,East,North+Up*.25f,.31f,.022f,Gold);
  for(int J=0;J<5;++J){
   const float T=J*Circle/5+Drift;
   Jewel(HaloSpot+Spin(East,North+Up*.25f,T)*.31f,.031f,Pale);
  }
  Glow(HaloSpot,.39f,Armor,.31f);
  return;
 }
 if((Id>=C::Falconer&&Id<=C::Beastbinder)||Id==C::Nightblade||Id==C::Harrier){
  for(float Sign:{-1.f,1.f}){
   const auto A=Crown+Side*(.138f*Sign);
   const auto B=A-East*.19f+Up*.212f+Side*(Sign*.084f);
   Tube(A,B,.112f,.008f,Shade,4);
   Tri(A+East*.07f,A-East*.046f,B+East*.013f,Pale);
   Cut(A+Up*.032f,B,.014f,Gold);
  }
  return;
 }
 if(Id==C::Tactician||Id==C::Cartographer||Id==C::Machinist||Id==C::Bombsmith||Id==C::Automaton||Id==C::Clockmaker){
  const auto Rim=Head-Side*.258f;
  Tube(Rim,Rim-Side*.052f,.121f,.133f,Gold,8);
  Tube(Rim-Side*.053f,Rim-Side*.062f,.088f,.082f,Navy,8);
  Cut(Rim,Rim+Up*.36f-East*.12f,.014f,Steel);
  Jewel(Rim+Up*.36f-East*.12f,.046f,Armor);
  for(int I=0;I<6;++I){
   const V Axis=Spin(Up,East,I*Circle/6+Drift);
   Box(Rim+Axis*.128f,Axis*.028f,Side*.04f,Side.Cross(Axis)*.029f,Gold);
  }
  return;
 }
 if((Id>=C::Swordmaster&&Id<=C::Warden)||Id==C::Saltwright){
  Tube(Back+East*.03f,Crown+East*.18f,.063f,.065f,Gold,6);
  for(int J=0;J<7;++J){
   const auto Base=Crown+East*((J-3)*.047f);
   const auto Top=Base+Up*(.19f-.008f*(J-4)*(J-4))-East*(.235f-.018f*J+.057f*std::sin(Drift));
   Tube(Base,Top,.031f,.056f,J==0||J==6?Gold:Armor,4);
  }
  if(Id==C::Valkyrie||Id==C::Bladesinger){
   for(float Sign:{-1.f,1.f}){
    const V Base=Head+Side*(.24f*Sign)+Up*.04f;
    for(int J=0;J<3;++J)Tube(Base,Base+Up*(.08f+.091f*J)-East*(.29f+.055f*J),.062f,.007f,Ice,4);
   }
  }
  return;
 }
 if(Id>=C::Sharpshooter&&Id<=C::Dragoon){
  const auto Peak=Head+Facing*.26f+Up*.129f;
  Box(Peak,Facing*.12f,Side*.185f,Up*.022f,Shade);
  Box(Peak+Up*.04f,Facing*.078f,Side*.039f,Up*.03f,Gold);
  Tube(Back,Back+Up*.099f,.125f,.116f,Pale,6);
  return;
 }
 const Ink Aura=Tints[int(Sequence.Tone)];
 switch(Sequence.Tone){
  case Tone::Volt:case Tone::Steel:
   for(float Sign:{-1.f,1.f}){
    const V Start=Crown+Side*(.159f*Sign);
    const V Elbow=Start-Up*.024f-East*.19f;
    const V End=Elbow+Up*.215f-East*.114f;
    Tube(Start,Elbow,.052f,.062f,Gold,5);
    Tube(Elbow,End,.062f,.011f,Aura,5);
    if(K>.38f)Spark(Start,End,.015f,Aura);
   }
   break;
  case Tone::Water:case Tone::Frost:
   for(int N=0;N<4;++N){
    const V Heel=Crown+East*((N-2)*.069f);
    const V Tip=Heel-East*(.42f-.081f*N)+Up*(.18f+.029f*N+.041f*std::sin(Drift*3+N));
    Tube(Heel,Tip,.084f,.004f,N==3?Ice:N%2?Aura:Armor,5);
   }
   break;
  case Tone::Fire:
   for(int J=-1;J<=1;++J){
    const float Lift=.21f+.066f*std::sin(8*Drift+J);
    const auto Start=Crown+East*(J*.117f);
    Tube(Start,Start+Up*Lift-East*.14f,.091f,.004f,J?Armor:Gold,5);
    Jewel(Start+Up*(Lift+.064f)-East*.172f,.024f,J?Gold:Pale);
   }
   Glow(Crown+Up*.117f,.327f,Aura,.47f);
   break;
  case Tone::Growth:
   for(int J=0;J<5;++J){
    const V Axis=Anchor(J*Circle/5);
    const V End=Crown+Axis*.205f+Up*(.132f+.067f*std::sin(Drift*3+J));
    Tube(Crown,End,.09f,.004f,J%2?Armor:Aura,5);
   }
   break;
  default:
   Tube(Crown,Crown+Up*.231f-East*.127f,.19f,.051f,Shade,7);
   Tube(Crown-Up*.025f,Crown+Up*.009f,.292f,.299f,Gold,8);
   break;
 }
}
void Receiver(V Base,V Cast,V Lateral,Ink Rim)
{
 const int Id=Take.Id;
 const V Side=Lateral-Cast*Lateral.Dot(Cast);
 const auto Rear=Base-Cast*.181f;
 if(Id==C::Bowyer||Id==C::Dragoon){
  const auto Shaft=Base+Cast*.349f;
  const V Bend=Id==C::Bowyer?Up:Side*.91f+Up*.38f;
  const float Draw=Bell(Launch);
  for(float Sign:{-1.f,1.f}){
   const V Center=Shaft+Bend*(.371f*Sign)-Cast*.049f;
   const V End=Center+Bend*(.297f*Sign)-Cast*(.142f+.071f*Draw);
   Tube(Shaft,Center,.068f,.051f,Armor,6);
   Tube(Center,End,.052f,.022f,Gold,6);
   Cut(End,Base-Cast*(.17f*Draw),.008f,Ice);
  }
  Weapon=Shaft+Cast*.341f;
  Tube(Base-Cast*.23f,Weapon,.027f,.018f,Steel,6);
  Tube(Weapon-Cast*.115f,Weapon,.062f,.002f,Rim,4);
  return;
 }
 const bool Long=Id==C::Sharpshooter||Id==C::Musketeer||Id==C::Railgunner;
 const float Span=Long?1.24f:Id==C::Gunsmith?.601f:.77f+.072f*(Id%3);
 const V Rail=Base+Cast*(Span*.28f);
 const V Upward=Cast.Cross(Side).Axis();
 Weapon=Base+Cast*Span;
 Box(Rail,Cast*.314f,Side*.089f,Upward*.104f,Steel);
 Box(Rail+Upward*.078f,Cast*.334f,Side*.095f,Upward*.042f,Armor);
 Box(Rear,Cast*.194f,Side*.071f,Upward*.094f,Navy);
 Box(Rail-Upward*.126f,Cast*.076f,Side*.072f,Upward*.115f,0x192c43);
 if(Id==C::Bombardier||Id==C::Bombsmith||Id==C::Saboteur){
  const auto Drum=Rail+Upward*.061f;
  const float Radius=Id==C::Bombardier?.19f:.139f;
  Weapon=Weapon+Upward*.061f;
  Tube(Drum-Cast*.33f,Weapon,Radius,Radius,Navy,8);
  Tube(Drum,Drum+Cast*.27f,Radius*1.06f,Radius*1.06f,Armor,8);
  Tube(Weapon-Cast*.059f,Weapon,Radius*1.1f,Radius*1.1f,Gold,8);
  Tube(Weapon,Weapon+Cast*.02f,Radius*.78f,Radius*.77f,0x091022,8);
  return;
 }
 if(Id==C::Sharpshooter){
  const V Scope=Rail+Upward*.19f;
  Tube(Scope-Cast*.259f,Scope+Cast*.184f,.055f,.09f,Navy);
  Tube(Scope+Cast*.184f,Scope+Cast*.204f,.092f,.081f,Ice);
 }else if(Id!=C::Musketeer){
  Box(Rail+Upward*.181f,Cast*.125f,Side*.048f,Upward*.05f,Navy);
  Cut(Rail+Upward*.183f-Side*.051f,Rail+Upward*.18f-Side*.056f+Cast*.093f,.016f,Rim);
 }
 if(Id==C::Railgunner||Id==C::Scattergunner){
  const V Spread=(Id==C::Railgunner?Upward*.104f:Side*.067f);
  for(float Sign:{-1.f,1.f}){
   Tube(Rail+Spread*Sign,Weapon+Spread*Sign,.071f,.064f,Steel,6);
   Tube(Weapon+Spread*Sign-Cast*.076f,Weapon+Spread*Sign,.074f,.08f,Gold,6);
  }
  if(Id==C::Railgunner)Spark(Rail+Cast*.33f,Weapon,.036f,Rim);
 }else{
  Tube(Rail,Weapon,.074f,.047f,Steel,6);
  Tube(Weapon-Cast*.087f,Weapon,.068f,.061f,Gold,6);
  if(Id==C::Musketeer)Tube(Rear,Weapon-Upward*.081f,.093f,.044f,0x884627,5);
  if(Id==C::Gunsmith||Id==C::Outrider){
   const V Hub=Base+Cast*.109f;
   Tube(Hub-Side*.15f,Hub+Side*.15f,.149f,.151f,Armor,8);
   Tube(Hub-Side*.174f,Hub-Side*.149f,.086f,.086f,Gold,6);
  }
 }
}
void WeaponEdge(V Grip,V Edge,V Split,float K,Ink Rim)
{
 const int Id=Take.Id;
 const V Hilt=Grip+Edge*.104f;
 Weapon=Hilt+Edge*1.26f+Split*.06f;
 Tube(Grip-Edge*.222f,Hilt,.033f,.037f,Navy);
 if(Id==C::Pikewarden||Id==C::Valkyrie||Id==C::Harpooner){
  Tube(Hilt-Edge*.777f,Weapon,.041f,.026f,Steel,6);
  Tube(Weapon-Edge*.381f,Weapon,.122f,.005f,Rim,4);
  for(float Sign:{-1.f,1.f}){
   const V Root=Weapon-Edge*.409f;
   Tube(Root,Root+Edge*.301f+Split*(.153f*Sign),.048f,.006f,Gold,4);
  }
 }else if(Id==C::Hammerhand||Id==C::Executioner||Id==C::Reaver){
  const auto Head=Weapon-Edge*.198f;
  Tube(Hilt,Weapon,.048f,.041f,Steel);
  if(Id==C::Hammerhand){
   Box(Head,Edge*.196f,Split*.267f,North*.128f,Armor);
   for(float S:{-1.f,1.f})Box(Head+Split*(.276f*S),Edge*.231f,Split*.061f,North*.148f,Rim);
  }else{
   for(float S:{-1.f,1.f}){
    if(Id==C::Reaver&&S<0)continue;
    const V Blade=Head+Split*(.311f*S);
    Quad(Head-Edge*.09f,Head+Edge*.09f,Blade+Edge*.323f,Blade-Edge*.206f,Armor);
    Cut(Blade+Edge*.323f,Blade-Edge*.206f,.035f,Rim);
   }
  }
 }else if(Id==C::Whipmaster){
  V Old=Hilt;
  for(int J=1;J<=17;++J){
   const float T=J/17.f;
   const V Next=Hilt+East*(1.39f*T)+Up*((.257f+.26f*K)*std::sin(T*6.1f-Drift*3)*T-.38f*T);
   Cut(Old,Next,.019f,Gold);
   if(J%3==0)Jewel(Next,.049f,Rim);
   Old=Next;
  }
  Weapon=Old;
 }else if(Id==C::Pitfighter){
  for(int J=-1;J<=1;++J){
   const auto Base=Grip+Split*(.076f*J);
   Tube(Base,Base+Edge*(.412f-.097f*J*J),.06f,.006f,Ice,5);
  }
  Weapon=Hilt+Edge*.306f;
 }else if(Id==C::Shieldbearer||Id==C::Warden){
  const auto Face=Grip+East*.153f;
  Tube(Grip,Face,.387f,.506f,Armor,8);
  Tube(Face,Face+East*.049f,.455f,.352f,Steel,8);
  Tube(Face+East*.043f,Face+East*.103f,.198f,.189f,Gold,8);
  Weapon=Face+East*.103f;
 }else{
  const float Length=Id==C::Nightblade?.71f:1.36f;
  const float Hook=Id==C::Bladesinger?.309f:.071f;
  Tube(Hilt-Split*.173f,Hilt+Split*.173f,.028f,.028f,Gold);
  const V Point=Hilt+Edge*Length+Split*Hook;
  const V Ridge=Between(Hilt,Point,.61f)-Split*Hook*.5f;
  Quad(Hilt-Split*.076f,Hilt+Split*.076f,Ridge+Split*.062f,Ridge-Split*.052f,Armor);
  Tri(Ridge-Split*.052f,Ridge+Split*.062f,Point,Rim);
  Spark(Hilt+Split*.068f,Ridge+Split*.057f,.018f,SparkColor);
  Spark(Ridge+Split*.057f,Point,.018f,SparkColor);
  Weapon=Point;
 }
}
