#pragma once
// Permanent catalog IDs are grouped by family. Append new groups without moving old ones.
namespace EdgeLaw
{
 constexpr int Classic=12, Families=30, Variants=12, Count=Families*Variants, Nodes=12, MaxTune=5, MaxXP=2000000;
 enum EKind:int {Cutlass,Hammer,Baton,Axe,Spear,Sickle,Fist,Greatsword,Dawnwheel,Censer,Rook,Lash,
  Gale,Shears,Auger,Flail,Tonfa,Coral,Trident,Claw,Chime,Starpick,Vise,Foil,
  Shunt,Harrow,Gaff,Orrery,Rotor,Reaper};
 constexpr int Gates[]={1,3,7,14,25,45,80,135,215,360,610,1000};
 constexpr int Ranks[]={0,12,32,64,110,174,256,360,492,660,860,1100,1390,1730,2120,2570,3100,3720};
 constexpr int LastRank=sizeof(Ranks)/sizeof(Ranks[0]);
 constexpr bool Valid(int Id){return Id>=0&&Id<Count;}
 constexpr int Family(int Id){return Valid(Id)?Id/Variants:0;}
 constexpr bool Mechanical(int Kind){return Kind>=Classic&&Kind<Families;}
 constexpr bool Armature(int Item){return Valid(Item)&&Mechanical(Family(Item));}
 constexpr int Style(int Id){return Valid(Id)?Id%Variants:0;}
 constexpr int Lock(int Id){return Gates[Style(Id)];}
 constexpr int Grade(int Id){return Style(Id)/2;}
 constexpr bool Starter(int Id){return Valid(Id)&&Style(Id)==0;}
 constexpr int Perk(int Id){return (Style(Id)+Family(Id)*3)%Variants;}
 constexpr int Points(int XP){int Value=0;for(int N:Ranks)Value+=XP>=N;return Value;}
 constexpr int Rank(int Bits,int N){return N<0||N>=Nodes?0:(Bits>>(2*N))&3;}
 constexpr int Spent(int Bits){int Sum=0;for(int N=0;N<Nodes;++N)Sum+=Rank(Bits,N);return Sum;}
 constexpr int Cap(int N){return N%4==3?1:3;}
 constexpr bool Legal(int Bits){
  if(Bits<0||Bits>0xffffff||Spent(Bits)>LastRank)return false;
  for(int I=0;I<Nodes;++I){
   if(Rank(Bits,I)>Cap(I))return false;
   if(I%4&&Rank(Bits,I)&&Rank(Bits,I-1)<2)return false;
  }
  return true;
 }
 constexpr bool Can(int Bits,int N,int XP){return N>=0&&N<Nodes&&Legal(Bits)&&Rank(Bits,N)<Cap(N)&&
  (!(N%4)||Rank(Bits,N-1)>=2)&&Spent(Bits)<Points(XP);}
 constexpr int Train(int Bits,int N,int XP){return Can(Bits,N,XP)?Bits+(1<<(2*N)):Bits;}
 constexpr int Cost(int Tune){return Tune>=0&&Tune<MaxTune?18+22*Tune:0;}
 constexpr bool Drop(int Kills){return Kills>=6&&(Kills-6)%27==0;}
 struct FBase {int Power,Rate,Reach,HalfArc,Targets,Stagger;};
 // Rate and stagger in ms, reach in cm. HalfArc is the actual cone half-angle.
 constexpr FBase Type[]={
  {104,375,252,57,3,230},{222,765,273,47,3,620},{76,315,234,38,2,330},{160,591,267,77,5,380},
  {137,480,393,24,3,230},{96,403,281,68,4,290},{91,289,203,37,1,345},{208,725,320,69,5,510},
  {111,412,265,57,3,215},{151,582,355,36,3,302},{149,551,231,53,3,584},{127,513,371,43,3,300},
  {90,347,246,77,5,193},{129,437,281,38,2,276},{173,597,329,25,2,357},
  {197,717,348,66,4,426},{78,304,217,43,2,384},{122,461,243,61,3,307},
  {154,548,386,32,3,249},{86,291,209,47,2,198},{147,574,293,64,5,468},
  {197,661,278,42,2,573},{146,478,226,35,1,478},{102,354,324,19,2,204},
  {207,672,223,32,2,530},{141,553,301,73,5,285},{126,438,378,26,2,244},
  {152,577,272,58,4,326},{83,316,205,62,3,187},{171,624,317,76,4,332}
 };
 constexpr int Sound(int Kind,bool Art){
  // Each new bank is light swing, heavy swing, light impact and heavy
  // impact. A technique layers the two attacks and the two contacts.
  if(Kind>=Shunt&&Mechanical(Kind))return 2814+(Kind-Shunt)*4+int(Art);
  if(Mechanical(Kind))return 2364+(Kind-Classic)*4+int(Art);
  return Art?(Kind<Dawnwheel?1496+2*Kind:1652+2*(Kind-Dawnwheel)):
             (Kind<Dawnwheel?1092+4*Kind:1636+4*(Kind-Dawnwheel));
 }
 constexpr int EdgeKind(int Id){return Family(Id);}
 struct FStats {float Power,Seconds,Reach,Degrees,Stagger;int Targets,Crit;};
 constexpr FStats Sheet(int Id,int Level,int Tune,int Copies,int Xp,int Bits)
 {
  const auto B=Type[Family(Id)];
  const int I=Style(Id);
  const int Speed=(I*7+Family(Id))%9-4;
  const int Marks=Copies<=1?0:Copies>=11?10:Copies-1;
  const float Growth=1.f+.035f*(Level<1?0:Level-1);
  const float Edge=1.f+.026f*I+.036f*Tune+.009f*Marks+.012f*(Points(Xp)-1)+.052f*Rank(Bits,0);
  return {B.Power*Growth*Edge*(1.f+.019f*Speed),(.001f*B.Rate)*(1.f+.028f*Speed-.038f*Rank(Bits,4)),
   float(B.Reach+((I*5)%7-3)*5+14*Rank(Bits,1)),float(B.HalfArc+((I*3)%5-2)*2+4*Rank(Bits,1)),
   .001f*B.Stagger*(1.f+.12f*Rank(Bits,5)),B.Targets+int(Rank(Bits,1)==3),7+I%4*3+Rank(Bits,2)*4};
 }
 constexpr int Roll(unsigned Seed,int Kills,int Salt=0)
 {
  unsigned X=Seed^unsigned(Kills)*0xb5297a4du^unsigned(Salt)*0x68e31da4u;
  X=(X^(X>>16))*0x21f0aaadu;X=(X^(X>>15))*0x735a2d97u;
  return int((X^(X>>15))&0x7fffffffu);
 }
 // Layout 0 reserves click for attacking. Layout 1 makes the D-pad the attack.
 // Layout 2 exchanges Nova and melee, leaving LT + RB as a spell in all layouts.
 enum EKey { None,Strike,Locker,Crew,Wheel,Nova };
 constexpr EKey Action(int Layout,bool Quick,bool LT,bool Stick,bool Left,bool Shoulder,bool Key,bool Open,bool Middle)
 {
  if(Open||(LT&&Left))return Locker;
  if(Key)return Strike;
  if(Stick){
   if(Quick&&!LT)return Wheel;
   return Layout==2?Nova:Layout==1?Crew:Strike;
  }
  if(Left)return Layout==1?Strike:Crew;
  if(Shoulder&&!LT)return Layout==2?Strike:Nova;
  if(Middle)return Quick?Wheel:Strike;
  return None;
 }
 static_assert(Count==360&&Gale==Classic&&Foil==23&&Shunt==24&&Reaper==Families-1&&Sound(Reaper,false)+3==2837&&Lock(359)==1000&&Sound(Foil,false)+3==2411&&Nodes==12&&LastRank==18&&Lock(95)==1000&&Lock(143)==1000&&Lock(287)==1000&&sizeof(Type)/sizeof(Type[0])==Families);
}
