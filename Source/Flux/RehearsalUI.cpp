#include "Rehearsal.h"
#include "Field.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace StudyDesk
{
 const FLinearColor Ink(.005f,.012f,.025f,.974f),Card(.012f,.032f,.051f),
   Trim(.075f,.155f,.21f),Light(.94f,.98f,1.f),Soft(.55f,.72f,.81f),
   Mint(.22f,.97f,.82f),Honey(1.f,.65f,.20f),Orchid(.76f,.60f,1.f);
 const FLinearColor Tones[]={Mint,Honey,Orchid};
 const TCHAR* const Titles[]={TEXT("Break the link"),TEXT("Crossfire"),TEXT("Crack the seal")};
 const TCHAR* const Goals[]={
  TEXT("Stop the repair. Crit, stagger or break the marked plate before it heals its neighbor and fires."),
  TEXT("Shoot the bracketed target. Switch to its partner and hit it with a fresh shot before the floor strike."),
  TEXT("Hit the marked target with a spell and a direct shot in either order. Its shield absorbs 75% until broken.")};
 const TCHAR* const Tips[]={
  TEXT("Try a headshot or cast a stun as the link forms."),
  TEXT("Follow the wire. One volley can only tag one end."),
  TEXT("Alternate spells each round to beat cooldowns.")};
 const TCHAR* const Places[]={TEXT("LEFT"),TEXT("CENTER"),TEXT("RIGHT")};
 static FString Amount(double N){
  return N>=1.e9?FString::Printf(TEXT("%.2fB"),N/1.e9):N>=1.e6?FString::Printf(TEXT("%.2fM"),N/1.e6):
   N>=10000.?FString::Printf(TEXT("%.1fk"),N/1000.):FString::Printf(TEXT("%.0f"),N);
 }
 struct FPage
 {
  AFluxHUD& Hud;UCanvas& Canvas;
  float U,X,Y;
  FPage(AFluxHUD& H,UCanvas& C,bool Anchor=false):Hud(H),Canvas(C){
   U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   X=Anchor?0.f:(C.SizeX-U*1280.f)*.5f;Y=Anchor?0.f:(C.SizeY-U*720.f)*.5f;
  }
  void Box(float A,float B,float W,float D,FLinearColor Tone){
   Hud.DrawRect(Tone,X+A*U,Y+B*U,W*U,D*U);
  }
  void Line(float A,float B,float C,float D,FLinearColor Tone,float W=2.f){
   Hud.DrawLine(X+A*U,Y+B*U,X+C*U,Y+D*U,Tone,FMath::Max(U*W,1.f));
  }
  void Text(const FString& Value,float A,float B,float Size,FLinearColor Tone,float Width=1400.f){
   const float Fit=FMath::Min(Size,Width/(.57f*FMath::Max(1,Value.Len())));
   FluxText(&Canvas,Value,X+A*U,Y+(B+(Size-Fit)*.5f)*U,Fit*U,Tone);
  }
  void Emblem(float A,float B,int Study,FLinearColor Tone){
   // Linked diamonds, opposed arrows, split hexagonal ward.
   if(Study==0){
    for(int Side:{-1,1})for(int Up:{-1,1}){
     Line(A+Side*23,B,A+Side*12,B+Up*11,Tone,3);
     Line(A+Side*12,B+Up*11,A+Side,B,Tone,3);
    }
   }else if(Study==1){
    for(int Side:{-1,1}){
     Line(A-19*Side,B+12*Side,A+19*Side,B-12*Side,Tone,3);
     Line(A-19*Side,B-12*Side,A+19*Side,B+12*Side,Tone,3);
     Line(A+19*Side,B+12*Side,A+8*Side,B+12*Side,Tone,3);
     Line(A+19*Side,B+12*Side,A+19*Side,B+2*Side,Tone,3);
    }
   }else for(int Side:{-1,1}){
    Line(A+4*Side,B-16,A+16*Side,B-8,Tone,3);
    Line(A+16*Side,B-8,A+16*Side,B+6,Tone,3);
    Line(A+16*Side,B+6,A+4*Side,B+17,Tone,3);
    Box(A+6*Side-2,B-2,4,4,Tone);
   }
  }
  void Track(float A,float B,float Width,const Rehearsal::FTrack& Value,int Index,FLinearColor Tone){
   const float Step=Width/5;
   for(int I=0;I<5;++I){
    const float H=A+I*Step;
    const auto Tint=Value.Won(I)?Tone:Value.FiredAt(I)?FLinearColor(1,.29f,.23f):I==Index?Light:Trim;
    Box(H,B,Step-5,4,Tint);
    if(Value.Won(I)){Line(H+3,B-6,H+7,B-2,Tint);Line(H+7,B-2,H+15,B-10,Tint);}
    if(Value.FiredAt(I)){Line(H+3,B-10,H+11,B-2,Tint);Line(H+3,B-2,H+11,B-10,Tint);}
   }
  }
 };
 static FString Coach(const Rehearsal::FTrack& S){
  if(S.Stops()==5)return S.Lost>1?TEXT("All cues stopped. Dodge to protect your health."):TEXT("All five stopped. Try matching this with a second kit.");
  if(S.NearMiss&&S.Study==1)return TEXT("One end landed. Switch to the second bracket.");
  if(S.NearMiss&&S.Study==2)return TEXT("Half a seal landed. Mix a gun hit with spell damage.");
  return Tips[S.Study];
 }
}

void FRehearsal::Draw(AFluxHUD& H,AField& F,UCanvas& C)const
{
 using namespace StudyDesk;
 if(F.Loom.Board.Active){F.Loom.Draw(H,F,C);return;}
 FPage D(H,C);
 const auto& Desk=F.Proof;
 const auto& Live=Desk.Current;
 const auto Tint=Tones[Study];
 D.Box(34,24,1212,672,Ink);D.Box(34,24,1212,3,Tint);
 D.Text(TEXT("EXPEDITION    /    PROOFROOM    /    SESSION ONLY"),64,43,16,Tint);
 D.Text(TEXT("The Rehearsal"),62,62,38,Light);
 D.Text(TEXT("35 seconds    /    5 cues    /    No XP or saves"),724,51,19,Light,470);
 D.Text(TEXT("VIEW / BACKSPACE    Leave range"),853,79,17,Soft);
 for(int I=0;I<3;++I){
  const bool Picked=I==Study;
  const int X=64+388*I;
  const auto Tone=Picked?Ink:Tones[I];
  D.Box(X,123,376,63,Picked?Tint:Card);
  D.Emblem(X+43,154,I,Tone);
  D.Text(Titles[I],X+83,139,25,Picked?Ink:Light);
  if(Picked)D.Box(X+346,148,10,10,Ink);
 }
 D.Text(Goals[Study],65,200,19,Light,1150);
 D.Text(FString::Printf(TEXT("Next    /    %s    +    %s    /    %s    +    %s"),Crew::Name(F.P->Hero),F.P->Gun(Desk.Preview).Name,
   F.P->SpellName(F.P->SpellSlot(0)),F.P->SpellName(F.P->SpellSlot(1))),65,238,19,Soft,838);
 D.Text(TEXT("LB / RB    Q / E    Family"),940,238,18,Mint);
 for(int I=0;I<2;++I){
  const float X=64.f+582*I;
  const auto Color=I?Honey:Mint;
  const auto& S=Scores[I];const auto& T=Desk.Runs[I].Score;
  const bool Next=Side==I;
  D.Box(X,277,570,240,Card);
  D.Box(X,277,570,Next?4:1,Next?Color:Trim);
  D.Box(X+18,295,35,35,Next?Color:Trim);
  D.Text(I?TEXT("B"):TEXT("A"),X+28,300,20,Next?Ink:Light);
  D.Text(Next?TEXT("RECORD HERE"):TEXT("REFERENCE"),X+66,303,16,Color);
  if(!S.Done||!F.ProofKits.IsValidIndex(I)||!F.ProofKits[I]){
   D.Text(TEXT("No completed drill"),X+20,353,25,Light);
   D.Text(Next?TEXT("Play all 35 seconds to set this result."):TEXT("Select the other slot with X before starting."),X+20,402,19,Soft);
   D.Text(Next?Tips[Study]:TEXT("Compare the same drill with different equipment."),X+20,459,17,Color,518);
   continue;
  }
  auto* Kit=F.ProofKits[I].Get();
  D.Text(Titles[S.Study],X+247,301,18,Light,205);
  D.Text(FString::Printf(TEXT("%d / 5"),S.Stops()),X+482,298,22,Color);
  D.Text(FString::Printf(TEXT("%s   /   %s   /   %s + %s"),Crew::Name(Kit->Hero),Kit->Gun().Name,
    Kit->SpellName(Kit->SpellSlot(0)),Kit->SpellName(Kit->SpellSlot(1))),X+20,337,17,Soft,528);
  D.Track(X+20,370,532,S,-1,Color);
  const TCHAR* Keys[]={TEXT("EFFECTIVE DPS"),TEXT("PLATES"),TEXT("HP LOST"),TEXT("ACCURACY")};
  const FString V[]={T.RateLabel(),FString::FromInt(S.Shattered),Amount(S.Lost),
    T.Shots?FString::Printf(TEXT("%.0f%%"),T.Accuracy()):FString(TEXT("--"))};
  for(int K=0;K<4;++K){
   const float J=X+20+K*133;
   D.Text(Keys[K],J,384,15,Soft);
   D.Text(V[K],J,402,22,Light,124);
  }
  D.Text(FString::Printf(TEXT("Spell damage  %s    /    Loom  %d    Wake  %d    Frame  %d"),*Amount(T.Spells),S.EchoHits,S.WakeUses,S.FrameUses),X+20,438,16,Soft,528);
  D.Text(Coach(S),X+20,474,18,Color,528);
 }
 FString Text=TEXT("Damage counts plate HP removed. Overkill and hits after 35s are excluded.");
 if(Scores[0].Done&&Scores[1].Done){
  Text=Scores[0].Study==Scores[1].Study?
    FString::Printf(TEXT("B minus A     /     Stops  %+d      Effective DPS  %+.1f      HP lost  %+.0f"),Scores[1].Stops()-Scores[0].Stops(),
      Desk.Runs[1].Score.DisplayRate()-Desk.Runs[0].Score.DisplayRate(),Scores[1].Lost-Scores[0].Lost):
    FString(TEXT("Different drills. Match the drill to compare results."));
 }
 if(Aborted)Text=TEXT("Run reset. Your previous results are safe. Start again with the new kit.");
 if(Live.Live())Text=TEXT("Paused. B resumes. Starting, replaying or changing the kit ends this attempt.");
 D.Text(Text,65,534,18,Tint,1150);
 D.Box(65,572,1150,1,Trim);
 D.Text(TEXT("LEFT / RIGHT   Drill"),65,591,18,Light);
 D.Text(TEXT("X   Record slot"),323,591,18,Light);
 D.Text(TEXT("Y / R   Replay result"),551,591,18,Scores[Side].Done?Light:Soft);
 D.Text(TEXT("MENU / TAB   Edit kit"),899,591,18,Light);
 D.Text(Side?TEXT("A / ENTER   Start B"):TEXT("A / ENTER   Start A"),65,635,20,Tint);
 D.Text(Live.Live()?TEXT("B / ESC    Resume"):TEXT("B / ESC    Free practice"),323,636,18,Light);
 D.Text(TEXT("RIGHT / M    Pause"),628,636,18,Soft);
 D.Text(Live.Live()?TEXT("Loom after drill"):TEXT("R3 / G    Try Spell Loom"),899,636,18,Live.Live()?Soft:Mint);
}

void FRehearsal::Score(AFluxHUD& H,AField& F,UCanvas& C)const
{
 using namespace StudyDesk;
 FPage D(H,C,true);
 const auto& S=F.Proof.Current;
 const auto Color=Tones[Run.Study];
 const int I=Run.Index(S.Elapsed);
 if(I<0)return;
 const bool Success=Run.Won(I);
 const bool End=Run.FiredAt(I)||Success;
 D.Box(30,28,318,214,Ink);D.Box(30,28,4,214,Color);
 D.Text(S.Live()?FString::Printf(TEXT("%s   /   %.1fs"),F.Proof.Slot?TEXT("B"):TEXT("A"),Rehearsal::Duration-S.Elapsed):FString(TEXT("FREE PRACTICE")),48,41,18,Color);
 D.Text(Titles[Run.Study],48,67,23,Light);
 if(!S.Live()){
  D.Text(TEXT("Test your current build freely."),48,109,17,Soft);
  D.Text(TEXT("MENU / TAB    Change kit"),48,138,17,Soft);
  D.Text(TEXT("LT + UP / G    Spellbook"),48,165,17,Soft);
 }else{
  D.Track(48,110,285,Run,I,Color);
  const bool First=(Run.Weapons&(1<<I))!=0,Cast=(Run.Magic&(1<<I))!=0;
  const auto* Instruction=Run.Study==0?TEXT("Crit, stun or break"):Run.Study==1?(First?TEXT("Hit second"):TEXT("Hit first")):
   Cast?TEXT("Fire here"):First?TEXT("Land a spell"):TEXT("Spell + gun");
  const FString Order=Success?FString(TEXT("STOPPED")):End?(Run.Study==0?FString(TEXT("DODGE THE BOLT")):FString(TEXT("MOVE OUT OF THE RING"))):
    FString::Printf(TEXT("%s   /   %s"),Places[Run.Next(I)],Instruction);
  D.Text(Order,48,125,19,Success?Mint:End?Honey:Light,284);
  const double Left=Rehearsal::Cutoff-(S.Elapsed-I*Rehearsal::Period);
  if(!End)D.Box(48,152,282.f*float(Left/Rehearsal::Cutoff),4,Left>1?Color:Honey);
  D.Text(FString::Printf(TEXT("Stops  %d    /    Damage  %s"),Run.Stops(),*Amount(S.Damage)),48,166,17,Soft,282);
 }
 D.Box(48,191,280,1,Trim);
 D.Text(TEXT("RIGHT / M    Rehearsal desk"),48,203,17,Color);
 const auto Text=F.Loom.Status(F);
 if(!Text.IsEmpty()){D.Box(30,247,318,35,Ink);D.Text(Text,48,254,17,Mint,282);}
 const auto& W=F.Trek.Wake.Window;
 if(W.Active||W.Primed){
  const auto Status=W.Active?FString::Printf(TEXT("WAKE    /    %s    %.1fs"),FWake::Name(W.Active),W.Live):
    FString::Printf(TEXT("WAKE    /    Dash    B / CTRL    %.1fs"),W.Ready);
  D.Box(30,285,318,34,Ink);D.Text(Status,48,292,17,Honey,282);
 }
}
