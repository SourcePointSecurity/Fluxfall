#pragma once
// Fieldcraft is elective. The magazine and its timing always belong to
// the firearm. A second press only schedules a follow-up at completion.
namespace FluxFieldcraft
{
 constexpr int Schools=3,Depth=5,Nodes=Depth*2,Cap=72,Longest=6;
 enum EStudy:int {Gunnery,Bladework,Spellwork};
 enum EStage:int {Rest,Loading,Tuned,Missed,Primed};
 enum ELayout:int {Fork,Bore,Wheel,Rend,Star,Orbit,Well,Spur,Salute,Sweep};
 struct FOption {const char* Title;const char* Rule;};
 constexpr const char* Names[]={"Gunnery","Bladework","Spellwork"};
 constexpr const char* Payoff[]={"Land a direct gun hit","Land a melee strike","Hit with a paid spell"};
 constexpr const char* Row[]={"Opening","Imprint","Echo","Recovery","Finale"};
 constexpr int Required[]={0,3,12,32,72};
 constexpr FOption Choices[Schools][Nodes]={
  {
   {"Split shot","Fire two diagonal lanes beyond the hit."},{"Throughline","Punch a 12 m line past the hit."},
   {"Rime cores","Chill survivors for 2.6 seconds."},{"Tin sparks","Set survivors alight for 3 seconds."},
   {"Rebound","Fire another lane on your left."},{"Long shot","Detonate a second burst 5 m beyond."},
   {"Reserve","Load back one tenth of the magazine."},{"Outrider","Cut 1.5 s from your dash recovery."},
   {"Crossfire","Sweep across the impact from both sides."},{"Overwatch","Seek a fresh target within 9 m."}
  },{
   {"Bronze wheel","Strike in a 5 m circle around you."},{"Rending wave","Cut a wide path through the front line."},
   {"Bell strike","Stun ordinary foes for 0.8 seconds."},{"Tithe","Restore 1% health per new victim."},
   {"Back watch","Send a pulse 3 m behind you."},{"Vanguard","Send a pulse 5 m past your strike."},
   {"Sidestep","Cut 1.5 s from your dash recovery."},{"Hold fast","Gain a ward for 7% of maximum health."},
   {"Twin guard","Sweep along both flanks."},{"Second hammer","Slam one target again at your strike."}
  },{
   {"Solar cross","Fire four rays through your target."},{"Lunar ring","Strike the center and a ring 3 to 8 m out."},
   {"Ion seed","Charge victims for 3 seconds."},{"Ice needle","Chill victims for 2.6 seconds."},
   {"Sanctuary","Cast a second circle at your feet."},{"Afterglow","Ignite a circle 4 m beyond the target."},
   {"Siphon","Restore eight mana on release."},{"Turn the page","Cool your other spell by two seconds."},
   {"Solstice","Cast four new rays on the diagonals."},{"Frost path","Freeze a lane back to your casting spot."}
  }
 };
 constexpr bool School(int Page){return Page>=0&&Page<Schools;}
 constexpr bool Valid(int N){return N>=0&&N<Nodes;}
 constexpr int Safe(int XP){return XP>=0&&XP<=Cap?XP:0;}
 constexpr int Tier(int XP){
  const int X=Safe(XP);
  int R=0;for(int Goal:Required)R+=int(X>=Goal);
  return R;
 }
 constexpr int Next(int XP){return Tier(XP)==Depth?0:Required[Tier(XP)];}
 constexpr int Mask(int Rank){return Rank>=1&&Rank<=Depth?(1<<Rank)-1:0;}
 constexpr int Plan(int Bits,int XP){return Bits<0||Bits>31?0:Bits&Mask(Tier(XP));}
 constexpr int Pick(int Bits,int RowId){return RowId<0||RowId>=Depth||Bits<0||Bits>31?0:(Bits>>RowId)&1;}
 constexpr int Change(int Bits,int Node,int XP){
  return Valid(Node)&&Node/2<Tier(XP)?(Plan(Bits,XP)&~(1<<(Node/2)))|((Node&1)<<(Node/2)):Plan(Bits,XP);
 }
 constexpr int Code(int Page,int Bits){return School(Page)&&Bits>=0&&Bits<=31?Page+1+4*Bits:0;}
 constexpr int PageOf(int Word){return Word>=1&&Word<=127&&(Word&3)?(Word&3)-1:-1;}
 constexpr int BitsOf(int Word){return PageOf(Word)<0?0:Word>>2;}
 constexpr bool Shape(int Word){return !Word||PageOf(Word)>=0;}
 constexpr bool Reachable(int Word,int XP){return Shape(Word)&&Plan(BitsOf(Word),XP)==BitsOf(Word);}
 constexpr int Gain(int Held,int Points){
  return Points<1||Points>2?Safe(Held):Safe(Held)+Points>Cap?Cap:Safe(Held)+Points;
 }
 constexpr float RestTime=9.f;
 struct FGate
 {
  float Lo=.4f,Hi=.68f;
  constexpr bool Inside(float T)const{return T>=Lo&&T<=Hi;}
  constexpr bool Center(float T)const{return T>=.48f&&T<=.60f;}
  constexpr int Score(float T)const{return !Inside(T)?0:Center(T)?2:1;}
 };
 // The shorter the reload, the larger the colored interval. In steady
 // mode it spans most of the reload. The center stripe is always the same.
 constexpr FGate Gate(float Seconds,bool Steady){
  if(Steady)return {.14f,.94f};
  if(Seconds<.8f)return {.26f,.82f};
  if(Seconds<1.45f)return {.34f,.74f};
  return {};
 }
 struct FClock
 {
  EStage Stage=Rest;
  FGate Band;
  int Score=0;
  float Life=0,RestLeft=0;
  unsigned Serial=0;
  bool Released=false;
  void Clear(){
   Stage=Rest;Score=0;Life=0;Released=false;
  }
  bool Begin(float Seconds,bool Steady){
   if(RestLeft>0||Stage==Primed||!(Seconds>0&&Seconds<120.f))return false;
   Stage=Loading;Score=0;Released=false;Band=Gate(Seconds,Steady);Life=0;
   return true;
  }
  bool Input(float T,bool Down,bool Pressed){
   if(Stage!=Loading)return false;
   if(!Down&&!Pressed){Released=true;return false;}
   if(!Released||!Pressed||!(T>=0.f&&T<=1.f))return false;
   Score=Band.Score(T);
   Stage=Score?Tuned:Missed;
   return true;
  }
  bool Finish(bool Refilled){
   if(Stage==Primed)return false;
   if(Stage!=Tuned||!Score||!Refilled){Clear();return false;}
   if(!++Serial)++Serial;
   Stage=Primed;Life=float(Longest);
   return true;
  }
  int Use(unsigned Tag){
   if(!Tag||Tag!=Serial||Stage!=Primed||Life<=0.f)return 0;
   const int Result=Score;
   Clear();RestLeft=RestTime;
   return Result;
  }
  void Tick(float Dt){
   if(!(Dt>0&&Dt<=180))return;
   RestLeft=RestLeft<=Dt?0.f:RestLeft-Dt;
   if(Stage==Primed){
    Life-=Dt;
    if(Life<=0)Clear();
   }
  }
 };
 // Position in cm in the horizontal impact frame. Positive X points
 // away from the shooter. The tactical viewer uses these same contours.
 constexpr bool Inside(ELayout Kind,float X,float Y){
  const float A=X<0?-X:X,B=Y<0?-Y:Y,D=X*X+Y*Y;
  if(!(D>=0&&D<100000000))return false;
  switch(Kind){
   case Fork:return D<=146*146||(X>=0&&X<=900&&B<=X*.6f+132&&B>=X*.6f-132);
   case Bore:return X>=-87&&X<=1200&&B<=145;
   case Wheel:return D<=500*500;
   case Rend:return D<=850*850&&X>=-50&&B<=210+.48f*X;
   case Star:return D<=790*790&&(A<148||B<148);
   case Orbit:return D<=148*148||(D>=300*300&&D<=800*800);
   case Well:return D<=415*415;
   case Spur:return D<=540*540;
   case Salute:return D<=910*910;
   case Sweep:return B<=114&&A<=830;
   default:return false;
  }
 }
 struct FPattern
 {
  int Page=0,Bits=0,Level=1;
  bool ValidRoute()const{
   return School(Page)&&Level>0&&Level<=Depth&&Bits>=0&&!(Bits&~Mask(Level));
  }
  bool Alt(int Step)const{return Step<Level&&Pick(Bits,Step)!=0;}
  ELayout First()const{return ELayout(2*Page+int(Alt(0)));}
  int Count()const{return 1+int(Level>=3)+int(Level>=5);}
  float Time(int Wave)const{return Wave==0?0.f:Wave==1?.36f:.74f;}
  int Slots(int Wave)const{
   return Wave==0?3:Wave==2&&Alt(4)&&Page!=Spellwork?1:2;
  }
  float Ratio(int Wave)const{
   return Wave==0?1.f:Wave==1?.56f:Page==Bladework&&Alt(4)?.91f:.65f;
  }
  float EchoX()const{return Page==Gunnery?(Alt(2)?500.f:0.f):Page==Bladework?(Alt(2)?500.f:-300.f):Alt(2)?400.f:0.f;}
  float EchoY()const{return Page==Gunnery&&!Alt(2)?-340.f:0.f;}
  bool OnUser(int Wave)const{
   return (Wave==0&&Page==Bladework)||(Wave==1&&Page!=Gunnery&&!Alt(2))||
    (Wave==2&&Page==Bladework&&!Alt(4));
  }
  bool CanRepeat(int Wave)const{return Wave==2&&Page==Bladework&&Alt(4);}
  bool Hits(int Wave,float X,float Y,float Range)const{
   if(!ValidRoute()||Wave<0||Wave>=Count())return false;
   if(!Wave)return Inside(First(),X,Y);
   if(Wave==1)return Inside(Page==Gunnery&&!Alt(2)?Bore:Well,X-EchoX(),Y-EchoY());
   if(Page==Gunnery)return Alt(4)?Inside(Salute,X,Y):Inside(Sweep,Y,X);
   if(Page==Bladework)return Alt(4)?Inside(Spur,X,Y):Inside(Sweep,Y,X)&&Y*Y>=150*150;
   if(!Alt(4))return Inside(Star,(X+Y)*.70710678f,(X-Y)*.70710678f);
   return Range>0&&X>=-Range&&X<=0&&Y>=-146&&Y<=146;
  }
 };
 static_assert(Choices[Spellwork][9].Title[0]=='F'&&Tier(0)==1&&Tier(72)==5&&Tier(10000)==1);
 static_assert(Shape(0)&&Shape(127)&&!Shape(4)&&Code(2,31)==127&&Plan(31,3)==3);
 static_assert(Gate(2,false).Score(.54f)==2&&Gate(2,false).Score(.8f)==0);
}
