#pragma once

// One primary incantation per school. The same school still owns its
// existing XP, nine skills, catalyst, recast and three evolution choices.
namespace FluxVerses
{
 constexpr int Schools=8,Kinds=3,Milestones=4,Steps=12,Victims=10,PerBeat=4;
 constexpr int Gates[]={4,9,16,24};
 constexpr int Unlock=Gates[0],Change=Gates[1],Expert=Gates[2],Master=Gates[3];
 constexpr int Min(int A,int B){return A<B?A:B;}
 constexpr int Max(int A,int B){return A>B?A:B;}
 constexpr double Clamp(double V,double Low=0.,double High=1.){return V>Low?(V<High?V:High):Low;}
 constexpr bool School(int Id){return Id>=0&&Id<Schools;}
 constexpr bool Valid(int Form){return Form>=0&&Form<Kinds;}
 constexpr int Need(int Form){return !Valid(Form)?-1:!Form?0:Form==1?Unlock:Change;}
 constexpr int Clean(int Form,int MK){
  if(!Valid(Form)||MK<Unlock)return 0;
  return Form==2&&MK<Change?1:Form;
 }
 constexpr bool Allowed(int Form,int MK){return Form==Clean(Form,MK);}
 constexpr int Tier(int MK){return MK<Unlock?0:MK<Change?1:MK<Expert?2:MK<Master?3:4;}
 constexpr int Next(int MK){return Tier(MK)<Milestones?Gates[Tier(MK)]:0;}
 constexpr int XP(int MK){return MK>1&&MK<=Master?10*(MK-1)*(MK+2):0;}
 constexpr int Rank(int MK,bool Loan){return Loan?Max(Master,MK):MK;}
 constexpr int Sound(int Id,int Form){return !School(Id)||!Valid(Form)||!Form?-1:1584+Id*2+Form-1;}
 enum class EKind:unsigned char {Storm,Jet,Ice,Wolf,Thread,Moon,Seed,Sun};
 struct FPage {
  const char* Name;
  const char* Original;
  const char* Summary;
  const char* Focus;
  const char* Tip;
  const char* Option[2];
  const char* Rule[2];
  const char* Up;
  const char* Finale;
  unsigned Color;
 };
 inline constexpr FPage Pages[]={
  {"Storm Kite","Arc instantly through a group of nearby enemies.",
   "Summon a kite that tags enemies for lightning strikes from above.",
   "Guide falling bolts with the reticle.","Aim at a visible enemy to call the kite.",
   {"Guide","Relay"},
   {"Follow your sight between bolts. Sweep across a second enemy to spread the charge.",
    "The kite seeks a fresh enemy near the last strike. Each bolt has less force."},
   "Another bolt falls before the kite folds.",
   "Hit two foes to fork the final bolt.",0x75ddff},
  {"Cinderjet","Launch explosive fireballs along your aim.",
   "Breathe a wall of fire as you move. Keep a target in the cone or sweep across a group.",
   "Sweep the flame with your aim.","Face a nearby group and sweep as you move.",
   {"Torch","Fan"},
   {"A focused flame reaches farther. Track a single runner through the whole burn.",
    "Widen the cone for close fights. It reaches less far and deals less per hit."},
   "The jet burns for one more pulse.",
   "Catch two foes for a long final flare.",0xff854b},
  {"Frostwake","Hold a freezing storm over an area.",
   "Paint your footsteps around the aim point. The trail shatters after a short delay.",
   "Strafe to draw a line of ice.","Aim at an enemy or at open ground.",
   {"Backtrack","March"},
   {"The newest frost breaks first. Strafe past the pack to send ice back along it.",
    "Break ice in the order you placed it. Each step travels farther, with narrower bursts."},
   "Cracks also strike between footprints.",
   "Move 2 m for a wider last fracture.",0x93efff},
  {"Howl Guard","Send a companion pack to chase enemies.",
   "A spectral wolf watches for attacks. Its howl hits a threat as it winds up, or a nearby foe.",
   "The wolf favors an enemy winding up.","Stand within scent range of a foe.",
   {"Heel","Watchpost"},
   {"The guard moves with you and howls toward the threat. Approach enemies to bring them in range.",
    "Leave the wolf at your aim point. It guards a smaller patch with a broader howl."},
   "An extra howl extends the watch.",
   "Catch a windup for 5% shield once.",0x79e8a8},
  {"Tide Thread","Push a wave through a line of enemies and pull them together.",
   "Throw a buoy. The current between you and the buoy strikes enemies while you strafe.",
   "Move across the lane to swing the current.","Aim at a foe or plant the buoy in open ground.",
   {"Towline","Undercut"},
   {"Pull ordinary foes toward the buoy. Move around them to keep them inside the line.",
    "The rope widens and shoves foes away from you. Each pulse has less force."},
   "The buoy gains its own splash radius.",
   "Move 2 m to widen the final sweep.",0x49dfcd},
  {"Moonfall","Store lunar blades and launch them with direct weapon hits.",
   "Mark a moving foe. The moon freezes over the last warning circle, then falls and sends out a rim.",
   "Watch where the moon locks.","Aim at a visible enemy to mark the fall.",
   {"Shadow","Lead"},
   {"The moon follows your target until the warning closes. Choose a heavy or stationary enemy.",
    "Lead a moving target. The warning circle steps ahead of its travel, with a wider, weaker impact."},
   "The rim reaches farther beyond impact.",
   "A clean impact sends a pulse inward.",0xc4a0ff},
  {"Spore Relay","Grow stationary pods to trap foes or intercept a shot.",
   "A bud hitches a ride on a foe, bursts, then seeks an untouched enemy for its next bloom.",
   "Start at one end of a crowd.","Aim at a visible host to plant the first bud.",
   {"Hitchhike","Seedbed"},
   {"Track the next host while the bud grows. Each burst favors a new target.",
    "Plant each bud at the host's first location. Blooms spread wider but stay where they land."},
   "Seeds can cross a bigger gap.",
   "Find three hosts for a larger last bloom.",0xbdea71},
  {"Daybreak","Charge a piercing beam with the aim trigger.",
   "Plant a little sun. Opposite rays cut the ground like the hands of a clock.",
   "The gold lines mark the next sweep.","Aim at a foe or plant the sun in open ground.",
   {"Sundial","Beacon"},
   {"The rays rotate through half a turn. Drop the sun between foes to sweep both sides.",
    "Steer the rays by aiming left or right. They reach farther, with a narrower cutting edge."},
   "Sunbeams grow longer as they turn.",
   "Hit two foes for a final halo.",0xffcf66}
 };
 static_assert(sizeof(Pages)/sizeof(*Pages)==Schools);
 constexpr const FPage& Page(int Id){return Pages[School(Id)?Id:0];}
 constexpr const char* Option(int Id,int Form){
  return !School(Id)||!Valid(Form)||!Form?"Original":Page(Id).Option[Form-1];
 }
 // These values come from the aggregate native spell stats. Spell cost,
 // recovery, XP, element pairing and hit attribution stay on the school.
 struct FNative {
  double Power=0,Radius=0,Interval=0,Duration=0,Reach=0,Pull=0;
  int Count=0,Mode=0,Wolf=0,Gift=0;
  bool Focused=false;
  constexpr bool Sane()const{
   return Power>0&&Power<1.e20&&Radius>0&&Radius<1.e6&&Interval>0&&Interval<120.&&
          Duration>0&&Duration<3600.&&Reach>=0&&Reach<1.e6&&Pull>=0&&Pull<1.e6&&
          Count>0&&Count<128&&Mode>=0&&Mode<=2&&Wolf>=0&&Wolf<16&&Gift>=0&&Gift<16;
  }
 };
 struct FPlan {
  int Id=-1,Form=0,MK=0;
  FNative Cast;
  constexpr bool Ready()const{return School(Id)&&Form>0&&Allowed(Form,MK)&&Cast.Sane();}
  constexpr EKind Kind()const{return EKind(School(Id)?Id:0);}
  constexpr bool B()const{return Form==2;}
  constexpr bool Plus()const{return MK>=Expert;}
  constexpr bool Full()const{return MK>=Master;}
  constexpr bool LockOn()const{return Id==0||Id==5||Id==6;}
  constexpr bool Anchored()const{return Id==2||(Id==3&&B())||Id==4||Id==7;}
  constexpr bool Selects()const{return Id==0||Id==3||Id==5||Id==6;}
  constexpr bool Tracks()const{return Id==0||Id==5||Id==3||(Id==6&&!B());}
  constexpr int Count()const{
   switch(Kind()){
   case EKind::Storm:return Min(7,4+Max(0,Cast.Count-4)/2+int(Plus()));
   case EKind::Jet:return Min(8,5+Max(0,Cast.Count-1)+int(Plus()));
   case EKind::Ice:return Min(8,5+Max(0,Cast.Count-7)/2);
   case EKind::Wolf:return Min(7,3+Max(0,Cast.Count-1)+int(Plus())+int(Cast.Duration>=14));
   case EKind::Thread:return 5+int(Cast.Mode==1);
   case EKind::Moon:return 2+int(Full())+int(Cast.Mode==1);
   case EKind::Seed:return Min(8,Cast.Count+int(Cast.Duration>8.5));
   case EKind::Sun:return Min(Steps,7+Max(0,Cast.Count-2)+int(Cast.Mode==1));
   }
   return 0;
  }
  constexpr double First()const{
   constexpr double Starts[]={.23,.145,.92,.32,.17,.82,.34,.22};
   return Starts[int(Kind())];
  }
  constexpr double Interval()const{
   switch(Kind()){
   case EKind::Storm:return .39;
   case EKind::Jet:return .214;
   case EKind::Ice:return Clamp(Cast.Interval*.23,.09,.21);
   case EKind::Wolf:return Clamp(Cast.Interval*.91*Stretch()*(Cast.Wolf==1?.78:1.),.36,.78);
   case EKind::Thread:return Clamp(Cast.Duration*.259,.19,.37);
   case EKind::Moon:return Clamp(Cast.Interval*.52*Stretch(),.14,.38);
   case EKind::Seed:return Clamp(Cast.Interval,.26,.46);
   case EKind::Sun:return Clamp(Cast.Interval*.238,.105,.31);
   }
   return 0.;
  }
  constexpr double At(int I)const{return First()+I*Interval();}
  constexpr double Life()const{return At(Count()-1)+.34;}
  constexpr double Reach()const{
   switch(Kind()){
   case EKind::Storm:return Clamp(2760.+1.32*Cast.Radius,3200.,5300.);
   case EKind::Jet:return Clamp((B()?798.:1020.)+.73*Cast.Radius,940.,1860.);
   case EKind::Ice:return 3600.;
   case EKind::Wolf:return Clamp(Cast.Radius*(B()?.85:1.),970.,3800.);
   case EKind::Thread:return Clamp(Cast.Reach,750.,3350.);
   case EKind::Moon:return Clamp(Cast.Reach,1140.,4200.);
   case EKind::Seed:return Clamp(Cast.Reach,620.,2850.);
   case EKind::Sun:return Clamp(Cast.Reach*.55,1600.,5400.);
   }
   return 0.;
  }
  constexpr double Spread()const{
   switch(Kind()){
   case EKind::Storm:return Clamp(Cast.Radius*.24,145.,315.);
   case EKind::Jet:return Clamp((B()?1.73:.95)*Cast.Radius,316.,1090.);
   case EKind::Ice:return Clamp(Cast.Radius*(B()?.47:.55),215.,570.);
   case EKind::Wolf:return Clamp(Cast.Radius*(B()?.26:.19)+45.*Cast.Wolf+17.*Cast.Gift,230.,695.);
   case EKind::Thread:return Clamp(Cast.Radius*(B()?.74:.52)*(Cast.Mode==2?1.45:1.),91.,420.);
   case EKind::Moon:return Clamp(Cast.Radius*(B()?1.23:1.)+9.*Max(0,Cast.Count-2),236.,790.);
   case EKind::Seed:return Clamp(Cast.Radius*(B()?1.38:1.)*(Cast.Mode==1?1.15:1.),191.,790.);
   case EKind::Sun:return Clamp((B()?1.85:2.55)*Cast.Radius,44.,240.);
   }
   return 0.;
  }
  constexpr double Jump()const{
   return Kind()==EKind::Seed?Clamp(Cast.Radius*1.84+Clamp(Cast.Duration-6.5,0.,7.)*29.+(Plus()?235.:0.),405.,1410.):
     Clamp(Cast.Radius*1.25,680.,1820.);
  }
  constexpr double Beam()const{return (B()?806.:655.)+40.*Max(0,Cast.Count-2);}
  constexpr int Limit()const{return Kind()==EKind::Storm?1:PerBeat;}
  constexpr double Gain()const{
   constexpr double Powers[]={.82,.34,1.29,1.93,.40,2.28,.94,.45};
   constexpr double Alternate[]={.85,.81,1.,.89,.79,.88,.79,1.};
   const int I=int(Kind());
   return Powers[I]*(B()?Alternate[I]:1.);
  }
  constexpr double PerTarget()const{
   constexpr double Caps[]={1.95,1.53,5.91,5.47,1.99,3.85,1.96,2.14};
   return Caps[int(Kind())];
  }
  constexpr double Total()const{
   constexpr double Caps[]={4.35,3.95,15.4,10.1,4.8,8.4,5.2,5.6};
   return Caps[int(Kind())];
  }
  constexpr double Grade(int I)const{
   if(Kind()==EKind::Moon&&I>0)return .49;
   if(Kind()==EKind::Thread&&I==5)return .55;
   if(Kind()==EKind::Seed&&Cast.Mode==1)return .86;
   return 1.;
  }
  constexpr double Stretch()const{
   return Kind()==EKind::Moon?Clamp(1.02-.055*Max(0,Cast.Count-2)-.016*(Cast.Duration-6),.71,1.1):
     Kind()==EKind::Wolf?Clamp(1.-.014*(Cast.Duration-10.),.86,1.):1.;
  }
 };
 // Each paid cast owns a single ledger. Failed contacts consume no
 // budget. A multi-pulse attack may hit again on a later beat.
 struct FEnemy {
  double Used=0;
  int Count=0,Last=-1;
 };
 struct FLedger {
  double Spent=0;
  int Unique=0,Hits=0,WardCursor=0;
  bool Reward=false,FirstPaid=false;
  constexpr double Amount(const FPlan& P,const FEnemy& Victim,int I,double HP,bool Major)const{
   if(!P.Ready()||I<0||I>=P.Count()||Victim.Last>=I||!(HP>0&&HP<1.e27)||
      !(Spent>=0&&Victim.Used>=0)||(!Victim.Count&&Unique>=Victims))return 0.;
   const double Unit=P.Cast.Power;
   const double Normal=Unit*P.Gain()*P.Grade(I);
   const double All=P.Total()*Unit-Spent;
   const double Enemy=P.PerTarget()*Unit-Victim.Used;
   const double Relative=HP*(Major?.0175:1.15)-Victim.Used;
   if(!(Normal>0.&&All>.001&&Enemy>.001&&Relative>.001))return 0.;
   return Clamp(Normal,0.,Clamp(All,0.,Clamp(Enemy,0.,Relative)));
  }
  constexpr bool Pay(FEnemy& Victim,int I,double Value){
   if(Victim.Last>=I||I<0||I>=Steps||!(Value>0&&Value<1.e23)||(!Victim.Count&&Unique>=Victims))return false;
   if(!Victim.Count)++Unique;
   if(!I)FirstPaid=true;
   ++Hits;++Victim.Count;Spent+=Value;Victim.Used+=Value;Victim.Last=I;return true;
  }
 };
 static_assert(XP(4)==180&&XP(9)==880&&XP(16)==2700&&XP(24)==5980);
 static_assert(Clean(2,3)==0&&Clean(2,4)==1&&Clean(2,9)==2&&Clean(0,80)==0&&Clean(3,80)==0);
}
