// Skyline, shipyard training deck and passively animated range dummies.
void Badge(V Hub)
{
 const V Face=V{-.1f,-1,0}.Axis(),Right=Up.Cross(Face).Axis();
 const Ink Materials[]={0x07111b,Navy,0x172337,Blend(Armor,0x15233b,.56f),Armor,Blend(Armor,Ice,.48f),Gold,0xffe7b1,Ice};
 const int Row=Take.Id-C::Original;
 Tube(Hub-Face*.13f,Hub,.674f,.676f,Navy,8,.39f);
 Loop(Hub+Face*.011f,Right,Up,.615f,.022f,Blend(Armor,Ice,.21f),8,.39f);
 auto Vertex=[&](int X,int Y){return Hub+Right*((X-64)*.0081f)+Up*((64-Y)*.0081f)+Face*.023f;};
 for(int I=Engraving[Row];I<Engraving[Row+1];++I){
  const auto& Piece=Insignia[I];
  Tri(Vertex(Piece.X,Piece.Y),Vertex(Piece.U,Piece.V),Vertex(Piece.A,Piece.B),Materials[Piece.Paint]);
 }
 for(float Sign:{-1.f,1.f}){
  const V Top=Hub+Right*(Sign*.41f)+Up*.44f;
  Cut(Top,Top+Up*2.29f,.018f,Steel);
  Cut(Hub+Right*(Sign*.78f),Hub+Right*(Sign*1.28f),.016f,Armor);
 }
}
void Harbor()
{
 const Ink Sky=Blend(0x3e7292,SparkColor,.28f);
 for(int J=0;J<Tall;++J){
  const float A=Ease(-4,137,float(J)*TileHeight/Tall);
  const Ink Row=Blend(0x0b203a,Sky,A);
  for(int I=0;I<Wide;++I)Put(J*Wide+I,Row);
 }
 const V HaloSpot=Eye+Ahead*32+Across*(7.18f+.092f*std::sin(Drift))+High*5.42f;
 const Ink Disc=Blend(Sky,0xffdaa4,.71f);
 Plate(HaloSpot,Across,High,.89f,Disc,24);
 Loop(HaloSpot,Across,High,1.02f,.018f,Disc,26);
 Glow(HaloSpot,3.2f,Disc,.35f);
 for(int I=0;I<15;++I){
  const float Angle=.74f*I;
  const V At=Eye+Ahead*27+Across*(10.65f*std::sin(Angle)+.06f*std::cos(Drift))+High*(3.32f+2.82f*std::sin(Angle*4.49f));
  Cut(At,At+Across*(.12f+.17f*(I%3)),.018f,Blend(Sky,Ice,.29f));
 }
 // A few distant orbital masts drift by parallax as the camera moves.
 for(int I=0;I<18;++I){
  const float X=(I-12)*1.42f,Y=9.5f+float(I%3);
  const float Height0=.25f+.42f*float((I*47)%7);
  const auto Casing=Blend(Sky,0x193852,.57f);
  Crate({X,Y,Height0*.5f-2.f},1.24f,.68f,Height0+4.f,Casing);
  Crate({X-.21f,Y-.18f,Height0+.23f},.23f,.24f,.55f,Casing);
  Crate({X-.12f,Y-.36f,Height0-.15f},.44f,.05f,.064f,0x81dadb);
  for(int J=0;J<4;++J){
   const V Band={X-.29f+.17f*float(J%3),Y-.363f,Height0-.37f-J*.4f};
   Cut(Band,Band+East*(.16f+.17f*(J%2)),.017f,J%3?0x507895:0xaf9976);
  }
 }
 for(int K=-3;K<=3;K++){
  const float X=K*3.12f;
  const Ink Panel=K%2?0x1c3951:0x213e56;
  Crate({X,4.54f,.14f},3.05f,.31f,1.3f,Panel);
  Crate({X,4.31f,.86f},3.03f,.12f,.19f,Steel);
  Crate({X+.35f,4.231f,.8f},2.22f,.045f,.047f,0x98c2cb);
  Crate({X-1.4f,4.34f,.58f},.24f,.63f,1.87f,Navy);
  Crate({X-1.4f,4.29f,1.59f},.13f,.17f,.22f,Gold);
  Cut({X-1.27f,4.331f,1.23f},{X+1.59f,4.331f,1.23f},.021f,Steel);
  Glow({X-1.4f,4.21f,1.59f},.18f,Gold,.37f);
 }
 Badge({.18f,3.96f,2.47f});
 // Inset slats and light strips establish true ground positions.
 Quad({-8,-5.2f,-.15f},{7,-5.2f,-.15f},{7,5,-.15f},{-8,5,-.15f},0x07101e);
 for(int K=-6;K<=4;++K)for(int J=-4;J<4;++J){
  const float X=K*1.48f,Y=J*1.28f;
  const int Alternate=(K+J)%2;
  Ink Panel=Alternate?0x20354a:0x253c52;
  if(J>1)Panel=Blend(Panel,0x2c4962,.42f);
  Quad({X,Y,0},{X+1.48f,Y,0},{X+1.48f,Y+1.28f,0},{X,Y+1.28f,0},Panel);
  Cut({X+.07f,Y+.032f,.002f},{X+1.39f,Y+.032f,.002f},.007f,0x364f64);
 }
 for(float Side:{-1.f,1.f}){
  const float Y=Side*2.77f;
  Crate({0,Y,0},12,.18f,.026f,Navy);
  Crate({0,Y,.014f},12,.039f,.026f,0x48afbf);
  for(int J=-6;J<=6;++J){
   const float X=.77f*J;
   Quad({X,Y+.19f*Side,.01f},{X+.14f,Y+.19f*Side,.01f},{X+.25f,Y+.31f*Side,.01f},{X+.11f,Y+.31f*Side,.01f},0x638499);
  }
 }
 for(int Side:{-1,1}){
  const V Spot{2.08f*Side,-.34f,.016f};
  const Ink Tint=Side<0?Armor:Red;
  Plate(Spot,East,North,1.12f,0x132638,12);
  Loop(Spot+Up*.004f,East,North,1.08f,.026f,Lit(Tint,.69f),12);
  Loop(Spot+Up*.006f,East,North,.87f,.008f,0x5c7284,12);
  for(int J=0;J<4;++J)Loop(Spot+Up*.008f,East,North,1.21f,.035f,Blend(Tint,Ice,.19f),4,Circle*J*.25f+.33f,.39f);
 }
 // Survey dashes separate a hand cast from a ranged impact.
 for(int J=-2;J<=2;++J){
  const float X=J*.41f;
  Crate({X,-1.12f,.017f},.18f,.04f,.025f,0x789cb0);
 }
}
void Target(V Center,float Scale,bool Spare)
{
 const float Flinch=Bell(Release);
 const Ink Rust=Spare?0xa35551:0xe45139;
 const Ink Lamp=Spare?0xfa8761:0xffb17a;
 const V Ground{Center.X,Center.Y,.031f};
 Plate(Ground,East,North*.77f,.58f*Scale,0x0b1827);
 Tube(Ground,Ground+Up*(.19f*Scale),.39f*Scale,.32f*Scale,Steel,9);
 Tube(Ground+Up*.14f,Center,.15f*Scale,.09f*Scale,Navy);
 Tube(Ground+Up*(.35f*Scale),Ground+Up*(.43f*Scale),.17f*Scale,.17f*Scale,Rust);
 const V Body=Center+Up*((Scale-1)*.67f)+East*(Spare?0:.13f*Flinch);
 const V Front=V{-.77f,-.63f,0}.Axis(),Side=Front.Cross(Up);
 const V Hinge=(Up+East*(Spare?.04f:.32f*Flinch)).Axis();
 Box(Body+Front*(-.11f*Scale),Front*(.21f*Scale),Side*(.28f*Scale),Hinge*(.33f*Scale),Steel);
 for(float Sign:{-1.f,1.f}){
  const V Pivot=Body+Side*(Sign*.39f*Scale)+Hinge*(.18f*Scale);
  const V Joint=Pivot-Hinge*(.31f*Scale)+Side*(Sign*.094f*Scale);
  Tube(Pivot,Joint,.124f*Scale,.085f*Scale,Navy);
  Tube(Joint,Joint-Hinge*(.27f*Scale),.122f*Scale,.077f*Scale,Steel);
  Box(Pivot,Front*(.15f*Scale),Side*(.133f*Scale),Hinge*(.126f*Scale),Rust);
  Box(Pivot+Front*(.159f*Scale),Front*.016f,Side*(.079f*Scale),Hinge*.027f,Lamp);
 }
 const V Badge=Body+Front*(.182f*Scale);
 Tube(Body,Badge,.34f*Scale,.32f*Scale,Rust,8);
 Plate(Badge+Front*.008f,Side,Hinge,.25f*Scale,Navy,10);
 Loop(Badge+Front*.012f,Side,Hinge,.205f*Scale,.022f*Scale,Lamp,14);
 Plate(Badge+Front*.019f,Side,Hinge,.087f*Scale,Ice,8);
 const V Head=Body+Hinge*(.49f*Scale);
 Tube(Head-Hinge*(.23f*Scale),Head,.11f*Scale,.09f*Scale,Navy);
 Tube(Head-Hinge*(.072f*Scale),Head+Hinge*(.144f*Scale),.219f*Scale,.177f*Scale,0x405169,7);
 Box(Head+Front*(.16f*Scale),Front*(.051f*Scale),Side*(.19f*Scale),Hinge*(.071f*Scale),Navy);
 Cut(Head+Front*(.23f*Scale)-Side*(.15f*Scale),Head+Front*(.23f*Scale)+Side*(.153f*Scale),.025f*Scale,Lamp);
 Glow(Head+Front*(.235f*Scale),.26f*Scale,Red,.46f);
 if(!Spare&&Flinch>0)Glow(Badge,.78f,Rust,.35f*Flinch);
}
void Buddy(V Spot,float Scale,Ink Color)
{
 const V Nose=(Mark-Spot).Axis(),Axis=Nose.Cross(Up).Axis();
 const V Face=Spot+Nose*.27f*Scale;
 const float Flutter=std::sin(Drift*6);
 Tube(Spot-Nose*.24f*Scale,Spot,.092f*Scale,.245f*Scale,Color,6);
 Tube(Spot,Face,.245f*Scale,.116f*Scale,Steel,6);
 Tube(Face,Face+Nose*.03f,.12f*Scale,.095f*Scale,Ice,8);
 for(float Side:{-1.f,1.f}){
  const auto Wing=Spot+Axis*(.43f*Side*Scale)+Up*((.13f+.14f*Flutter)*Scale);
  Tri(Spot,Spot-Nose*.28f*Scale,Wing-Nose*.32f*Scale,Gold);
  Tri(Spot-Nose*.08f*Scale,Wing-Nose*.32f*Scale,Wing,Color);
  Cut(Wing,Wing-Nose*.31f*Scale,.016f,Ice);
 }
 Spark(Spot-Nose*.18f*Scale,Spot-Nose*(.46f*Scale),.048f,Color);
 Glow(Face,.29f,Ice,.5f);
}
// Two equal links solve joint positions for the moving grip and planted feet.
static V Joint(V Root,V End,V Aim,float Reach)
{
 const V Delta=End-Root;
 const V Axis=Delta.Axis();
 const V Bend=(Aim-Axis*Aim.Dot(Axis)).Axis();
 const float Arc=std::sqrt(std::max(0.f,Reach*Reach-Delta.Dot(Delta)*.25f));
 return Root+Delta*.5f+Bend*Arc;
}
void Mantle(V Top,float Length,float Run)
{
 auto Fold=[&](float X,float Y){
  const float Curl=std::sin(Y*4.4f-Drift*2.f+X*1.6f);
  const float Wave=.14f*Curl*Y;
  return Top+V{-.25f-Y*(.16f+.47f*Run)+Wave,Y*(.09f-.22f*Run)+X*(.27f+.19f*Y),-Length*Y+.08f*Y*X*X+.055f*Y*Curl};
 };
 const Ink Cloth=Blend(Armor,0x162442,.42f);
 for(int J=0;J<5;++J)for(int I=0;I<6;++I){
  const float U=(I-3)/3.f,V0=J/5.f;
  const V A=Fold(U,V0),B=Fold(U+1.f/3.f,V0),D=Fold(U,V0+.2f),C0=Fold(U+1.f/3.f,V0+.2f);
  const Ink Tint=Lit(Cloth,I%2?.74f:1.06f);
  Quad(A,B,C0,D,Tint);
  if(J==4)Cut(C0,D,.018f,Gold);
  if(I==0||I==5)Cut(I?B:A,I?C0:D,.015f,Blend(Armor,Ice,.5f));
 }
}
void Operator()
{
 const float Charge=Bell(Launch);
 const float Follow=Bell(Release);
 const float Action=std::max(Charge,Follow);
 const V Spine=(Shoulder-Feet).Axis(),Side=V{.44f,.90f,0}.Axis();
 const V Front=Side.Cross(Spine);
 const Ink Rim=Blend(Armor,Ice,.52f),Shade=Blend(Armor,Steel,.57f);
 const V Waist=Feet+V{0,0,.944f-.083f*Charge};
 Plate(Feet+Up*.023f,East*1.33f,North*.72f,.44f,0x071521);
 const bool Long=Take.Id>=C::Sailmaker&&Take.Id<=C::Tailwind;
 Mantle(Shoulder,Long?1.42f:1.01f,Action+(Long?.48f:.045f));
 for(float Sign:{-1.f,1.f}){
  const V Hip=Waist+Side*(.157f*Sign);
  const float Step=Bell(Unit((Time-(Sign>0?.19f:.27f))/.22f))+Bell(Unit((Time-(Sign>0?.67f:.61f))/.19f));
  const V Ankle=Feet+V{.31f*Sign-.03f,.164f*Sign,.18f+Step*(Fighter()?.24f:.079f)};
  const V Knee=Joint(Hip,Ankle,East+Side*Sign*.52f,.447f);
  Tube(Hip,Knee,.17f,.127f,Navy);
  Tube(Between(Hip,Knee,.12f),Between(Hip,Knee,.73f),.17f,.157f,Steel,6);
  Tube(Knee,Ankle,.119f,.09f,0x102337);
  Tube(Between(Knee,Ankle,.09f),Between(Knee,Ankle,.79f),.143f,.101f,Shade,6);
  Box(Knee+East*.069f,East*.079f,North*.134f,Up*.10f,Armor);
  Crate(Ankle+V{.084f,0,-.068f},.36f,.23f,.146f,Navy);
  Crate(Ankle+V{.19f,0,-.041f},.16f,.236f,.119f,Steel);
  Crate(Ankle+V{.19f,0,.019f},.14f,.221f,.03f,Shade);
  Tube(Ankle,Ankle+Up*.061f,.117f,.117f,Gold);
 }
 Tube(Waist-Up*.06f,Shoulder,.22f,.294f,Navy,8);
 Tube(Waist,Waist+Spine*.114f,.239f,.24f,0x6f7c8a,8);
 Tube(Between(Waist,Shoulder,.42f),Shoulder+Up*.011f,.239f,.33f,Armor,7);
 Tube(Between(Waist,Shoulder,.51f),Between(Waist,Shoulder,.61f),.293f,.295f,Shade,7);
 Box(Waist-Side*.235f+Up*.08f,East*.126f,North*.086f,Up*.078f,0x262f40);
 Crate(Waist+V{.025f,-.33f,.089f},.101f,.012f,.052f,Gold);
 const V Chest=Shoulder+Front*.309f-Spine*.19f;
 Box(Chest,Front*.036f,Side*.135f,Up*.089f,Steel);
 Cut(Chest+Front*.046f-Side*.12f,Chest+Front*.046f+Side*.12f,.02f,Ice);
 const float Pivot=Follow*.34f-Charge*.27f;
 const V View=V{.92f,-.43f+.11f*Charge,.045f+Pivot*.3f}.Axis();
 const V Head=Shoulder+Spine*.231f+Front*.036f;
 Tube(Shoulder,Head,.148f,.14f,Steel,8);
 Tube(Head-Up*.106f,Head+Up*.127f,.195f,.226f,Navy,8);
 Tube(Head+Up*.10f,Head+Up*.214f,.236f,.146f,Armor,8);
 const V Glass=Head+View*.191f+Up*.037f;
 Box(Glass,View*.058f,Side*.175f,Up*.077f,0x081323);
 const V Visor=Glass+View*.073f;
 Spark(Visor-Side*.166f,Visor+Side*.166f,.034f,Rim);
 Glow(Visor,.22f,Armor,.57f);
 Tube(Head-Side*.185f,Head-Side*.235f,.095f,.101f,Steel,7);
 Tube(Head-Side*.235f,Head-Side*.25f,.073f,.052f,Rim,6);
 Crest(Head,Side,View,Shade,Action);
 const bool Blade=Fighter();
 const bool Gun=!Blade&&((Take.Id>=C::Sharpshooter&&Take.Id<=C::Dragoon)||Take.Id==C::Tactician||Take.Id==C::Bombsmith||Method==Form::Turret||(Method==Form::Volley&&!Signature())||Method==Form::Ricochet);
 const V Aim=(Mark-Shoulder).Axis();
 const V Raised=V{1,0,.95f-1.8f*Action}.Axis();
 const V Cast=Gun?Aim:Blade?Raised:V{1,-.029f,.14f+.39f*Charge-.22f*Follow}.Axis();
 V Hands[2];
 for(int K=0;K<2;++K){
  const float Sign=K?1.f:-1.f;
  const V Root=Shoulder+Side*(.292f*Sign);
  V End=Root+Cast*(.496f+.137f*Action)-Up*(.25f-.22f*Action)-Side*(Sign*.124f);
  if(Gun)End=Shoulder+Aim*(K?.69f:.36f)-Up*(K?.16f:.21f)-Side*.095f;
  else if(K)End=Root+Front*.13f-Up*(.53f-.28f*Charge)-Side*.11f;
  const V Elbow=Joint(Root,End,Up*(-1.f)+Side*(.35f*Sign)-East*.5f,.369f);
  Tube(Root,Elbow,.117f,.10f,Steel);
  Tube(Elbow,End,.087f,.065f,Navy);
  Tube(Between(Elbow,End,.18f),Between(Elbow,End,.81f),.119f,.095f,Shade,6);
  Tube(Between(Elbow,End,.72f),Between(Elbow,End,.85f),.113f,.106f,Rim,6);
  Tube(Root-Spine*.128f,Root+Spine*.092f,.193f,.152f,Armor,6);
  Tube(Root+Spine*.088f,Root+Spine*.135f,.154f,.114f,Rim,6);
  Tube(End-Cast*.035f,End+Cast*.091f,.091f,.078f,0x283c51,6);
  Hands[K]=End;
 }
 Weapon=Hands[0]+Cast*.135f;
 if(Gun){
  Receiver(Hands[0]+Up*.113f,Cast,Side,Rim);
 }else if(Blade){
  const V Edge=V{.31f+.88f*Action,-.14f,1.09f-1.56f*Action}.Axis();
  WeaponEdge(Weapon,Edge,North.Cross(Edge).Axis(),Action,Rim);
 }else if(Charge>0){
  Jewel(Weapon,.05f+.08f*Charge,SparkColor);
  Glow(Weapon,.58f*Charge,SparkColor,.58f);
 }
}
