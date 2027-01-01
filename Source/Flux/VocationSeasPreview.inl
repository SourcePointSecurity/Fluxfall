// The planner, inventory and class desk share these motions with one renderer.
// Hold each contact for a separate beat so that the two replies read in order.
void SeaMoves()
{
 if(!FluxSeas::Active(Take.Id)||(Take.Track!=ETrack::Path&&Take.Track!=ETrack::Form))return;
 using D=FluxSeas::EStep;
 const int Stage=FluxSeas::Rehearsal(Time)==2?1:0;
 const auto& Pair=FluxSeas::Read(Take.Id*3+Take.Col);
 const float U=Unit((Time-(Stage?FluxSeas::FinishAt:FluxSeas::ReplyAt))/FluxSeas::ShowFor),K=Bell(U);
 if(K<=.004f)return;
 const V Hit=Mark-Ahead*.65f;
 const V Core=Feet+Up*.9f;
 const float W=Stage?.054f:.036f;
 const Ink Tint=Blend(SparkColor,Ice,.45f);
 switch(Pair.Move(Stage)){
  case D::Cross:
   for(float Dn:{-1.f,1.f}){
    const V Arm=Across*.96f+Up*(.86f*Dn);
    Strike(Hit-Arm,Hit+Arm,K,W);
    Jewel(Hit+Arm*(2.f*U-1.f),.105f*K,Ice);
   }
   break;
  case D::Volley:
   for(float N:{-1.f,0.f,1.f}){
    const V End=Hit+North*(N*1.84f)+Up*(.35f*N);
    Strike(Weapon,End,K,W);
    Jewel(Between(Weapon,End,U),.135f*K,Tint);
   }
   break;
  case D::Orbit:
   for(int I=0;I<3;++I){
    const float Arc=(I/3.f+U)*Circle;
    Loop(Core,East,North,1.74f,W*K,Tint,14,Arc,1.53f);
    Jewel(Core+Spin(East,North,Arc)*1.74f,.18f*K,SparkColor);
   }
   break;
  case D::Shield:
   Loop(Core+East*.79f,North,Up,1.15f,W*K,SparkColor,8);
   Loop(Core+East*.81f,North,Up,1.04f,.024f*K,Tint,8);
   Meter(Shoulder+Up*.74f,Action::Guard,K);
   break;
  case D::Pillar:
   Well(Ground(Hit),.67f,K);
   Strike(Ground(Hit),Ground(Hit)+Up*(2.2f+K),K,W*2.3f);
   Fountain(Ground(Hit),U,8);
   break;
  case D::Wake:
   for(float Side:{-.68f,.68f}){
    const V Tail=Feet-East*2.15f+North*Side+Up*.35f;
    Strike(Core,Tail,K,W);
    Splash(Tail,U);
   }
   break;
  case D::Spray:
   for(int I=-3;I<=3;++I){
    const V To=Hit+North*(I*.68f)+Up*(I%2?.28f:-.22f);
    const float T=Unit(U*1.4f-(I%2?.20f:.04f));
    const V A=Between(Weapon,To,T);
    Spark(A,Between(Weapon,To,Unit(T+.21f)),.045f*K,Tint);
    Jewel(A,.125f*K,SparkColor);
   }
   break;
  case D::Tow:
   for(int I=0;I<10;++I){
    const float T=(I+.95f-U*.89f)*.1f;
    Loop(Between(Weapon,Hit,T),East,I%2?Up:North,.14f,.029f*K,I%2?Tint:SparkColor,8);
   }
   Lunge(Hit,U,.78f,.55f);
   break;
  case D::Mend:
   Well(Feet,1.45f,K);
   Meter(Shoulder+Up*.8f,Action::Heal,K);
   Fountain(Feet,U,9);
   break;
  case D::Lance:
   Strike(Weapon,Hit+East*2.64f,K,W*1.6f);
   for(float T:{.22f,.45f,.68f})Loop(Between(Weapon,Hit+East*2.64f,T+U*.2f),North,Up,.38f,W*K,Tint);
   break;
  case D::Crush:
   for(int I=0;I<6;++I){
    const V Ray=Spin(Across,High,I*Circle/6.f);
    Strike(Hit+Ray*(1.76f-U),Hit+Ray*(1.f-U),K,W);
   }
   Loop(Hit,Across,High,1.4f-U,W*K,Tint);
   break;
  case D::Chain:
   Strike(Weapon,Hit,K,W);
   Strike(Hit,Secondary,K,W);
   Strike(Secondary,Hit-North*1.94f,K,W);
   Splash(Secondary,U);
   break;
  default:break;
 }
}
