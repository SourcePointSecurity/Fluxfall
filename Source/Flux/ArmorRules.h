#pragma once

// This code is intentionally engine-independent. The same economy and combat
// state machine run in the game, the automation suite and the portable tests.
namespace UndertowPlate
{
 enum : int { Reef=0,Skiff,Lantern,Ballast,Tideslip,Foundry,Harrier,Accord,Cinder,Orbit,Count,Cap=10,Legacy=-2 };
 constexpr int Need[]={0,1,2,4,6,9,13,18,24,31,40};
 constexpr int Gate[]={0,1,1,3,12,30,65,150,300,450,600};
 constexpr int StyleRank=3;
 constexpr bool Valid(int Id){return Id>=0&&Id<Count;}
 constexpr int Clean(int Pieces){return Pieces<0?0:Pieces>Need[Cap]?Need[Cap]:Pieces;}
 constexpr int Rank(int Pieces,int Level)
 {
  int R=0;
  while(R<Cap&&Gate[R+1]<=Level&&Need[R+1]<=Pieces)++R;
  return R;
 }
 constexpr bool CanFit(int Id,int Style,int R)
 {
  return Id==-1?Style==0:Valid(Id)&&R>0&&R<=Cap&&Style>=0&&Style<=(R>=StyleRank?2:0);
 }
 constexpr int Price(int Pieces,int Level)
 {
  const int R=Rank(Pieces,Level);
  if(R==Cap||Gate[R+1]>Level||Pieces<0)return 0;
  return R==0?55:(Need[R+1]-Pieces)*(14+3*R);
 }
 struct FQuote
 {
  int Id=-1,Pieces=-1,Cost=0;
  bool Open() const {return Valid(Id)&&Cost>0;}
  bool Purchase(int Item,int Level,int& Value,int& Alloy) const
  {
   if(!Open()||Id!=Item||Value!=Pieces||Cost!=Price(Value,Level)||Alloy<Cost)return false;
   Alloy-=Cost;
   Value=Need[Rank(Value,Level)+1];
   return true;
  }
 };
 struct FFind
 {
  int Item=-1,Amount=0,Extra=0;
  bool Focused=false;
  int BonusItem=-1;
 };
 // An order is due on every third clear, counted independently of target.
 // Changing the target cannot bank extra rolls. Only one item is paid per
 // clear. A separate integer mixer never consumes the weapon RNG stream.
 inline FFind Choose(const int* Counts,int Seed,int Wave,int Target,int Phase)
 {
  if(!Counts||Wave<=0)return {};
  const int Size=Wave%5?1:2;
  auto Pack=[&](int Id,bool Directed)->FFind {
   const int Free=Need[Cap]-Clean(Counts[Id]);
   if(Free>=Size)return {Id,Size,0,Directed};
   // A double clear near cap can finish this suit and progress another.
   // Convert overflow only if the whole rack is complete.
   for(int K=1;K<Count;++K){
    const int Other=(Id+K)%Count;
    if(Clean(Counts[Other])<Need[Cap])return {Id,1,0,Directed,Other};
   }
   return {Id,1,8,Directed};
  };
  if(Phase==2&&Valid(Target)&&Clean(Counts[Target])<Need[Cap]){
   return Pack(Target,true);
  }
  unsigned V=unsigned(Seed)^unsigned(Wave)*0x9e3779b9u;
  V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;V^=V>>16;
  int Missing[Count]={},Open[Count]={};
  int A=0,B=0;
  for(int I=0;I<Count;++I){
   const int Value=Clean(Counts[I]);
   if(!Value)Missing[A++]=I;
   if(Value<Need[Cap])Open[B++]=I;
  }
  if(!B)return {-1,0,8*Size,false};
  const int Id=A?Missing[V%unsigned(A)]:Open[V%unsigned(B)];
  return Pack(Id,false);
 }

 enum class EEvent : unsigned char { Impact,Dash,Spell,Reload,Critical,Assist,Takedown };
 struct FStats
 {
  int Id=-1,Style=0,Grade=0;
  // Cut, Pace, Reserve, Edge and Spent are percentages.
  int Cut=0,Pace=0,Reserve=0,Edge=0,Spent=0;
  float Life=0,Delay=0,Brace=0,Walk=0;
  constexpr bool Equipped()const{return Valid(Id);}
 };
 constexpr FStats Build(int Id,int Style,int RankValue)
 {
  if(Id<0||!CanFit(Id,Style,RankValue))return {};
  const int R=RankValue;
  const bool A=Style==1,B=Style==2;
  FStats S;S.Id=Id;S.Style=Style;S.Grade=R;
  switch(Id){
   case Reef:
    S.Edge=A?5:B?18:10;S.Cut=46+2*R+(A?-12:B?12:0);S.Delay=A?5:7;
    break;
   case Skiff:
    S.Cut=20+R+(A?-10:B?15:0);S.Pace=15+R-(B?10:0);S.Life=A?3.5f:2;S.Delay=5;
    break;
   case Lantern:
    S.Reserve=9+R+(A?-5:B?7:0);S.Life=A?8:B?1.8f:4;S.Delay=7;
    break;
   case Ballast:
    S.Brace=A?.35f:B?1.25f:.7f;S.Walk=A?390:65;
    S.Cut=26+R+(A?-10:B?15:0);S.Life=3.5f;S.Delay=6;
    break;
   case Tideslip:
    S.Edge=A?55:40;S.Cut=25+R+(A?-9:B?15:0);S.Pace=A?28:B?0:20;S.Life=3;S.Delay=10;
    break;
   case Foundry:
    S.Spent=A?25:B?75:50;S.Edge=80;
    S.Reserve=12+R+(A?-6:B?9:0);S.Life=8;S.Delay=10;
    break;
   case Harrier:
    S.Reserve=9+R+(A?-4:B?6:0);S.Life=A?4.2f:B?1.45f:2.6f;S.Delay=A?5:B?8:6;
    break;
   case Accord:
    S.Cut=20+R+(A?-7:B?9:0);S.Pace=A?24:B?5:14;S.Life=A?3.4f:B?2:3;S.Delay=6;
    break;
   case Cinder:
    S.Cut=17+R+(A?11:B?-6:0);S.Pace=A?0:B?27:16;S.Life=A?2.4f:B?3.5f:3;S.Delay=7;
    break;
   case Orbit:
    S.Edge=A?35:B?0:20;S.Cut=28+R+(A?-10:B?15:0);S.Pace=A?10:B?24:17;
    S.Life=A?2:B?3.5f:2.7f;S.Delay=A?6:B?10:8;
    break;
   default:break;
  }
  return S;
 }

 struct FContact
 {
  EEvent Event;
  float HP,MaxHealth;
  float Incoming=0;
  bool Broken=false;
  int Loaded=0,Capacity=0;
 };
 struct FState
 {
  FStats Current;
  float Cool=0,Life=0,Reserve=0,Braced=0;
  float LastBlock=0,Flash=0;
  int Serial=0;
  static float Decay(float V,float Dt){return V>Dt?V-Dt:0;}
  void End(){Life=Reserve=0;Current={};}
  void Change(){End();Braced=Flash=LastBlock=0;} // deliberately retains Cool
  void Step(const FStats& S,float Dt,float Aim,float Speed,bool Ground,float MaxHealth)
  {
   if(Dt<=0)return;
   Cool=Decay(Cool,Dt);Life=Decay(Life,Dt);Flash=Decay(Flash,Dt);
   if(Current.Equipped()&&(Current.Id!=S.Id||Current.Style!=S.Style))Change();
   if(Life<=0)End();
   if(Current.Reserve&&Reserve>MaxHealth*.01f*Current.Reserve)
    Reserve=MaxHealth*.01f*Current.Reserve;
   if(S.Id==Ballast&&Aim>=.75f&&Ground&&Speed<=S.Walk){
    Braced=Braced+Dt>S.Brace?S.Brace:Braced+Dt;
   }else{
    Braced=0;
    if(Current.Id==Ballast)End();
   }
  }
  float Speed()const{return Life>0?1+.01f*Current.Pace:1.f;}
  bool ReadyFor(const FStats& S,const FContact& C)const
  {
   if(!S.Equipped()||C.HP<=0||C.MaxHealth<=0||Cool>0)return false;
   switch(S.Id){
    case Reef:return C.Event==EEvent::Impact&&C.Incoming*100>=C.MaxHealth*S.Edge;
    case Skiff:return C.Event==EEvent::Dash;
    case Lantern:return C.Event==EEvent::Spell;
    case Ballast:return C.Event==EEvent::Impact&&C.Incoming>0&&Braced>=S.Brace;
    case Tideslip:return C.Event==EEvent::Impact&&(C.Broken||
      (C.Incoming>0&&(C.HP-C.Incoming)*100<=C.MaxHealth*S.Edge));
    case Foundry:return C.Event==EEvent::Reload&&C.HP*100<C.MaxHealth*S.Edge&&
      C.Capacity>0&&C.Loaded>0&&C.Loaded<=C.Capacity&&C.Loaded*100LL>=1LL*C.Capacity*S.Spent;
    case Harrier:return C.Event==EEvent::Critical;
    case Accord:return C.Event==EEvent::Assist;
    case Cinder:return C.Event==EEvent::Takedown;
    case Orbit:return C.Event==EEvent::Impact&&C.Incoming>0&&C.Capacity>0&&C.Loaded>=0&&
       100LL*C.Loaded<=1LL*C.Capacity*S.Edge;
    default:return false;
   }
  }
  // Returns damage prevented after the existing shield has taken its share.
  float React(const FStats& S,const FContact& C)
  {
   if(!S.Equipped()||C.HP<=0||C.MaxHealth<=0)return 0;
   if(Current.Equipped()&&(S.Id!=Current.Id||S.Style!=Current.Style))Change();
   const bool Start=ReadyFor(S,C);
   if(Start){
    Current=S;Cool=S.Delay;Life=S.Life;Reserve=C.MaxHealth*.01f*S.Reserve;
    Serial=Serial>=1000000000?1:Serial+1;LastBlock=0;Flash=.46f;
   }
   if(C.Event!=EEvent::Impact||C.Incoming<=0||(!Start&&Life<=0))return 0;
   const float CapValue=C.MaxHealth*.01f*Current.Reserve;
   if(Reserve>CapValue)Reserve=CapValue;
   const float Block=Current.Reserve?(C.Incoming<Reserve?C.Incoming:Reserve):C.Incoming*.01f*Current.Cut;
   Reserve=Decay(Reserve,Block);
   if(Current.Id==Reef||(Current.Reserve&&Reserve<=0))End();
   if(Block>0){LastBlock=Block;Flash=.46f;}
   return Block;
  }
 };
}
