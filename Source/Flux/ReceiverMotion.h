#pragma once
#include <cmath>
#include <cstdint>

// Render-only, receiver-local motion. Units match the presentation rig.
// The gameplay camera, aim ray, shot decisions and clocks never read this.
namespace ReceiverMotion
{
 enum class EStroke : uint8_t {
  Carrier,Slide,Pump,Belt,Bolt,Wheel,Field,Rotor,Pressure,Cord,Twin,Petal,Tube
 };
 struct FResponse {
  EStroke Stroke;
  // Recovery (ms), stock push (mm), rise and wrist roll (tenths of
  // degrees), inward cant on reload (degrees), magazine arc (mm),
  // and lateral velocity scale for ejection (%).
  int Return,Push,Rise,Twist,Cant,Arc,Throw;
 };
 namespace Library
 {
  using S=EStroke;
  inline constexpr FResponse Beds[]={
    {S::Carrier,177,  0,  0,  9,  4, 17,100}, //  0 Kestrel. Keep its calibrated first-frame stock pull.
    {S::Slide,  143, -8, 14,-22, -7, 10,104}, //  1 Courier
    {S::Pump,   372,  8, 11, 12, -4, 14, 96}, //  2 Reed
    {S::Belt,   246,  4, -7,-11,  6, 31, 92}, //  3 Ox
    {S::Slide,  114,-11, -5,  7, -2, 16,114}, //  4 Kite
    {S::Bolt,   424, 11,  6,  7,  7, 23, 84}, //  5 sniper
    {S::Carrier,193,  4,  3,-17,  2, 22,113}, //  6 AK
    {S::Wheel,  292,  1, 19,-29, -8, 25, 88}, //  7 revolver
    {S::Pump,   314,  9, 13, 17, 10, 29, 92}, //  8 scatter
    {S::Field,  252, -5, -8, 14, -9, 21, 96}, //  9 coil
    {S::Rotor,  222, -7,-11,-18, 11, 35,113}, // 10 rotary
    {S::Carrier,108,-12, -5,  6,  1, 20,121}, // 11 vector
    {S::Field,  166,-11, -5,-13, -5, 15,104}, // 12 pulse
    {S::Field,  302,  4,  2,  6,  5, 28, 88}, // 13 lance
    {S::Tube,   383, 13,  7, 19,  9, 30, 84}, // 14 hammer
    {S::Slide,  120,-10,  4, 13, -6, 11,119}, // 15 fang
    {S::Tube,   422, 14, 14, -9, 14, 34, 86}, // 16 cannon
    {S::Field,  184, -7, -5, 21, -6, 19,112}, // 17 prism
    {S::Rotor,  201,-10,-13,-21,  7, 16,114}, // 18 vortex
    {S::Tube,   329, 10, 10, 24,  8, 28, 92}, // 19 breaker
    {S::Field,  212, -5, -2, -6, -4, 18, 96}, // 20 needle
    {S::Rotor,  255, -4,-12,-23, 13, 35,118}, // 21 cyclone
    {S::Carrier,168, -2,  5, 10,  6, 36,108}, // 22 bullpup
    {S::Pressure,338, 8,  7, 17,  9, 29,111}, // 23 breach
    {S::Field,  278, -4,-10,-15, -4, 20,119}, // 24 ion
    {S::Pressure,382, 6,  1,-17,  5, 27, 96}, // 25 harpoon
    {S::Cord,   308,-14,-12, 26, -5, 19,107}, // 26 recurve
    {S::Pump,   355,  4, 15, 22, 10, 32, 96}, // 27 rampart
    {S::Field,  302,  4,  7,-17,  8, 21,126}, // 28 dynamo
    {S::Rotor,  229, -5, -7, 20,  7, 30,100}, // 29 skipper
    {S::Slide,  141,-12,  7,  9, -4, 11,116}, // 30 cadence
    {S::Belt,   268,  5,  1,-17, 12, 33, 90}, // 31 bellows
    {S::Tube,   374, 13, 14, 20,  9, 29, 90}, // 32 cleaver
    {S::Carrier,173, -1,  4,  8,  6, 22,105}, // 33 trident
    {S::Pressure,334, 6,  8,-24, 10, 28,115}, // 34 pitch
    {S::Twin,   145, -8, 10, 24, -6, 13,103}, // 35 duet
    {S::Pressure,279,-2, -7, 14,  3, 21,111}, // 36 hailstone
    {S::Petal,  222, -6, -2,-14, -6, 25, 83}, // 37 shiver
    {S::Field,  177, -7,  2, 10, -8, 14,117}, // 38 diadem
    {S::Field,  215, -6,  3, 12, -5, 21,112}, // 39 sundog
    {S::Pump,   313, 10,  6,-18,  8, 31, 92}, // 40 chasm
    {S::Petal,  332, -9,  3, 22, -4, 18,121}, // 41 bellvine
    {S::Field,  208, -5, -4, 11,  5, 23,112}, // 42 krait
    {S::Carrier,198, -3,  6, 15, -3, 19,112}, // 43 bobbin
    {S::Pump,   346, 11, 13, 23, 10, 30, 97}, // 44 ratchet
    {S::Belt,   195, -1,  1,-11,  6, 34, 88}, // 45 accord
    {S::Pressure,271, 3, -1,  9,  7, 28,119}, // 46 shrike
    {S::Pressure,325, 4,  6,-13,  8, 25,103}, // 47 fanlight
    {S::Pump,   317,  7, 10, 16,  9, 31, 98}, // 48 tapper
    {S::Rotor,  201, -6, -4, 15,  6, 20,118}, // 49 stoker
    {S::Bolt,   402,  9,  4, -9, 10, 24, 89}, // 50 longspur
    {S::Belt,   248,  2, -4, 15,  8, 30, 94}, // 51 cicada
    {S::Field,  204, -7,  8,-16, -6, 12,111}, // 52 tine
    {S::Slide,  117,-12, -3, 12,  3, 17,118}, // 53 mainspring
    {S::Wheel,  243,  2, 18,-24, -4, 15,103}, // 54 turnstile
    {S::Bolt,   436, 11,  8, 15,  8, 29, 85}, // 55 crosstie
    {S::Tube,   353, 10, 12,-17,  7, 24,102}, // 56 palisade
    {S::Field,  163,-11, -8,-12,  5, 13,116}, // 57 gannet
    {S::Wheel,  267,  3, 16, 25, -7, 17, 97}, // 58 killick
    {S::Bolt,   418,  8,  5,-12, 11, 27, 93}, // 59 snowline
    {S::Tube,   340, 12,  9, 23,  9, 30, 93}, // 60 thresher
    {S::Field,  174, -9,-10, 13, -4, 12,110}, // 61 fulmar
    {S::Wheel,  278,  5, 13, 22, -8, 16, 98}, // 62 catspaw
    {S::Bolt,   429,  6,  4,-10, 14, 24, 91}, // 63 polestar
    {S::Tube,   353, 10,  7, 20, 11, 27, 94}, // 64 cutwater
    {S::Field,  182,-10, -7,-14,  8, 16,119}, // 65 helmsman
    {S::Bolt,   379,  9,  3,-13,  9, 30, 95}, // 66 shearwater
    {S::Carrier, 162, -5, 10, 11,  6, 26,101}, // 67 tocsin
    {S::Wheel,   237,  9, 10, -6, -8, 19,107}, // 68 caroler
    {S::Pump,    358, 10,  9,  8, 12, 21,116}, // 69 calliope
    {S::Bolt,    437,  7,  8,-14, -5, 25, 98}, // 70 dulcet
    {S::Belt,    233, -5, 10,  8, -8, 30,107}, // 71 campana
    {S::Slide,   143, -5,  9, 19,  6, 22,104}, // 72 rattlepin
    {S::Petal,   276,  9, 10,  5, 11, 18,113}, // 73 timbrel
    {S::Field,   270,  8,  9, -9, -6, 27,113}, // 74 octave
    {S::Cord,    437, 10, 10, 12, 12, 31,104}, // 75 chancery
    {S::Tube,    426, 10, 11,-17,-13, 24,110}, // 76 bellowsong
    {S::Wheel,   232,  9,  9, 20,  9, 17,101}, // 77 chorister
    {S::Carrier, 213, -4,  9,-12,-10, 25,104}, // 78 sorrel
    {S::Wheel,   254,  9, 10, 19,  9, 18,101}, // 79 nectar
    {S::Cord,    375, 10, 11, 17, 12, 32,107}, // 80 briar
    {S::Field,   200, -6, 10,-13, -5, 22,107}, // 81 sundew
    {S::Pump,    311, 10, 10, 18, 12, 25,104}, // 82 morel
    {S::Tube,    325,  9,  9, -5,-11, 29,104}, // 83 kumquat
    {S::Bolt,    381,  8,  8, 15,  6, 26, 98}, // 84 hazel
    {S::Belt,    180, -4, 11, 25,  9, 26,113}, // 85 wisteria
    {S::Slide,   155, -4,  9,-13, -8, 23, 98}, // 86 croton
    {S::Petal,   247,  9,  9,  8, 10, 16,104}, // 87 snappea
    {S::Cord,    437, 10, 10, 14, 11, 28,110}, // 88 nightshade
    {S::Belt,    197, -5, 10,  7,  6, 27,104}, // 89 tuyere
    {S::Wheel,   244,  9, 10,-13, -8, 19,101}, // 90 quench
    {S::Pump,    384, 10, 11,  6, 11, 24,110}, // 91 riser
    {S::Slide,   143, -5,  9, 12,  8, 21,101}, // 92 striker
    {S::Tube,    437, 11, 11, 21, 14, 32,107}, // 93 cruet
    {S::Field,   193, -4,  9,-13,-10, 23,110}, // 94 kettle
    {S::Carrier, 241,  7,  8, -7, -5, 20,104}, // 95 gritter
    {S::Bolt,    437,  9, 10, 14,  8, 28,107}, // 96 bessemer
    {S::Petal,   294, 10, 10,  8, 12, 23,101}, // 97 hardpan
    {S::Wheel,   267,  8,  9, 16,  7, 17, 98}, // 98 swage
    {S::Tube,    395, 10, 10,-10,-12, 26,107}, // 99 dross
    {S::Tube,    437, 11, 11, 21, 14, 27,116}, // 100 nautilus
    {S::Slide,   148, -5,  8, -7, -7, 23,104}, // 101 skate
    {S::Carrier, 211,  9, 10,-13,-10, 28,101}, // 102 barbel
    {S::Wheel,   230,  9, 10, 24,  9, 19,110}, // 103 murex
    {S::Bolt,    420,  8,  8,-12, -8, 22, 98}, // 104 pipefish
    {S::Pump,    336,  9, 11, 12, 11, 25,107}, // 105 clawfoot
    {S::Cord,    402,  8, 10,  5,  7, 24,101}, // 106 petrel
    {S::Belt,    234,  9, 11,  8,  9, 30,107}, // 107 whalefall
    {S::Field,   172, -5,  9,-23, -6, 24,104}, // 108 abyssal
    {S::Slide,   152, -5,  8,  7,  7, 20,101}, // 109 mackerel
    {S::Wheel,   306,  9, 10,  8, -9, 18,107}, // 110 corsair
    {S::Petal,   326,  9,  9,-15,-11, 20,107}, // 111 cowrie
    {S::Carrier, 198, -4,  9, 13,  9, 25,104}, // 112 remora
    {S::Pump,    297, 10, 10, -8,-11, 22, 98}, // 113 paddle
    {S::Tube,    428, 10, 11,  9, 12, 29,110}, // 114 trawler
    {S::Bolt,    376,  8,  8, 24,  6, 26, 98}, // 115 narwhal
    {S::Cord,    358, 10, 10,-26,-12, 30,104}, // 116 oarfish
    {S::Field,   186, -4, 10, 13, 11, 24,104}, // 117 orison
    {S::Wheel,   227, 10, 10,-14,-11, 19,107}, // 118 scarab
    {S::Carrier, 209, -4,  9, 14,  9, 27,107}, // 119 estrella
    {S::Pump,    315,  9, 10, -9,-10, 22,101}, // 120 janus
    {S::Bolt,    437,  8, 10, 16,  8, 30,101}, // 121 lunette
    {S::Belt,    220,  8, 10,  8, -6, 27,110}, // 122 obelisk
    {S::Cord,    437,  9, 10,-24,-11, 29,113}, // 123 serpentis
    {S::Petal,   279,  9,  9,  6,  9, 19,104}, // 124 sundial
    {S::Tube,    437, 10, 11, 18, 13, 28,113}, // 125 nebula
    {S::Slide,   143, -5,  9,-16, -6, 25,101}, // 126 gemina
    {S::Field,   167, -4, 10, 23, 10, 26,107}, // 127 analemma
    {S::Wheel,   274,  9,  9,-14, -8, 17,110}, // 128 khepri
    {S::Pump,    351,  9, 10,-11,-10, 25,107}, // 129 equinox
    {S::Carrier, 172, -4,  9, 10, 11, 23,110}, // 130 coronet
    {S::Belt,    251,  8, 10,  8,  7, 31,116}, // 131 ananke
    {S::Tube,    437, 11, 10, 22, 14, 27,104}, // 132 meteora
    {S::Bolt,    437,  9, 11,-17, -9, 29,113}, // 133 celestine
    {S::Carrier, 190, -8,  9, 19,  8, 23,105}, // 134 gantline
    {S::Wheel,   248,  8,  8,-15, -7, 18,102}, // 135 lanyard
    {S::Belt,    240, 10, 10, 22, 11, 28,110}, // 136 hawser
    {S::Bolt,    390,  7,  9, 10,  6, 25,100}, // 137 marline
    {S::Slide,   142, -9,  8,-20, -9, 21,107}, // 138 rigger
    {S::Cord,    437,  9,  9, 22, 10, 24,109}, // 139 bowline
    {S::Pump,    364, 11,  9,-12,-12, 26,114}, // 140 splice
    {S::Field,   217,  8, 10,-20, -8, 24,104}, // 141 ratline
    {S::Tube,    434, 11,  8, 16, 13, 29,115}, // 142 halyard
    {S::Petal,   282, 10,  9,-11,-11, 18,111}, // 143 carrick
    {S::Wheel,   262,  7,  8, 16,  6, 17,100}, // 144 bower
    {S::Pump,    342,  9, 10,  8, 10, 27,109}, // 145 shackle
    {S::Bolt,    437,  8,  8,-18, -7, 25,103}, // 146 deadeye
    {S::Slide,   139, -7,  8, 20,  7, 22,101}, // 147 clipper
    {S::Belt,    209,-10, 10,-18,-11, 28,112}, // 148 bobstay
    {S::Carrier, 174, -8,  9, 23,  7, 23,102}, // 149 flemish
    {S::Cord,    437, 11, 10,-10,-14, 25,117}, // 150 sailmaker
    {S::Carrier, 183, -7,  9,-18, -7, 24,101}, // 151 rimeguard
    {S::Wheel,   249,  9,  8,  9,  9, 18,107}, // 152 floe
    {S::Field,   283, 10, 10,-24,-11, 24,111}, // 153 albedo
    {S::Belt,    242,  9,  9, 18,  9, 29,107}, // 154 moraine
    {S::Slide,   139, -8,  8,-12, -7, 21,103}, // 155 niveus
    {S::Tube,    437, 11, 10,-22,-13, 29,115}, // 156 icefall
    {S::Bolt,    418,  7,  8, 14,  6, 24,100}, // 157 firn
    {S::Cord,    437, 11,  9, 20, 12, 26,114}, // 158 nunatak
    {S::Pump,    334, 10,  9,-18,-11, 26,112}, // 159 glissade
    {S::Petal,   278,  8,  8, 22,  7, 17,102}, // 160 snowcap
    {S::Field,   251,  9, 10,-10,-10, 23,108}, // 161 vitrice
    {S::Tube,    437, 10,  9,  6, 12, 28,113}, // 162 rookery
    {S::Wheel,   273,  8,  8, 16,  8, 18,104}, // 163 facet
    {S::Belt,    233, -9, 10,-12,-10, 30,108}, // 164 driftglass
    {S::Pump,    375, 10, 10,  8, 11, 28,111}, // 165 halite
    {S::Slide,   136, -8,  8,-19, -8, 21,105}, // 166 skater
    {S::Bolt,    424,  8,  9, 20,  8, 25,105}, // 167 whiteout
  };
 }
 inline constexpr int Count=sizeof(Library::Beds)/sizeof(Library::Beds[0]);
 constexpr bool Valid(int Model){return Model>=0&&Model<Count;}
 constexpr const FResponse& Profile(int Model){return Library::Beds[Valid(Model)?Model:0];}
 constexpr float Clamp(float V,float A=0,float B=1){return V<A?A:V>B?B:V;}
 constexpr float S(float From,float To,float Time){
  const float T=Clamp((Time-From)/(To-From));
  return T*T*(3-2*T);
 }
 constexpr float Pulse(float From,float At,float To,float T){
  return S(From,At,T)*(1-S(At,To,T));
 }
 // The poses are additive to the normal stock kick. A catch, second
 // impulse or decaying torsion follows the travel of each mechanism.
 struct FPhase {float Push=0,Rise=0,Torque=0;};
 inline FPhase Action(EStroke Stroke,float T,float Heat){
  if(T<0||T>=1)return {};
  const float Head=1-S(0,.57f,T);
  const float Return=Pulse(.12f,.43f,.98f,T);
  const float Tail=Pulse(.34f,.7f,1,T);
  switch(Stroke){
  case EStroke::Slide:return {Head-.46f*Return,Head-.32f*Return,Head+.23f*Return};
  case EStroke::Carrier:return {Head-.21f*Return,Head-.34f*Return,Head-.52f*Return};
  case EStroke::Pump:{
   const float Pull=Pulse(.17f,.41f,.72f,T),Latch=Pulse(.60f,.79f,.995f,T);
   return {Head+.52f*Pull-.41f*Latch,Head-.58f*Pull+.22f*Latch,Head-.81f*Pull+.17f*Latch};
  }
  case EStroke::Belt:return {Head-.16f*Tail,Head+.18f*Heat*Return,Head-.84f*Return+.38f*Tail};
  case EStroke::Bolt:return {Head+.33f*Return-.34f*Tail,Head-.25f*Tail,Head+.7f*Return-.3f*Tail};
  case EStroke::Wheel:return {Head-.32f*Return,Head+.20f*Return-.33f*Tail,Head+.11f*Return-.22f*Tail};
  case EStroke::Field:{
   const float Ring=std::cos(12.57f*T)*(1-S(0,1,T));
   return {Head-.43f*Return,.65f*Head+.35f*Ring,Ring};
  }
  case EStroke::Rotor:return {Head-.37f*Return,Head-.24f*Tail,(1+.16f*Heat)*std::cos(9.42f*T)*(1-S(0,1,T))};
  case EStroke::Pressure:return {Head+.41f*Return,Head+.33f*Return-.27f*Tail,Head-.61f*Return-.16f*Tail};
  case EStroke::Cord:return {Head-.34f*Return,Head-.5f*Return+.27f*Tail,Head-.53f*Return+.31f*Tail};
  case EStroke::Twin:return {Head-.48f*Return,Head-.28f*Return,Head-.54f*Return};
  case EStroke::Petal:return {Head-.20f*Return,Head+.39f*Return,Head+.37f*Return-.15f*Tail};
  default:return {Head+.34f*Return-.19f*Tail,Head-.43f*Return,Head+.19f*Return-.35f*Tail};
  }
 }
 struct FPose {
  float X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0;
  float FireElbow=0,SupportElbow=0,Settle=0,Finger=0;
  bool Active()const{return X||Y||Z||Pitch||Yaw||Roll;}
 };
 struct FArm {
  // One analytically integrated angular spring. A burst can excite it,
  // but the amplitude is bounded independently of the display frame rate.
  float Bend=0,Speed=0,Force=0;
  void Advance(float Dt){
   if(Dt<=0||(!Bend&&!Speed))return;
   constexpr float Drag=15.f,Frequency=29.f;
   const float A=Bend,B=(Speed+Drag*A)/Frequency;
   const float Q=std::exp(-Drag*Dt),C=Q*std::cos(Frequency*Dt),D=Q*std::sin(Frequency*Dt);
   Bend=A*C+B*D;
   Speed=Frequency*(B*C-A*D)-Drag*Bend;
   if(std::abs(Bend)<.0002f&&std::abs(Speed)<.007f)Bend=Speed=0;
  }
  FPose Sample(int Id,float Dt,float Age,float Aim,float Reload,bool Fired,float Kick,float Heat,bool Left,uint32_t Counted)
  {
   if(!Valid(Id)||Dt<=0||Dt>.15f||Age<0){*this={};return {};}
   const auto& P=Profile(Id);
   const float Dir=Left?-1.f:1.f;
   Advance(Dt);
   if(Fired){
    Force=Clamp(Kick,.18f,1.35f);
    const float Side=P.Stroke==EStroke::Twin?Dir:(Counted&1u?1.f:-1.f);
    Speed=Clamp(Speed+Side*Force*(24+.62f*std::abs(P.Twist)),-66.f,66.f);
   }
   const float Time=Age*(1000.f/P.Return);
   const float Grip=Clamp(Force)*(1-S(0,.97f,Time));
   const float Feed=Clamp(Reload);
   const float Sight=Clamp(Aim);
   const float Free=1-S(.05f,.84f,Sight);
   const float Lift=Pulse(.04f,.36f,.835f,Sight)*(1-S(0,.055f,Feed));
   const float Roll=S(.015f,.195f,Feed)*(1-S(.705f,1,Feed));
   const float Leave=Pulse(.15f,.31f,.48f,Feed);
   const float Seat=Pulse(.61f,.703f,.815f,Feed);
   const float Catch=Pulse(.724f,.834f,.98f,Feed);
   const float Drive=Free*Force*(1-S(0,.21f,Feed));
   const float Twist=P.Twist*.1f*Dir;
   const float KickOff=Clamp(Bend,-1.32f,1.32f)*Free*(1-S(.026f,.19f,Feed));
   const auto Phase=Action(P.Stroke,Time,Heat);
   FPose Out;
   // Lift the stock under the cheek rather than turning the camera.
   // All added sight offsets are exactly zero before full alignment.
   Out.X=-.1f*P.Push*Phase.Push*Drive-.46f*Lift+Free*(.72f*Leave-.83f*Seat+.31f*Catch);
   Out.Y=(.22f*Twist*Phase.Torque*Drive+.29f*KickOff)+.23f*Twist*Lift+
       Free*(.065f*P.Cant*Roll-.44f*Leave+.57f*Seat);
   Out.Z=.22f*Phase.Rise*Drive+.35f*Lift+Free*(.055f*P.Cant*Roll-.26f*Leave+.48f*Seat);
   Out.Pitch=.1f*P.Rise*Phase.Rise*Drive-.48f*Lift+Free*(.13f*P.Cant*Roll-.68f*Leave+1.33f*Seat-.6f*Catch);
   Out.Yaw=.14f*Twist*Phase.Torque*Drive+.41f*KickOff+.4f*Lift+
       Free*(.16f*P.Cant*Roll-.7f*Leave+.56f*Seat);
   Out.Roll=Twist*Phase.Torque*Drive+KickOff+1.19f*Twist*Lift+
       Free*(-P.Cant*Roll+2.3f*Leave-2.66f*Seat+1.33f*Catch);
   // Sleeves lag the receiver while both palms stay locked to their seats.
   Out.FireElbow=Clamp(1.43f*Grip+.53f*std::abs(KickOff)+1.67f*Seat,0,2.5f);
   Out.SupportElbow=Clamp(1.61f*Grip+1.75f*Leave+.83f*Seat,0,2.5f);
   Out.Settle=Clamp(1.21f*Roll+2.1f*Leave-1.02f*Seat,-1.f,3.3f);
   Out.Finger=Pulse(.06f,.43f,.83f,Time)*(P.Stroke==EStroke::Slide||P.Stroke==EStroke::Wheel?.32f:.16f);
   return Out;
  }
 };
 // These arcs modify the unseated interval alone. The end of the empty
 // pass and start of the fresh pass share the exact same off-screen pose.
 struct FSweep {double X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0;};
 inline FSweep Sweep(int Model,double Free,bool Removing)
 {
  if(!Valid(Model)||Free<=0||Free>=1)return {};
  const auto& P=Profile(Model);
  const double Arc=4.*Free*(1.-Free),Weight=Arc*Arc;
  const double Curve=Weight*P.Arc*.1;
  const double Hand=Removing?1.:-1.;
  const bool Short=P.Stroke==EStroke::Slide||P.Stroke==EStroke::Wheel;
  const double Flick=Hand*(1.-2.*Free)*Weight;
  return {Curve*(Model==22?1.03:Short?-.26:-.69),Curve*(Removing?.54:-.72),
    -Curve*(Removing?.31:.57),Flick*(Short?6.2:4.3),Hand*Curve*1.8,
    (Short?5.2:3.1)*Flick-Hand*Curve*.95};
 }
 struct FPalm {float Forward,Outside,Lower,Yaw,Roll;};
 inline FPalm Reach(int Model,float Grip,bool Returning){
  if(!Valid(Model)||Grip<=0.f||Grip>=1.f)return {};
  const auto& P=Profile(Model);
  const float T=4*Grip*(1-Grip);
  const float W=T*T,Lead=Returning?1.f:-1.f;
  return {W*(Model==22?1.88f:.056f*P.Cant),-W*.058f*P.Arc,
     -W*(Returning?.56f:1.23f),W*.13f*P.Twist*Lead,W*(Returning?3.5f:-4.3f)};
 }
}

