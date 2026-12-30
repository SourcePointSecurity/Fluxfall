#pragma once
// The three marks are independent of weapon rarity, hero or purchased spell
// ranks. A missing or malformed school is inert. Old profiles start unequipped.
namespace GuardianHeart
{
 constexpr int Beasts=3,Full=36,Step[]={1,8,19,36};
 constexpr bool Valid(int Id){return Id>=0&&Id<Beasts;}
 constexpr const char* Names[]={"Crown of Glass","Ash Bell","Storm Needle"};
 constexpr const char* Token[]={"hart","crab","drake"};
 constexpr const char* Ability[]={"Prism fan","Mist garden","Kiln line","Ash guard","Chain squall","Wake step"};
 constexpr const char* Effect[]={
  "Fire a fan of cold rays at up to three foes in front.",
  "Chill foes around you and regain mana per hit.",
  "Drive two firebursts down your line of aim.",
  "Catch an ordinary bolt and strike back with fire.",
  "Chain lightning through three visible targets.",
  "Dash within five seconds to split two storm bolts."};
 constexpr const char* Control[]={
  "Aim at targets within 19 m. Cover blocks each ray.",
  "Hit up to five enemies in a 9 m circle.",
  "The blasts land 6 and 12 m ahead. Each foe is hit once.",
  "Intercept for 3 s. Boss attacks still pass through.",
  "The first jump reaches 16 m. Later jumps reach 8 m.",
  "Use your usual dash. The bolts reach 14 m."};
 constexpr const char* Upgrade[]={
  "Split into five rays","Ripple extends to 13 m","Add an 18 m blast",
  "Catch up to three bolts","Chain to two more enemies","Split into four bolts"};
 constexpr const char* Crown[]={
  "Each hit returns 2 mana","Gain a ward per victim","Ignite foes for 3 seconds",
  "Each catch cools Nova","Last jump restores 6 mana","Cut the dash cooldown in half"};
 constexpr int Level(int Marks){
  return Marks<1||Marks>Full?0:Marks<8?1:Marks<19?2:Marks<36?3:4;
 }
 constexpr int Next(int Marks){return Level(Marks)<4?Step[Level(Marks)]:0;}
 constexpr int Earn(int Breaks,bool Clean){
  return 2+(Breaks<0?0:Breaks>3?3:Breaks)+int(Clean);
 }
 constexpr int Marks(int Bits,int Id){
  if(!Valid(Id)||Bits<0||Bits>=1<<18)return 0;
  const int X=(Bits>>(Id*6))&63;
  return X<=Full?X:0;
 }
 constexpr int Accrue(int Bits,int Id,int Breaks,bool Clean){
  int Out=0;
  for(int I=0;I<Beasts;++I){
   const int Value=Marks(Bits,I)+(I==Id?Earn(Breaks,Clean):0);
   Out|=(Value>Full?Full:Value)<<(I*6);
  }
  return Out;
 }
 constexpr bool Allowed(int Bits,int Code){
  return !Code||(Code>0&&Code<=6&&Level(Marks(Bits,(Code-1)/2))>=1+(Code-1)%2);
 }
 constexpr int Form(int Id,bool Mend){return Valid(Id)?1+2*Id+int(Mend):0;}
 constexpr int Beast(int Code){return Code>0&&Code<=6?(Code-1)/2:-1;}
 constexpr bool Healing(int Code){return Code>0&&Code<=6&&!(Code&1);}
 constexpr bool Enhanced(int Tier){return Tier>=3;}
 constexpr int Limit(int Code,int Tier){
  return Code==1?(Enhanced(Tier)?5:3):Code==2?5:Code==3?(Enhanced(Tier)?9:6):
    Code==4?(Enhanced(Tier)?3:1):Code==5?(Enhanced(Tier)?5:3):Code==6?(Enhanced(Tier)?4:2):0;
 }
 constexpr float Pulse(int Code,int Rank,int Level){
  return !(Code>0&&Code<=6&&Rank>=1&&Rank<=4&&Level>0)?0.f:
    (65.f+3.1f*Level)*(Code==1?.84f:Code==2?.44f:Code==3?1.03f:Code==4?1.16f:Code==5?.74f:1.05f);
 }
 static_assert(Allowed(0,0)&&!Allowed(0,1)&&!Allowed(0,7)&&Beast(Form(2,true))==2);
 static_assert(Earn(3,true)==6&&Earn(-1,false)==2&&Level(Full)==4&&Next(0)==1);
}
