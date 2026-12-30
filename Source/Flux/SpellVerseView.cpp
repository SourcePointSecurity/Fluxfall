#include "SpellVerse.h"
#if FLUX_SPELL_VERSES
#include "SpellVerseArt.h"
#include "SpellVerseDiagram.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace FluxVerses::UI
{
 const FLinearColor Night(.004f,.009f,.020f),Layer(.012f,.025f,.047f),Tile(.022f,.044f,.072f);
 const FLinearColor Hover(.056f,.112f,.165f),Silver(.49f,.67f,.77f),Paper(.93f,.98f,1.f);
 const FLinearColor Gold(1.f,.68f,.21f),Melon(1.f,.32f,.21f),Mint(.23f,.92f,.72f);
 static FLinearColor Hue(int Id){
  const auto Paint=Page(Id).Color;
  return FLinearColor::FromSRGBColor(FColor((Paint>>16)&255,(Paint>>8)&255,Paint&255));
 }
 static FString Words(const char* Phrase){return FString(ANSI_TO_TCHAR(Phrase));}
 struct FCanvasBoard {
  AFluxHUD& H;
  const AField& F;
  UCanvas& C;
  float X0,Y0,U;
  FCanvasBoard(AFluxHUD& HUD,const AField& Field,UCanvas& Canvas):H(HUD),F(Field),C(Canvas){
   U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   X0=(C.SizeX-1280.f*U)*.5f;Y0=(C.SizeY-720.f*U)*.5f;
  }
  void Rect(float X,float Y,float Width,float Height,FLinearColor Ink){
   H.DrawRect(Ink,X0+U*X,Y0+U*Y,U*Width,U*Height);
  }
  void Line(float X,float Y,float ToX,float ToY,float Thickness,FLinearColor Ink){
   H.DrawLine(X0+U*X,Y0+U*Y,X0+U*ToX,Y0+U*ToY,Ink,FMath::Max(.8f,Thickness*U));
  }
  void Text(const FString& Copy,float X,float Y,float Size,FLinearColor Ink,float Width,bool Center=false){
   const float Space=FluxTextWidth(Copy,Size);
   const float Actual=Space>Width&&Space>0?Size*Width/Space:Size;
   FluxText(&C,Copy,X0+U*X,Y0+U*Y,U*Actual,Ink,Center);
  }
  void Wrap(const FString& Copy,float X,float Y,float Size,FLinearColor Ink,float Width,int Count){
   TArray<FString> WordsNow;
   Copy.ParseIntoArrayWS(WordsNow);
   TArray<FString,TInlineAllocator<3>> Lines;
   for(const auto& Word:WordsNow){
    if(!Lines.Num()||(Lines.Num()<Count&&FluxTextWidth(Lines.Last()+TEXT(" ")+Word,Size)>Width))
     Lines.Add(Word);
    else Lines.Last()+=TEXT(" ")+Word;
   }
   for(int I=0;I<Lines.Num();++I)Text(Lines[I],X,Y+I*(Size+2),Size,Ink,Width);
  }
  void Act(FBox Bounds,const FString& Copy,bool Enabled,bool Primary=false){
   const bool Over=Bounds.Hot(F.Pointer);
   const auto Ink=Enabled&&Primary?Gold:Over?Hover:Tile;
   Rect(Bounds.X,Bounds.Y,Bounds.W,Bounds.H,Ink);
   if(Over)Rect(Bounds.X,Bounds.Y+Bounds.H-3,Bounds.W,3,Paper);
   Text(Copy,Bounds.X+Bounds.W*.5f,Bounds.Y+(Bounds.H-20)*.5f,18,
     Enabled?(Primary?Night:Paper):Silver,Bounds.W-24,true);
  }
  void Card(const FDesk& State,int I,FLinearColor Accent){
   const auto Z=Row(I);
   const auto& Book=Page(State.Id);
   const bool Viewed=State.Look==I;
   const bool Active=State.Base==I;
   const bool Available=Allowed(I,State.MK);
   const auto Ink=Viewed?Accent:Silver;
   Rect(Z.X,Z.Y,Z.W,Z.H,Viewed?Hover:Z.Hot(F.Pointer)?Tile:Layer);
   Rect(Z.X,Z.Y,4,Z.H,Viewed?Accent:Active?Gold:Tile);
   if(Viewed)for(const auto Start:{Z.Y,Z.Y+Z.H-2})Rect(Z.X,Start,Z.W,2,Accent);
   const auto Name=I?Words(Book.Name)+TEXT("   /   ")+Words(Option(State.Id,I)):FString(F.P->SpellName(State.Id));
   const auto Badge=Active?FString(TEXT("ACTIVE")):!Available?FString::Printf(TEXT("MK %d"),Need(I)):
    I?FString(TEXT("OPEN")):FString(TEXT("ORIGINAL"));
   Text(Name,Z.X+18,Z.Y+10,23,Viewed?Ink:Paper,338);
   Text(Badge,Z.X+402,Z.Y+15,16,Active?Gold:Available?Silver:Melon,95,true);
   Wrap(Words(I?Book.Rule[I-1]:Book.Original),Z.X+18,Z.Y+44,18,Viewed?Paper:Silver,Z.W-39,3);
  }
  void Actor(float X,float Y,bool Friend,bool Lit,bool Marked,double Walk,FPoint Aim){
   const auto Ink=Friend?Mint:Lit?Gold:Paper;
   // A small pose in mid-stride. Red shoulders on hostile dummies,
   // a mint cape on the operator and orange feet on a confirmed hit.
   Rect(X-11,Y+7,22,4,Night);
   const float Step=float(4.2*Walk);
   Line(X-3,Y,X-6-Step,Y+8,3,Ink);Line(X+3,Y,X+6+Step,Y+8,3,Ink);
   if(Friend)Line(X-6,Y-11,X-13,Y+4,5,Mint);
   Rect(X-9,Y-13,18,13,Night);Rect(X-7,Y-12,14,11,Ink);
   Rect(X-5,Y-24,10,10,Night);Rect(X-4,Y-23,8,7,Ink);
   Rect(X-10,Y-11,20,4,Friend?Mint:Melon);Rect(X-4,Y-21,8,2,Friend?Night:Melon);
   if(Friend)Line(X+4,Y-6,X+4+20.f*float(Aim.X),Y-6+13.f*float(Aim.Y),3.4f,Paper);
   if(Lit||Marked){
    const auto Tint=Lit?Gold:Melon;
    Line(X-7,Y-33,X,Y-28,2,Tint);Line(X,Y-28,X+7,Y-33,2,Tint);
    if(Lit)Rect(X-11,Y+10,22,2,Gold);
   }
  }
  void Arena(const FPlan& Rule,FLinearColor Accent){
   constexpr float X=565,Y=170,W=float(FDiagram::W),Height=float(FDiagram::H);
   const bool Still=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25||F.Reel.Freeze;
   const double Life=Rule.Life();
   if(!Rule.Ready())return;
   const double Timer=F.GetWorld()?double(F.GetWorld()->GetRealTimeSeconds()):0.;
   const double Clock=Still?Rule.At(Rule.Kind()==EKind::Moon?0:Rule.Count()/2)+.073:
    Clamp(FMath::Fmod(Timer,Life+.55)-.21,0.,Life-.153);
   FStage Cast;
   if(!Cast.Cast(Rule,Clock))return;
   const auto Frame=FDiagram::Frame(Rule);
   Rect(X,Y,W,Height,Night);
   auto Mark=[&](FPoint P,FPoint Q,float Width,FLinearColor Color){
    auto A=Frame.Project(P),B=Frame.Project(Q);
    if(FDiagram::Cut(A,B,3.))
     Line(X+float(A.X),Y+float(A.Y),X+float(B.X),Y+float(B.Y),Width,Color);
   };
   for(int K=-13;K<=16;++K){
    const double Edge=K*200.;
    Mark({Edge,-2700.,-65.},{Edge,2700.,-65.},1,K?Layer:Tile);
    Mark({-2700.,Edge,-65.},{3500.,Edge,-65.},1,K?Layer:Tile);
   }
   Art::Draw(Cast.Scene,Still,[&](const Art::FStroke& S){
    auto Dye=S.Ink==Art::EInk::White?Paper:S.Ink==Art::EInk::Edge?Silver:
      S.Ink==Art::EInk::Warning?Gold:S.Ink==Art::EInk::Low?Hover:Accent;
    Dye.A=float(S.Alpha);
    Mark(S.A,S.B,float(Clamp(S.Width*.334,1.1,3.8)),Dye);
   });
   const auto Player=Frame.Project(Cast.Scene.Player);
   Actor(X+float(Player.X),Y+float(Player.Y),true,false,false,std::sin(Clock*8.),Cast.Scene.Look);
   for(int J=0;J<FStage::Count;++J){
    const auto Location=Frame.Project(Cast.Foes[J]);
    const bool Flash=Cast.Lit[J]>=0&&Clock-Cast.Lit[J]<.22;
    const bool Tag=J==Cast.Host&&Rule.Selects()&&(!Cast.Scene.Locked||Rule.Kind()!=EKind::Moon);
    Actor(X+float(Location.X),Y+float(Location.Y),false,Flash,Tag,std::sin(Clock*11.+J),{});
   }
   const auto Cue=Rule.Kind()==EKind::Moon&&Cast.Scene.Locked?TEXT("MARK LOCKED"):Still?TEXT("STILL"):TEXT("SIMULATION");
   Text(Cue,X+10,Y+8,14,Silver,118);
   Text(FString::Printf(TEXT("HITS   %02d"),Cast.Scene.Book.Hits),X+W-81,Y+8,15,Gold,74);
   Text(TEXT("YOU"),X+9,Y+Height-26,14,Mint,43);
   Text(TEXT("FOE"),X+58,Y+Height-26,14,Melon,42);
   Text(TEXT("GOLD   /   NEXT STRIKE"),X+102,Y+Height-26,14,Gold,173);
   if(!Still)Rect(X,Y+Height-3,W*float(Clock/Life),3,Accent);
  }
  void Original(int Id,FLinearColor Accent){
   Rect(565,170,641,250,Night);
   constexpr float Width=440;
   if(!F.Reel.Draw(H,C,F,FReel::Spell(Id),X0+U*666,Y0+U*171,U*Width))
    Text(TEXT("Original preview unavailable"),886,279,20,Silver,410,true);
   const auto& Encore=SpellRecast::Cards[Id];
   Text(TEXT("ORIGINAL CAST    /    GAMEPLAY"),565,437,17,Accent,339);
   Text(FString::Printf(TEXT("MK 2    /    %s"),ANSI_TO_TCHAR(Encore.Name)),919,437,17,Gold,281);
   Wrap(Words(Page(Id).Original),565,475,19,Paper,625,2);
   Wrap(TEXT("A verse replaces the first cast. At MK 2 tap the same spell again in its recast window. This second action works with every verse."),565,531,17,Silver,632,3);
  }
  void Alternate(const FDesk& State,FLinearColor Accent){
   const auto Rule=Plan(*F.P,State.Id,State.Look,State.PreviewMK());
   const auto& Book=Page(State.Id);
   Arena(Rule,Accent);
   const auto SchoolStats=F.P->Spell(State.Id);
   Text(FString::Printf(TEXT("MK %d     /     %d pulses     /     %.2fs last hit     /     %.1f mana     /     %.1fs cooldown"),
      State.PreviewMK(),Rule.Count(),Rule.At(Rule.Count()-1),SchoolStats.Cost,SchoolStats.Cooldown),565,431,18,Paper,639);
   Text(FString::Printf(TEXT("Range %.1f m      %.0f first hit      %.0f max per foe before bonuses"),
      .01*Rule.Reach(),Rule.Cast.Power*Rule.Gain()*Rule.Grade(0),Rule.Cast.Power*Rule.PerTarget()),
      565,458,17,Silver,639);
   Rect(565,488,641,1,Hover);
   for(int I=0;I<2;++I){
    const int Threshold=Gates[I+2];
    const float At=501.f+I*34.f;
    const bool Own=Threshold<=State.MK;
    const bool On=Threshold<=State.PreviewMK();
    Text(FString::Printf(TEXT("MK %d"),Threshold),565,At,18,Own?Accent:On?Gold:Silver,64);
    Text(Words(I?Book.Finale:Book.Up),649,At,18,On?Paper:Silver,552);
   }
   Text(State.Projected()?FString(TEXT("Preview only. Your damage, equipment and XP are unchanged.")):
    FString::Printf(TEXT("Recast    /    %s     %s"),ANSI_TO_TCHAR(SpellRecast::Cards[State.Id].Name),
     State.MK>=2?TEXT("on a second tap"):TEXT("at MK 2")),565,573,16,State.Projected()?Gold:Silver,637);
  }
 };
}

void FSpellVerse::Button(AFluxHUD& H,const AField& F,UCanvas& C,int School)const
{
 namespace V=FluxVerses;
 using namespace FluxVerses::UI;
 if(!F.P||!V::School(School))return;
 FCanvasBoard D(H,F,C);
 const auto Bounds=V::Entry;
 const auto Tint=Hue(School);
 const auto Form=F.P->VerseChoice(School);
 const auto Name=Form?Words(V::Page(School).Name):F.P->VerseMK(School)>=V::Unlock?
    FString(TEXT("Original")):FString(TEXT("MK 4"));
 D.Rect(Bounds.X,Bounds.Y,Bounds.W,Bounds.H,Bounds.Hot(F.Pointer)?Hover:Tile);
 D.Rect(Bounds.X,Bounds.Y,3,Bounds.H,Tint);
 D.Text(TEXT("View / J    Spell Verses"),Bounds.X+14,Bounds.Y+5,17,Paper,199);
 D.Text(Name,Bounds.X+293,Bounds.Y+5,17,Form?Gold:Tint,154,true);
}
void FSpellVerse::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 namespace V=FluxVerses;
 using namespace FluxVerses::UI;
 if(!F.P||!Desk.Open())return;
 FCanvasBoard D(H,F,C);
 const int Id=Desk.Id;
 const auto& Book=V::Page(Id);
 const auto Tint=Hue(Id);
 const auto& P=*F.P;
 const auto Rank=P.SpellMK(Id);
 const int Next=V::Next(Desk.MK);
 const auto XP=Next?FMath::Max(0,V::XP(Next)-P.SpellCareerXP(Id)):0;
 const auto Progress=P.Bench.Loan?FString(TEXT("RANGE LOAN    /    UNSAVED")):
   Next?FString::Printf(TEXT("%d XP to MK %d"),XP,Next):FString(TEXT("ALL VERSES OPEN"));
 H.DrawRect(FLinearColor(.001f,.003f,.009f,.88f),0,0,C.SizeX,C.SizeY);
 D.Rect(30,22,1220,676,Night);D.Rect(30,22,1220,3,Tint);
 D.Text(TEXT("SPELL VERSES"),55,35,32,Paper,240);
 D.Text(P.SpellName(Id),312,41,24,Tint,234);
 D.Text(FString::Printf(TEXT("MK %d"),Rank),557,41,23,Paper,93);
 D.Text(Progress,680,43,18,P.Bench.Loan?Gold:Silver,261);
 const auto Slot=P.SpellSlot(0)==Id?TEXT("LEFT    LT + LB / 1"):P.SpellSlot(1)==Id?
   TEXT("RIGHT    LT + RB / 2"):TEXT("UNBOUND");
 D.Text(Slot,1100,40,21,Gold,239,true);
 D.Text(TEXT("D-pad, stick or arrows to move. Click a card to preview. Changes here leave your Evolution draft intact."),
    55,70,16,Silver,1168);
 D.Text(TEXT("PRIMARY CAST"),55,107,21,Paper,210);
 D.Text(Desk.Locked?TEXT("PROTECTED"):TEXT("CHOOSE ONE"),332,111,16,Silver,190);
 const auto Title=Desk.Look?Words(Book.Name)+TEXT("   /   ")+Words(V::Option(Id,Desk.Look)):
   FString(P.SpellName(Id))+TEXT("   /   Original");
 D.Text(Title,548,103,25,Tint,423);
 if(Desk.Look&&Desk.MK<V::Master)
  D.Act(V::Compare,Desk.Projected()?TEXT("X / R    Your rank"):TEXT("X / R    See MK 24"),true);
 else D.Text(Desk.Look?TEXT("FULL VERSE"):TEXT("ORIGINAL REEL"),1104,108,17,Silver,220,true);
 for(int I=0;I<V::Kinds;++I)D.Card(Desk,I,Tint);
 D.Rect(548,154,675,450,Layer);
 if(Desk.Look)D.Alternate(Desk,Tint);else D.Original(Id,Tint);
 const auto Hint=Desk.Look?Words(Book.Summary):FString(TEXT("Your original school, skill points and catalysts stay available. Switch back here at any time."));
 D.Wrap(Hint,55,560,17,Silver,467,3);
 const auto Caption=Desk.Locked||Desk.Projected()?FString(TEXT("Preview only")):
  Desk.Future()?FString::Printf(TEXT("Opens at spell MK %d"),V::Need(Desk.Look)):
  Desk.Look==Desk.Base?FString(TEXT("Equipped")):
  FString(TEXT("A / Enter    Equip "))+Words(V::Option(Id,Desk.Look));
 D.Act(V::Apply,Caption,Desk.CanApply(),Desk.CanApply());
 D.Text(Notice.IsEmpty()?FString(TEXT("No points spent. Swap for free.")):Notice,
    720,635,17,Notice.IsEmpty()?Silver:Gold,359,true);
 D.Act(V::Close,TEXT("B / Esc    Evolutions"),true);
}
#endif
