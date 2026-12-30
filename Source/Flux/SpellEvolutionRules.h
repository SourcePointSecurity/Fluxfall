#pragma once

// Independent from the nine original perks, their budget and their rank
// encoding. Three rows in nine bits. 0 = empty, 1..3 = left, 4..6 = right.
// 7 is reserved. Earlier save data loads with zero in every school.
namespace SpellEvo
{
 inline constexpr int Schools=8,Rows=3,Sides=2,Nodes=Rows*Sides,MaxRank=3;
 inline constexpr int Thresholds[]={3,4,6,8,10,14,18};
 inline constexpr int Capacity=int(sizeof(Thresholds)/sizeof(*Thresholds));
 inline constexpr int MaxMK=Thresholds[Capacity-1];
 inline constexpr int Unlock[]={3,6,10};
 inline constexpr int Limit=(1<<(3*Rows))-1;
 inline constexpr int MaxContacts=5;
 inline constexpr double ReplyTime=4.5,ReplyRadius=550.;
 constexpr bool Valid(int Id){return Id>=0&&Id<Schools;}
 constexpr bool Row(int R){return R>=0&&R<Rows;}
 constexpr bool Node(int N){return N>=0&&N<Nodes;}
 constexpr int Budget(int MK){
  int Result=0;
  for(int I:Thresholds)Result+=int(MK>=I);
  return Result;
 }
 constexpr int Next(int MK){return Budget(MK)<Capacity?Thresholds[Budget(MK)]:0;}
 constexpr int MinXP(int MK){
  return MK>1&&MK<=MaxMK?10*(MK-1)*(MK+2):0;
 }
 constexpr int Raw(int Code,int R){return Code>=0&&Code<=Limit&&Row(R)?(Code>>(R*3))&7:0;}
 constexpr int Side(int Code,int R){
  const int Part=Raw(Code,R);
  return Part>0&&Part<=6?(Part-1)/3:-1;
 }
 constexpr int Rank(int Code,int R){
  const int Part=Raw(Code,R);
  return Part>0&&Part<=6?(Part-1)%3+1:0;
 }
 constexpr int Pick(int Code,int N){return Node(N)&&Side(Code,N/2)==N%2?Rank(Code,N/2):0;}
 constexpr int Spent(int Code){return Rank(Code,0)+Rank(Code,1)+Rank(Code,2);}
 constexpr int Place(int Code,int R,int Which,int Points){
  if(!Row(R)||Which<0||Which>=Sides||Points<0||Points>MaxRank)return Code;
  const int Mask=7<<(3*R);
  return (Code&~Mask)|((Points?Points+Which*3:0)<<(3*R));
 }
 constexpr int Clean(int Code,int MK){
  if(Code<0||Code>Limit)return 0;
  int Out=0,Left=Budget(MK);
  for(int R=0;R<Rows&&Left>0;++R){
   if(MK<Unlock[R]||!Rank(Code,R))break;
   const int Keep=Rank(Code,R)>Left?Left:Rank(Code,R);
   Out=Place(Out,R,Side(Code,R),Keep);
   Left-=Keep;
  }
  return Out;
 }
 constexpr bool Legal(int Code,int MK=MaxMK){return Code==Clean(Code,MK);}
 constexpr int Required(int Code){
  if(!Legal(Code))return -1;
  if(!Code)return 0;
  for(int MK:Thresholds)if(Legal(Code,MK))return MK;
  return -1;
 }
 enum class EStep:unsigned char {Bad,Locked,Prior,Empty,Full,Learn,Raise,Swap};
 constexpr EStep Step(int Code,int MK,int N){
  if(!Node(N)||!Legal(Code,MK))return EStep::Bad;
  const int R=N/2;
  if(MK<Unlock[R])return EStep::Locked;
  if(R&&!Rank(Code,R-1))return EStep::Prior;
  if(Side(Code,R)>=0&&Side(Code,R)!=N%2)return EStep::Swap;
  if(Rank(Code,R)>=MaxRank)return EStep::Full;
  if(Spent(Code)>=Budget(MK))return EStep::Empty;
  return Rank(Code,R)?EStep::Raise:EStep::Learn;
 }
 constexpr int Train(int Code,int MK,int N){
  const auto S=Step(Code,MK,N);
  if(S==EStep::Learn||S==EStep::Raise)return Place(Code,N/2,N%2,Pick(Code,N)+1);
  if(S==EStep::Swap)return Place(Code,N/2,N%2,Rank(Code,N/2));
  return Code;
 }
 constexpr int Refund(int Code,int N){
  if(!Legal(Code)||!Pick(Code,N))return Code;
  return Clean(Place(Code,N/2,N%2,Pick(Code,N)-1),MaxMK);
 }
 // A locked node still previews its first rank. This deliberately produces
 // an illustration, never a valid grant or a change to the user's draft.
 constexpr int Illustrate(int Code,int N){
  if(!Node(N))return 0;
  int Out=Clean(Code,MaxMK);
  for(int I=0;I<N/2;++I)if(!Rank(Out,I))Out=Place(Out,I,0,1);
  int Level=Rank(Out,N/2);
  if(!Level)Level=1;
  if(Pick(Out,N)&&Level<MaxRank&&Spent(Out)<Capacity)++Level;
  return Place(Out,N/2,N%2,Level);
 }
 struct FChoice
 {
  const char* Name;
  const char* Text;
 };
 struct FBook
 {
  unsigned Color;
  FChoice Move[2],Trick[2],Final[2];
 };
 // Each first-row form has a distinctive footprint. The second row changes
 // that footprint, timing or direction. Third row is a solo test or a link.
 inline constexpr FBook Books[]={
  {0x77dfff,
   {{"Switchyard","A pair of live rails cross at the target. Strikes downrange, then across."},
    {"Delta relay","Three conductors close a triangle around the impact. Catch enemies on its edges."}},
   {{"Phase shift","Turn the circuit 45 degrees. Enemies stay charged for 1 / 1.5 / 2 s."},
    {"Long lead","Extend each wire by 12 / 21 / 30%. The current jumps sooner."}},
   {{"Ground loop","Catch two enemies to cut lightning recovery by 0.5 / 0.8 / 1.1 s."},
    {"Spark gap","Link to send a second bolt between the two impacts, catching the whole lane."}}},
  {0xff8155,
   {{"Kiln wheel","A wheel of fire opens in three rings. Hit enemies as the rim sweeps past."},
    {"Split flue","Twin jets fork beyond the target. Shoot at the front of a group."}},
   {{"Blast doors","Spread the flames. Push movable enemies back 65 / 95 / 125 cm."},
    {"Inward flare","Run the ignition in reverse. Draw enemies inward 80 / 120 / 160 cm."}},
   {{"Hearth guard","Catch a foe below half health for a shield worth 3 / 5 / 7% of max HP."},
    {"Kiln seam","Link to burst along a line across the second impact. Aim at the center of a row."}}},
  {0x8bf7ff,
   {{"Glacier run","Three ice shelves step back toward you. Cast beyond the pack."},
    {"Hail cups","Three clusters of hail fall across the target from side to side."}},
   {{"Driven snow","Drive the pattern away from you by 0.5 / 1 / 1.5 m per step."},
    {"Thaw line","Widen each hit and extend the chill to 1.6 / 2 / 2.4 s."}},
   {{"Melt pool","Hit a chilled enemy to recover 4 / 6 / 8 mana."},
    {"Cold snap","Link to chill a ring around the second impact. Aim just off center."}}},
  {0x6ef5a7,
   {{"Pincer hunt","Two hunting paths sweep around the target and close like jaws."},
    {"Den watch","Claws rake the space between you and the target in a broad returning arc."}},
   {{"Wolf trail","Shift the hunt toward you. Foes below half HP take 12 / 18 / 24% extra damage."},
    {"Pack leader","Enlarge the hunt. Stagger ordinary enemies for 0.2 / 0.3 / 0.4 s."}},
   {{"Stay close","Catch an enemy within 6 m of you to recover 2 / 3 / 4% of max HP."},
    {"Full chase","Link to send two converging packs through the second target."}}},
  {0x41e1d6,
   {{"Sinkhole","A rotating undertow tightens around the impact. Draw enemies into the eye."},
    {"Twin wakes","Two currents run away from each other along your casting line."}},
   {{"Keel drag","Turn the current across the lane. Drag foes inward 95 / 135 / 175 cm."},
    {"Foam crest","Reach farther and knock enemies back 60 / 90 / 120 cm."}},
   {{"Open sea","Catch an enemy at 8 m or farther to cut evade recovery by 0.5 / 0.8 / 1.1 s."},
    {"Water lock","Link to slam two waves into the second target from opposite sides."}}},
  {0xc3a0ff,
   {{"Phase cut","Two lunar blades slash diagonally across the target in succession."},
    {"Twin orbit","Two moons circle the target. Sweep enemies off the outer track."}},
   {{"Half turn","Reverse the sweep. Compress the orbit by 10 / 18 / 26% for close targets."},
    {"Long night","Stretch the sweep and charge enemies for 1.1 / 1.6 / 2.1 s."}},
   {{"Lonely moon","Hit exactly one enemy to recover 5 / 8 / 11 mana."},
    {"Dark side","Link for two crescent strikes beyond the second target."}}},
  {0xb5eb68,
   {{"Rose trellis","Three flowers bloom along a row, starting at the center."},
    {"Heartvine","A pair of vines winds down the firing lane. Tag the farthest enemy."}},
   {{"Rose twist","Bend the hedge 45 degrees. Bind ordinary foes for 0.25 / 0.38 / 0.51 s."},
    {"Sliproot","Grow toward the far side and drag enemies 70 / 105 / 140 cm inward."}},
   {{"Seed harvest","Catch two enemies to recover 2 / 3 / 4% of max HP."},
    {"Thorn cage","Link for a triangular cage around the second impact. Enemies on its sides are bound."}}},
  {0xffd16e,
   {{"Noon sweep","A shaft of light sweeps a half circle across the far side of the target."},
    {"Pin focus","A bright rim shrinks in three stages until it burns the center."}},
   {{"Flank flare","Turn light across the lane. Deal 12 / 18 / 24% extra damage at 10 m or more."},
    {"Fast glass","Narrow the light and shorten the sweep by 18 / 28 / 38%."}},
   {{"Clear day","Catch an enemy at 12 m or farther to cut lens recovery by 0.6 / 0.9 / 1.2 s."},
    {"Prism cross","Link to split the light into three axes through the second target."}}}
 };
 static_assert(sizeof(Books)/sizeof(*Books)==Schools);
 inline constexpr const char* Titles[]={"FORM","MOTION","FINISH"};
 constexpr const FChoice& Choice(int Id,int N){
  const auto& B=Books[Valid(Id)?Id:0];const int I=Node(N)?N:0;
  return I<2?B.Move[I]:I<4?B.Trick[I-2]:B.Final[I-4];
 }
 struct FPlan
 {
  int School=-1,Code=0;
  constexpr bool Set()const{return Valid(School)&&Code>0&&Legal(Code);}
  constexpr int Form()const{return Set()?School*2+Side(Code,0):-1;}
  constexpr int Trick()const{return Set()&&Rank(Code,1)?School*2+Side(Code,1):-1;}
  constexpr bool Solo()const{return Set()&&Side(Code,2)==0;}
  constexpr bool Relay()const{return Set()&&Side(Code,2)==1;}
  constexpr int Grade()const{return Rank(Code,0);}
  constexpr int Level()const{return Rank(Code,1);}
  constexpr int Last()const{return Rank(Code,2);}
  constexpr const char* Name(bool Link=false)const{
   return Set()?Choice(School,Link?5:Side(Code,0)).Name:"Base spell";
  }
  constexpr int Sound()const{return Set()?1512+Form():-1;}
  constexpr int Shape(bool Link)const{return Link?(Relay()?16+School:-1):Form();}
  constexpr int Count(bool Link)const{return !Set()?0:Link?(Relay()?3:0):(Grade()==3?5:4);}
  constexpr float Ratio(bool Link)const{
   if(!Set()||(Link&&!Relay()))return 0;
   constexpr float Power[]={.48f,.36f,.84f,.69f,.46f,.54f,.40f,.39f};
   return Power[School]*(Link?.46f+.16f*Last():.78f+.15f*Grade());
  }
  constexpr bool Reverse()const{return Trick()==3||Trick()==10;}
  constexpr double Speed()const{
   if(Trick()==1)return .94-.04*Level();
   if(Trick()==15)return .92-.10*Level();
   return 1.;
  }
  constexpr double Gain()const{
   switch(Trick()){
    case 1:return 1.03+.09*Level();
    case 2:case 7:case 9:case 11:return 1.05+.06*Level();
    case 10:return .98-.08*Level();
    case 15:return 1.-.04*Level();
    default:return 1.;
   }
  }
  constexpr double Turn()const{
   switch(Trick()){
    case 0:case 12:return .7853981633974483;
    case 8:case 14:return 1.5707963267948966;
    default:return 0.;
   }
  }
  constexpr float Reach(bool Link)const{
   return !Set()?0.f:Link?float(ReplyRadius):float(480*Gain());
  }
 };
 struct FContact
 {
  float Life=0,Max=0,Range=0;
  bool Major=false,Cold=false,Forbidden=false;
  constexpr bool Valid()const{return Life>0&&Life<3.e38f&&Max>0&&Max<3.e38f&&!Forbidden;}
  constexpr bool Hurt()const{return Valid()&&Life<Max*.5f;}
 };
 constexpr float Damage(const FPlan& P,float Unit,const FContact& F,bool Link){
  if(!P.Set()||!F.Valid()||!(Unit>0&&Unit<3.e38f))return 0;
  const bool Extra=!Link&&((P.Trick()==6&&F.Hurt())||(P.Trick()==14&&F.Range>=1000));
  const float Bonus=Extra?1.06f+.06f*P.Level():1.f;
  const float LimitHP=F.Max*(F.Major?(Link?.0023f:.0036f):(Link?.10f:.15f));
  const float Value=Unit*P.Ratio(Link)*Bonus;
  return Value>LimitHP?LimitHP:Value;
 }
 struct FStatus
 {
  float Bind=0,Pull=0,Volt=0,Chill=0;
 };
 constexpr FStatus Status(const FPlan& P,bool Link)
 {
  FStatus Out;
  if(!P.Set())return Out;
  if(P.School==2)Out.Chill=Link?1.75f:1.1f;
  if(P.School==4&&P.Form()==8)Out.Pull=-.5f;
  if(Link){
   if(P.School==6)Out.Bind=.55f;
   return Out;
  }
  const int L=P.Level();
  switch(P.Trick()){
   case 0:Out.Volt=.5f+.5f*L;break;
   case 2:Out.Pull=.35f+.3f*L;break;
   case 3:Out.Pull=-.4f-.4f*L;break;
   case 5:Out.Chill=1.2f+.4f*L;break;
   case 7:Out.Bind=.1f+.1f*L;break;
   case 8:Out.Pull=-.55f-.4f*L;break;
   case 9:Out.Pull=.30f+.30f*L;break;
   case 11:Out.Volt=.6f+.5f*L;break;
   case 12:Out.Bind=.12f+.13f*L;break;
   case 13:Out.Pull=-.35f-.35f*L;break;
   default:break;
  }
  return Out;
 }
 struct FGift
 {
  float Health=0,Ward=0,Mana=0,Cool=0,Dash=0;
  constexpr bool Any()const{return Health>0||Ward>0||Mana>0||Cool>0||Dash>0;}
 };
 struct FTally
 {
  int Hits=0;
  bool Wounded=false,Near=false,Far=false,Long=false,Chilled=false,Paid=false;
  constexpr bool Confirm(const FContact& Target,float Actual){
   if(Paid||!Target.Valid()||!(Actual>0&&Actual<3.e38f)||Hits>=MaxContacts)return false;
   ++Hits;
   Wounded|=Target.Hurt();Near|=Target.Range<=600;Far|=Target.Range>=800;Long|=Target.Range>=1200;
   Chilled|=Target.Cold;
   return true;
  }
  constexpr FGift Finish(const FPlan& P,bool Link){
   FGift G;
   if(Paid||Link||!P.Solo()||!Hits)return G;
   Paid=true;
   const int N=P.Last();
   switch(P.School){
    case 0:if(Hits>=2)G.Cool=.2f+.3f*N;break;
    case 1:if(Wounded)G.Ward=.01f+.02f*N;break;
    case 2:if(Chilled)G.Mana=2.f+2.f*N;break;
    case 3:if(Near)G.Health=.01f+.01f*N;break;
    case 4:if(Far)G.Dash=.2f+.3f*N;break;
    case 5:if(Hits==1)G.Mana=2.f+3.f*N;break;
    case 6:if(Hits>=2)G.Health=.01f+.01f*N;break;
    case 7:if(Long)G.Cool=.3f+.3f*N;break;
    default:break;
   }
   return G;
  }
 };
 struct FStamp
 {
  FPlan Plan;
  unsigned Serial=0;
  float Power=0;
  bool Landed=false;
  constexpr bool Fresh()const{return !Landed&&Valid(Plan.School)&&Serial>0&&Power>0&&Power<3.e38f;}
  constexpr bool Take(){if(!Fresh())return false;Landed=true;return true;}
 };
 struct FLink
 {
  FPlan Plan;
  float Power=0;
  unsigned Latest=0;
  double Left=0;
  constexpr bool Live()const{return Plan.Relay()&&Latest&&Left>0;}
  constexpr bool Open(const FStamp& Cast,unsigned Counter){
   if(!Cast.Landed||!Cast.Plan.Relay()||!Cast.Serial||Cast.Serial>Counter||Live())return false;
   Plan=Cast.Plan;Power=Cast.Power;Latest=Counter;Left=ReplyTime;return true;
  }
  constexpr bool Answers(const FStamp& NextCast,double Distance2)const{
   return Live()&&NextCast.Landed&&Valid(NextCast.Plan.School)&&NextCast.Plan.School!=Plan.School&&
    NextCast.Serial>Latest&&Distance2>=0&&Distance2<=ReplyRadius*ReplyRadius;
  }
  constexpr void Age(double Dt){
   if(!(Dt>0&&Dt<1.e9)||!Live())return;
   if(Left<=Dt+1.e-6)*this=FLink{};else Left-=Dt;
  }
 };
 static_assert(Budget(2)==0&&Budget(3)==1&&Budget(6)==3&&Budget(10)==5&&Budget(18)==7);
 static_assert(Clean(0,18)==0&&Clean(1,2)==0&&!Legal(-1)&&!Legal(7));
}
