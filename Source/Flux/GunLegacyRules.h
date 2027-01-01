#pragma once
#include "ArsenalBook.h"

// The ledger contains one byte per permanent gun ID. No XP is copied,
// rerolled, transferred, spent or stored in the ledger. An absent entry
// means the exact same weapon as before this feature.
namespace GunLegacy
{
 enum class EPath:unsigned char { Plain,Switchback,Faultline,Rainmaker };
 enum class EStyle:unsigned char { Volley,Sidearm,Scatter,Precision,Siege,Channel };
 enum class EEvent:unsigned char { None,Prime,Release };
 constexpr int Paths=3,Styles=6,Schools=8;
 constexpr int Gates[]={8,20,30,45,60,80};
 constexpr int FirstMK=Gates[0],ChoiceMK=Gates[1],TwinMK=Gates[3],TopMK=Gates[5];
 constexpr int GatesTotal=int(sizeof(Gates)/sizeof(*Gates));
 constexpr int Alternate=4,Signature=8,MaxWord=15;
 constexpr int MaxTargets=3;
 constexpr int FloorXP(int MK){return MK>1&&MK<=TopMK?10*(MK-1)*(MK+6):0;}
 constexpr int Unlocked(int MK){
  int Result=0;for(int T:Gates)if(MK>=T)++Result;
  return Result;
 }
 constexpr int Next(int MK){return Unlocked(MK)<GatesTotal?Gates[Unlocked(MK)]:0;}
 constexpr int Attained(int Prior,int Now){
  int Out=0;for(int MK:Gates)if(Prior<MK&&MK<=Now)Out=MK;
  return Out;
 }
 constexpr bool School(int Id){return Id>=0&&Id<Schools;}
 constexpr bool Valid(int Word){return Word==0||(Word>0&&Word<=MaxWord&&(Word&3));}
 constexpr EPath Route(int Word){return Valid(Word)?EPath(Word&3):EPath::Plain;}
 constexpr int Make(EPath Path,bool Alt=false,bool Final=false){
  const int Id=int(Path);
  return Id>0&&Id<=Paths?Id+(Alt?Alternate:0)+(Final?Signature:0):0;
 }
 constexpr int Need(int Word){return !Valid(Word)?-1:!Word?0:Word&Signature?TwinMK:Word&Alternate?ChoiceMK:FirstMK;}
 constexpr int Clean(int Word,int MK){
  if(!Valid(Word)||MK<FirstMK)return 0;
  return Word&(3+(MK>=ChoiceMK?Alternate:0)+(MK>=TwinMK?Signature:0));
 }
 constexpr bool Allowed(int Word,int MK){return Clean(Word,MK)==Word;}
 constexpr int Row(int Code){return int(Route(Code))-1;}
 constexpr int Branch(int Code){return Valid(Code)&&Code?(Code>>2):-1;}
 constexpr int Sound(int Code){return Row(Code)<0?-1:1540+Row(Code)*4+Branch(Code);}
 constexpr int Generation(int Word,int MK){return Valid(Word)&&Word?Unlocked(MK):0;}
 constexpr float Clip(float N,float Low,float High){return N>=Low?(N<=High?N:High):Low;}
 constexpr int Min(int A,int B){return A<B?A:B;}
 constexpr int Max(int A,int B){return A>B?A:B;}
 // No gun ID arithmetic here. New catalog rows and all variants of a real
 // model share its rhythm. The full 168-model catalog has explicit families.
 constexpr EStyle Style(int Model){
  if(Arsenal::Handles(Model))return EStyle(Arsenal::Design(Model).Legacy);
  switch(Model){
   case 1:case 7:case 30:case 35:case 52:case 54:case 58:case 62:
    return EStyle::Sidearm;
   case 2:case 8:case 14:case 19:case 27:case 32:case 40:case 44:case 48:case 56:case 60:case 64:case 66:
    return EStyle::Scatter;
   case 5:case 9:case 13:case 20:case 25:case 26:case 28:case 43:case 47:case 50:case 55:
    return EStyle::Precision;
   case 16:case 23:case 29:case 34:case 36:case 37:case 41:case 46:case 59:case 63:
    return EStyle::Siege;
   case 12:case 17:case 18:case 24:case 38:case 39:case 42:case 49:case 51:
    return EStyle::Channel;
   case 0:case 3:case 4:case 6:case 10:case 11:case 15:case 21:case 22:case 31:case 33:
   case 45:case 53:case 57:case 61:case 65:
   default:return EStyle::Volley;
  }
 }
 struct FRhythm {
  const char* Label;
  float Lift;     // additional seconds for longer cycles
  float Wait;     // extra delay before the second fault shot
  int Travel;     // movement to complete the handling challenge
  int TopUp;      // percent of the magazine
  float Recoil;   // percentage points over standard handling
 };
 inline constexpr FRhythm Rhythms[]={
  {"Volley",.10f,.095f,210,16,2},
  {"Sidearm",.00f,.055f,180,23,0},
  {"Scatter",.32f,.085f,155,21,1},
  {"Precision",.44f,.155f,165,17,4},
  {"Ordnance",.58f,.125f,150,15,1},
  {"Channel",.18f,.070f,200,18,3}
 };
 static_assert(int(sizeof(Rhythms)/sizeof(*Rhythms))==Styles);
 constexpr const FRhythm& TimeTable(int Model){return Rhythms[int(Style(Model))];}
 constexpr int Tax(int Code){
  return Route(Code)==EPath::Switchback?3:Route(Code)==EPath::Faultline?4:Route(Code)==EPath::Rainmaker?5:0;
 }
 constexpr float Direct(int Code){return float(100-Tax(Code))*.01f;}
 struct FOption {const char* Name;const char* Detail;};
 struct FCard {
  const char* Name;
  const char* Role;
  const char* Short;
  unsigned RGB;
  FOption Start[2],Finish[2];
 };
 inline constexpr FCard Cards[]={
  {"Switchback","HANDLING","Hit from two stances",0x54e5ce,
   {{"Sight flip","Hit from the hip, then through your sight. Either order works."},
    {"Side run","Land a hit, move the required distance, then land another hit."}},
   {{"Quick lever","Brace the gun and shorten the next reload while braced."},
    {"Loose rounds","Brace for a shorter time and feed rounds straight into the magazine."}}},
  {"Faultline","DAMAGE","Time a second shot",0xffad5c,
   {{"Double tap","When the mark closes, hit the same enemy again. Early shots can still deal damage."},
    {"Offset","When the mark closes, hit another enemy 2 to 18 m from the first."}},
   {{"Split core","A delayed impact follows the marked target. Hits one foe hard."},
    {"Wide break","The impact bursts across a 5.5 m area. Up to three enemies share the blast."}}},
  {"Rainmaker","MAGIC","Link a spell and a shot",0xc8a5ff,
   {{"Spell first","Cast either equipped spell, then land a weapon hit. Recasts cannot start a link."},
    {"Gun first","Land a hit, then cast either equipped spell while the mark holds."}},
   {{"Wellspring","Apply the school's effect to one enemy and recover mana."},
    {"Weather front","Apply it to up to three enemies within 5.5 m. Shorten the spell's recovery."}}}
 };
 inline constexpr const char* Lessons[]={
  "Choose a path","Alternate opener","Longer window","Second finish","Stronger finish","Final beat and faster recovery"
 };
 static_assert(sizeof(Cards)/sizeof(*Cards)==Paths&&sizeof(Lessons)/sizeof(*Lessons)==GatesTotal);
 constexpr const FCard& Card(int Code){return Cards[Row(Code)>=0?Row(Code):0];}
 constexpr const char* Name(int Code){return Row(Code)>=0?Card(Code).Name:"Original";}
 constexpr const char* Action(int Code){return Code&&Valid(Code)?Card(Code).Start[(Code&Alternate)!=0].Name:"No opener";}
 constexpr const char* Finish(int Code){return Code&&Valid(Code)?Card(Code).Finish[(Code&Signature)!=0].Name:"No finish";}
 struct FSchool {
  const char* Label;
  unsigned RGB;
  float Stun,Arc,Chill,Burn,Force;
 };
 // Secondary school flavors share status rules with classes. Bosses,
 // airborne targets and practice plates keep the normal movement guards.
 inline constexpr FSchool Magic[]={
  {"Charge",0x78d9ff,.12f,2.55f,0,0,0},
  {"Ignite",0xff864a,0,0,0,2.10f,0},
  {"Chill",0xa4ebff,0,0,2.75f,0,0},
  {"Pounce",0x74e798,.32f,0,0,0,-1.20f},
  {"Push",0x67dacd,.16f,0,0,0,1.75f},
  {"Eclipse",0xb78aff,0,1.60f,1.45f,0,0},
  {"Entangle",0xb8e469,.52f,0,.85f,0,0},
  {"Flare",0xffcd65,0,.90f,0,1.25f,0}
 };
 static_assert(sizeof(Magic)/sizeof(*Magic)==Schools);
 constexpr const FSchool& Element(int Id){return Magic[School(Id)?Id:0];}
 struct FKit {
  int Code=0,MK=0,Model=-1,Capacity=0;
  float Period=0; // actual interval after attachments and talents
  constexpr bool Ready()const{
   return Code!=0&&Allowed(Code,MK)&&Model>=0&&Capacity>0&&Period>0&&Period<600;
  }
  constexpr EPath Path()const{return Route(Code);}
  constexpr bool Alt()const{return (Code&Alternate)!=0;}
  constexpr bool Final()const{return (Code&Signature)!=0;}
  constexpr bool Veteran()const{return MK>=Gates[4];}
  constexpr const FRhythm& Beat()const{return TimeTable(Model);}
  constexpr float Cadence()const{return Clip(Period,.045f,1.25f);}
  constexpr float Delay()const{
   return Path()==EPath::Faultline?.13f+Beat().Wait+.79f*Cadence():0;
  }
  constexpr float Window()const{
   const float Base=Path()==EPath::Switchback?3.3f:Path()==EPath::Faultline?2.15f:4.25f;
   return Base+Beat().Lift+Cadence()*.5f+(MK>=Gates[2]?.75f:0.f);
  }
  constexpr float Recovery()const{
   const float Base=Path()==EPath::Switchback?7.2f:Path()==EPath::Faultline?5.6f:7.5f;
   return Base-(MK>=TopMK?.95f:0.f);
  }
  constexpr float FocusTime()const{return Final()?2.5f:4.f;}
  constexpr float FinishDelay()const{
   return Path()==EPath::Switchback?0.f:Path()==EPath::Faultline?(Final()?.26f:.18f):.15f;
  }
  constexpr float KickCut()const{return (Final()?14.f:25.f)+Beat().Recoil+(Veteran()?7.f:0.f);}
  constexpr float LoadCut()const{return Final()?0.f:Veteran()?35.f:28.f;}
  constexpr int Rounds()const{
   const int Rate=Beat().TopUp+(Veteran()?6:0);
   return Min(Veteran()?10:8,Max(1,(Min(Max(0,Capacity),10000)*Rate+99)/100));
  }
  constexpr int Targets()const{return Final()?MaxTargets:1;}
  constexpr float Radius()const{return Final()?550.f:0.f;}
  constexpr float Payload()const{return Final()?(Veteran()?.19f:.16f):(Veteran()?.48f:.40f);}
  constexpr float Damage(float DPS,float EnemyMax,bool Major)const{
   if(!Ready()||Path()!=EPath::Faultline||!(DPS>0&&DPS<3.e38f&&EnemyMax>0&&EnemyMax<3.e38f))return 0;
   const float Cap=EnemyMax*(Major?(Final()?.0024f:.004f):(Final()?.12f:.20f));
   return Clip(DPS*Payload(),0.f,Cap);
  }
  constexpr float Mana()const{return Final()?0.f:Veteran()?10.f:7.f;}
  constexpr float Cool()const{return Final()?(Veteran()?1.15f:.75f):0.f;}
 };
 struct FContact {
  unsigned Serial=0;
  bool Sight=false,Alive=false,Same=false;
  double Moved2=0,Span2=0;
 };
 // Pure contact state machine. Releases are ordered when the projectile
 // leaves the weapon. A bolt already in flight can neither finish nor open
 // a later pair. An early pellet never advances the timing gate.
 struct FClock {
  FKit Kit;
  unsigned Fence=0;
  double Left=0,Wait=0,Rest=0,Braced=0;
  int ElementId=-1;
  bool Sight=false,ReloadPaid=false;
  constexpr bool Armed()const{return Left>0&&Kit.Ready();}
  constexpr bool Open()const{return Armed()&&Wait<=0;}
  constexpr bool Charge()const{return Rest<=0&&Kit.Ready();}
  constexpr void Drop(){
   Left=Wait=0;Sight=false;ElementId=-1;
  }
  constexpr void Bind(FKit New,unsigned Issued,bool Fresh){
   Drop();Kit=New;Fence=Issued;Braced=0;ReloadPaid=false;
   if(Fresh)Rest=0;
  }
  static constexpr double Reduce(double A,double Dt){return A<=Dt+1.e-6?0.:A-Dt;}
  constexpr void Age(double Dt,unsigned Issued){
   if(!(Dt>0&&Dt<1.e7))return;
   if(Rest>0){
    Rest=Reduce(Rest,Dt);
    if(!Rest)Fence=Issued;
   }
   Braced=Reduce(Braced,Dt);
   if(!Armed())return;
   Wait=Reduce(Wait,Dt);Left=Reduce(Left,Dt);
   if(!Left){Drop();Fence=Issued;}
  }
  constexpr void LoseActor(unsigned Issued){
   if(Armed()&&Kit.Path()==EPath::Faultline&&!Kit.Alt()){Drop();Fence=Issued;}
  }
  constexpr EEvent Begin(unsigned Issued,int SchoolId,bool Scoped){
   if(!Charge()||Armed())return EEvent::None;
   Fence=Issued;Left=Kit.Window();Wait=Kit.Delay();Sight=Scoped;ElementId=SchoolId;
   return EEvent::Prime;
  }
  constexpr EEvent Pay(unsigned Issued){
   if(!Open()||!Charge())return EEvent::None;
   if(Kit.Path()==EPath::Rainmaker&&!School(ElementId))return EEvent::None;
   Rest=Kit.Recovery();Left=Wait=0;Fence=Issued;
   Braced=Kit.Path()==EPath::Switchback?Kit.FocusTime():0.;ReloadPaid=false;
   return EEvent::Release;
  }
  constexpr EEvent Spell(int Id,unsigned Issued){
   if(!School(Id)||!Charge()||Kit.Path()!=EPath::Rainmaker)return EEvent::None;
   if(!Kit.Alt())return Begin(Issued,Id,false);
   if(!Open())return EEvent::None;
   ElementId=Id;return Pay(Issued);
  }
  constexpr EEvent Hit(FContact H,unsigned Issued){
   if(!Charge()||!H.Serial||H.Serial<=Fence||H.Serial>Issued)return EEvent::None;
   if(Kit.Path()==EPath::Rainmaker){
    if(Kit.Alt())return Begin(Issued,-1,H.Sight);
    return Pay(Issued);
   }
   if(!Armed()){
    if(!H.Alive&&Kit.Path()==EPath::Faultline&&!Kit.Alt())return EEvent::None;
    return Begin(Issued,-1,H.Sight);
   }
   if(!Open())return EEvent::None;
   if(Kit.Path()==EPath::Switchback){
    const double D=Kit.Beat().Travel;
    if(Kit.Alt()?!(H.Moved2>=D*D&&H.Moved2<1.e12):H.Sight==Sight)return EEvent::None;
   }else if(Kit.Path()==EPath::Faultline){
    if(Kit.Alt()?(H.Same||!(H.Span2>=40000.&&H.Span2<=3240000.)):!H.Same)return EEvent::None;
   }else return EEvent::None;
   return Pay(Issued);
  }
  constexpr float Recoil()const{
   return Braced>0&&Kit.Ready()&&Kit.Path()==EPath::Switchback?1.f-.01f*Kit.KickCut():1.f;
  }
  constexpr float Reload(){
   if(ReloadPaid||!Braced||!Kit.Ready()||Kit.Path()!=EPath::Switchback||Kit.Final())return 1.f;
   ReloadPaid=true;return 1.f-.01f*Kit.LoadCut();
  }
 };
 static_assert(Next(7)==8&&Next(8)==20&&Next(45)==60&&Next(60)==80&&Next(80)==0);
 static_assert(FloorXP(8)==980&&FloorXP(20)==4940&&FloorXP(45)==22440&&FloorXP(80)==67940);
 static_assert(!Valid(-1)&&Valid(0)&&!Valid(4)&&!Valid(8)&&!Valid(12)&&!Valid(16));
 static_assert(Clean(15,19)==3&&Clean(15,20)==7&&Clean(15,45)==15);
}
