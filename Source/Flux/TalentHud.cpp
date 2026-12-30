#include "TalentDeck.h"
#include "TrainingMap.h"
#include "Field.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace TalentHud
{
 using namespace FluxTalent;
 const FLinearColor Ink(.003f,.009f,.019f),Base(.008f,.019f,.036f),Panel(.014f,.035f,.063f),
  Rail(.042f,.086f,.127f),Soft(.45f,.61f,.72f),Text(.91f,.95f,1.f),Gold(1,.68f,.2f),
  Fresh(.25f,1,.81f),Rose(1,.4f,.3f),Fog(.2f,.32f,.43f);
 constexpr int Kind[]={Specialization,Operator,Weapon,Spell,Spell,Plate};
 constexpr const TCHAR* Labels[]={
  TEXT("CLASS"),TEXT("OPERATOR"),TEXT("FIREARM"),TEXT("SPELL   A"),TEXT("SPELL   B"),TEXT("ARMOR"),
  TEXT("Core skills"),TEXT("Ascension"),TEXT("Doctrines"),TEXT("Weapon arts"),TEXT("Spellbook"),TEXT("Techniques"),
  TEXT("Pets"),TEXT("Operators"),TEXT("Power paths"),TEXT("Armor rack"),TEXT("Loadouts"),TEXT("Armory")};
 constexpr const TCHAR* Details[]={
  TEXT("Points follow your level. Each class keeps its own choices."),
  TEXT("Every operator gets points from the same collection of boss shards."),
  TEXT("Every gun keeps its own points. Earn more by raising its MK."),
  TEXT("Master a school to earn points. Choices follow it to either slot."),
  TEXT("Master a school to earn points. Choices follow it to either slot."),
  TEXT("Collect matching parts to raise armor rank and earn points."),
  TEXT("Spend character points on the active specialization."),
  TEXT("Continue developing your class with advanced skills."),
  TEXT("Choose a perk for each unlocked doctrine row."),
  TEXT("Improve the equipped weapon with its original MK points."),
  TEXT("Change the two equipped spells and invest in schools."),
  TEXT("Build a chain of actions to trigger a technique in combat."),
  TEXT("Call an ally, choose a role and spend bond points."),
  TEXT("Choose your operator and develop their core power."),
  TEXT("Change how your operator power behaves."),
  TEXT("Wear armor, change its lining or place an order for parts."),
  TEXT("Save a loadout or compare it with the current one."),
  TEXT("Compare, sort and equip guns. Open the forge or the workshop.")};
 int Id(const UFluxSave& P,int Slot){return Owner(P,Kind[Slot],Slot==4?1:0);}
 int Total(const UFluxSave& P){
  int Amount=0;
  for(int I=0;I<6;++I)if(I!=4||Id(P,3)!=Id(P,4))Amount+=Free(P,Kind[I],Id(P,I));
  return Amount;
 }
 FString Detail(const UFluxSave& P,int I){
  switch(I){
   case 6:case 7:case 9:return FString::Printf(TEXT("%d points available"),P.Points((I-6)*15));
   case 8:return FString::Printf(TEXT("%d rows open"),P.Points(30));
   case 10:return FString::Printf(TEXT("%s    /    %s"),P.SpellName(P.SpellSlot(0)),P.SpellName(P.SpellSlot(1)));
   case 11:return TEXT("Conditions and effects");
   case 12:
    if(FieldPet::Valid(P.PetSlot)){
     const int Rank=FieldPet::Level(FieldPet::XP(P,P.PetSlot));
     return FString::Printf(TEXT("Bond %d    /    %d available"),Rank,Rank-FieldPet::Spent(FieldPet::Code(P,P.PetSlot)));
    }
    return TEXT("Choose a companion");
   case 13:return FString::Printf(TEXT("%s    /    %d shards"),Crew::Name(P.Hero),P.Shards);
   case 14:return Crew::Power(P.Hero);
   case 15:return Name(Plate,P.Plate);
   case 16:return TEXT("Save and compare builds");
   case 17:return FString::Printf(TEXT("%d collected    /    %d"),P.Owned.Num(),P.GunCount());
   default:return {};
  }
 }

 struct FPainter
 {
  AFluxHUD& H;
  UCanvas& C;
  const AField& F;
  float Scale,X0,Y0;
  FPainter(AFluxHUD& In,UCanvas& Canvas,const AField& Field):H(In),C(Canvas),F(Field){
   Scale=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   X0=(C.SizeX-1280*Scale)*.5f;Y0=(C.SizeY-720*Scale)*.5f;
  }
  void Box(float X,float Y,float W,float Height,FLinearColor Tint)const{
   H.DrawRect(Tint,X0+X*Scale,Y0+Y*Scale,W*Scale,Height*Scale);
  }
  void Stroke(float X,float Y,float A,float B,float Size,FLinearColor Tint)const{
   H.DrawLine(X0+X*Scale,Y0+Y*Scale,X0+A*Scale,Y0+B*Scale,Tint,Size*Scale);
  }
  void Write(const FString& S,float X,float Y,float Size,FLinearColor Tint,bool Center=false)const{
   FluxText(&C,S,X0+X*Scale,Y0+Y*Scale,Size*Scale,Tint,Center);
  }
  void Lines(const FString& S,float X,float Y,int Length,float Size,FLinearColor Tint)const{
   int A=0,Row=0;
   while(A<S.Len()&&Row<4){
    int End=FMath::Min(S.Len(),A+Length);
    if(End<S.Len()){
     while(End>A&&S[End]!=' ')--End;
     if(End==A)End=A+Length;
    }
    Write(S.Mid(A,End-A),X,Y+(Size+4)*Row,Size,Tint);
    A=End;while(A<S.Len()&&S[A]==' ')++A;
    ++Row;
   }
  }
  void Button(float X,float Y,float W,float Height,const FString& S,FLinearColor Tint,bool Filled=false)const{
   const bool Over=F.Pointer.Over(X,Y,W,Height);
   Box(X,Y,W,Height,Over?Text:Filled?Tint:Rail);
   Write(S,X+W*.5f,Y+(Height-19)*.5f,17,Over||Filled?Ink:Tint,true);
  }
  void Gem(float X,float Y,int R,float Weight,FLinearColor Tint)const{
   Stroke(X,Y-R,X+R,Y,Weight,Tint);Stroke(X+R,Y,X,Y+R,Weight,Tint);
   Stroke(X,Y+R,X-R,Y,Weight,Tint);Stroke(X-R,Y,X,Y-R,Weight,Tint);
  }
  // Small silhouettes are drawn in authored coordinates to stay crisp at all scales.
  void Emblem(int I,float X,float Y,FLinearColor Tint)const{
   auto L=[&](float A,float B,float D,float E){Stroke(X+A,Y+B,X+D,Y+E,2.3f,Tint);};
   switch(I){
    case 0:case 6:case 7:
     L(-12,-9,0,-15);L(0,-15,12,-9);L(-12,-9,-10,7);L(12,-9,10,7);
     L(-10,7,0,15);L(10,7,0,15);L(-6,-2,0,2);L(0,2,6,-2);
     if(I==7){L(-6,-7,0,-3);L(0,-3,6,-7);}break;
    case 1:case 13:
     Gem(X,Y-6,8,2.3f,Tint);L(-14,11,-10,5);L(-10,5,10,5);L(10,5,14,11);L(-14,11,14,11);break;
    case 2:case 9:case 17:
     for(int J=-1;J<=1;++J){
      const int U=J*10,A=J==0?-13:-8;
      L(U-3,10,U-3,A+5);L(U-3,A+5,U,A);L(U,A,U+3,A+5);L(U+3,A+5,U+3,10);L(U+3,10,U-3,10);
     }break;
    case 3:case 4:case 10:
     L(6,-15,-10,1);L(-10,1,1,1);L(1,1,-5,14);L(-5,14,10,-3);L(10,-3,0,-3);L(0,-3,6,-15);break;
    case 5:case 15:
     L(-6,-11,0,-6);L(0,-6,6,-11);L(-6,-11,-15,-8);L(6,-11,15,-8);
     L(15,-8,10,11);L(-15,-8,-10,11);L(-10,11,10,11);L(-7,1,7,1);L(-5,6,5,6);break;
    case 12:
     Gem(X,Y+6,8,3,Tint);Gem(X-10,Y-4,3,2.8f,Tint);Gem(X,Y-10,3,2.8f,Tint);Gem(X+10,Y-4,3,2.8f,Tint);break;
    case 16:
     for(int J=-1;J<=1;++J){L(-9,8*J,13,8*J);Box(X-15,Y+8*J-2,4,4,Tint);}break;
    default:
     L(-12,-8,0,11);L(12,-8,0,11);L(-12,-8,12,-8);Gem(X,Y+11,4,2.5f,Tint);Gem(X-12,Y-8,4,2.5f,Tint);Gem(X+12,Y-8,4,2.5f,Tint);break;
   }
  }
 };
}

void FFluxTalentDesk::Badge(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace TalentHud;
 if(!Available(F)||Active)return;
 FTrainingMap::Badge(HUD,F,C);
 FPainter A(HUD,C,F);
 const int Left=Total(*F.P);
 A.Button(618,38,170,36,Left>0?FString::Printf(TEXT("LT / U   Build +%d"),Left):FString(TEXT("LT / U   Build room")),Gold,true);
}

void FFluxTalentDesk::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 using namespace TalentHud;
 if(!F.P||Index<0||Index>=18)return;
 if(Training){Training->Draw(HUD,F,C);return;}
 const auto& P=*F.P;
 const int K=Plan.PageId,I=Plan.Subject;
 const FPainter A(HUD,C,F);
 A.Box(26,20,1228,687,Ink);A.Box(27,22,1226,615,Base);
 const FLinearColor Accent=Editing?Color(K):Gold;
 A.Box(26,20,1228,2,Rail);A.Box(26,20,241,3,Accent);
 A.Button(871,40,177,48,Editing?TEXT("LB / Q   Prev tree"):TEXT("LB / Q   Previous"),Text);
 A.Button(1058,40,177,48,Editing?TEXT("RB / E   Next tree"):TEXT("RB / E   Next"),Text);
 auto Action=[&](int Slot,const FString& What,FLinearColor Tint,bool Solid=false){
  A.Button(46+199*Slot,651,190,46,What,Tint,Solid);
 };
 Action(5,Discard?TEXT("B / Esc   Discard"):TEXT("B / Esc    Back"),Discard?Rose:Text);
 if(!Editing){
  A.Write(TEXT("BUILD ROOM"),46,34,36,Text);
  A.Write(FString::Printf(TEXT("LEVEL %d      /      %s      +      %s"),P.Level,Crew::Name(P.Hero),*Name(Specialization,P.Spec).ToUpper()),48,77,16,Soft);
  A.Write(TEXT("TRAINING"),598,45,16,Soft);
  A.Write(FString::Printf(TEXT("%d points ready"),Total(P)),598,64,23,Gold);
  A.Write(TEXT("01     /     TRAINING"),46,111,17,Gold);
  A.Write(TEXT("02     /     SKILLS"),448,111,17,Fresh);
  A.Write(TEXT("03     /     CREW & GEAR"),850,111,17,Color(Plate));
  for(int J=0;J<18;++J){
   const float X=45+402*(J/6),Y=141+78*(J%6);
   const bool On=J==Index,Hot=F.Pointer.Over(X,Y,386,69);
   const auto Hue=J<6?Color(Kind[J]):J<12?Fresh:Color(Plate);
   A.Box(X,Y,386,69,On?Hue:Hot?Rail:Panel);
   if(!On)A.Box(X,Y,3,69,Hot?Text:Hue);
   A.Emblem(J,X+34,Y+34,On?Ink:Hue);
   if(J<6){
    const int PageId=Kind[J],SubjectId=Id(P,J);
    const int Have=Free(P,PageId,SubjectId);
    A.Write(Labels[J],X+65,Y+10,15,On?Ink:Hue);
    A.Write(Name(PageId,SubjectId),X+65,Y+29,22,On?Ink:Text);
    if(SubjectId>=0){
     A.Write(FString::Printf(TEXT("+%d"),Have),X+347,Y+21,24,On?Ink:Have?Gold:Soft,true);
     const int n=Points(P,PageId,SubjectId);
     for(int L=0;L<Limit;++L)
      A.Box(X+65+L*21,Y+58,18,3,L<n-Have?(On?Ink:Hue):L<n?(On?Text:Gold):On?Hue*.6f:Rail);
    }
   }else{
    A.Write(Labels[J],X+66,Y+9,22,On?Ink:Text);
    A.Write(Detail(P,J),X+66,Y+37,16,On?Ink:Soft);
   }
  }
  A.Write(Until>F.Clock?Notice:FString(Details[Index]),48,612,18,Until>F.Clock?Gold:Text);
  Action(0,TEXT("A / Enter   Open"),Fresh,true);Action(4,TEXT("Menu / Tab   Resume"),Text);
  FTrainingMap::Invitation(HUD,F,C);
  return;
 }
 if(!Cell(Target)||Index>=6)return;
 const int Used=Spent(Plan.Draft),Left=Plan.Allowance-Used;
 const FString Who=Name(K,I).ToUpper();
 A.Emblem(Index,68,61,Accent);
 A.Write(Who,101,33,Who.Len()>22?27:31,Text);
 A.Write(FString(Labels[Index])+TEXT("    /    ")+Progress(P,K,I),103,72,16,Accent);
 A.Write(FString::Printf(TEXT("%d / %d"),Left,Plan.Allowance),661,32,30,Accent);
 A.Write(TEXT("UNSPENT"),661,72,15,Soft);
 A.Box(46,105,1189,1,Rail);

 // Show the affordable route as a ghost and mark dependent removals separately.
 // No preview mutates the live profile or its equipped gear.
 const bool Own=Has(Plan.Draft,Target);
 const int Ghost=HasRoute&&!Own?Route.Bits&~Plan.Draft:0;
 const int Drop=HasRoute?Plan.Draft&~Route.Bits:0;
 auto CenterX=[](int N){return 164+260*(N%3);};
 auto Top=[](int N){return 169+86*(N/3);};
 for(int J=0;J<3;++J)A.Write(FString(Lane(K,I,J)).ToUpper(),CenterX(J),128,19,Target%3==J?Accent:Soft,true);
 // Horizontal junctions denote free cross-lane routes. Dotted lines lead
 // through the route being inspected, solid lines mark invested branches.
 for(int N=3;N<Nodes;++N){
  const int X=CenterX(N),Y=Top(N);
  const bool Wired=Has(Plan.Draft,N);
  const auto Wire=Wired?Accent:Has(Ghost,N)?(Route.Fits?Fresh:Gold):Rail;
  A.Stroke(X,Y-20,X,Y,Wired?3:2,Wire);
  if(N<12&&N%3!=2)A.Stroke(X,Y-10,X+260,Y-10,1,Rail);
  if(Has(Ghost,N)||Wired)A.Gem(X,Y-10,3,2,Wire);
 }
 for(int N=0;N<Nodes;++N){
  const int X=CenterX(N)-119,Y=Top(N);
  const bool Cap=N>=12,On=N==Target,Hot=F.Pointer.Over(X,Y,238,66);
  const bool In=Has(Plan.Draft,N),New=In&&!Has(Plan.Original,N),Removed=!In&&Has(Plan.Original,N);
  const bool Additional=Has(Ghost,N),Gone=N!=Target&&Has(Drop,N),Reachable=Left>0&&Ready(Plan.Draft,N);
  const auto Paint=Gone?Rose:In?Accent:Additional?(Route.Fits?Fresh:Gold):Reachable?Soft:Fog;
  A.Box(X,Y,238,66,On?Text:Hot?Soft:In||Additional||Removed?Paint:Rail);
  FLinearColor Wash=Accent*.2f;Wash.A=1.f;
  A.Box(X+2,Y+2,234,62,In?Wash:On?Rail:Hot?Panel:Base);
  A.Box(X+3,Y+3,4,60,Paint);
  if(Cap)A.Gem(X+25,Y+33,13,2,Paint);
  A.Gem(X+25,Y+33,Cap?8:9,2,Paint);
  if(In)A.Box(X+22,Y+30,6,6,Paint);
  else if(Additional)A.Box(X+23,Y+31,4,4,Paint);
  const FString Ability=Title(K,I,N);
  A.Write(Ability,X+47,Y+11,Ability.Len()>17?17:19,On||In||Additional?Text:Reachable?Text:Soft);
  const TCHAR* State=Gone?TEXT("LINKED REFUND"):New?TEXT("IN PREVIEW"):In?TEXT("LEARNED"):
    Removed?TEXT("REMOVED"):Additional?(Route.Fits?TEXT("ON ROUTE"):TEXT("NEEDS POINTS")):
    Reachable?TEXT("AVAILABLE"):Cap?TEXT("CAPSTONE"):TEXT("LOCKED");
  A.Write(State,X+47,Y+37,14,Removed?Rose:Paint);
 }
 A.Box(831,118,404,467,Panel);A.Box(831,118,404,3,Accent);
 A.Write(FString::Printf(TEXT("%02d    /    %s"),Target+1,Target>=12?TEXT("CAPSTONE"):Lane(K,I,Target%3)),853,142,16,Accent);
 const auto Heading=Title(K,I,Target);
 A.Write(Heading,852,166,Heading.Len()>17?25:29,Text);
 A.Lines(Description(K,I,Target),854,210,34,19,Text);
 A.Box(853,314,359,1,Rail);
 A.Write(Target>=12?TEXT("ONE CAPSTONE    /    7 EARLIER POINTS"):TEXT("AUTOMATIC ROUTE"),853,330,16,Soft);
 const FString Cost=Own?FString::Printf(TEXT("Refund for %d point%s"),Route.Removed,Route.Removed==1?TEXT(""):TEXT("s")):
  !HasRoute||Spent(Route.Bits)>Limit?FString(TEXT("Choose another path")):
  FString::Printf(TEXT("%d to learn%s"),Route.Added,Route.Removed?TEXT("   /   swap capstone"):TEXT(""));
 A.Write(Cost,852,356,23,Own?Rose:Route.Fits?Fresh:Gold);
 const TCHAR* Info=Own?(Route.Removed>1?TEXT("A refund also removes the marked skills that require this one."):TEXT("Refund this skill to spend the point elsewhere. You can undo before applying.")):
  Target>=12?TEXT("Learn rows 3 and 4 in this lane. A new capstone replaces the old one."):
  TEXT("Selecting this skill adds missing steps on the shortest available path.");
 A.Lines(Info,854,392,40,16,Soft);
 A.Box(853,475,359,1,Rail);
 A.Write(Plan.Dirty()?TEXT("UNSAVED PREVIEW"):TEXT("EQUIPPED BUILD"),853,493,15,Plan.Dirty()?Gold:Fresh);
 A.Write(Subject(P,K,I),853,515,19,Text);
 for(int L=0;L<Limit;++L){
  const auto Fill=L<Used?Accent:L<Plan.Allowance?Gold:Rail;
  A.Box(854+L*36,559,32,6,Fill);
 }
 const FString State=Discard?FString(TEXT("Press Back again to discard edits, or Apply to save them.")):
   Until>F.Clock?Notice:Plan.Dirty()?FString(TEXT("This is a preview. Apply changes to use them in combat.")):
   FString(Details[Index]);
 A.Write(State,47,606,18,Discard?Rose:Until>F.Clock||Plan.Dirty()?Gold:Soft);
 Action(0,Own?TEXT("A / Enter   Refund"):TEXT("A / Enter   Route"),Text);
 Action(1,TEXT("Y / C    Try path"),Gold);
 Action(2,TEXT("X / R    Clear"),Text);
 Action(3,TEXT("View / Bksp   Undo"),Plan.Undoable?Text:Soft);
 Action(4,P.ReadOnly()?TEXT("Preview only"):TEXT("RT / P    Apply"),P.ReadOnly()?Soft:Fresh,Plan.Dirty()&&!P.ReadOnly());
}
