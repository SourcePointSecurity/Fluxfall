#include "Field.h"
#include "Loadout.h"
#include "Hero.h"
#include "Type.h"
#include "Resonance.h"
#include "Engine/Canvas.h"

namespace GuideDesk
{
 static const TCHAR* Tactic(const UFluxSave& D,bool Boss,int Family){
  if(Family==2){
   if(!Boss)return TEXT("Splash the group, then chain the survivors.");
   return D.SpellRank(7,6)?TEXT("Hold aim for the beam, then chain it."):TEXT("Release aim for the beam, then chain it.");
  }
  if(Family==1)return Boss?TEXT("Plant the line. Blast the same target."):TEXT("Pull foes into your storm. Fire up close.");
  if(!Boss)return TEXT("Chain a storm target. Aim during stun.");
  if(D.SpellRank(5,6))return TEXT("Stay in blade range. Aim for a beam.");
  return TEXT("Shoot to launch blades. Aim for a beam.");
 }
 static int NextPoint(const UFluxSave& D){
  const int N=D.ArtBudget(D.Equipped);
  // Mirror the fifteen weapon milestones. QA checks every breakpoint.
  constexpr int Gates[]={2,3,4,5,6,7,8,9,10,11,12,13,20,30,40};
  return N>=0&&N<15?Gates[N]:0;
 }
 static FString Metric(const UFluxSave& S,int I){
  switch(I){
   case 0:return FString::Printf(TEXT("%.0f"),S.DPSFor(S.Equipped));
   case 1:return FString::Printf(TEXT("%d    /    %.2fs"),S.Magazine(),S.ReloadTime());
   case 2:return FString::Printf(TEXT("%.0f"),S.MaxHP());
   case 3:case 4:{
    const int K=S.SpellSlot(I-3);
    return FString::Printf(TEXT("%s    %.1fs"),S.SpellName(K),S.Spell(K).Cooldown);
   }
   case 5:return FString::Printf(TEXT("%.1f"),S.Spell(S.SpellSlot(0)).Cost+S.Spell(S.SpellSlot(1)).Cost);
   case 6:
    for(int N=57;N<60;++N)if(S.Rank(N))return S.Node(N).Name;
    return TEXT("None");
   default:return FString::Printf(TEXT("%d     /     %d     /     %d"),S.Points(0)+S.Points(15),S.ArtPoints(S.Equipped),
    S.SpellPoints(S.SpellSlot(0))+S.SpellPoints(S.SpellSlot(1)));
  }
 }
}

void FLoadoutMenu::GuideDraw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const
{
 if(PairMode){PairDraw(Hud,F,Canvas);return;}
 const auto& P=*F.P;
 const auto* D=F.LoadoutPreview.Get();
 const int Family=P.ArtFamily(P.Equipped);
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float L=(Canvas.SizeX-1280*U)*.5f,T=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor BG(.003f,.009f,.019f,.99f),Card(.012f,.029f,.051f),Tile(.02f,.053f,.086f),Line(.08f,.16f,.22f);
 const FLinearColor White(.94f,.99f,1),Muted(.50f,.68f,.78f),Gold(1,.62f,.2f),Mint(.15f,.91f,.78f),Dark(.005f,.016f,.032f);
 const auto Accent=BossPlan?Gold:Mint;
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){Hud.DrawRect(C,L+X*U,T+Y*U,W*U,H*U);};
 auto Text=[&](const FString& S,float X,float Y,float Height,FLinearColor C,bool Center=false){
  FluxText(&Canvas,S,L+X*U,T+Y*U,Height*U,C,Center);
 };
 auto Fit=[&](const FString& S,float X,float Y,float W,FLinearColor C){
  const float Size=FMath::Clamp(W/(.55f*FMath::Max(S.Len(),1)),15.f,19.f);
  Text(S,X,Y+(19-Size)*.5f,Size,C);
 };
 Hud.DrawRect(BG,0,0,float(Canvas.SizeX),float(Canvas.SizeY));
 Text(TEXT("LOADOUTS    /    EXPEDITION"),43,23,16,Accent);
 Text(TEXT("Build around this gun"),42,41,36,White);
 Text(TEXT("Up / Down    Crew fits"),624,28,17,Accent);
 Text(TEXT("Left / Right    Target"),624,56,17,Muted);
 for(int I=0;I<2;++I){
  const bool On=BossPlan==(I==1);
  const float X=839.f+I*202.f;
  Box(X,32,195,50,On?Accent:Tile);
  Text(I?TEXT("Bosses"):TEXT("Packs"),X+97,46,21,On?Dark:White,true);
 }
 Box(42,104,455,428,Card);Box(42,104,455,4,Accent);
 Text(FString::Printf(TEXT("%s    /    %s"),Crew::Name(P.Hero),*P.CallingName()),63,123,17,Muted);
 Text(P.Gun().Name,61,151,29,White);
 const int Next=GuideDesk::NextPoint(P);
 const int MK=P.GunLevel(P.Equipped);
 Fit(Next?FString::Printf(TEXT("MK %d    /    Next weapon point at MK %d"),MK,Next):
  FString::Printf(TEXT("MK %d    /    All 15 weapon points earned"),MK),63,191,411,Muted);
 const FString Trick=P.WeaponBehavior(P.Equipped);
 Fit(Trick.IsEmpty()?(Family==0?FString(TEXT("Use sustained fire and aim between targets.")):
  Family==1?FString(TEXT("Close the gap and fire from the hip.")):FString(TEXT("Aim for weak points at range."))):Trick,63,223,411,White);
 Box(63,259,410,1,Line);
 if(D){
  const int A=D->SpellSlot(0),B=D->SpellSlot(1);
  const auto* Pair=ArcPair::Rule(A,B);
  Text(Pair?Pair->Name:TEXT("Spell pair"),63,274,24,Accent);
  Fit(Pair?Pair->Effect:TEXT(""),63,304,411,White);
  Text(TEXT("LT + LB   /   1"),63,340,16,Muted);
  Text(D->SpellName(A),63,364,20,White);
  Text(TEXT("LT + RB   /   2"),276,340,16,Muted);
  Text(D->SpellName(B),276,364,20,White);
  Fit(GuideDesk::Tactic(*D,BossPlan,Family),63,410,411,White);
  Fit(TEXT("Hit one foe with both spells within 3s."),63,438,411,Muted);
  Box(63,476,410,1,Line);
  Text(Repath?TEXT("Rebuild this gun's weapon arts"):TEXT("Keep ranks and fill free points"),63,491,19,Repath?Gold:Mint);
 }
 Box(513,104,724,428,Card);
 const int N=Pages();
 Text(Page?TEXT("RANK CHANGES"):TEXT("PREVIEW"),533,121,16,Mint);
 Text(TEXT("EQUIPPED"),807,121,16,Muted);
 Text(TEXT("PROPOSED"),1017,121,16,Gold);
 Text(FString::Printf(TEXT("%d / %d"),Page+1,N),1187,121,16,Muted,true);
 if(!Page&&D){
  static const TCHAR* Titles[]={TEXT("Base DPS"),TEXT("Magazine / reload"),TEXT("Max health"),
    TEXT("Left / cooldown"),TEXT("Right / cooldown"),TEXT("Pair mana cost"),TEXT("Gun capstone"),TEXT("Free skill / gun / spell")};
  for(int I=0;I<8;++I){
   const float Y=156.f+I*38.f;
   if(!(I%2))Box(521,Y-4,708,36,Tile);
   const FString Old=GuideDesk::Metric(P,I),New=GuideDesk::Metric(*D,I);
   Text(Titles[I],533,Y+3,18,Muted);
   Fit(Old,807,Y+3,199,White);Fit(New,1017,Y+3,202,New==Old?White:Mint);
  }
  int ActiveArt=INDEX_NONE;
  for(int I=57;I<60;++I)if(D->Rank(I))ActiveArt=I;
  const int Goal=57+BuildGuide::Route(Family,BossPlan).Goal;
  Fit(ActiveArt==INDEX_NONE?FString::Printf(TEXT("Goal    /    %s     %s"),D->Node(Goal).Name,D->Node(Goal).Effect):
   FString::Printf(TEXT("Equips    /    %s     %s"),D->Node(ActiveArt).Name,D->Node(ActiveArt).Effect),533,467,683,Accent);
  Text(TEXT("DPS includes reloads. Critical hits and firing techniques vary in combat."),533,498,16,Muted);
 }else if(Page){
  for(int I=0;I<9;++I){
   const int J=(Page-1)*9+I;if(!Changes.IsValidIndex(J))break;
   const auto& C=Changes[J];const float Y=156.f+I*41.f;
   if(!(I%2))Box(521,Y-4,708,36,Tile);
   Fit(C.Choice,533,Y+3,260,White);Fit(C.Before,807,Y+3,199,Muted);Fit(C.After,1017,Y+3,202,Mint);
   Text(C.Group,533,Y+22,13,Muted);
  }
 }
 const FString Block=FLoadoutRules::Blocked(F);
 FString Status=Notice;
 if(Status.IsEmpty()){
  if(!Problem.IsEmpty())Status=Problem;
  else if(!Block.IsEmpty())Status=Block;
  else if(FLoadoutRules::Same(Original,Proposed))Status=TEXT("Already equipped. Try another target or rebuild weapon arts.");
  else if(Armed)Status=Repath?TEXT("Replace this gun's arts and apply the proposed skills and spells? All four saved slots stay unchanged."):
   TEXT("Apply this spell pair and rank changes now? All four saved slots stay unchanged.");
  else Status=FString::Printf(TEXT("%d rank %s. Review with LB / RB or Q / E. No currency spent. Saved slots stay unchanged."),Changes.Num(),
    Changes.Num()==1?TEXT("change"):TEXT("changes"));
 }
 Box(42,553,1195,59,Armed?Gold:Tile);Box(42,553,4,59,Armed?White:Accent);
 Fit(Status,62,573,1153,Armed?Dark:White);
 Box(42,631,1195,1,Line);
 Text(Armed?TEXT("A / Enter   Confirm"):TEXT("A / Enter   Apply"),45,651,18,D&&Block.IsEmpty()?Mint:Muted);
 Text(Repath?TEXT("Y / C   Keep current ranks"):TEXT("Y / C   Rebuild gun arts"),321,651,18,Gold);
 Text(TEXT("LB RB / Q E   Review"),721,651,18,White);
 Text(Armed?TEXT("B / Esc   Cancel"):TEXT("B / Esc   Loadouts"),1036,651,18,White);
}
