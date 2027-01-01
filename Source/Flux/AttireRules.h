#pragma once

// The first two catalogs retain their 128-item layout and byte encoding.
// Breakshore appends four designs per body socket and eight unique bands.
namespace FluxAttire
{
 constexpr int Body=14,Fingers=10,Places=Body+Fingers,Cuts=20,Bands=40;
 constexpr int Page=8,BandPage=16,FirstRing=Page*Body,Volume=FirstRing+BandPage;
 constexpr int Prior=2*Volume,Added=4,PriorCuts=Page*2,PriorBands=BandPage*2;
 constexpr int RingStart=Prior+Added*Body,Count=RingStart+2*Added,Tiers=6,Dyes=9,Cloak=12;
 constexpr int Capes=Cuts-Page;
 constexpr int Tracks=3,Cap=3,MaxLevel=12,Points=6;
 enum EStat:int { Guard,Health,Spell,Power,Reload,Haste,Focus,Tempo,Stats };
 constexpr const char* StatNames[]={"Damage blocked","Health","Spell power","Gun power","Reload speed","Spell haste","Mana efficiency","Class power"};
 constexpr const char* TrackNames[]={"Guard","Arcana","Arsenal"};
 constexpr const char* TrackText[]={"Block more damage. Rank 3 grants health.",
   "Stronger spells. Rank 3 lowers mana cost.","Raise gun power. Rank 3 speeds up reloads."};
 constexpr const char* Location[]={"Helmet","Visor","Gorget","Pauldrons","Mail","Cuirass","Bracers","Gauntlets",
  "Belt","Legplates","Greaves","Boots","Cloak","Amulet","Left thumb","Left index","Left middle","Left ring","Left little",
  "Right thumb","Right index","Right middle","Right ring","Right little"};
 constexpr const char* Sets[]={"Breakwater","Heartroot","Starweave","Firewatch","Quickdraw","Hourglass","Deepwell","Highcall",
   "Ashcoil","Rimeshell","Sparkline","Seabound","Sunforge","Nightjar","Thornjaw","Moonglass",
   "Waveglass","Redwake","Foamlark","Stormfin"};
 constexpr const char* BandNames[]={"Seawall","Briarheart","Twin suns","Matchlock","Rook","Daybreak","Wellstone","Beacon",
  "Breaker's oath","Scarlet seal","Eclipse","Dragon tooth","Slipknot","Last light","Night pool","Resonance",
   "Smolder","Hoarfrost","Fulcrum","Salt pearl","Lion sun","Echo vane","Bramble","Dark star",
   "Ash signet","Glacier","Relay pin","Undertow","Morning","Wind song","Hook tooth","Twilight",
   "Sextant","Blood keel","White gull","Arc drift","Pilot star","Hot rivet","Sea feather","Volt ring"};
 constexpr const char* Finish[]={"Original","Ash","Crimson","Lagoon","Indigo","Ochre","Frost","Orchid","Copper"};
 constexpr unsigned Swatches[]={0,0x35414d,0xc7493c,0x1dbca5,0x3659bd,0xe7a443,0xb1e1f0,0xac65cd,0xb86a43};
 constexpr unsigned Hue[]={0xbacada,0x6fea94,0x54beff,0xc78afa,0xffb453,0xff6980};
 constexpr const char* Grade[]={"Common","Uncommon","Rare","Epic","Legendary","Mythic"};
 constexpr const char* Bonuses[]={"Hitting your dash raises a shield.","Finish a reload to heal.",
  "Casting a spell restores mana.","A takedown puts rounds in the magazine.",
  "Reload to refresh your dash.","Dash to cut both spell timers.",
  "Regain mana on a takedown.","Spell casts shorten the operator cooldown.",
  "Reload to prime a burning hit.","Dash to prime a freezing hit.",
  "Cast to prime a charged hit.","A kill primes a soaking hit.",
  "Spell casts raise a shield.","Reload to refresh your pet.",
  "Dash to prime the next melee strike.","A takedown shortens both spell timers.",
  "Dash to refill part of your magazine.","Finish reloading to gain Haste.",
  "Cast a spell to regain health.","A takedown brings your dash back sooner."};
 constexpr const char* SetAmount[]={"3% / 5% HP","2% / 4% HP","3 / 6 mana","5% / 10% mag",
  "0.45 / 0.90 sec","0.3 / 0.6 sec","3 / 6 mana","0.6 / 1.2 sec",
  "12 / 24%","12 / 24%","12 / 24%","12 / 24%","4% / 7% HP","1.2 / 2.4 s","18 / 36%","0.4 / 0.8 s",
  "6 / 12% mag","1.25 / 2.5 s","1.5 / 3% HP","0.5 / 1.0 s"};
 constexpr int StatForSet[]={Guard,Health,Spell,Power,Haste,Reload,Focus,Tempo,
    Power,Health,Spell,Focus,Guard,Haste,Reload,Tempo,Reload,Haste,Health,Tempo};
 constexpr int Triggers[]={0,1,2,3,1,0,3,2,1,0,2,3,2,1,0,3,0,1,2,3};
 constexpr float Cooldowns[]={8,9,5,4,7,6,5,7,5,6,5,6,7,6,6,5,6,7,8,5};
 constexpr const char* Arts[]={"Torch flight","Ice petals","Storm vane","High tide",
    "Sun guard","Wingsong","Hook sweep","Moon gate","Backwash","Wake sail","Lifebuoy","Ground fork"};
 constexpr const char* Actions[]={"Burn nearby enemies.","Freeze the back rank.",
    "Jolt up to four foes.","Soak and stagger a group.",
    "Raise a 16% shield.","Call your pet sooner and gain Haste.",
    "Pin enemies and prime melee.","Refill mana and shorten both spell timers.",
    "Block up to four incoming bolts and reload 12%.","Gain Haste and cut the operator timer by 2.2 s.",
    "Heal 7% and raise an 8% shield.","Jam up to five enemies in a forward arc."};
 constexpr int CapeRest[]={10,11,11,9,12,11,10,12,10,11,13,12};
 constexpr int Inborn[]={Health,Power,Focus,Guard,Haste,Guard,Spell,Reload,Focus,Health,Guard,Reload,Haste,Tempo};
 constexpr int Gates[]={1,3,8,15,27,45};
 constexpr int XP[]={0,60,150,270,420,610,840,1110,1430,1800,2220,2700};
 constexpr bool Valid(int Key){return Key>=0&&Key<Count;}
 constexpr bool LocationOK(int Slot){return Slot>=0&&Slot<Places;}
 constexpr int Options(int Slot){return LocationOK(Slot)?(Slot<Body?Cuts:Bands):0;}
 constexpr int PerPage(int Slot){return Slot<Body?Page:BandPage;}
 constexpr int PageStart(int Slot,int Cut){return Cut/PerPage(Slot)*PerPage(Slot);}
 constexpr int PageSize(int Slot,int Cut){
  const int N=Options(Slot)-PageStart(Slot,Cut);
  return N<PerPage(Slot)?N:PerPage(Slot);
 }
 constexpr int NextPage(int Slot,int Cut){
  if(Cut<0||Cut>=Options(Slot))return -1;
  const int First=PageStart(Slot,Cut),Next=First+PerPage(Slot);
  const int Start=Next<Options(Slot)?Next:0;
  return Start+(Cut-First)%PageSize(Slot,Start);
 }
 constexpr int Item(int Slot,int Cut){
  if(Cut<0||Cut>=Options(Slot))return -1;
  if(Slot<Body&&Cut>=PriorCuts)return Prior+Slot*Added+Cut-PriorCuts;
  if(Slot>=Body&&Cut>=PriorBands)return RingStart+Cut-PriorBands;
  return Slot<Body?Volume*(Cut/Page)+Slot*Page+Cut%Page:
                   Volume*(Cut/BandPage)+FirstRing+Cut%BandPage;
 }
 constexpr bool Ring(int Id){return Valid(Id)&&(Id>=Prior?Id>=RingStart:Id%Volume>=FirstRing);}
 constexpr int SlotOf(int Id){return !Valid(Id)?-1:Ring(Id)?Body:Id>=Prior?(Id-Prior)/Added:Id%Volume/Page;}
 constexpr int CutOf(int Id){
  if(Valid(Id)&&Id>=Prior)return Ring(Id)?PriorBands+Id-RingStart:PriorCuts+(Id-Prior)%Added;
  return !Valid(Id)?-1:Ring(Id)?(Id/Volume)*BandPage+(Id%Volume-FirstRing):
       (Id/Volume)*Page+Id%Page;
 }
 constexpr int Set(int Id){return !Valid(Id)?-1:Id>=Prior?PriorCuts+(Id-Prior)%Added:(Id/Volume)*Page+Id%Page;}
 constexpr int Sound(int Family,int Cue){
  return Family>=PriorCuts&&Family<Cuts&&Cue>=0&&Cue<4?2884+4*(Family-PriorCuts)+Cue:-1;
 }
 constexpr bool OtherBand(int Id){
  return Ring(Id)&&(Id>=Prior?Id>=RingStart+Added:CutOf(Id)%BandPage>=Page);
 }
 constexpr int Primary(int Id){return Valid(Id)?StatForSet[Set(Id)]:-1;}
 constexpr int Member(int SetId,int Index){
  if(SetId<0||SetId>=Cuts||Index<0||Index>=Body+2)return -1;
  if(Index>=Body&&SetId>=PriorCuts)return RingStart+SetId-PriorCuts+(Index-Body)*Added;
  return Index<Body?Item(Index,SetId):Item(Body,(SetId/Page)*BandPage+SetId%Page+(Index-Body)*Page);
 }
 constexpr int Cape(int Id){return SlotOf(Id)==Cloak&&Id>=Volume?Set(Id)-Page:-1;}
 // Keep the 24 worn bytes. Codes 1..128 and 129..144 retain their old
 // meanings. Third-volume designs occupy 145..148 or 145..152 per slot.
 constexpr int Wear(int Id){
  if(!Valid(Id))return 0;
  if(Id>=Prior)return Volume+BandPage+1+CutOf(Id)-(Ring(Id)?PriorBands:PriorCuts);
  return Id<Volume?Id+1:Volume+1+CutOf(Id)-(Ring(Id)?BandPage:Page);
 }
 constexpr int ReadWear(int Slot,int Code){
  if(!LocationOK(Slot)||Code<=0)return -1;
  if(Code<=Volume)return Code-1;
  if(Code>Volume+BandPage){
   if(Code>Volume+BandPage+2*Added)return -1;
   return Item(Slot,(Slot<Body?PriorCuts:PriorBands)+Code-Volume-BandPage-1);
  }
  return Code>Volume+PerPage(Slot)?-1:Item(Slot,PerPage(Slot)+Code-Volume-1);
 }
 constexpr bool Fits(int N,int Id){return Valid(Id)&&Item(N,CutOf(Id))==Id;}
 constexpr int Level(int Value){
  if(Value<0)return 0;
  int At=1;while(At<MaxLevel&&Value>=XP[At])++At;
  return At;
 }
 constexpr int Limit(int Value){return Level(Value)/2;}
 constexpr int Ranks(int V,int Branch){return Branch>=0&&Branch<Tracks&&V>=0&&V<64?(V>>(Branch*2))&3:0;}
 constexpr int Spent(int V){return Ranks(V,0)+Ranks(V,1)+Ranks(V,2);}
 constexpr bool Legal(int V,int Budget){return V>=0&&V<64&&Spent(V)<=Budget&&Budget<=Points;}
 constexpr int Change(int V,int Branch,int Dir,int Budget){
  if(!Legal(V,Budget)||Branch<0||Branch>=Tracks||(Dir!=-1&&Dir!=1))return V;
  const int R=Ranks(V,Branch)+Dir;
  if(R<0||R>Cap||Spent(V)+Dir>Budget)return V;
  return V+Dir*(1<<(2*Branch));
 }
 constexpr int LevelCap(int L){
  int Q=0;while(Q+1<Tiers&&L>=Gates[Q+1])++Q;
  return Q;
 }
 constexpr int Cost(int Id,int Tier){
  if(!Valid(Id)||Tier<0||Tier>=Tiers)return 0;
  constexpr int Rates[]={30,48,76,122,210,365};
  return Rates[Tier]+(Ring(Id)?0:10);
 }
 // A preset remembers the item, dye and tree allocation, never ownership,
 // grade or XP. Empty slots use zero so old builds can remain unspecified.
 constexpr int Pack(int Id,int Dye,int V){return Valid(Id)&&Dye>=0&&Dye<Dyes&&Legal(V,Points)?((Id%Volume)+1)|(Dye<<8)|(V<<12)|((Id/Volume)<<18):0;}
 constexpr int Unpack(int Code){return (Code&255)?(Code&255)-1+((Code>>18)&3)*Volume:-1;}
 constexpr int DyeOf(int Code){return (Code>>8)&15;}
 constexpr int Tree(int Code){return (Code>>12)&63;}
 constexpr bool Shape(int Slot,int Code){
  return LocationOK(Slot)&&(Code==0||(Code>0&&Fits(Slot,Unpack(Code))&&Pack(Unpack(Code),DyeOf(Code),Tree(Code))==Code));
 }
 constexpr bool ValidKit(const int* List,int Size){
  if(Size!=Places||!List)return false;
  unsigned long long Rings=0;
  for(int I=0;I<Places;++I){
   const int Code=List[I];
   if(!Shape(I,Code))return false;
   if(Code&&I>=Body){
    const auto Bit=1ull<<CutOf(Unpack(Code));
    if(Rings&Bit)return false;
    Rings|=Bit;
   }
  }
  return true;
 }
 // All modifiers use per-mille units. Values are summed first, then capped
 // once so a change of slot order cannot alter the result.
 struct FBenefits
 {
  int Value[Stats]{};
  int Pieces[Cuts]{};
  int Worn=0;
  constexpr void Add(int Key,int Tier,int Experience,int V){
   if(!Valid(Key)||Tier<0||Tier>=Tiers||Experience<0||!Legal(V,Limit(Experience)))return;
   const int Family=Set(Key);
   const bool Band=Ring(Key);
   ++Worn;++Pieces[Family];
   Value[Primary(Key)]+=Band?2+Tier/2+Level(Experience)/5:4+Tier+Level(Experience)/3;
   Value[Band?(Primary(Key)+(OtherBand(Key)?5:1))%Stats:Inborn[SlotOf(Key)]]+=Band?1+Tier/3:2+Tier/2;
   constexpr int Main[3]={Guard,Spell,Power},Extra[3]={Health,Focus,Reload};
   for(int I=0;I<Tracks;++I){
    const int R=Ranks(V,I);
    Value[Main[I]]+=R;
    if(R==Cap)Value[Extra[I]]+=Band?1:2;
   }
  }
  constexpr int Get(int S)const{
   constexpr int Ceil[]={100,130,135,115,125,110,120,120};
   return S<0||S>=Stats?0:Value[S]>Ceil[S]?Ceil[S]:Value[S];
  }
  constexpr float Gain(int S)const{return 1.f+.001f*Get(S);}
  constexpr float Reduce(int S)const{return 1.f-.001f*Get(S);}
  constexpr int Bonus(int S)const{return S<0||S>=Cuts?0:Pieces[S]>=6?2:Pieces[S]>=3?1:0;}
 };
 struct FDrop {int Id=-1,Tier=-1,Experience=0,Ranks=0;bool First=false,Improved=false;};
 constexpr unsigned Mix(unsigned V){
  V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);
 }
 constexpr bool Due(int Kills,bool Major){return Kills>0&&(Kills==3||Kills==8||Kills%19==0||Major);}
 constexpr int RollTier(unsigned V,int Operator,bool Major){
  const int Luck=V%1000u;
  int Q=Luck<9?5:Luck<51?4:Luck<164?3:Luck<361?2:Luck<629?1:0;
  const int Top=LevelCap(Operator);
  if(Major&&Q<Top-1)Q=Top-1;
  return Q<Top?Q:Top;
 }
 // The bag has 320 entries. An odd stride still needs to avoid a factor
 // of five to see every item before settling for an owned duplicate.
 constexpr int Stride(unsigned Draw){
  const int Odd=1+2*int((Draw>>21)%(Count/2));
  return Odd%5?Odd:Odd+2;
 }
 static_assert(Count==320&&Places==24&&Item(23,15)==127&&Item(23,31)==255);
 static_assert(Item(0,16)==256&&Item(13,19)==311&&Item(14,32)==312&&Item(23,39)==319);
 static_assert(Wear(256)==145&&Wear(311)==148&&Wear(319)==152&&ReadWear(23,Wear(319))==319);
 static_assert(ReadWear(0,137)==-1&&ReadWear(0,149)==-1&&ReadWear(14,153)==-1);
 static_assert(Unpack(Pack(319,8,15))==319&&Set(Member(19,15))==19&&Sound(19,3)==2899);
 static_assert(Capes==12&&sizeof(Arts)/sizeof(*Arts)==Capes&&sizeof(Actions)/sizeof(*Actions)==Capes&&sizeof(CapeRest)/sizeof(*CapeRest)==Capes);
 static_assert(Item(13,7)==111&&Item(0,8)==128&&Item(13,15)==239&&Item(14,16)==240);
 static_assert(sizeof(Sets)/sizeof(*Sets)==Cuts&&sizeof(Bonuses)/sizeof(*Bonuses)==Cuts&&
    sizeof(SetAmount)/sizeof(*SetAmount)==Cuts&&sizeof(Cooldowns)/sizeof(*Cooldowns)==Cuts&&
    sizeof(StatForSet)/sizeof(*StatForSet)==Cuts&&sizeof(Triggers)/sizeof(*Triggers)==Cuts);
 static_assert(Unpack(Pack(255,8,15))==255&&ReadWear(23,Wear(255))==255&&Wear(255)<256);
 static_assert(Set(Member(15,15))==15&&Set(Item(14,8))==0&&Set(Item(14,24))==8);
 static_assert(Fits(14,Item(23,0))&&!Fits(1,Item(2,0)));
 static_assert(sizeof(Location)/sizeof(*Location)==Places&&sizeof(BandNames)/sizeof(*BandNames)==Bands);
 static_assert(sizeof(XP)/sizeof(*XP)==MaxLevel);
}
