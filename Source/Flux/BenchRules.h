#pragma once
// Gun fittings are a permanent collection shared by the guns of one operator.
// Every released 13-slot code retains its exact previous value. More than
// fifteen 4-bit fields cannot fit in a positive int64, so extension builds
// use a tagged base-nine number. Zero always selects factory hardware.
namespace BenchRules
{
 using FitCode=long long;
 enum ESocket:int {Muzzle,Barrel,Grip,Magazine,Stock,Laser,Optic,Receiver,Ammunition,Core,
  TriggerGroup,Sling,Spring,Sensor,ThrowLever,Reticle,Tint,Charm,Sockets};
 enum EAxis:int {Power,Cycle,Load,Group,Draw,Steady,Size,Speed,Axes};
 enum EEvent:int {Plain,Quiet,Dim,Scorch,Close,Far,Steal,Guard,Summon,Frost,Mercy,Spark,Surge,Head,Finish,SteadyHands,Duel,Tempo,Shatter,Cut,
  FirstRound,Measured,RollShot,AirTime,Grounded,Counterload,Overwatch,Predator,SideSight,ArcBrake,Events};
 static_assert(Events<=32);
 constexpr int Items=8,Functional=15,Inventory=Items*Functional,Tiers=6,Cap=12,Plans=3,MaxParts=1000000;
 constexpr int Legacy=10,OldSlots=13,OldCount=Legacy*Items;
 constexpr int CardPitch=24,CardHeight=23;
 constexpr int OldSocket(int S){return S<Legacy?S:S+(Functional-Legacy);}
 constexpr bool Valid(int S,int I){return S>=0&&S<Sockets&&I>=0&&I<=Items;}
 constexpr int Index(int S,int I){return S*Items+I-1;}
 // Target IDs 80..87 already represent charms in existing profiles. Never
 // reinterpret them as the newly appended trigger collection entries.
 constexpr int Key(int S,int I){return S==Charm?OldCount+I-1:Index(S,I)+(S>=Legacy?Items:0);}
 constexpr int TargetSlot(int K){
  if(K<0||K>=Inventory+Items)return -1;
  return K<OldCount?K/Items:K<OldCount+Items?int(Charm):K/Items-1;
 }
 constexpr bool Collectible(int S,int I){return Valid(S,I)&&I>0&&(S<Functional||S==Charm);}
 constexpr FitCode Extension=1LL<<60;
 struct FPlaceValues {
  FitCode At[Sockets+1]{};
  constexpr FPlaceValues(){
   At[0]=1;
   for(int S=0;S<Sockets;++S)At[S+1]=At[S]*(Items+1);
  }
 };
 inline constexpr FPlaceValues Places{};
 static_assert(Places.At[Sockets]<Extension&&Reticle==Functional&&Sockets==18);
 constexpr int Read(FitCode V,int S){
  if(S<0||S>=Sockets||V<0)return 0;
  if(V>=Extension)return int((V-Extension)/Places.At[S]%(Items+1));
  if(S>=Legacy&&S<Functional)return 0;
  const int Old=S<Legacy?S:S-(Functional-Legacy);
  return int((V>>(4*Old))&15);
 }
 constexpr bool Extended(FitCode Raw){
  return Raw%Places.At[Functional]>=Places.At[Legacy];
 }
 constexpr bool Shape(FitCode V){
  if(V>=Extension)return V-Extension<Places.At[Sockets]&&Extended(V-Extension);
  if(V<0||V>0xfffffffffffffLL)return false;
  for(int I=0;I<OldSlots;++I)if(((V>>(4*I))&15)>Items)return false;
  return true;
 }
 constexpr FitCode Set(FitCode V,int S,int I){
  if(!Valid(S,I)||V<0)return V;
  if(V>=Extension){
   if(!Shape(V))return V;
   const FitCode Raw=(V-Extension)+(I-Read(V,S))*Places.At[S];
   if(Extended(Raw))return Extension+Raw;
   FitCode Original=0;
   for(int K=0;K<OldSlots;++K)Original|=FitCode(Read(Extension+Raw,OldSocket(K)))<<(4*K);
   return Original;
  }
  if(S<Legacy||S>=Functional){
   const int Old=S<Legacy?S:S-(Functional-Legacy);
   return (V&~(15LL<<(4*Old)))|(FitCode(I)<<(4*Old));
  }
  if(I==0||!Shape(V))return V;
  FitCode Next=Extension+I*Places.At[S];
  for(int K=0;K<OldSlots;++K)Next+=((V>>(4*K))&15)*Places.At[OldSocket(K)];
  return Next;
 }
 constexpr int RankGate[]={1,1,1,2,3,5,8,13,24};
 constexpr int Unlock(int I){return I>=0&&I<=Items?RankGate[I]:0;}
 constexpr int GradeFloor(int I){return I>=8?4:I>=7?3:I>=5?2:1;}
 constexpr int GradeCap(int Level){return Level>=30?6:Level>=12?5:Level>=6?4:Level>=3?3:Level>=2?2:1;}
 constexpr int Capacity(int Mark,int Quality){
  if(Mark>=9)return 10+int(Mark>=12)+int(Mark>=18);
  const int Value=1+(Mark<1?1:Mark)+(Quality>=4)+(Quality>=8);
  return Value>=10?10:Value;
 }
 constexpr int NextMark(int Mark,int Quality){
  const int Now=Capacity(Mark,Quality);
  return Now>=Cap?0:Now==11?18:Now==10?12:Mark<1?2:Mark+1;
 }
 constexpr int TrackGoal=4;
 constexpr int GradeLevel(int Grade){return Grade>=6?30:Grade==5?12:Grade==4?6:Grade==3?3:Grade==2?2:1;}
 constexpr int NextLevel(int Item,int Tier){
  const int L=GradeLevel(Tier>0?Tier+1:GradeFloor(Item));
  return L>Unlock(Item)?L:Unlock(Item);
 }
 constexpr bool Drops(int K){return K>=3&&(K-3)%9==0;}
 constexpr int Cost(int Grade,int I){
  return Grade<0||Grade>=Tiers?0:!Grade?9+3*I:10+Grade*Grade*4;
 }
 constexpr int Scraps(int Grade){return 2+(Grade>0?Grade:1);}
 struct FPart {
  const char* Name;
  int Cost;
  EAxis Gain;
  int Bonus;
  EAxis Lose;
  int Drawback;
  EEvent Effect=Plain;
 };
 // A player's copy with a higher grade improves the benefit without magnifying
 // the drawback. Percentages describe the base model at its lowest grade.
 constexpr FPart Guide[Functional][Items]={
  {
   {"Ported brake",1,Steady,18,Group,3},{"Felt suppressor",1,Group,8,Power,3,Quiet},
   {"Split compensator",1,Steady,26,Draw,6},{"Flash cone",1,Group,9,Steady,4,Dim},
   {"Vented choke",2,Group,24,Cycle,6},{"Whisper can",2,Group,17,Draw,4,Quiet},
   {"Jet diverter",2,Cycle,14,Steady,12},{"Dragon crown",3,Power,10,Draw,9,Scorch}
  },{
   {"Cutback",1,Draw,17,Group,9},{"Fluted",1,Speed,5,Steady,4},
   {"Heavy sleeve",1,Power,6,Speed,4},{"Long bore",2,Group,18,Draw,12,Far},
   {"Cooling rib",2,Cycle,12,Load,6},{"Lattice",2,Draw,22,Steady,6},
   {"Duplex",2,Power,9,Group,8,Close},{"Prism tube",3,Group,22,Speed,6,Head}
  },{
   {"Hand stop",1,Load,9,Group,4},{"Angled",1,Draw,14,Steady,5},
   {"Vertical",1,Steady,19,Speed,3},{"Bipod",1,Group,15,Draw,14,SteadyHands},
   {"Guard",2,Steady,14,Load,7,Guard},{"Offset",2,Load,14,Steady,4},
   {"Tether hook",2,Speed,6,Group,6,Cut},{"Shock wedge",3,Steady,21,Load,9,Spark}
  },{
   {"Speed pull",1,Load,15,Size,9},{"Extended",1,Size,26,Load,8},
   {"Compact",1,Draw,20,Size,17},{"Double stack",2,Size,42,Load,12},
   {"Heavy drum",3,Size,75,Load,22},{"Reserve box",2,Size,48,Speed,7},
   {"Siphon",2,Size,16,Load,4,Steal},{"Dynamo",3,Load,21,Size,13,Surge}
  },{
   {"Pad",1,Steady,13,Draw,3},{"Wire",1,Speed,6,Steady,6},
   {"Folded",1,Draw,24,Steady,15},{"Stabilizer",1,Group,13,Speed,4},
   {"Counterweight",2,Steady,32,Speed,8},{"Carbon",2,Speed,9,Group,5},
   {"Medic brace",2,Steady,12,Draw,7,Mercy},{"Exoframe",3,Steady,25,Load,10,Duel}
  },{
   {"Crimson",1,Group,11,Draw,3},{"Rangefinder",1,Group,7,Speed,3,Far},
   {"Mint",1,Draw,12,Group,3},{"Pulse",1,Cycle,7,Steady,5},
   {"Spotlight",2,Draw,12,Load,5,Close},{"Threat light",2,Group,11,Draw,8,Finish},
   {"Arc emitter",2,Group,10,Steady,8,Spark},{"Ring array",3,Draw,22,Speed,6,Summon}
  },{
   {"Open iron",1,Draw,16,Group,5},{"Reflex",1,Draw,10,Steady,3},
   {"Dot",1,Group,9,Load,3},{"Scout",1,Steady,14,Draw,6},
   {"Rangefinder",2,Group,15,Draw,7,Far},{"Night prism",2,Steady,11,Load,5,Finish},
   {"Marksman",2,Group,16,Speed,4,Head},{"Sniper",3,Group,28,Draw,16,Head}
  },{
   {"Light bolt",1,Cycle,9,Steady,7},{"Rigid block",1,Power,7,Cycle,6},
   {"Satin return",1,Load,12,Draw,6},{"Viper cam",2,Cycle,18,Power,7},
   {"Breaker",2,Power,14,Cycle,9},{"Balanced cam",2,Steady,16,Draw,5,Tempo},
   {"Permafrost",2,Cycle,7,Load,8,Frost},{"Tribunal",3,Power,15,Steady,16,Duel}
  },{
   {"Stable load",1,Group,11,Power,3},{"Heavy load",1,Power,7,Steady,8},
   {"Flechette",1,Group,8,Draw,4,Close},{"Frostglass",2,Group,8,Load,9,Frost},
   {"Ember",2,Power,6,Group,6,Scorch},{"Ion",2,Cycle,7,Steady,8,Spark},
   {"Split quartz",2,Power,9,Cycle,8,Shatter},{"Sable",3,Power,11,Size,13,Finish}
  },{
   {"Pinion",1,Load,11,Steady,5},{"Sled",1,Speed,6,Load,4},
   {"Relay",1,Draw,9,Load,7,Summon},{"Beacon",2,Size,15,Draw,7,Guard},
   {"Riptide",2,Cycle,10,Steady,6,Tempo},{"Confluence",2,Load,14,Power,4,Surge},
   {"Fencer",2,Power,9,Size,9,Cut},{"Crown cell",3,Power,12,Load,12,Shatter}
  },{
   {"Fine shoe",1,Draw,9,Steady,5},{"Long pull",1,Group,12,Cycle,5},
   {"Half cock",1,Steady,10,Load,7,Measured},{"First light",2,Draw,11,Size,9,FirstRound},
   {"Fan trigger",2,Cycle,13,Group,10},{"Overtravel",2,Power,7,Draw,10,Measured},
   {"Split sear",2,Cycle,10,Steady,8,FirstRound},{"Gavel",3,Group,16,Cycle,11,Overwatch}
  },{
   {"Field loop",1,Speed,5,Steady,5},{"Quick hook",1,Draw,12,Load,5},
   {"Paracord",1,Load,8,Group,5,AirTime},{"Drop catch",2,Steady,14,Draw,10,Grounded},
   {"Slip buckle",2,Speed,6,Size,8,RollShot},{"Float line",2,Group,15,Steady,7,AirTime},
   {"Half hitch",2,Load,12,Speed,4,Cut},{"Tandem",3,Speed,8,Load,8,Summon}
  },{
   {"Leaf stack",1,Steady,16,Draw,4},{"Soft return",1,Group,10,Cycle,4},
   {"Wave washer",1,Load,8,Size,6,Grounded},{"Long stroke",2,Steady,22,Speed,6},
   {"Belleville",2,Size,14,Load,9,Counterload},{"Skip coil",2,Cycle,11,Draw,8,RollShot},
   {"Damped twin",2,Steady,19,Group,8,SideSight},{"Safe harbor",3,Load,15,Cycle,6,Counterload}
  },{
   {"Compass",1,Group,9,Draw,4},{"Vane",1,Draw,10,Speed,3},
   {"Lead lamp",1,Steady,11,Group,7,Overwatch},{"Spur finder",2,Group,15,Load,9,Predator},
   {"Blue shift",2,Draw,14,Size,6,ArcBrake},{"Storm eye",2,Steady,15,Speed,6,Spark},
   {"High pass",2,Speed,6,Draw,10,Predator},{"Triangulator",3,Group,19,Cycle,9,Head}
  },{
   {"Low throw",1,Draw,13,Steady,5},{"Paddle",1,Load,11,Speed,3},
   {"Cant latch",1,Group,8,Draw,7,SideSight},{"Speed gate",2,Draw,16,Group,8,RollShot},
   {"Flip stop",2,Load,13,Size,7,FirstRound},{"Turn key",2,Steady,17,Cycle,5,Measured},
   {"Reed switch",2,Draw,15,Speed,4,ArcBrake},{"Signal lever",3,Load,14,Steady,12,Surge}
  }
 };
 constexpr int Price(int S,int I){return Valid(S,I)&&I>0&&S<Functional?Guide[S][I-1].Cost:0;}
 constexpr int Spend(FitCode V){
  int N=0;
  for(int S=0;S<Functional;++S)N+=Price(S,Read(V,S));
  return N;
 }
 constexpr int GradeBonus(const FPart& Part,int Grade){
  return (Part.Bonus*(100+8*(Grade<=1?0:Grade>=6?5:Grade-1))+50)/100;
 }
 struct FStats {
  int Points[Axes]{};
  unsigned Effects=0;
  constexpr void Add(const FPart& Part,int Grade){
   Points[Part.Gain]+=GradeBonus(Part,Grade);
   Points[Part.Lose]-=Part.Drawback;
   if(Part.Effect!=Plain)Effects|=1u<<Part.Effect;
  }
  constexpr float Raise(EAxis Axis,float Floor,float Ceiling)const{
   const float Scale=1.f+.01f*Points[Axis];return Scale<Floor?Floor:Scale>Ceiling?Ceiling:Scale;
  }
  constexpr float Damage()const{return Raise(Power,.64f,1.55f);}
  constexpr float CapacityScale()const{return Raise(Size,.55f,2.2f);}
  constexpr float Recovery()const{return 1.f/Raise(Load,.61f,1.76f);}
  constexpr float Interval()const{return 1.f/Raise(Cycle,.65f,1.52f);}
  constexpr float Spread()const{return 1.f/Raise(Group,.68f,2.3f);}
  constexpr float Aim()const{return Raise(Draw,.55f,1.8f);}
  constexpr float Recoil()const{return 1.f/Raise(Steady,.66f,2.05f);}
  constexpr float Movement()const{return Raise(Speed,.8f,1.19f);}
 };
 constexpr bool Has(unsigned Mask,EEvent Event){return (Mask&(1u<<int(Event)))!=0;}
 constexpr unsigned Noise(unsigned Seed,int N,int Shift){
  unsigned V=Seed^(unsigned(N)*0x75bcb759u)^(unsigned(Shift)*0x59d2f15du);
  V=(V^(V>>15))*0x94d049bbu;
  V=(V^(V>>13))*0x85ebca6bu;
  return V^(V>>16);
 }
 static_assert(Shape(0x8888888888888LL)&&!Shape(0x10000000000000LL)&&!Shape(0x90000000)&&!Shape(-1));
 static_assert(Spend(0x1111111111LL)==10&&Spend(0x880000000000LL)==0);
 static_assert(Capacity(1,0)==2&&Capacity(9,0)==10&&Capacity(3,8)==6);
 static_assert(Capacity(11,8)==10&&Capacity(12,0)==11&&Capacity(18,0)==Cap);
 static_assert(Set(Set(0x8888888888888LL,Sling,8),Sling,0)==0x8888888888888LL);
 static_assert(Key(Charm,1)==80&&TargetSlot(87)==Charm&&Key(TriggerGroup,1)==88);
}
