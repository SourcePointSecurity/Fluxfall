#pragma once
#include "EdgeLaw.h"
#include "ArsenalBook.h"

// The armory uses the same catalogue indices as the range director. One reel
// teaches the base action shared by all trims of a firearm or blade family.
namespace GearRehearsal
{
 constexpr int Models=168,Count=Models+EdgeLaw::Families;
 constexpr int Frames=72,Rate=18;
 constexpr float Lead=.22f,Length=float(Frames)/Rate,Period=Length+Lead+.24f;
 constexpr bool Valid(int N){return N>=0&&N<Count;}
 constexpr bool Edge(int N){return N>=Models&&N<Count;}
 constexpr bool ValidRange(int First,int Take){return Valid(First)&&Take>0&&Take<=Count-First;}
 constexpr int Family(int N){return !Valid(N)?-1:Edge(N)?N-Models:N;}
 constexpr int Example(int N){
  constexpr int Style[]={9,6,11,5,8,10,7,11,10,8,7,11,
                         11,8,9,6,10,11,10,8,11,9,8,11,
                         10,9,11,8,10,11};
  static_assert(sizeof(Style)/sizeof(Style[0])==EdgeLaw::Families);
  return Edge(N)?Family(N)*EdgeLaw::Variants+Style[Family(N)]:-1;
 }
 template<class T> constexpr int Gun(int Model,int Limit,T Lookup){
  if(!Valid(Model)||Edge(Model))return -1;
  for(int I=0;I<Limit;++I)if(Lookup(I)==Model)return I;
  return -1;
 }
 // Separate melee silhouettes, tight pellet spreads, staggered firing lanes
 // and three targets almost on one axis for piercing fire and aimed lances.
 constexpr bool Line(int N){return (Arsenal::Handles(N)&&Arsenal::Design(N).Gift==Arsenal::EGift::Pierce)||N==26||N==55||N==59||N==63||N==66;}
 constexpr bool Wide(int N){return (Arsenal::Handles(N)&&Arsenal::Design(N).Rays>1)||N==2||N==8||N==14||N==19||N==27||N==32||N==44||N==48||N==56||N==60||N==64;}
 constexpr bool Far(int N){return (Arsenal::Handles(N)&&Arsenal::Design(N).Port==55)||N==5||N==9||N==13||N==20||N==28||N==43||N==47||N==50;}
 struct FMark {float X,Y;};
 constexpr FMark Mark(int N,int Slot){
  const float Sign=Slot==1?-1.f:Slot==2?1.f:0.f;
  if(Edge(N)){
   const int Kind=Family(N);
   if(EdgeLaw::Mechanical(Kind)){
    // Place a high-reach target outside the two-metre auger threshold,
    // and keep the claw and vise inside their short striking envelope.
    const bool Long=Kind==EdgeLaw::Trident||Kind==EdgeLaw::Auger||Kind==EdgeLaw::Foil||Kind==EdgeLaw::Gaff;
    const bool Short=Kind==EdgeLaw::Claw||Kind==EdgeLaw::Tonfa||Kind==EdgeLaw::Vise||Kind==EdgeLaw::Rotor||Kind==EdgeLaw::Shunt;
    const float Ahead=Kind==EdgeLaw::Gaff?308.f:Long?262.f:Short?148.f:203.f;
    return {Ahead-(Slot?12.f:0.f),Sign*(Long?102.f:Short?95.f:121.f)};
   }
   const float Front=Kind==EdgeLaw::Fist?157.f:Kind==EdgeLaw::Spear?279.f:193.f;
   return {Front+(Slot?Kind==EdgeLaw::Spear?17.f:-9.f:0.f),Sign*(Kind==EdgeLaw::Spear?107.f:123.f)};
  }
  if(Line(N))return {663.f+174.f*Slot,Sign*9.f};
  const float Front=Far(N)?1020.f:Wide(N)?436.f:N==46?874.f:N==49?565.f:718.f;
  const float Offset=Wide(N)?167.f:Far(N)?253.f:194.f;
  return {Front+(Slot==1?51.f:Slot==2?-44.f:0.f),Sign*Offset};
 }
 constexpr bool During(float T,float Begin,float End){return T>=Begin&&T<End;}
 constexpr bool Track(int N){return (Arsenal::Handles(N)&&Arsenal::Design(N).Pump==Arsenal::EPump::Change)||N==0||N==1||N==3||N==4||N==6||N==7||N==10||N==11||N==12||N==16||N==18||N==21||N==22||N==29||N==31||N==45||N==53||N==54||N==61||N==62||N==65;}
 constexpr int Target(int N,float T){
  if(Edge(N)){
   const int Kind=Family(N);
   if(Kind==EdgeLaw::Spear||Kind==EdgeLaw::Hammer||Kind==EdgeLaw::Greatsword||
      Kind==EdgeLaw::Auger||Kind==EdgeLaw::Trident||Kind==EdgeLaw::Foil||Kind==EdgeLaw::Flail||
      Kind==EdgeLaw::Shunt||Kind==EdgeLaw::Gaff)return 0;
   return During(T,1.44f,2.17f)?1:During(T,2.23f,2.84f)?2:0;
  }
  if(!Track(N))return 0;
  if(N==45)return During(T,1.16f,2.16f)?1:T>=2.16f?2:0;
  return During(T,1.16f,2.78f)?(N%2?1:2):0;
 }
 constexpr float Side(int N){
  if(Edge(N))return .042f;
  if(Arsenal::Handles(N)){
   const auto K=Arsenal::Design(N).Pump;
   return K==Arsenal::EPump::Run||K==Arsenal::EPump::Reverse?.78f:0.f;
  }
  if(Line(N)||N==36)return 0.f;
  return N==53?.83f:N==4||N==11||N==15?.39f:Wide(N)?.11f:.18f;
 }
 constexpr bool Sight(int N,float T){
  if(Edge(N))return false;
  if(Arsenal::Handles(N)){
   const auto K=Arsenal::Design(N).Pump;
   if(K==Arsenal::EPump::Focus||K==Arsenal::EPump::Brace)return During(T,.23f,3.33f);
   if(K==Arsenal::EPump::Rise)return During(T,1.23f,2.52f);
   if(K==Arsenal::EPump::Fade)return During(T,.21f,1.19f);
   if(K==Arsenal::EPump::Crit)return During(T,.18f,2.89f);
   if(K==Arsenal::EPump::Land)return During(T,1.46f,3.28f);
   if(K==Arsenal::EPump::Thaw)return During(T,.12f,.98f)||During(T,1.66f,2.51f);
   if(K==Arsenal::EPump::Reef)return During(T,.13f,3.21f);
  }
  if(N==31||N==43||N==47||N==59)return During(T,.29f,2.87f);
  if(N==53||N==45||N==49)return false;
  return During(T,1.18f,2.81f);
 }
 // Real trigger pulls. Charged shots require a release, the launcher needs a
 // fresh press, and the pressurized pump stores a bonus during its return.
 constexpr bool Pull(int N,float T,float Step){
  if(Edge(N)||T<.39f||T>=3.34f)return false;
  if(Arsenal::Handles(N)){
   const auto& D=Arsenal::Design(N);
   using K=Arsenal::EPump;
   switch(D.Pump){
   case K::Beat:{
    const float Beat=.01f*D.Cost;
    const float At=T-.41f;
    return At>=0&&At-Beat*int(At/Beat)<(Step<.087f?.069f:.099f);
   }
   case K::Rest:case K::Focus:case K::Brace:
    return During(T,.99f,1.18f)||During(T,2.11f,2.36f)||During(T,3.11f,3.31f);
   case K::Rise:case K::Fade:
    return During(T,.45f,.81f)||During(T,1.62f,1.98f)||During(T,2.98f,3.28f);
   case K::Change:case K::Repeat:
    return During(T,.43f,.85f)||During(T,1.61f,2.17f)||During(T,3.09f,3.33f);
   case K::Vent:
    return During(T,.39f,.41f+Step*(D.Cost+.43f))||During(T,.81f+Step*(D.Cost+.43f),3.25f);
   case K::Low:case K::Burst:case K::Hit:
    return During(T,.39f,3.33f);
   case K::Land:
    return During(T,1.36f,1.62f)||During(T,1.97f,2.32f)||During(T,2.92f,3.27f);
   case K::Run:case K::Forward:case K::Back:
    return During(T,.92f,1.36f)||During(T,1.65f,2.04f)||During(T,2.44f,3.31f);
   case K::Reverse:
    return During(T,.91f,1.37f)||During(T,2.24f,3.06f);
   case K::Hitch:case K::Haul:case K::Tack:case K::Reef:case K::Thaw:
   case K::Scull:case K::Crack:
    return During(T,1.32f,1.65f)||During(T,2.89f,3.19f);
   case K::Glide:
    return During(T,.89f,1.09f)||During(T,2.34f,2.55f);
   default:return During(T,.41f,1.14f)||During(T,1.73f,2.4f)||During(T,2.92f,3.27f);
   }
  }
  switch(N){
   case 1:case 7:case 35:case 36:
    return During(T,.39f,.58f)||During(T,.79f,1.01f)||During(T,1.58f,1.79f)||During(T,2.01f,2.23f)||During(T,2.98f,3.19f);
   case 24:case 38:case 39:case 45:case 51:case 57:
    return During(T,.4f,1.78f)||During(T,1.97f,2.98f);
   case 28:
    return During(T,.4f,1.11f)||During(T,1.68f,2.39f);
   case 30:
    return Step>0&&int((T-.39f)/Step*2.f)%2==0;
   case 31:case 47:case 59:
    return During(T,1.08f,2.77f);
   case 34:case 46:
    return During(T,.39f,.68f)||During(T,1.69f,1.98f)||During(T,2.76f,3.05f);
   case 37:case 40:
    return During(T,.4f,1.f)||During(T,1.87f,2.47f);
   case 42:
    return During(T,.41f,.41f+Step*5.72f)||During(T,.67f+Step*5.72f,2.76f);
   case 48:
    return During(T,.4f,.58f)||During(T,.72f,1.16f)||During(T,1.68f,1.99f)||During(T,2.11f,2.62f);
   case 49:
    return During(T,.4f,.4f+Step*8.75f)||During(T,.79f+Step*8.75f,2.93f);
   case 53:
    return During(T,.91f,1.69f)||During(T,2.28f,3.12f);
   case 61:
    return During(T,.41f,1.01f)||During(T,1.53f,2.69f)||During(T,2.96f,3.32f);
   case 62:
    return During(T,.45f,.65f)||During(T,1.43f,1.73f)||During(T,2.21f,2.47f)||During(T,2.98f,3.25f);
   case 63:
    return During(T,.93f,1.1f)||During(T,1.95f,2.14f)||During(T,3.03f,3.29f);
   case 64:case 66:
    return During(T,.44f,.76f)||During(T,1.56f,1.87f)||During(T,2.26f,2.59f)||During(T,3.08f,3.29f);
   case 65:
    return During(T,.42f,1.35f)||During(T,1.66f,2.73f)||During(T,2.99f,3.29f);
   default:
    return During(T,.4f,1.05f)||During(T,1.59f,2.61f)||During(T,2.99f,3.25f);
  }
 }
 static_assert(Models==Arsenal::ModelCount&&Count==198&&Example(Models+29)==359&&Example(Models+23)==287&&Example(Models)==9&&Example(Models+7)==95&&Example(Models+11)==143);
}
