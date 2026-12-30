#include "SpellEvolution.h"
#if FLUX_SPELL_EVOLUTIONS
#include "Field.h"
#include "SpellEvolutionMotion.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace SpellEvo::UI
{
 const FLinearColor Deep(.004f,.009f,.020f),Panel(.012f,.025f,.047f),Raised(.028f,.058f,.088f);
 const FLinearColor Rail(.077f,.128f,.176f),Soft(.46f,.64f,.74f),Paper(.93f,.98f,1.f);
 const FLinearColor Gold(1.f,.68f,.21f),Caution(1.f,.41f,.23f);
 static FLinearColor Hue(int School){
  const auto RGB=Books[School].Color;
  return FLinearColor::FromSRGBColor(FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255));
 }
 struct FSheet
 {
  AFluxHUD& H;
  UCanvas& C;
  const AField& F;
  float U,X0,Y0;
  FSheet(AFluxHUD& HUD,UCanvas& Canvas,const AField& Field):H(HUD),C(Canvas),F(Field){
   U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
   X0=.5f*(C.SizeX-1280*U);Y0=.5f*(C.SizeY-720*U);
  }
  void Rect(float X,float Y,float W,float Height,const FLinearColor& Ink){
   H.DrawRect(Ink,X0+X*U,Y0+Y*U,W*U,Height*U);
  }
  void Stroke(float X,float Y,float A,float B,float Size,const FLinearColor& Ink){
   H.DrawLine(X0+X*U,Y0+Y*U,X0+A*U,Y0+B*U,Ink,FMath::Max(.8f,U*Size));
  }
  void Text(const FString& Word,float X,float Y,float Size,const FLinearColor& Ink,float Width,bool Center=false){
   const float Need=FluxTextWidth(Word,Size);
   const float Use=Need>Width&&Need>0?Size*Width/Need:Size;
   FluxText(&C,Word,X0+X*U,Y0+Y*U,Use*U,Ink,Center);
  }
  void Copy(const FString& Phrase,float X,float Y,float W,float Font,const FLinearColor& Ink,int RowsMax){
   TArray<FString> Words;
   Phrase.ParseIntoArrayWS(Words);
   TArray<FString,TInlineAllocator<3>> Lines;
   for(const auto& Word:Words){
    if(!Lines.Num()||(Lines.Num()<RowsMax&&FluxTextWidth(Lines.Last()+TEXT(" ")+Word,Font)>W))
     Lines.Add(Word);
    else Lines.Last()+=TEXT(" ")+Word;
   }
   for(int J=0;J<Lines.Num();++J)Text(Lines[J],X,Y+J*(Font+2),Font,Ink,W);
  }
  void Icon(int Id,float X,float Y,float Radius,const FLinearColor& Ink){
   Motion::Emblem(Id,{},Radius,0.,1.,[&](const Motion::FStroke& S){
    Stroke(X+float(S.A.Y),Y-float(S.A.X),X+float(S.B.Y),Y-float(S.B.X),float(S.Width),Ink);
   });
  }
  void Act(FRect R,const FString& Word,bool Enabled,bool Lead=false){
   const bool Over=R.Hot(F.Pointer);
   const auto Fill=Enabled&&Lead?Gold:Over?Rail:Raised;
   Rect(R.X,R.Y,R.W,R.H,Fill);
   if(Over)Rect(R.X,R.Y+R.H-3,R.W,3,Paper);
   Text(Word,R.X+.5f*R.W,R.Y+(R.H-20)*.5f,18,Lead&&Enabled?Deep:Enabled?Paper:Soft,R.W-20,true);
  }
  void Plot(const FBeat& Beat,const FLinearColor& Tint){
   constexpr float X=733,Y=225,W=234,Height=183;
   const auto CenterX=X+W*.5f,CenterY=Y+Height*.5f;
   const bool Still=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;
   const double Life=Beat.Life();
   const double Age=Still?Life*.5:FMath::Fmod(F.GetWorld()?double(F.GetWorld()->GetRealTimeSeconds()):0.,Life+1.02);
   const double Now=Still?Life*.5:Clip(Age-.38,0.,Life);
   double Extent=500.;
   for(int I=0;I<Beat.Steps();++I){
    const auto Area=Beat.Trace(I);
    for(int J=0;J<Area.Count;++J){
     const auto& Band=Area.Areas[J];
     const double Far=FMath::Sqrt(FMath::Max(Band.A.Length2(),Band.B.Length2()));
     Extent=FMath::Max(Extent,Far+Band.Width);
    }
   }
   const float Scale=80.f/float(Extent);
   Rect(X,Y,W,Height,Deep);
   for(int I=-5;I<=5;++I){
    const float Offset=I*200.f*Scale;
    const auto Color=I?Panel:Raised;
    if(FMath::Abs(Offset)<W*.5f)Stroke(CenterX+Offset,Y,CenterX+Offset,Y+Height,1,Color);
    if(FMath::Abs(Offset)<Height*.5f)Stroke(X,CenterY+Offset,X+W,CenterY+Offset,1,Color);
   }
   // Draw all footprints faintly underneath the moving crest. Hollow
   // centers stay hollow and each division always means two metres.
   auto Paint=[&](bool Skeleton,const Motion::FStroke& S){
    auto Brush=S.Ink==Motion::EInk::White?Paper:S.Ink==Motion::EInk::Gold?Gold:Tint;
    Brush.A=Skeleton?(Still?.78f:.28f):float(S.Light);
    const float Weight=Skeleton?(Still?1.9f:1.3f):2.6f;
    Stroke(CenterX+Scale*float(S.A.Y),CenterY-Scale*float(S.A.X),
           CenterX+Scale*float(S.B.Y),CenterY-Scale*float(S.B.X),Weight,Brush);
   };
   Motion::Draw({Beat,Now,true},[&](const Motion::FStroke& S){Paint(true,S);});
   if(!Still)Motion::Draw({Beat,Now,false},[&](const Motion::FStroke& S){Paint(false,S);});
   Rect(CenterX-2.5f,CenterY-2.5f,5,5,Paper);
   Stroke(X+12,Y+Height-16,X+12,Y+Height-32,1.8f,Soft);
   Stroke(X+12,Y+Height-32,X+8,Y+Height-27,1.8f,Soft);
   Stroke(X+12,Y+Height-32,X+16,Y+Height-27,1.8f,Soft);
   Text(TEXT("2 m"),X+8,Y+5,13,Soft,48);
   if(!Still)Rect(X,Y+Height-2,W*float(Now/Life),2,Tint);
  }
 };
 static FString Prompt(const FDraft& D){
  const int N=D.Focus;
  if(D.Locked)return TEXT("Protected profile. Preview only.");
  switch(Step(D.Code,D.MK,N)){
   case EStep::Locked:return FString::Printf(TEXT("Unlock this row at school MK %d."),Unlock[N/2]);
   case EStep::Prior:return TEXT("Train one skill in the row above first.");
   case EStep::Empty:
    if(Next(D.MK))return FString::Printf(TEXT("Next point at MK %d. Refund to reassign now."),Next(D.MK));
    return TEXT("All 7 points spent. Refund to reassign.");
   case EStep::Full:return TEXT("At maximum rank. Switch sides for free.");
   case EStep::Swap:return FString::Printf(TEXT("Keep rank %d when switching sides."),Rank(D.Code,N/2));
   case EStep::Raise:return TEXT("Next rank costs 1 evolution point.");
   case EStep::Learn:return TEXT("Learn this skill for 1 evolution point.");
   default:return TEXT("Choose a skill.");
  }
 }
}

void FSpellEvolution::Button(AFluxHUD& H,const AField& F,UCanvas& C,int School)const
{
 using namespace SpellEvo::UI;
 if(!F.P||!SpellEvo::Valid(School))return;
 FSheet D(H,C,F);
 const auto Region=SpellEvo::Entry;
 const auto Tint=Hue(School);
 const int MK=F.P->EvolutionMK(School);
 const int Points=SpellEvo::Budget(MK)-SpellEvo::Spent(F.P->EvolutionCode(School));
 const auto Label=MK<3?FString(TEXT("MK 3")):Points>0?FString::Printf(TEXT("%d PT"),Points):FString(TEXT("VIEW"));
 D.Rect(Region.X,Region.Y,Region.W,Region.H,Region.Hot(F.Pointer)?Rail:Raised);
 D.Rect(Region.X,Region.Y,3,Region.H,Tint);
 D.Text(TEXT("RS down / L   Evo + Verses"),Region.X+11,Region.Y+7,16,Paper,188);
 D.Text(Label,Region.X+232,Region.Y+7,16,Points>0?Gold:Tint,59,true);
}

void FSpellEvolution::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 namespace E=SpellEvo;
 using namespace SpellEvo::UI;
 if(!Desk.Open()||!F.P)return;
 FSheet D(H,C,F);
 const auto& S=Desk;
 const auto& P=*F.P;
 const auto Shade=Hue(S.Id);
 const auto Mark=P.SpellMK(S.Id);
 const bool Loan=P.Bench.Loan&&S.MK>Mark;
 const int Future=E::Next(S.MK);
 const auto& Current=E::Choice(S.Id,S.Focus);
 const int Highlight=S.Focus/2;
 const auto Step=E::Step(S.Code,S.MK,S.Focus);
 H.DrawRect(FLinearColor(.001f,.003f,.009f,.88f),0,0,C.SizeX,C.SizeY);
 D.Rect(30,22,1220,676,Deep);D.Rect(30,22,1220,3,Shade);
 D.Text(TEXT("EVOLUTIONS"),55,35,31,Paper,218);
 D.Text(P.SpellName(S.Id),276,40,24,Shade,246);
 D.Text(FString::Printf(TEXT("MK %d"),Mark),531,38,23,Paper,83);
 const auto Explain=Loan?FString(TEXT("LOAN   /   ALL ROWS OPEN")):Future?
  FString::Printf(TEXT("%d XP to MK %d"),FMath::Max(0,E::MinXP(Future)-E::MinXP(Mark)-P.SpellProgress(S.Id)),Future):
  FString(TEXT("ALL POINTS EARNED"));
 D.Text(Explain,628,43,17,Loan?Gold:Soft,231);
 D.Text(FString::Printf(TEXT("%d / %d POINTS FREE"),S.Left(),E::Budget(S.MK)),1219-156,37,22,Gold,306,true);
 D.Text(TEXT("LB / RB     Q / E     Change school"),56,69,15,Soft,365);
 D.Text(TEXT("D-pad or arrows to move. Click a skill to preview it."),422,69,15,Soft,479);
 D.Text(S.Locked?TEXT("READ ONLY"):S.Dirty()?TEXT("UNAPPLIED DRAFT"):
        F.Practice?TEXT("PRACTICE KIT ONLY"):TEXT("SAVED BUILD"),1071,69,15,S.Dirty()?Gold:Soft,279,true);
 for(int I=0;I<E::Schools;++I){
  const auto T=E::Tab(I);
  const bool Active=I==S.Id;
  const auto Tint=Hue(I);
  D.Rect(T.X,T.Y,T.W,T.H,Active?Tint:T.Hot(F.Pointer)?Rail:Panel);
  D.Icon(I,T.X+17,T.Y+18,10.f,Active?Deep:Tint);
  D.Text(P.SpellName(I),T.X+33,T.Y+8,15,Active?Deep:Paper,T.W-39);
  const int Code=Active?S.Code:P.EvolutionCode(I);
  const int Free=E::Budget(P.EvolutionMK(I))-E::Spent(Code);
  const auto Name=Free?FString::Printf(TEXT("MK %d    +%d"),P.SpellMK(I),Free):
   FString::Printf(TEXT("MK %d     %s"),P.SpellMK(I),Code?TEXT("SET"):TEXT("BASE"));
  D.Text(Name,T.X+33,T.Y+30,14,Active?Deep:Free?Gold:Soft,T.W-40);
 }
 for(int R=0;R<E::Rows;++R){
  const auto Origin=E::Tile(2*R);
  const bool Open=S.MK>=E::Unlock[R];
  const int Which=E::Side(S.Code,R);
  const auto Line=FString::Printf(TEXT("0%d    %s      /      MK %d"),R+1,ANSI_TO_TCHAR(E::Titles[R]),E::Unlock[R]);
  D.Text(Line,56,Origin.Y-25,17,Open?Shade:Soft,245);
  if(R>0){
   const int Prior=E::Side(S.Code,R-1);
   const float A=Prior==1?539.f:Prior==0?347.f:376.f;
   const float B=Which==1?539.f:Which==0?347.f:376.f;
   const float Y=Origin.Y;
   const auto Wire=Which>=0?Shade:Rail;
   D.Stroke(A,Y-36,A,Y-19,2,Wire);
   D.Stroke(A,Y-19,B,Y-19,2,Wire);
   D.Stroke(B,Y-19,B,Y-2,2,Wire);
   D.Rect(B-2,Y-5,5,5,Wire);
  }
  for(int J=0;J<2;++J){
   const int N=2*R+J;
   const auto Tile=E::Tile(N);
   const auto& Skill=E::Choice(S.Id,N);
   const bool Selected=N==S.Focus;
   const int Trained=E::Pick(S.Code,N),Applied=E::Pick(S.Base,N);
   const auto Rim=Selected?Paper:Trained?Shade:Tile.Hot(F.Pointer)?Soft:Rail;
   const float Inset=Selected?2.8f:1.25f;
   D.Rect(Tile.X,Tile.Y,Tile.W,Tile.H,Rim);
   D.Rect(Tile.X+Inset,Tile.Y+Inset,Tile.W-2*Inset,Tile.H-2*Inset,Selected?Raised:Panel);
   if(Selected)D.Rect(Tile.X,Tile.Y,5,Tile.H,Shade);
   D.Text(ANSI_TO_TCHAR(Skill.Name),Tile.X+14,Tile.Y+7,21,Trained?Shade:Paper,204);
   const auto Hint=!Open?TEXT("LOCKED"):Applied!=Trained?TEXT("DRAFT"):
    Trained?TEXT("ACTIVE"):R==2&&J==1?TEXT("LINK"):R==2?TEXT("SOLO"):Which>=0?TEXT("SWAP"):TEXT("");
   D.Text(Hint,Tile.X+263,Tile.Y+11,14,Applied!=Trained?Gold:Trained?Shade:Soft,74,true);
   D.Copy(ANSI_TO_TCHAR(Skill.Text),Tile.X+14,Tile.Y+34,Tile.W-28,15.7f,Open?Paper:Soft,3);
   for(int I=0;I<3;++I)D.Rect(Tile.X+15+31*I,Tile.Y+93,27,4,I<Trained?Shade:Rail);
  }
 }
 const int Sample=S.Preview();
 const E::FPlan Preview{S.Id,Sample};
 const bool Combo=S.Focus==5;
 const E::FBeat Beat{Preview,Combo,414.};
 D.Rect(716,163,507,418,Panel);D.Rect(716,163,507,2,Shade);
 D.Text(ANSI_TO_TCHAR(Current.Name),733,174,24,Paper,292);
 D.Text(FString::Printf(TEXT("PREVIEW   /   RANK %d"),E::Rank(Sample,Highlight)),1102,179,15,Gold,198,true);
 D.Text(Combo?TEXT("SECOND IMPACT    /    LINK"):TEXT("FIRST IMPACT    /    TOP VIEW"),734,204,14,Soft,238);
 D.Plot(Beat,Shade);
 D.Text(ANSI_TO_TCHAR(Preview.Name(Combo)),986,219,20,Shade,218);
 const auto Unit=P.Spell(S.Id).Damage;
 const auto Power=Unit*Preview.Ratio(Combo);
 D.Text(FString::Printf(TEXT("%.0f  damage"),Power),986,250,24,Paper,215);
 D.Text(FString::Printf(TEXT("%.0f%% of one spell hit"),100.*Preview.Ratio(Combo)),986,279,15,Soft,218);
 D.Text(FString::Printf(TEXT("%d targets maximum"),Preview.Count(Combo)),986,306,17,Paper,219);
 D.Text(FString::Printf(TEXT("First strike in %.2f s"),Beat.At(0)),986,333,17,Paper,219);
 D.Text(FString::Printf(TEXT("%d pulse%s     /     %.2f s"),Beat.Steps(),Beat.Steps()==1?TEXT(""):TEXT("s"),Beat.Life()),986,358,16,Soft,219);
 D.Text(Combo?TEXT("10% cap     Boss 0.23%"):TEXT("15% cap     Boss 0.36%"),986,385,15,Soft,219);
 D.Rect(733,420,473,1,Rail);
 const auto How=Combo?TEXT("Land the other spell in the gold ring within 4.5 s. A fresh cast is required."):
  Highlight==2?TEXT("Meet the condition before the last pulse to earn one reward. Each enemy counts once."):
  TEXT("The first hit of a fresh cast starts the pattern. The white dot marks its center. Each enemy can be hit once.");
 D.Copy(How,734,432,472,17,Paper,3);
 D.Text(Prompt(S),734,502,17,Gold,466);
 const auto Free=Notice.IsEmpty()?FString(TEXT("Spends evolution points only. Your base tree stays intact.")):Notice;
 D.Copy(Free,734,531,472,16,Soft,2);
 const bool Allowed=!S.Locked&&(Step==E::EStep::Raise||Step==E::EStep::Learn||Step==E::EStep::Swap);
 const auto Action=Step==E::EStep::Raise?TEXT("A / Enter    Rank up"):Step==E::EStep::Swap?TEXT("A / Enter    Switch"):TEXT("A / Enter    Learn");
 D.Text(TEXT("Switch sides to keep rank. Emptying a row refunds all lower rows."),55,591,16,Soft,770);
 F.Magic.Verses.Button(H,F,C,S.Id);
 D.Act(E::Learn,Action,Allowed);
 D.Act(E::Undo,TEXT("X / R    Refund"),!S.Locked&&E::Pick(S.Code,S.Focus)>0);
 D.Act(E::Apply,TEXT("Y / F    Apply draft"),!S.Locked&&S.Dirty(),true);
 D.Act(E::Reset,TEXT("L3 / Z    Clear draft"),!S.Locked&&S.Code);
 D.Act(E::Exit,TEXT("B / Esc    Spellbook"),true);
 if(!S.Confirm())return;
 H.DrawRect(FLinearColor(.001f,.003f,.009f,.83f),0,0,C.SizeX,C.SizeY);
 D.Rect(301,254,678,209,Deep);D.Rect(301,254,678,3,Gold);
 D.Text(TEXT("Discard this draft?"),640,281,30,Paper,579,true);
 D.Text(FString::Printf(TEXT("Your applied %s skills and XP will stay unchanged."),P.SpellName(S.Id)),640,326,19,Soft,614,true);
 D.Act(E::Lose,TEXT("A / Enter    Discard"),true);
 D.Act(E::Stay,TEXT("B / Esc    Keep editing"),true,true);
}
#endif
