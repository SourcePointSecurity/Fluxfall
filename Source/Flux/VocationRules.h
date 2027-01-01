#pragma once
// Stable class IDs and training rules. The three legacy specialization
// indices stay in their original domain. They select the inherited foundation.
namespace FluxClasses
{
 enum EKind:int { Gunner,Medic,Arcanist,Paladin,Sorcerer,Fighter,Rogue,Berserker,Warlock,
   Necromancer,Ranger,Engineer,Gunslinger,Druid,Monk,Bard,Chronomancer,Beastmaster,Duelist,
   Stormcaller,Pyromancer,Cryomancer,Demolitionist,
   Corsair,Hydromancer,Volcanist,Galvanist,Saltwright,Firebrand,Thunderer,
   Rainsinger,Furnacer,Arclighter,Harpooner,Kilnkeeper,Skybreaker,Mistwalker,
   Glassblower,Aurorist,Undertaker,Coalrunner,Conduit,Tidekeeper,Ashspeaker,
   Railweaver,Rimeguard,Greensinger,Astronomer,Sharpshooter,Gunsmith,Musketeer,
   Outrider,Bombardier,Scattergunner,Railgunner,Bowyer,Saboteur,Dragoon,
   Swordmaster,Reaver,Shieldbearer,Pitfighter,Executioner,Whipmaster,Pikewarden,
   Hammerhand,Bladesinger,Nightblade,Tactician,Valkyrie,Harrier,Warden,
   Falconer,Kennelmaster,Reefcaller,Nestwarden,Swarmwright,Beastbinder,Sailmaker,
   Stormwing,Firetail,Veilkeeper,Sunweaver,Tailwind,Apothecary,Chaplain,
   Alchemist,Oracle,Runesmith,Dreamcaller,Cartographer,Machinist,Bombsmith,
   Automaton,Clockmaker,Shipwright,
#include "VocationSeasClasses.inl"
   Count };
 constexpr int Original=Demolitionist+1,PageSize=24,Pages=5;
 static_assert(Original==23&&Count==PageSize*Pages);
 constexpr bool Extended(int Id){return Id>=Original&&Id<Count;}
 constexpr int Bases=3,Cols=3,Rows=6,Nodes=Rows*Cols,Budget=20,MaxRank=2;
 using Code=long long;
 struct FRole {
  const char *Name,*Power,*Style,*Summary;
  int Base;
  unsigned Color;
  float Cooldown,Duration;
 };
 constexpr FRole Roster[]={
  {"Gunner","Feed belt","Automatic fire","Keep firing to build heat. Reload to vent a blast.",Gunner,0x59ddff,19,8},
  {"Medic","Lifeline","Recovery","Fight inside a recovery field. Kills reinforce its shield.",Medic,0x69efaa,23,9},
  {"Arcanist","Spell echo","Spell combos","Weave spells for echoes. Alternate schools to recover mana.",Arcanist,0xbf98ff,21,9},
  {"Paladin","Vow of steel","Guardian","Guard against attacks, then aim a stronger smite.",Medic,0xffcb68,22,6},
  {"Sorcerer","Element wheel","Elemental gunfire","Cast spells to cycle fire, frost and lightning rounds.",Arcanist,0xf29bff,20,10},
  {"Fighter","Vanguard","Close quarters","Alternate close shots with strikes to stagger the pack.",Gunner,0xffa778,18,8},
  {"Rogue","Blackout","Ambush","Slip out of sight. Break cover with a lethal opening.",Gunner,0xc8a8ff,18,5},
  {"Berserker","Blood rush","Melee sustain","Chain close kills to extend the rush and recover health.",Medic,0xff8278,22,7},
  {"Warlock","Binding curse","Linked damage","Bind a group. Hitting one spreads damage to the others.",Arcanist,0xd58bff,23,8},
  {"Necromancer","Wake the fallen","Summons","Raise spectral gunners. Kills add spirits to the formation.",Arcanist,0x70efbe,25,10},
  {"Ranger","Trail mark","Hunting","Mark your quarry. Distant shots hit harder. Kills pass it on.",Gunner,0xa9ee86,17,9},
  {"Engineer","Field turret","Sentry","Deploy an automatic turret. Reload to direct a salvo.",Gunner,0xffc564,24,10},
  {"Gunslinger","High noon","Multi-target","Sweep your sights over targets to line up a volley.",Gunner,0xffad66,18,4},
  {"Druid","Briar patch","Area control","Grow a field of roots. Hold the patch to recover health.",Medic,0x9bdc72,22,9},
  {"Monk","Palm wave","Movement","Evade and strike to power up a directional shock wave.",Medic,0x71e4db,18,6},
  {"Bard","First beat","Timing","Time attacks to the beat to strengthen the final chord.",Medic,0xff9fcb,20,8},
  {"Chronomancer","Borrowed time","Delayed damage","Slow a group. Repeat part of your damage when time resumes.",Arcanist,0x93aaff,23,7},
  {"Beastmaster","Pack order","Companion","Call a hunting partner. Follow your pet with gunfire.",Medic,0xf4bd69,21,10},
  {"Duelist","Challenge","Counterattack","Challenge a single foe. Parry a hit to counterattack.",Gunner,0x9bdfff,18,7},
  {"Stormcaller","Ground wire","Lightning","Arc between enemies. Strike charged targets to chain again.",Arcanist,0x70cfff,21,8},
  {"Pyromancer","Firebreak","Fire","Lay a lane of flame. Burning enemies erupt on defeat.",Arcanist,0xff965c,21,8},
  {"Cryomancer","Winter glass","Ice","Freeze a cluster, then shatter it with gunfire or melee.",Arcanist,0x96f5ff,21,7},
  {"Demolitionist","Powder trail","Explosives","Scatter three mines. Enemies set off a chain reaction.",Gunner,0xffbc6f,20,9},
  {"Corsair","Raking tide","Deck guns","Mark a firing line. Hit and reload for a soaking broadside.",Gunner,0x39daca,20,6},
  {"Hydromancer","Floodplain","Water control","Raise a spring. Cast and shoot to send a wave downrange.",Medic,0x4feac7,20,8},
  {"Volcanist","Caldera","Molten lanes","Ignite a lane. Evade and cast to strike with falling lava.",Arcanist,0xff703a,21,8},
  {"Galvanist","Jump leads","Live circuits","Electrify a pack. Cast then crit to connect more targets.",Arcanist,0x96bbff,22,8},
  {"Saltwright","Salt cathedral","Tidal guard","Raise a shield. Take a hit and cast to grow a brine reef.",Medic,0x66ede6,18,6},
  {"Firebrand","Torch parade","Fire strikes","Rush into melee. Strike and evade to blaze a way out.",Medic,0xff8856,21,8},
  {"Thunderer","Afterclap","Arc hammer","Charge your palm. Evade into a melee hit for a thunderclap.",Medic,0x939aff,22,8},
  {"Rainsinger","Rain refrain","Recovery","Play the beat. Heal then cast to call a restorative shower.",Medic,0x77d9ff,22,10},
  {"Furnacer","Smelting line","Burning ammo","Vent gun heat on reload. Fire right after for a molten beam.",Gunner,0xffab43,21,8},
  {"Arclighter","Static field","Storm traps","Set electric mines. Shoot and evade to throw a charged ring.",Gunner,0x97aaff,22,8},
  {"Harpooner","Deep line","Wet quarry","Mark distant prey. Crit then reload for a piercing harpoon.",Gunner,0x56d2d3,22,10},
  {"Kilnkeeper","Fireroom","Heat aura","Hold a healing field. Land a shot then heal for a fire ward.",Medic,0xffc464,23,10},
  {"Skybreaker","Flashpoint","Sky magic","Cycle elemental shots. Shoot then cast for a diving sky bolt.",Arcanist,0x92a1ff,24,10},
  {"Mistwalker","Sea fret","Wet ambush","Slip from sight. Evade and hit a shot to roll in the fog.",Gunner,0x5ad3da,18,6},
  {"Glassblower","Lampwork","Heat and ice","Freeze the pack. Cast and strike to spin hot glass through it.",Arcanist,0xff9e9d,21,8},
  {"Aurorist","Polar lights","Aurora arcs","Cycle spell schools. Cast twice to fan bolts across the sky.",Arcanist,0x87f7f2,22,8},
  {"Undertaker","Drowned crew","Tide spirits","Raise spirits. Kill then cast to call a drowned sharpshooter.",Arcanist,0x5bdec3,22,10},
  {"Coalrunner","Fire starter","Chase fire","Chain close hits. Shoot then strike to send out a fire front.",Gunner,0xff8359,21,8},
  {"Conduit","Paired current","Linked arcs","Bind nearby foes. Strike then shoot to arc between them.",Arcanist,0x7692ff,22,8},
  {"Tidekeeper","Moon pull","Time and sea","Slow a group. Cast and evade to sweep a reef across the zone.",Arcanist,0x5be5d4,20,8},
  {"Ashspeaker","Funeral pyre","Burn spirits","Summon ghost guns. Cast and score a kill to erupt in flame.",Arcanist,0xff744d,23,10},
  {"Railweaver","Arc rails","Rail rifle","Sweep your sights. A crit and another hit fire a rail beam.",Gunner,0xadbdff,20,6},
  {"Rimeguard","Blue glacier","Ice guard","Brace for impact. Evade and take a hit to raise an ice wall.",Medic,0x8cdaff,18,6},
  {"Greensinger","Emerald grove","Living roots","Grow a refuge. Strike and cast to raise a spiral of vines.",Medic,0x9cef74,21,8},
  {"Astronomer","Twin suns","Gravity","Hold a time field. Cast then use Nova for a collapsing ring.",Arcanist,0xd4adff,22,8},
  {"Sharpshooter","Sight picture","Rifle crits","Mark your quarry. Two gun crits pierce the formation behind it.",Gunner,0xffc57e,22,10},
  {"Gunsmith","Proof round","Magazine","Build heat as you fire. Hit and reload to mount a second gun.",Gunner,0xd4aa6e,21,8},
  {"Musketeer","Fire by rank","Burst fire","Line up a volley. Reload and crit to fan incendiary rounds.",Gunner,0xff9051,20,6},
  {"Outrider","Revolving door","Pistol rush","Disappear, then evade and crit to fling a ring of bullets.",Gunner,0xffba7a,18,6},
  {"Bombardier","Air strike","Shell barrage","Lay mines. Reload and trigger Nova to call an air strike.",Gunner,0xffaa62,21,8},
  {"Scattergunner","Full choke","Close shots","Chain close hits. Strike and reload to fire a cone of shot.",Gunner,0xf5b67e,22,8},
  {"Railgunner","Coil driver","Piercing","Heat the coil. Land a shot and then a crit for a piercing arc.",Gunner,0x889cff,20,8},
  {"Bowyer","Broadhead","Arrow traps","Pick a quarry. Hit then kill to snare a group with root arrows.",Gunner,0x9ddb79,23,10},
  {"Saboteur","Silent fuse","Ambush mines","Ambush from cover. Evade and reload to raise a hidden mine belt.",Gunner,0xc395e2,20,6},
  {"Dragoon","Sky lance","Spear jumps","Build a palm wave. Evade and strike to thrust a lance of light.",Medic,0xfee691,20,8},
  {"Swordmaster","Seven cuts","Blade strings","Parry a challenge. Two melee hits unleash crossing cuts.",Gunner,0xbddff1,21,8},
  {"Reaver","Crimson keel","Axe sustain","Chain close kills. Strike then kill to launch a shadow wave.",Medic,0xff747d,22,8},
  {"Shieldbearer","Shield rush","Front guard","Brace an attack. After taking a hit, strike for a steel guard.",Medic,0xffd784,18,6},
  {"Pitfighter","Title bout","Bare hands","Attack up close. Strike then land a crit for a pair of fire fists.",Gunner,0xffa087,21,8},
  {"Executioner","Last verdict","Heavy blade","Challenge a foe. Land a crit and a melee hit to drop a heavy blade.",Gunner,0xbe96f1,22,8},
  {"Whipmaster","Reel in","Long reach","Prepare a palm wave. Strike and evade to catch a linked group.",Medic,0xdab2ff,20,8},
  {"Pikewarden","Wall of pikes","Zone defense","Guard a firing line. Hit a shot and take a hit for a thorn fence.",Medic,0xcfdb75,19,6},
  {"Hammerhand","Iron tide","Hammer burst","Close the gap. Strike and trigger Nova for a tidal impact.",Gunner,0x80dfe1,22,8},
  {"Bladesinger","Singing steel","Rhythm blade","Play on beat. Follow a gun hit with a strike for a blade dance.",Medic,0xffbedd,22,10},
  {"Nightblade","Curtain call","Stealth cuts","Ambush a foe. Land a crit and evade to send a diving shade.",Gunner,0xc594ff,19,6},
  {"Tactician","Pincer move","Fire lanes","Set a turret. Reload and land a shot to close a crossfire net.",Gunner,0xffcf83,24,10},
  {"Valkyrie","Winged charge","Air strikes","Hold your guard. Evade then shoot to call a diving javelin.",Medic,0xacb9ff,18,6},
  {"Harrier","Rolling breach","Mobile guns","Sweep your aim. Evade and reload to fan out barbed rounds.",Gunner,0xb2e377,19,6},
  {"Warden","Force barrier","Counterfire","Challenge one foe. Return fire after a hit to raise a light ward.",Gunner,0xffe19c,22,8},
  {"Falconer","Hunter return","Pet and gun","Call a hunter. Follow a pet assist with gunfire to send a falcon.",Medic,0xeabe73,22,10},
  {"Kennelmaster","Pack sprint","Pet rush","Hunt together. Strike before a pet assist to send a pack charging.",Medic,0x9fe376,23,10},
  {"Reefcaller","Dolphin pair","Pet and sea","Call a hunter. Cast before a pet assist to raise a double geyser.",Medic,0x48e1dc,24,10},
  {"Nestwarden","Brood light","Pet support","Raise a healing field. Heal after an assist to hatch a light guard.",Medic,0xffe398,22,10},
  {"Swarmwright","Hive signal","Pet drones","Place a sentry. Hit before a pet assist to release a drone swarm.",Gunner,0xa5a8ff,23,10},
  {"Beastbinder","Moon leash","Pet magic","Bind the pack. Cast after an assist to pull a shadow leash taut.",Arcanist,0xcb8bff,22,8},
  {"Sailmaker","Full sail","Tidal cape","Hold a healing patch. Evade then cast for a tidal fan and cape recovery.",Medic,0x47dfd0,20,8},
  {"Stormwing","Cloak of arcs","Volt cape","Arc through a group. Evade and reload for a charged cape ring.",Arcanist,0x91a2ff,21,8},
  {"Firetail","Trailing sun","Fire cape","Lay a fire lane. Evade and crit to dive through it in flame.",Arcanist,0xff7940,22,8},
  {"Veilkeeper","Vanishing veil","Shade cape","Slip away. Cast and evade to open a shadow ring around you.",Gunner,0xd18aff,18,6},
  {"Sunweaver","Thread of day","Light cape","Create a refuge. Heal then evade to stitch a fence of light.",Medic,0xffe184,23,10},
  {"Tailwind","Lift and turn","Gust cape","Prime a palm wave. Strike and evade for an outward fan of force.",Medic,0xcab0ff,22,8},
  {"Apothecary","Healing mist","Remedies","Deploy a recovery field. Cast and heal to scatter healing spores.",Medic,0x9fee9e,22,10},
  {"Chaplain","Sacred ground","Guard and heal","Guard the squad. Recover after a hit to call a shield fountain.",Medic,0xffe0a0,19,6},
  {"Alchemist","Boiling point","Mixed magic","Change elements on cast. Reload to chain a volatile mixture.",Arcanist,0xff9f61,24,10},
  {"Oracle","Seeing stars","Future sight","Stop time. Follow a spell with a crit to fire a star beam.",Arcanist,0xfcefb5,20,8},
  {"Runesmith","Twin seals","Spell blades","Cycle schools. Fire after a cast to cut two icy runes in the air.",Arcanist,0x88d9f3,21,8},
  {"Dreamcaller","Sleepwalker","Shadow magic","Bind your foes. Cast and use Nova to raise a column of night.",Arcanist,0xddacff,22,8},
  {"Cartographer","Star map","Spell travel","Recover mana by switching spells. Shoot then cast to map a gravity ridge.",Arcanist,0xcba2ff,20,8},
  {"Machinist","Walking gun","Sentries","Deploy a gun. Reload and crit for a walking support cannon.",Gunner,0xffc589,23,10},
  {"Bombsmith","Cluster fuse","Blast traps","Scatter mines. Shoot and trigger Nova for an electric barricade.",Gunner,0x91bbff,22,8},
  {"Automaton","Overclock","Arc machines","Reload for a turret salvo. Follow with a spell for a machine beam.",Gunner,0x7fa7ff,22,10},
  {"Clockmaker","Rewind spring","Cooldowns","Store damage in time. Reload and evade to unwind a frost spiral.",Arcanist,0x9bdbff,21,8},
  {"Shipwright","Moving port","Water guns","Deploy a turret. Reload and strike to launch a soaking skiff.",Gunner,0x5cddcc,24,10},
#include "VocationSeasRoster.inl"
 };
 static_assert(sizeof(Roster)/sizeof(*Roster)==Count);
 constexpr bool Valid(int Id){return Id>=0&&Id<Count;}
 constexpr int Base(int Id){return Valid(Id)?Roster[Id].Base:Gunner;}
 constexpr int Effective(int Id,int Spec){
  return Valid(Id)&&Spec==Base(Id)?Id:Spec>=0&&Spec<Bases?Spec:int(Gunner);
 }
 constexpr int Caps[Rows]={2,2,2,2,1,1};
 constexpr int Threshold[Rows]={0,1,3,5,8,11};
 constexpr int Levels[Budget]={1,2,3,5,7,10,14,18,23,29,36,44,53,63,75,90,110,140,180,225};
 constexpr int Points(int Level){
  int N=0;
  while(N<Budget&&Levels[N]<=Level)++N;
  return N;
 }
 constexpr int Rank(Code V,int N){
  return V>=0&&N>=0&&N<Nodes?int((V>>(2*N))&3):0;
 }
 // Three independent 3-bit focus pins. Zero follows the highest learned
 // node. A short or pre-1.2.1 save can therefore never strand a path.
 // Saved focus occupies the original 9 low bits. An explicit signature
 // distinguishes form choices from invalid values in pre-1.2.1 saves.
 constexpr int FormMark=0x46200000,FormMask=0x7e00;
 constexpr bool FocusWord(int P){
  if(P>=0&&P<=511)return true;
  if(P<0||(P&~(FormMask|511))!=FormMark||!(P&FormMask))return false;
  for(int C=0;C<Cols;++C)if(((P>>(9+2*C))&3)==3)return false;
  return true;
 }
 constexpr int Shape(int P,int Col){
  return !FocusWord(P)||Col<0||Col>=Cols?0:(P>>(9+Col*2))&3;
 }
 constexpr int PutShape(int P,int Col,int Mode){
  if(!FocusWord(P)||Col<0||Col>=Cols||Mode<0||Mode>2)return P;
  int Next=((P&~(3<<(9+Col*2)))|(Mode<<(9+Col*2)))&~FormMark;
  return (Next&FormMask)?Next|FormMark:Next;
 }
 constexpr int Root(int Col,int Mode){
  return Col<0||Col>=Cols||Mode<0||Mode>2?-1:Col+Mode*2*Cols;
 }
 constexpr bool CanShape(Code V,int Col,int Mode){
  return Mode==0?(Col>=0&&Col<Cols):Rank(V,Root(Col,Mode))>0;
 }
 constexpr int Pin(int Packed,int Col){
  return !FocusWord(Packed)||Col<0||Col>=Cols?0:(Packed>>(Col*3))&7;
 }
 constexpr int PutPin(int Packed,int Col,int Row){
  if(!FocusWord(Packed)||Col<0||Col>=Cols||Row<-1||Row>=Rows)return Packed;
  return (Packed&~(7<<(3*Col)))|((Row+1)<<(3*Col));
 }
 constexpr int CleanFocus(Code V,int Packed){
  int Out=0;
  for(int C=0;C<Cols;++C){
   const int R=Pin(Packed,C)-1;
   if(R>=0&&R<Rows&&Rank(V,R*Cols+C))Out=PutPin(Out,C,R);
   const int Mode=Shape(Packed,C);
   if(Mode&&CanShape(V,C,Mode))Out=PutShape(Out,C,Mode);
  }
  return Out;
 }
 constexpr int FocusNode(Code V,int Packed,int Col){
  if(Col<0||Col>=Cols)return -1;
  const int R=Pin(Packed,Col)-1;
  if(R>=0&&R<Rows&&Rank(V,R*Cols+Col))return R*Cols+Col;
  for(int Row=Rows-1;Row>=0;--Row)
   if(Rank(V,Row*Cols+Col))return Row*Cols+Col;
  return -1;
 }
 constexpr Code Set(Code V,int N,int R){
  return N<0||N>=Nodes||R<0||R>Caps[N/Cols]?V:(V&~(3LL<<(2*N)))|(Code(R)<<(2*N));
 }
 constexpr int Spent(Code V,int Before=Rows){
  int N=0;
  for(int I=0;I<Before*Cols&&I<Nodes;++I)N+=Rank(V,I);
  return N;
 }
 constexpr int Apex(Code V){
  for(int C=0;C<Cols;++C)if(Rank(V,15+C))return C;
  return -1;
 }
 enum class EBlock:int {None,Unavailable,Full,Points,Earlier,Link,Bridge,Apex};
 // Each skill requires its immediate parent. The bridge also needs a
 // second-tier link to either other branch. One signature apex is allowed.
 constexpr EBlock Check(Code V,int I,int Limit){
  if(V<0||I<0||I>=Nodes)return EBlock::Unavailable;
  const int R=I/Cols,C=I%Cols;
  if(Rank(V,I)>=Caps[R])return EBlock::Full;
  if(Spent(V)>=Limit)return EBlock::Points;
  if(R>0&&!Rank(V,I-Cols))return EBlock::Link;
  if(R==4&&!Rank(V,3+(C+1)%3)&&!Rank(V,3+(C+2)%3))return EBlock::Bridge;
  if(R==5&&Apex(V)>=0)return EBlock::Apex;
  if(Spent(V,R)<Threshold[R])return EBlock::Earlier;
  return EBlock::None;
 }
 constexpr Code Learn(Code V,int N,int Limit){
  return Check(V,N,Limit)==EBlock::None?Set(V,N,Rank(V,N)+1):V;
 }
 // The original 18 nodes occupy bits 0..35. A linear extension needs only
 // a depth and an optional equipped step per branch. The tag distinguishes
 // this from old or corrupted codes. A plain allocation stays byte-identical.
 constexpr int Steps=5,AllRows=Rows+Steps,AllNodes=AllRows*Cols,MaxEcho=10;
 constexpr Code BaseMask=(1LL<<(2*Nodes))-1,EchoTag=0x14bLL<<54;
 constexpr int EchoPoints(int Mastery){return Mastery<3?0:Mastery>=30?MaxEcho:Mastery/3;}
 constexpr bool Tagged(Code V){return V>=0&&(V>>54)==(EchoTag>>54);}
 constexpr int Depth(Code V,int Col){
  return Tagged(V)&&Col>=0&&Col<Cols?int((V>>(36+3*Col))&7):0;
 }
 constexpr int Chosen(Code V,int Col){
  return Tagged(V)&&Col>=0&&Col<Cols?int((V>>(45+3*Col))&7):0;
 }
 constexpr int Used(Code V){return Depth(V,0)+Depth(V,1)+Depth(V,2);}
 constexpr int Echo(Code V,int Col){
  const int D=Depth(V,Col),P=Chosen(V,Col);
  return D>0&&D<=Steps?(P>0&&P<=D?P:D)-1:-1;
 }
 constexpr bool Gate(Code V,int Col){
  return Col>=0&&Col<Cols&&Rank(V,12+Col)&&Apex(V)>=0;
 }
 constexpr Code WriteEcho(Code V,int Col,int D,int P){
  if(Col<0||Col>=Cols||D<0||D>Steps||P<0||P>D||V<0)return V;
  const int Shift=Col*3;
  const Code Bits=((7LL<<36)|(7LL<<45))<<Shift;
  const Code Result=(V&~Bits)|EchoTag|((Code(D)<<36|Code(P)<<45)<<Shift);
  return Used(Result)?Result:Result&BaseMask;
 }
 constexpr Code SelectEcho(Code V,int Col,int Step){
  return Step< -1||Step>=Depth(V,Col)?V:WriteEcho(V,Col,Depth(V,Col),Step+1);
 }
 constexpr int Trained(Code V,int N){
  if(N<Nodes)return Rank(V,N);
  return N<AllNodes&&Depth(V,N%Cols)>N/Cols-Rows?1:0;
 }
 constexpr Code Grow(Code V,int N,int PointsLeft,bool Route=false){
  if(N<Nodes||N>=AllNodes||!Gate(V,N%Cols)||PointsLeft>MaxEcho)return V;
  const int C=N%Cols,D=Depth(V,C),End=N/Cols-Rows+1;
  if(D>=End||(!Route&&D+1!=End)||Used(V)+End-D>PointsLeft)return V;
  return WriteEcho(V,C,End,Chosen(V,C));
 }
 constexpr Code Prune(Code V,int N){
  if(N<Nodes||N>=AllNodes||!Trained(V,N))return V;
  const int C=N%Cols,D=N/Cols-Rows,P=Chosen(V,C);
  return WriteEcho(V,C,D,P<=D?P:0);
 }
 constexpr Code Trim(Code V,int Limit,int Extra=MaxEcho){
  if(V<0||(V>BaseMask&&!Tagged(V))||Limit<0)return 0;
  if(Limit>Budget)Limit=Budget;
  Code Result=0;
  for(int N=0;N<Nodes;++N){
   const int R=Rank(V,N);
   if(R>Caps[N/Cols])continue;
   for(int K=0;K<R;++K)Result=Learn(Result,N,Limit);
  }
  if(Tagged(V)){
   if(Extra>MaxEcho)Extra=MaxEcho;
   for(int C=0;C<Cols&&Extra>0;++C){
    if(!Gate(Result,C)||Depth(V,C)>Steps)continue;
    const int D=Depth(V,C)<Extra?Depth(V,C):Extra,P=Chosen(V,C);
    Result=WriteEcho(Result,C,D,P<=D?P:0);
    Extra-=D;
   }
  }
  return Result;
 }
 constexpr bool Legal(Code V,int Limit,int Extra=MaxEcho){
  return V>=0&&Limit>=0&&Limit<=Budget&&Extra>=0&&Extra<=MaxEcho&&Trim(V,Limit,Extra)==V;
 }
 constexpr Code Refund(Code V,int N,int Limit){
  return Rank(V,N)?Trim(Set(V,N,Rank(V,N)-1),Limit):V;
 }
 // A two-path recommendation is a legal prefix at every level. The other
 // column supplies the bridge needed by the first, then the second finisher.
 constexpr Code Plan(int Branch,int Limit){
  if(Branch<0||Branch>=Cols)return 0;
  constexpr int Route[Budget]={0,3,0,6,1,9,4,3,12,6,9,15,7,10,1,4,13,7,10,2};
  const int End=Limit<Budget?Limit:Budget;
  Code Result=0;
  for(int I=0;I<End;++I){
   const int Index=Route[I]/3*3+(Route[I]%3+Branch)%3;
   Result=Learn(Result,Index,End);
  }
  return Result;
 }
 constexpr Code CompletePath(int Branch,int Limit,int Extra){
  Code Out=Plan(Branch,Limit);
  if(!Out||Extra<=0)return Out;
  for(int K=0;K<Cols;++K)
   for(int I=0;I<Steps;++I)Out=Grow(Out,Nodes+I*Cols+(Branch+K)%Cols,Extra);
  return Out;
 }
 constexpr bool Routes(){
  for(int C=0;C<Cols;++C)for(int L=0;L<=Budget;++L){
   const Code V=Plan(C,L);
   if(!Legal(V,L)||Spent(V)!=L||Apex(V)!=(L>=12?C:-1))return false;
  }
  return true;
 }
 static_assert(Points(1)==1&&Points(225)==20&&Points(0)==0);
}
