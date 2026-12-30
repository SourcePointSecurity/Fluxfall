V Ground(V P)const{return {P.X,P.Y,.062f};}
void Strike(V Start,V End,float K,float Width0=.033f)
{
 if(K<=0)return;
 const Ink Bright=Blend(SparkColor,Ice,.6f);
 const V Axis=(End-Start).Axis();
 const V Right=Axis.Cross(Up).Axis();
 const V Lift=Right.Cross(Axis).Axis();
 const int Sections=Element==Tone::Volt?9:Element==Tone::Water?12:6;
 V Last=Start;
 for(int J=1;J<=Sections;++J){
  const float Q=float(J)/Sections;
  const float W=Bell(Q);
  const float Phase=Q*Circle*1.63f-Drift*3;
  auto Head=Between(Start,End,Q);
  if(Element==Tone::Volt){
   Head=Head+Up*(W*.21f*std::sin(22.f*Phase+J*1.8f))+Right*(W*.16f*std::cos(6.1f*Phase));
   if(J==3||J==7)Spark(Head,Head+Right*.24f+Up*(J==3?.18f:-.28f),Width0*.6f,SparkColor);
  }else if(Element==Tone::Water){
   Head=Head+Lift*(W*(.14f+.16f*std::cos(Phase)))+Right*(W*.14f*std::sin(Phase));
   if(J%3==0)Jewel(Head+Lift*(.13f+.14f*std::sin(Phase*2)),.046f*K,Bright);
  }else if(Element==Tone::Fire){
   Head=Head+Lift*(W*.083f*std::sin(Phase));
   Tri(Last,Head,Head+Up*(.17f*K)+Axis*.13f,0xff4f14);
   Glow(Head,.31f,0xff3208,.39f*K);
  }else if(Element==Tone::Gravity||Element==Tone::Shadow){
   Head=Head+Spin(Right,Lift,Phase)*(.11f*W);
  }
  Spark(Last,Head,Width0*(.46f+K),SparkColor);
  Last=Head;
 }
 Glow(Start,.46f*K,SparkColor,.35f);
 Glow(End,.65f*K,SparkColor,.39f);
}
void Splash(V Point,float Amount)
{
 const float K=Bell(Amount);
 if(K<=0)return;
 const Ink Bright=Blend(SparkColor,Ice,.46f);
 const int Chips=Element==Tone::Water?13:8;
 for(int I=0;I<Chips;++I){
  const float T=I*.51f+Take.Id*.71f+Take.Col*.27f;
  const float Speed=.36f+.16f*float((I*13+Take.Id)%5);
  const V Dir=Spin(Across,High,T)+Ahead*(.56f*std::cos(T*3.1f));
  auto End=Point+Dir*(Speed*Amount)+Up*(.23f*K-.2f*Amount);
  const float R=K*(.032f+.02f*float(I%3));
  switch(Element){
   case Tone::Water:{
    End=End+Up*(.43f*K-.39f*Amount);
    Tube(End,End+Up*(R*2),R,0,Bright,5);
    Tube(End,End-Up*(R*.7f),R,R*.5f,SparkColor,5);
    break;
   }
   case Tone::Fire:case Tone::Frost:{
    const bool Heat=Element==Tone::Fire;
    const V Lift=Heat?Up:Dir.Axis();
    Tube(End,End+Lift*(R*3.7f),R*1.48f,0,Heat?(I%2?Gold:SparkColor):Bright,5);
    if(Heat)Glow(End,.25f*K,SparkColor,.5f);
    break;
   }
   case Tone::Growth:
    Tri(End,End+Dir*(R*3),End+Up*(R*1.8f),Bright);break;
   case Tone::Shadow:case Tone::Gravity:
    Jewel(End,R*1.2f,I%2?SparkColor:Bright);break;
   default:Spark(End,End+Dir*(R*2.4f),R*.31f,Bright);break;
  }
 }
 const V AheadOf=Point-Ahead*.034f;
 Loop(AheadOf,Across,High,.11f+Amount*.64f,.022f*K,Bright,21,Drift,Circle*.76f);
 Glow(AheadOf,.21f+K*.69f,SparkColor,K*.69f);
}
void Well(V GroundPoint,float Scale,float K)
{
 if(K<=0)return;
 const Ink Bright=Blend(SparkColor,Ice,.38f);
 Loop(GroundPoint,East,North,Scale,.023f*K,SparkColor,24,Drift);
 for(int J=0;J<4;++J){
  const float T=J*Circle*.25f+Drift;
  Loop(GroundPoint+Up*.058f,East,North,Scale*.73f,.035f*K,Bright,6,T,.97f);
  const V Base=GroundPoint+Anchor(T)*Scale;
  Cut(Base,Base+Up*(.32f*K),.013f,Bright);
 }
 Glow(GroundPoint+Up*.16f,Scale*.62f,SparkColor,.43f*K);
}
void Fountain(V Point,float Phase,int Count)
{
 const auto Base=Ground(Point);
 const float K=Bell(Phase);
 if(K<=0)return;
 Well(Base,.42f+.56f*K,K);
 for(int N=0;N<Count;++N){
  const float R=Circle*N/Count+.48f*std::sin(Drift);
  const auto Dir=Anchor(R);
  const auto Heel=Base+Dir*(.22f+.32f*Phase);
  const auto Top=Heel+Up*((1.18f+.36f*std::cos(3*R))*K)+Dir*(.48f*Phase);
  const float Width0=.057f+.078f*K;
  Tube(Heel,Top,Width0,Element==Tone::Water?.03f:.003f,SparkColor,5);
  Spark(Heel+Dir*.048f,Top,.018f,Blend(SparkColor,Ice,.6f));
  if(Element==Tone::Water)Jewel(Top+Up*(.19f*K),.054f,Ice);
 }
}
void Lunge(V Spot,float Phase,float Radius,float Slope)
{
 const float K=Bell(Phase);
 if(K<=0)return;
 const V X=V{1,0,Slope}.Axis();
 const V Y=V{-.1f,-.88f,.4f}.Axis();
 for(int N=0;N<18;++N){
  const float T=float(N)/18.f;
  const float O=-2.05f+Phase*2.24f;
  const auto A=Spin(X,Y,T*2.52f+O);
  const auto B=Spin(X,Y,(T+.056f)*2.52f+O);
  Quad(Spot+A*(Radius-.22f*Bell(T)*K),Spot+A*Radius,Spot+B*Radius,
       Spot+B*(Radius-.22f*Bell(T+.056f)*K),Blend(SparkColor,Ice,T*.57f));
  Cut(Spot+A*Radius,Spot+B*Radius,.017f*K,Ice);
 }
}
void Sentry(V Spot,float K)
{
 const V Base=Ground(Spot),Cap=Base+Up*(.85f*K);
 const V Aim=(Mark-Cap).Axis();
 for(int I=0;I<3;++I)Tube(Base+Anchor(I*Circle/3)*.34f,Cap,.065f,.048f,Steel,5);
 Tube(Cap-Up*.16f,Cap,.19f,.252f,Armor,7);
 Tube(Cap,Cap+Up*.21f,.264f,.176f,Navy,7);
 Tube(Cap,Cap+Aim*.5f,.106f,.067f,Steel,7);
 Tube(Cap+Aim*.39f,Cap+Aim*.51f,.082f,.076f,Gold,7);
 Strike(Cap+Aim*.52f,Mark,K,.03f);
}
void Meter(V Spot,Action Kind,float K)
{
 const Ink Color=Kind==Action::Heal?0x75ffac:Kind==Action::Ammo?Gold:Kind==Action::Guard?0x88ddff:SparkColor;
 const V Hub=Spot+High*(.32f+.08f*K)-Ahead*.4f;
 const float R=.24f+.11f*K;
 const V X=Across*R,Y=High*R;
 Plate(Hub,Across,High,R,Navy,16);
 const V Center=Hub-Ahead*.016f;
 Loop(Center,Across,High,R,.017f,Color,18);
 auto Bar=[&](float X0,float Y0,float X1,float Y1,float W=.023f){
  Cut(Center+X*X0+Y*Y0,Center+X*X1+Y*Y1,W,Ice);
 };
 if(Kind==Action::Heal){
  Bar(-.54f,0,.54f,0,.048f);Bar(0,-.54f,0,.54f,.048f);
 }else if(Kind==Action::Guard){
  Bar(-.45f,.42f,.45f,.42f);
  for(float D:{-1.f,1.f}){Bar(.45f*D,.42f,.35f*D,-.2f);Bar(.35f*D,-.2f,0,-.59f);}
 }else if(Kind==Action::Ammo){
  for(float D:{-1.f,0.f,1.f})Bar(.37f*D,-.45f,.37f*D,.46f-.21f*D*D,.028f);
 }else if(Kind==Action::Mana){
  for(float D:{-1.f,1.f}){Bar(0,.62f,D*.43f,-.19f);Bar(D*.43f,-.19f,0,-.54f);}
 }else if(Kind==Action::Cape){
  Bar(-.23f,.53f,.23f,.53f);
  for(float D:{-1.f,1.f}){Bar(D*.23f,.53f,D*.55f,-.5f);Bar(D*.55f,-.5f,0,-.28f);}
 }else if(Kind==Action::Pet||Kind==Action::Bond||Kind==Action::Duet){
  if(Kind==Action::Pet){
   for(float D:{-1.f,0.f,1.f})Bar(.42f*D,.44f-.12f*D*D,.42f*D,.18f-.12f*D*D,.03f);
   Bar(-.29f,-.38f,.29f,-.38f,.06f);
  }else for(float D:{-1.f,1.f}){
   if(Kind==Action::Bond)Loop(Center+X*(D*.27f),Across,High,.33f*R,.024f,Ice,9);
   else{Bar(.5f*D,-.38f*D,.5f*D,.33f*D);Bar(.5f*D,.33f*D,.03f*D,.33f*D);}
  }
 }else{
  const V Arm=Center+Spin(X,Y,Drift*3)*.58f;
  Cut(Center,Arm,.024f,Ice);
  Bar(-.31f,-.19f,0,0);
  const int Segments=int(Kind)-int(Action::Spell)+2;
  for(int J=0;J<Segments;++J)Loop(Center,Across,High,R*.74f,.012f,Color,2,J*Circle/Segments,.33f);
 }
 Glow(Center,R*1.52f,Color,.18f*K);
}
void Prompt(Input Type,float Phase)
{
 const float K=Bell(Phase);
 if(K<=0)return;
 switch(Type){
  case Input::Shot:case Input::Crit:
   Spark(Weapon,Mark,.018f+.011f*K,Gold);
   if(Type==Input::Crit)Halo(Mark+Up*.4f-Ahead*.26f,.24f,Gold);
   break;
  case Input::Melee:Lunge(Weapon,Phase,.88f,.8f);break;
  case Input::Assist:Strike(Partner,Mark,K,.022f);break;
  case Input::Dash:
   for(int J=0;J<3;++J){
    const V A=Feet+Up*(.24f*J+.18f);
    Cut(A-East*(K*.8f),A+East*.37f,.017f,Ice);
   }
   break;
  case Input::Reload:Meter(Shoulder-Across*.52f,Action::Ammo,K);break;
  case Input::Heal:Meter(Shoulder-Across*.52f,Action::Heal,K);break;
  case Input::Hurt:Spark(Mark,Shoulder,.019f,Red);break;
  case Input::Nova:Well(Ground(Feet),.8f+Phase,K);break;
  case Input::Kill:Splash(Mark,Phase);break;
  default:Strike(Weapon,Mark,K,.025f);break;
 }
}
// A learned follow-up carries its actual seven-point flight profile.
void Encore()
{
 const auto& Skill=FluxEncore::Skill(Take.Id,Take.Col,Take.Variant);
 for(int Side:{-1,1}){
  const float T=Side<0?Release:Return;
  const float K=Bell(T);
  if(K<=0||!Skill.Valid())continue;
  const V Hub=Weapon+Across*.39f+High*.47f-Ahead*.47f;
  for(int J=0;J<FluxEncore::Ink::Segments;++J){
   const auto Line=FluxEncore::Ink::Segment(Skill,Side,J);
   const float Radians=Line.Spin*.01745329f*T;
   const V Slide=Spin(Across,High,Radians),Lift=Spin(High,Across*(-1),Radians);
   auto Lifted=[&](FluxEncore::Ink::FVertex Vertex){
    return Hub+Slide*float((Vertex.X+Line.Travel.X*T)*.45)+Lift*float((Vertex.Y+Line.Travel.Y*T)*.44)
       +Ahead*float((Vertex.Z+Line.Travel.Z*T)*.22);
   };
   Spark(Lifted(Line.Begin),Lifted(Line.End),Line.Width*.38f*K,Side<0?Armor:SparkColor);
  }
 }
}
// A travelling lip curls over the body of the wave. Foam leaves the crest
// along short arcs while the leading edge overtakes the cast point.
void Breaker(V Base,float K,float U)
{
 constexpr float X[]={-.96f,-.76f,-.51f,-.331f,-.22f,-.087f,.094f,.293f,.478f,.59f,.63f,.571f};
 constexpr float Z[]={.0f,.089f,.213f,.39f,.59f,.79f,.937f,1.f,.985f,.919f,.831f,.772f};
 constexpr Ink Dye[]={0x174283,0x185f9c,0x137aad,0x1196ba,0x0fb2c7,0x32d0db,0x64edf1,0xc8ffff,0xffffff,0xd5ffff,0x96f7fb};
 constexpr int Rows=24,Steps=11;
 V Grid[Rows+1][Steps+1];
 const float P=Drift*3;
 for(int N=0;N<=Rows;++N){
  const float Q=float(N)/Rows,S=Q*2-1;
  const float Lip=(.83f+.093f*std::sin(Q*16+P)+.086f*std::cos(Q*29-P))*(1-.5f*S*S);
  const float H=1.93f*K*Lip;
  for(int J=0;J<=Steps;++J){
   const float O=.17f*std::cos(Q*6.1f-P*.31f)+.046f*std::sin(P*3+Q*33-J*.64f)*Z[J];
   Grid[N][J]=Base+V{X[J]*(.68f+.39f*K)+O-.49f*S*S,1.57f*S,H*Z[J]};
  }
 }
 for(int N=0;N<Rows;++N){
  for(int J=0;J<Steps;++J){
   const float Sheen=.935f+.078f*std::sin(P+N*.95f-J*.54f);
   Quad(Grid[N][J],Grid[N+1][J],Grid[N+1][J+1],Grid[N][J+1],Lit(Dye[J],Sheen));
  }
  if(N%3!=1){
   const int R=2+(N*13)%4;
   Cut(Grid[N][R]+Up*.015f,Grid[N+1][R]+Up*.015f,.011f*K,0xbfffff);
  }
  const float T=U*2.26f+N*.618f;
  const float Age=T-std::floor(T);
  const V Foam=Grid[N][8]+V{Age*.625f,Age*std::sin(P+N)*.18f,K*(.39f*Bell(Age)-.434f*Age)};
  const float R=K*(.023f+.033f*Bell(Age));
  Jewel(Foam,R,N%2?Ice:0x9bfbff);
  if(N%4==0){
   const V Streak=Grid[N][7]+Up*(.057f*K);
   Cut(Streak,Streak+V{.18f,.046f,.096f*Bell(Age)},.012f*K,Ice);
   Glow(Streak,.32f*K,0x42deff,.24f);
  }
 }
 Loop(Base-East*.31f+Up*.019f,East*1.22f,North*1.91f,.72f,.019f*K,0x86f5ff,26,P,Circle*.83f);
}
void Meteor(V Impact,int Index,float U)
{
 const float Phase=Unit((U-.151f*Index)/.382f);
 const float Fall=Unit(Phase/.64f);
 const V Path=V{.89f,.36f*(Index-1),-3.13f};
 const V Center=Impact-Path*(1-Fall*Fall);
 const float Power=Bell(Phase);
 if(Power<=0)return;
 const auto Forward=Path.Axis();
 const auto Cross=Forward.Cross(North).Axis();
 const auto Back=Center-Forward*(1.19f*Power);
 const float Size=.239f*Power;
 Tube(Back,Center,.006f,Size*1.03f,0xff5318,7);
 for(int J=0;J<6;++J){
  const auto Rim=Spin(Cross,North,Drift+J*Circle/6);
  const auto Crust=Center+Rim*Size*.9f;
  const auto Trail=Crust-Forward*(Power*(.93f+.29f*std::sin(Drift*4+J)));
  Tube(Crust,Trail,.075f*Power,.002f,J%2?Gold:Red,4);
  Jewel(Crust-Forward*(1.44f*Power),.042f*Power,Gold);
 }
 Jewel(Center,Size*1.16f,0x7a2316);
 Tube(Center,Center+Forward*Size,Size,Size*.41f,Gold,7);
 Glow(Center,.63f*Power,0xff4a09,.79f);
 if(Fall>=1){
  const float At=Unit((Phase-.64f)/.36f);
  Loop(Ground(Impact),East,North,.27f+At*.89f,.044f*Power,Gold,20);
  for(int N=0;N<7;++N){
   const auto Dir=Anchor(N*Circle/7);
   const auto Spot=Ground(Impact)+Dir*(At*.775f);
   Tube(Spot,Spot+Up*((N%2?.68f:.49f)*Bell(At))+Dir*.09f,.072f*Power,.005f,N%2?Gold:Red,5);
  }
 }
}
void Transform()
{
 Prompt(Sequence.First,Unit((Time-.09f)/.17f));
 Prompt(Sequence.Then,Unit((Time-.27f)/.17f));
 const float U=Release,K=Bell(U);
 if(K<=0)return;
 const auto P=Sequence.Shape;
 const auto& Pattern=FluxAspects::Pattern(P);
 const int Count=Pattern.Beats;
 const auto From=Weapon;
 const V Mid=Between(From,Mark,.5f);
 const Ink Core=Blend(SparkColor,Ice,.52f);
 const float Impact=Unit((U-.12f)/.79f);
 switch(P){
  case Shape::Fan:
   for(int N=-1;N<=1;++N)Strike(From,Mark+North*(N*1.63f)+Up*(.32f*N),K);break;
  case Shape::Wave:{
   const V Spot=Ground(Between(Feet,Mark,Unit(U*2)));
   if(Element==Tone::Water){
    // The first crest and first falling cinder reach the marked effect
    // frame together. The wave keeps rolling past the target on the tail.
    const V Front=Ground(Between(Feet,Mark,Unit(U*3.32f)))+East*(.91f*std::max(0.f,U-.30f));
    Breaker(Front,K,U);break;
   }
   auto Surf=[&](int N,float Y){
    const float H=.97f+.19f*std::sin(Drift*6+N*.67f)+.08f*std::cos(N*1.1f);
    const float X=.21f*std::cos((N-7)*.39f)-.46f*Bell(Y)+.44f*Y*Y;
    return Spot+V{X,.241f*(N-7),Y*K*H*1.54f};
   };
   for(int N=0;N<14;++N){
    for(int J=0;J<3;++J){
     const float A=J/3.f,B=(J+1)/3.f;
     Quad(Surf(N,A),Surf(N+1,A),Surf(N+1,B),Surf(N,B),Blend(0x224a8e,SparkColor,.27f+J*.29f));
    }
    Spark(Surf(N,1),Surf(N+1,1),.027f,Core);
    if(N%2)Jewel(Surf(N,1)+Up*(.14f+.089f*std::sin(Drift*3+N))+East*.14f,.048f,Core);
   }
   break;
  }
  case Shape::Anvil:
   for(int N=0;N<Count;++N){
    const V At=N==0?Mark:N==1?Secondary:Mark+North*(-1.04f);
    if(Element==Tone::Fire)Meteor(At,N,U);
    else Strike(At+Up*3.14f-East*.72f,At,K,.064f);
   }
   break;
  case Shape::Net:
   Strike(From,Mark,K);Strike(Mark,Secondary,K);
   for(int N=0;N<3;++N)Loop(Mark+Up*((N-1)*.23f),East,North,.45f,.017f,SparkColor,10,Drift+N);
   break;
  case Shape::Reef:
   for(int N=0;N<Count;++N){
    const V At=Ground(Mark+North*((N-2)*.65f))-East*.25f;
    const V Tip=At+Up*(K*(1.29f+.21f*(N%2)))+East*.37f;
    Tube(At,Tip,.29f,0,SparkColor,5);
    Spark(At,Tip,.027f,Core);
   }
   break;
  case Shape::Claw:Lunge(Mid-High*.13f,U,1.52f,.74f);Lunge(Mid,U,1.27f,-.7f);break;
  case Shape::Fountain:Fountain(Mark,U,8);break;
  case Shape::Beam:Strike(From,Mark+East*1.57f,K,.077f);Halo(Mid,.35f+K*.13f,Core);break;
  case Shape::Torus:
   for(int J=0;J<3;++J)Well(Ground(Feet)+Up*(.17f*J),.52f+U*(2.91f+J*.53f),K);
   break;
  case Shape::Javelin:{
   const V Tip=Between(From,Mark,Unit(U*2.86f));
   const V Dir=(Mark-From).Axis();
   Strike(From,Tip,K,.044f);
   Tube(Tip-Dir*.29f,Tip+Dir*.34f,.162f,0,Core,6);
   break;
  }
  case Shape::Bastion:{
   Well(Ground(Feet),1.31f,K);
   for(int N=0;N<5;++N){
    const V A=Ground(Feet)+Anchor((N-2)*.61f)*1.25f;
    Spark(A,A+Up*(K*2.02f),.045f,Core);
   }
   Loop(Feet+Up*(K*2.03f),East,North,1.26f,.025f,SparkColor,20,-1.28f,2.56f);
   break;
  }
  case Shape::Falcon:{
   const V Dive=Between(From,Mark,Unit(U*2))+Up*(Bell(Unit(U*2))*1.12f);
   Buddy(Dive,.98f,SparkColor);Strike(Dive,Mark,K,.023f);break;
  }
  case Shape::Helix:{
   V Last=From;
   for(int N=1;N<=25;++N){
    const float A=N/25.f;
    const V At=Between(From,Mark,A)+Spin(North,Up,A*Circle*2.5f+Drift)*(.55f*Bell(A));
    Spark(Last,At,.032f,SparkColor);Last=At;
   }
   break;
  }
  case Shape::Sentry:Sentry(Feet+East*1.08f-North*.69f,K);break;
  default:break;
 }
 if(P!=Shape::Bastion&&P!=Shape::Torus)Splash(Mark,Impact);
}
void Branch()
{
 const float U=Unit((Time-.13f)/.52f),K=Bell(U);
 if(K<=0)return;
 const auto At=Between(Weapon,Mark,Ease(.07f,.68f,U));
 const auto Floor=Ground(Mark);
 const auto Mid=Between(Weapon,Mark,.5f);
 const V Axis=(Mark-Weapon).Axis();
 const auto Core=Blend(SparkColor,Ice,.54f);
 switch(Method){
  case Form::Volley:
   for(int J=0;J<3;++J){
    const float Pos=Unit(U*1.6f-.21f*J);
    const auto Bolt=Between(Weapon,Mark,Pos)+Up*(.13f*(1-J));
    Spark(Bolt-Axis*(.48f*K),Bolt,.04f,SparkColor);
    Glow(Bolt,.25f,SparkColor,.71f);
   }
   break;
  case Form::Ricochet:
   Strike(Weapon,Mark,K);Strike(Mark,Secondary,K);Spark(Secondary,Mid+Up*.69f,.021f,Core);break;
  case Form::Summon:{
   const V Summoned=Mid+Up*(.68f*K)+North*.42f;
   Buddy(Summoned,1.1f,SparkColor);Strike(Summoned,Mark,K);break;
  }
  case Form::Turret:Sentry(Feet+East*1.1f-North*.51f,K);break;
  case Form::Ward:{
   const V Center=Shoulder+East*.82f-Up*.25f;
   Loop(Center,North,Up,.95f*K,.047f,SparkColor,6,Drift*.25f);
   Loop(Center,North,Up,.75f*K,.021f,Core,6,Drift*.25f);
   Spark(Mark,Center,.028f,Red);
   Glow(Center,.97f,SparkColor,.55f*K);
   break;
  }
  case Form::Evade:
   for(int N=0;N<4;++N){
    const V Point=Feet+Up*(.26f+.27f*N);
    Spark(Point-East*(1.75f*K),Point+East*.39f,.026f,SparkColor);
   }
   break;
  case Form::Orbit:
   for(int N=0;N<3;++N){
    const float R=Circle*N/3+Drift*3;
    const V A=Feet+Up*1.17f+Anchor(R)*1.12f;
    Loop(Feet+Up*1.17f,East,North,1.12f,.023f,SparkColor,8,R-1.28f,1.26f);
    Jewel(A,.18f,Core);
   }
   break;
  case Form::Retaliate:Spark(Mark,Weapon,.024f,Red);Strike(Weapon,Secondary,K);Halo(Weapon,.31f,Core);break;
  case Form::Bombard:{
   const auto Drop=Mark+V{-.61f,0,3.2f}*(1-Unit(U*1.3f));
   Strike(Drop+Up*.62f,Drop,K,.084f);Well(Floor,.82f,K);
   break;
  }
  case Form::Field:Well(Floor,1.52f,K);Well(Floor+Up*.15f,1.09f,K);break;
  case Form::Spiral:
   for(int N=0;N<3;++N){
    const V Pivot=Mark+Up*((N-1)*.32f);
    Loop(Pivot,East,North,.84f-.11f*N,.029f,SparkColor,16,Drift*2+N,4.3f);
    Jewel(Pivot+Anchor(Drift*2+N)*(.84f-.11f*N),.10f,Core);
   }
   break;
  case Form::Mines:
   for(int N=0;N<3;++N){
    const V Spot=Floor+Anchor(.7f+Circle*N/3)*.81f;
    Tube(Spot,Spot+Up*.181f,.25f,.14f,Blend(Armor,Steel,.68f),6);
    Loop(Spot+Up*.186f,East,North,.104f,.036f,SparkColor,9);
    Glow(Spot+Up*.21f,.41f,SparkColor,.8f*K);
   }
   break;
  case Form::Gate:
   for(float Sign:{-1.f,1.f}){
    const auto Portal=Mid+East*Sign*.85f;
    Loop(Portal,North,Up,.81f*K,.048f,SparkColor,18);
    Loop(Portal,North,Up,.63f*K,.026f,Core,16,Drift,4.2f);
   }
   Strike(Weapon,Mark,K);break;
  case Form::Blade:Lunge(Shoulder+East*.8f,U,1.49f,.67f);break;
  case Form::Trap:
   for(int N=0;N<6;++N){
    const auto Pin=Floor+Anchor(N*Circle/6);
    Cut(Pin,Pin+Up*(.86f*K),.048f,SparkColor);
    Spark(Pin+Up*(.86f*K),Mark,.022f,Core);
   }
   break;
  case Form::Shatter:Fountain(Mark,U,6);break;
  case Form::Tether:Strike(Weapon,Mark,K);Strike(Mark,Secondary,K);Halo(Mark,.33f,Core);break;
  case Form::Recall:{
   const V Node=Between(Weapon,Mark,Bell(U))+Up*.18f;
   Loop(Node,Across,High,.32f,.06f,SparkColor,11,Drift*4,4.52f);
   Strike(Weapon,Node,K,.019f);
   break;
  }
  default:break;
 }
 if(Take.Track==ETrack::Form)Halo(At,.18f+Take.Variant*.09f,Core);
 if(Method!=Form::Ward&&Method!=Form::Evade&&Method!=Form::Orbit)Splash(Mark,Unit((U-.5f)*2));
}
V EffectPoint(Site Where)const{
 switch(Where){
  case Site::Caster:return Shoulder;
  case Site::Origin:return Feet+V{.72f,.11f,.37f};
  case Site::Left:return Mark+North*1.20f;
  case Site::Right:return Mark-North*1.12f;
  case Site::Pet:return Partner;
  case Site::Nearby:return Secondary;
  case Site::Aim:return Mark+Up*.21f;
  default:return Mark;
 }
}
void Effect(const Event& E,float U,int Sign)
{
 const float K=Bell(U);
 if(K<=0||!E.Any())return;
 const auto Kind=E.Action;
 const auto Place=EffectPoint(E.Site);
 const auto Point=Place-Ahead*.33f;
 const auto Core=Blend(SparkColor,Ice,.44f);
 if(Kind>=Action::Heal){
  const V Spot=Shoulder+Across*(Sign<0?.69f:-.64f)+Up*.21f;
  Meter(Spot,Kind,K);
  Well(Ground(Feet),.52f+K*.34f,K);
  if(Kind==Action::Bond||Kind==Action::Duet||Kind==Action::Pet)Strike(Partner,Spot,K,.018f);
  return;
 }
 const V Beam=(Mark-Weapon).Axis();
 const V Victim=Place.X<0?Mark:Secondary;
 const float Force=.84f+std::min(.37f,E.Amount*.22f);
 switch(Kind){
  case Action::Burst:Well(Ground(Place),Force*(.17f+U),K);Splash(Point,U);break;
  case Action::Fork:Strike(Place,Victim,K);Strike(Place,Mark-North*1.24f,K);break;
  case Action::Return:Strike(Place,Between(Place,Weapon,U),K);Halo(Point,.16f+.24f*K,Core);break;
  case Action::Orbit:Lunge(Point,U,.89f,-.68f);Lunge(Point,U,1.01f,.6f);break;
  case Action::Lance:Strike(Place-Beam*1.08f,Place+Beam*1.53f,K,.052f);break;
  case Action::Pull:case Action::Repel:{
   const bool Inward=Kind==Action::Pull;
   for(int N=0;N<7;++N){
    const V D=Spin(Across,High,N*Circle/7);
    const auto At=Point+D*(.24f+(Inward?1-U:U)*.76f);
    const auto Tail=At+D*(Inward?.22f:-.22f);
    Spark(Tail,At,.026f,Core);
    Tube(Tail,At,.078f,0,SparkColor,5);
   }
   break;
  }
  case Action::Freeze:
   for(int N=0;N<5;++N){
    const auto Foot=Ground(Point)+Anchor(Circle*N/5)*.29f;
    Tube(Foot,Foot+Up*(.63f+K*1.37f)+Anchor(Circle*N/5)*.24f,.17f,0,0xadf4ff,5);
   }
   break;
  case Action::Burn:
   for(int N=0;N<7;++N){
    const V Base=Ground(Point)+Anchor(Circle*N/7)*.34f;
    Tube(Base,Base+Up*(K*(1.23f+.37f*std::sin(N+Drift*3))),.16f,0,N%2?Gold:0xff421b,4);
    Glow(Base+Up*.42f,.68f,0xff3e1a,.43f*K);
   }
   break;
  case Action::Shock:
   for(int N=0;N<3;++N){
    const auto At=Point+Across*(.33f*(N-1));
    Spark(At+Up*.93f,At-Across*.12f,.024f,0x8895ff);
    Spark(At-Across*.12f,At+Across*.15f,.024f,0x8895ff);
    Spark(At+Across*.15f,At-Up*.38f,.024f,0x8895ff);
   }
   break;
  case Action::Stun:{
   const V Hub=Point+Up*.83f;
   Loop(Hub,East,North,.42f,.016f,Gold);
   for(int N=0;N<3;++N)Jewel(Hub+Anchor(Drift*2+N*Circle/3)*.42f,.094f,Gold);
   break;
  }
  default:break;
 }
}
