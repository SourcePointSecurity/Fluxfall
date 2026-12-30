#include "GunLegacy.h"
#if FLUX_GUN_LEGACY
#include "Field.h"
#include "GunLegacyGlyph.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace GunLegacy::UI
{
 const FLinearColor Deep(.004f,.009f,.020f),Panel(.012f,.025f,.047f),Raised(.028f,.058f,.088f);
 const FLinearColor Rail(.077f,.128f,.176f),Soft(.49f,.65f,.74f),Paper(.93f,.98f,1.f);
 const FLinearColor Gold(1.f,.68f,.21f),Amber(1.f,.45f,.23f);
 static FString Word(const char* Raw){return FString(ANSI_TO_TCHAR(Raw));}
 static FLinearColor Color(unsigned RGB){
  return FLinearColor::FromSRGBColor(FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255));
 }
 static FLinearColor Hue(int Code){return Code?Color(Card(Code).RGB):Gold;}
 static FString State(int Code){
  if(!Code)return TEXT("Original    /    full direct damage");
  return Word(Name(Code))+TEXT("   /   ")+Word(Action(Code))+TEXT("   /   ")+Word(Finish(Code));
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
  void Rect(float X,float Y,float W,float Height,const FLinearColor& Dye){
   if(W>0&&Height>0)H.DrawRect(Dye,X0+X*U,Y0+Y*U,W*U,Height*U);
  }
  void Frame(const FBox2& Box,float Size,const FLinearColor& Dye){
   Rect(Box.X,Box.Y,Box.W,Size,Dye);Rect(Box.X,Box.Y+Box.H-Size,Box.W,Size,Dye);
   Rect(Box.X,Box.Y,Size,Box.H,Dye);Rect(Box.X+Box.W-Size,Box.Y,Size,Box.H,Dye);
  }
  void Text(const FString& Caption,float X,float Y,float Size,const FLinearColor& Dye,float Width,bool Center=false){
   const float Need=FluxTextWidth(Caption,Size);
   const float Use=Need>Width&&Need>0?Size*Width/Need:Size;
   FluxText(&C,Caption,X0+X*U,Y0+Y*U,Use*U,Dye,Center);
  }
  void Copy(const FString& Phrase,float X,float Y,float W,float Font,const FLinearColor& Dye){
   TArray<FString> Words;
   Phrase.ParseIntoArrayWS(Words);
   TArray<FString,TInlineAllocator<3>> Lines;
   for(const auto& Item:Words){
    if(!Lines.Num()||(Lines.Num()<3&&FluxTextWidth(Lines.Last()+TEXT(" ")+Item,Font)>W))
     Lines.Add(Item);
    else Lines.Last()+=TEXT(" ")+Item;
   }
   for(int J=0;J<Lines.Num();++J)Text(Lines[J],X,Y+J*(Font+2),Font,Dye,W);
  }
  void Trace(const Glyph::FStroke& S,float X,float Y,float Scale,const FLinearColor& Tint,const FLinearColor& SchoolDye){
   using K=Glyph::EInk;
   auto Dye=S.Shade==K::Bright?Tint:S.Shade==K::Hot?Gold:S.Shade==K::Element?SchoolDye:
     S.Shade==K::White?Paper:S.Shade==K::Faint?Soft:S.Shade==K::Black?Deep:FLinearColor(.23f,.35f,.44f);
   Dye.A=float(S.Alpha);
   H.DrawLine(X0+U*(X+Scale*float(S.A.X)),Y0+U*(Y+Scale*float(S.A.Y)),
              X0+U*(X+Scale*float(S.B.X)),Y0+U*(Y+Scale*float(S.B.Y)),Dye,
              FMath::Max(.8f,U*Scale*float(S.Size)));
  }
  void Act(FBox2 R,const FString& Caption,bool Enabled,bool Lead=false){
   const bool Over=R.Hot(F.Pointer);
   const auto Fill=Enabled&&Lead?Gold:Over?Rail:Raised;
   Rect(R.X,R.Y,R.W,R.H,Fill);
   if(Over)Rect(R.X,R.Y+R.H-3,R.W,3,Paper);
   Text(Caption,R.X+.5f*R.W,R.Y+(R.H-20)*.5f,18,Lead&&Enabled?Deep:Enabled?Paper:Soft,R.W-20,true);
  }
  void RailBar(const FBoard& S){
   static const TCHAR* Stops[]={TEXT("Pick a path"),TEXT("Opener B"),TEXT("Window +0.75 s"),
      TEXT("Finish B"),TEXT("Boost finishes"),TEXT("Final beat  /  -0.95 s")};
   for(int I=0;I<GatesTotal;++I){
    const float X=55.f+195.f*I;
    const bool On=Gates[I]<=S.MK,Beyond=Next(S.MK)==Gates[I];
    const auto Tint=On?Hue(S.Preview()):Beyond?Gold:Soft;
    Rect(X,96,191,49,On?Raised:Panel);
    Rect(X,96,191,2,On||Beyond?Tint:Rail);
    Text(FString::Printf(TEXT("MK %d%s"),Gates[I],Beyond?TEXT("     NEXT"):TEXT("")),
      X+95,101,15,Tint,167,true);
    Text(Stops[I],X+95,120,16,On?Paper:Soft,173,true);
   }
  }
  void Path(const FBoard& S,int I){
   const auto R=PathCard(I);
   const int Code=S.Options[I];
   const bool Viewing=S.Shown==I,Focus=Viewing&&!S.RowIndex;
   const auto& Item=Card(Code);
   const auto Tint=Hue(Code);
   Rect(R.X,R.Y,R.W,R.H,R.Hot(F.Pointer)?Rail:Viewing?Raised:Panel);
   Rect(R.X,R.Y,4,R.H,Tint);
   if(Focus)Frame(R,2,Tint);
   Glyph::Draw({Code,-1,S.MK,.5,false,false,true},[&](const Glyph::FStroke& T){
    Trace(T,R.X+46,R.Y+52,1.07f,Tint,Tint);
   });
   Text(Word(Item.Name),R.X+83,R.Y+10,25,Viewing?Tint:Paper,168);
   Text(Word(Item.Role),R.X+311,R.Y+16,15,Soft,112,true);
   Text(Word(Item.Short),R.X+83,R.Y+44,17,Paper,274);
   Text(FString::Printf(TEXT("-%d%% hit damage"),Tax(Code)),R.X+83,R.Y+71,16,Amber,151);
   const bool Current=Row(S.Base)==I,Staged=Row(S.Draft)==I&&S.Dirty();
   const auto Label=Staged?TEXT("DRAFT"):Current?TEXT("ACTIVE"):Viewing?TEXT("PREVIEW"):TEXT("");
   Text(Label,R.X+309,R.Y+71,15,Staged?Gold:Tint,110,true);
  }
  void Option(const FBoard& S,int I,int J){
   const int Code=S.Preview();
   const auto& Item=I?Card(Code).Finish[J]:Card(Code).Start[J];
   const auto R=ChoiceCard(I,J);
   const auto Tint=Hue(Code);
   const int At=J?(I?TwinMK:ChoiceMK):FirstMK;
   const bool Viewing=S.Side(I+1)==J,Focus=Viewing&&S.RowIndex==I+1;
   const bool Locked=At>S.MK;
   Rect(R.X,R.Y,R.W,R.H,R.Hot(F.Pointer)?Rail:Viewing?Raised:Panel);
   if(Viewing)Rect(R.X,R.Y,4,R.H,Tint);
   if(Focus)Frame(R,2,Tint);
   Text(Word(Item.Name),R.X+14,R.Y+9,20,Viewing?Tint:Paper,177);
   const bool Worn=Row(S.Base)==S.Shown&&int(!!(S.Base&(I?Signature:Alternate)))==J;
   const auto BadgeText=Locked?FString::Printf(TEXT("MK %d"),At):Worn?FString(TEXT("ACTIVE")):
     Viewing?FString(TEXT("VIEW")):FString();
   Text(BadgeText,R.X+249,R.Y+12,15,Locked?Amber:Worn?Gold:Soft,84,true);
   Copy(Word(Item.Detail),R.X+14,R.Y+38,R.W-27,16,Viewing?Paper:Soft);
  }
  void Forecast(const FBoard& S){
   const auto& P=*F.P;
   const int Code=S.Preview();
   const int MK=FMath::Max(Need(Code),S.MK);
   const FKit Rule=Build(P,S.Id,Code,MK);
   if(!Rule.Ready())return;
   constexpr float X=701,Y=296,W=522,Ht=265;
   const auto Tint=Hue(Code);
   const bool Still=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;
   const double Age=F.GetWorld()?double(F.GetWorld()->GetRealTimeSeconds()):0.;
   // The original two actions are condensed. The timing strip that follows
   // plays at actual speed for the selected family and fitted fire interval.
   const double Lead=LeadTime(Rule),GoldSpan=GoldTime(Rule),Length=Lead+GoldSpan;
   const double Cycle=2.45+Length+.74;
   const double Moment=Still?2.45+Lead+.4*GoldSpan:FMath::Fmod(Age,Cycle);
   const double UTime=Still?.76:Glyph::Clamp((Moment-.28)/3.1);
   const int Which=!Still&&Rule.Path()==EPath::Rainmaker&&FMath::Fmod(Age,2.*Cycle)>=Cycle?1:0;
   const int Id=P.SpellSlot(Which);
   const auto HueSpell=Color(Element(Id).RGB);
   Rect(X,Y,W,Ht,Panel);Rect(X,Y,W,2,Tint);
   Text(FString::Printf(TEXT("%s   /   %s"),ANSI_TO_TCHAR(Rule.Beat().Label),ANSI_TO_TCHAR(Action(Code))),
      X+16,Y+9,18,Paper,270);
   Text(FString::Printf(TEXT("%s   /   MK %d"),MK>S.MK?TEXT("LOCKED"):TEXT("PREVIEW"),MK),
      X+413,Y+10,16,MK>S.MK?Amber:Tint,183,true);
   Rect(X+14,Y+34,W-28,98,Deep);
   for(int I=0;I<7;++I)Rect(X+46+I*71,Y+38,1,89,Panel);
   Rect(X+27,Y+82,W-54,1,Panel);
   Glyph::Preview(Rule,UTime,Id,Still,[&](const Glyph::FStroke& Stroke){
    Trace(Stroke,X+59,Y+35,.84f,Tint,HueSpell);
   });
   const float DirectScale=Direct(Code)/Direct(S.Base);
   const auto Current=P.DamageFor(S.Id);
   Text(FString::Printf(TEXT("Hit %.1f  >  %.1f      /      %.2f s window      /      %.2f s recovery"),
     Current,Current*DirectScale,Rule.Window(),Rule.Recovery()),X+16,Y+136,17,Paper,490);
   FString Top,Bottom;
   if(Rule.Path()==EPath::Switchback){
    Top=Rule.Alt()?FString::Printf(TEXT("Move %.2f m between hits.   Brace for %.1f s."),.01*Rule.Beat().Travel,Rule.FocusTime()):
     FString::Printf(TEXT("Change aim stance.   Brace for %.1f s."),Rule.FocusTime());
    Bottom=FString::Printf(TEXT("-%.0f%% recoil"),Rule.KickCut())+(Rule.Final()?
     FString::Printf(TEXT("     /     restore up to %d rounds"),Rule.Rounds()):
     FString::Printf(TEXT("     /     -%.0f%% next reload time"),Rule.LoadCut()));
   }else if(Rule.Path()==EPath::Faultline){
    Top=FString::Printf(TEXT("Wait %.2f s     /     %.0f extra per hit before caps   x%d"),
      Rule.Delay(),P.DPSFor(S.Id)*DirectScale*Rule.Payload(),Rule.Targets());
    Bottom=Rule.Final()?TEXT("Caps at 12% health, 0.24% on major foes."):
      TEXT("Caps at 20% health, 0.40% on major foes.");
   }else{
    Top=FString::Printf(TEXT("%s    /    %s    x%d"),P.SpellName(Id),ANSI_TO_TCHAR(Element(Id).Label),Rule.Targets());
    Bottom=Rule.Final()?FString::Printf(TEXT("Recover up to %.2f s on the spell you paid for."),Rule.Cool()):
     FString::Printf(TEXT("Return up to %.0f mana on a clear, live target."),Rule.Mana());
   }
   Text(Top,X+16,Y+158,17,Rule.Path()==EPath::Rainmaker?HueSpell:Tint,490);
   Text(Bottom,X+16,Y+180,17,Soft,490);
   const int Partner=PartnerSchool(Id,P.SpellSlot(0),P.SpellSlot(1));
   const auto Accent=School(Partner)?Color(Element(Partner).RGB):Tint;
   const double At=Moment-2.45;
   const bool Lit=At>=Lead,Scored=At>=Length;
   const double Phase=Glyph::Clamp(Scored?(At-Length)/.74:Lit?(At-Lead)/GoldSpan:At/Lead);
   Rect(X+14,Y+203,W-28,56,Deep);
   Glyph::DrawBeat({Code,Partner,TopMK,Phase,Scored,Lit,Still},[&](const Glyph::FStroke& Stroke){
    Trace(Stroke,X+43,Y+231,.70f,Tint,Accent);
   });
   Text(FString::Printf(TEXT("MK 80   /   FINAL BEAT      Wait %.2f s     Gold %.2f s"),Lead,GoldSpan),
      X+78,Y+205,15,S.MK<TopMK?Soft:Lit?Gold:Tint,425);
   FString Task;
   if(Rule.Path()==EPath::Switchback)
    Task=FString::Printf(TEXT("Move %.2f m and hit   /   +1 round and 1.25 s steady"),.01*StepCm(Rule));
   else if(Rule.Path()==EPath::Faultline)Task=TEXT("Aim at the marked survivor   /   one aftershock");
   else Task=School(Partner)?FString::Printf(TEXT("Hip hit   /   relay %s at half strength"),ANSI_TO_TCHAR(Element(Partner).Label)):
     FString(TEXT("Equip two different schools to relay an effect."));
   Text(Task,X+78,Y+225,16,Paper,425);
   const float Gate=423.f*float(Lead/Length);
   Rect(X+78,Y+248,423,4,Rail);Rect(X+78+Gate,Y+248,423-Gate,4,Gold);
   Rect(X+77+423*float(Glyph::Clamp(At/Length)),Y+245,3,10,Paper);
  }
 };
}

void FGunLegacy::Button(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 using namespace GunLegacy::UI;
 if(!F.P)return;
 FSheet D(H,C,F);
 const auto R=GunLegacy::Badge;
 const int Id=F.P->Equipped,Code=F.P->LegacyCode(Id),MK=F.P->LegacyMK(Id);
 const auto Tint=Hue(Code);
 D.Rect(R.X,R.Y,R.W,R.H,R.Hot(F.Pointer)?Rail:Raised);D.Rect(R.X,R.Y,3,R.H,Tint);
 D.Text(TEXT("RS down / L    Gun Legacy"),R.X+13,R.Y+11,16,Paper,192);
 const auto Status=MK<GunLegacy::FirstMK?FString(TEXT("MK 8")):
   Code?Word(GunLegacy::Name(Code)):FString(TEXT("READY"));
 D.Text(Status,R.X+252,R.Y+11,15,Tint,82,true);
}
void FGunLegacy::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 namespace L=GunLegacy;
 using namespace GunLegacy::UI;
 if(!Desk.Open()||!F.P||Desk.Id!=F.P->Equipped)return;
 const auto& P=*F.P;
 const auto& S=Desk;
 const auto Tint=Hue(S.Preview());
 const int Raw=P.GunLevel(S.Id),Future=L::Next(S.MK);
 const bool Loan=P.Bench.Loan;
 FSheet D(H,C,F);
 H.DrawRect(FLinearColor(.001f,.003f,.009f,.91f),0,0,C.SizeX,C.SizeY);
 D.Rect(30,22,1220,676,Deep);D.Rect(30,22,1220,3,Tint);
 D.Text(TEXT("GUN LEGACY"),55,33,30,Paper,216);
 D.Text(P.Gun(S.Id).Name,288,36,24,P.LootColor(S.Id),291);
 D.Text(FString::Printf(TEXT("MK %d"),Raw),592,37,22,Paper,124);
 const auto Info=Loan?FString::Printf(TEXT("LOAN   /   LEGACY MK %d"),S.MK):Future?
   FString::Printf(TEXT("%d XP to MK %d"),FMath::Max(0,L::FloorXP(Future)-P.GunXP[S.Id]),Future):
   FString(TEXT("ALL MILESTONES"));
 D.Text(Info,723,41,17,Loan?Gold:Soft,228);
 D.Text(S.Locked?TEXT("READ ONLY"):S.Dirty()?TEXT("UNAPPLIED DRAFT"):F.Practice?TEXT("PRACTICE ONLY"):TEXT("FREE TO CHANGE"),
   1083,39,18,S.Dirty()?Gold:Soft,269,true);
 D.Text(TEXT("LB / RB   or   Q / E     Switch path"),55,69,16,Soft,335);
 D.Text(TEXT("D-pad, stick or arrows to move. Click a card to preview it."),409,69,16,Soft,529);
 D.Text(P.RarityName(S.Id),1083,69,16,P.LootColor(S.Id),244,true);
 D.RailBar(S);
 D.Text(TEXT("1     CHOOSE A PATH"),55,151,16,Tint,314);
 D.Text(TEXT("MK 80     After a finish, release the trigger. Fire once on gold."),460,151,16,Soft,761);
 for(int I=0;I<L::Paths;++I)D.Path(S,I);
 D.Text(TEXT("2     OPENER"),55,293,16,Tint,290);
 D.Text(TEXT("3     FINISH"),55,430,16,Tint,290);
 for(int I=0;I<2;++I)for(int J=0;J<2;++J)D.Option(S,I,J);
 D.Forecast(S);
 D.Rect(55,575,1168,1,Rail);
 D.Text(S.Dirty()?TEXT("DRAFT"):TEXT("ACTIVE"),55,590,16,S.Dirty()?Gold:Soft,84);
 D.Text(State(S.Draft),146,589,18,Hue(S.Draft),530);
 const FString Tip=S.Locked?FString(TEXT("Preview only. This profile is read only.")):!Notice.IsEmpty()?Notice:
   S.Dirty()&&S.Draft!=S.Preview()?FString(TEXT("Apply uses the staged draft shown on the left.")):
   F.Practice?FString(TEXT("Practice only. Changes leave with the kit.")):
   FString(TEXT("Stage a preview, then apply the draft to this gun."));
 D.Text(Tip,702,590,16,S.Dirty()?Gold:Soft,521);
 const int Required=L::Need(S.Preview());
 const auto StageText=Required>S.MK?FString::Printf(TEXT("Locked until MK %d"),Required):
    S.Draft==S.Preview()?FString(TEXT("Already selected")):FString(TEXT("A / Enter    Stage preview"));
 D.Act(L::Select,StageText,S.Stageable());
 D.Act(L::Blank,TEXT("X / R    Stage original"),S.Editable()&&S.Draft!=0);
 D.Act(L::Apply,TEXT("Y / F    Apply draft"),S.Applicable(),true);
 D.Act(L::Exit,TEXT("B / Esc    Weapon Arts"),true);
 if(!S.Ask)return;
 H.DrawRect(FLinearColor(.001f,.003f,.009f,.84f),0,0,C.SizeX,C.SizeY);
 D.Rect(301,254,678,209,Deep);D.Rect(301,254,678,3,Gold);
 D.Text(TEXT("Discard the staged Legacy?"),640,281,30,Paper,606,true);
 D.Text(TEXT("Your active path and weapon XP will stay unchanged."),640,326,19,Soft,614,true);
 D.Act(L::Lose,TEXT("A / Enter    Discard"),true);
 D.Act(L::Keep,TEXT("B / Esc    Keep editing"),true,true);
}

FLinearColor FGunLegacy::Ink()const
{
 namespace L=GunLegacy;
 if((Beat.Phase==L::EBeat::Open&&Beat.Released&&!Beat.Loading)||
    (Beat.Phase==L::EBeat::Won&&Beat.Feedback>0))return L::UI::Gold;
 if(Beat.Phase==L::EBeat::Lost&&Beat.Feedback>0)return L::UI::Amber;
 return GunLegacy::UI::Hue(Chain.Kit.Code);
}
float FGunLegacy::Progress()const
{
 const auto& Rule=Chain.Kit;
 namespace L=GunLegacy;
 if(Beat.Phase==L::EBeat::Lead)return L::Clip(float(1.-Beat.Left/L::LeadTime(Rule)),0,1);
 if(Beat.Phase==L::EBeat::Open)return L::Clip(float(Beat.Left/L::GoldTime(Rule)),0,1);
 if(Beat.Active()||(Beat.Phase==L::EBeat::Won&&Beat.Feedback>0))return 1.f;
 if(Beat.Phase==L::EBeat::Lost&&Beat.Feedback>0)return 0.f;
 if(Chain.Armed()){
  if(Chain.Wait>0&&Rule.Delay()>0)return GunLegacy::Clip(float(1.-Chain.Wait/Rule.Delay()),0,1);
  return GunLegacy::Clip(float(Chain.Left/Rule.Window()),0,1);
 }
 if(Chain.Braced>0)return GunLegacy::Clip(float(Chain.Braced/Rule.FocusTime()),0,1);
 if(Chain.Rest>0)return GunLegacy::Clip(float(1.-Chain.Rest/Rule.Recovery()),0,1);
 return 1.f;
}
FString FGunLegacy::Cue(const AField& F)const
{
 namespace L=GunLegacy;
 if(!F.P||F.Dead||F.Menu||!F.Ready||F.Clear||F.Wait>0||!Bound(F))return {};
 const auto& Rule=Chain.Kit;
 if(Beat.Active()&&Running(F)){
  if(Beat.Phase==L::EBeat::Flight)return TEXT("Final beat   /   in flight");
  if(Beat.Phase==L::EBeat::Impact)return TEXT("Final beat   /   contact");
  if(Beat.Loading)return TEXT("Final beat   /   reloading");
  const bool Fire=Beat.Phase==L::EBeat::Open;
  FString Task;
  if(!Beat.Released)Task=TEXT("Release fire");
  else if(Rule.Path()==L::EPath::Switchback){
   const double Gap=FMath::Max(0.,L::StepCm(Rule)-FVector::Dist2D(F.GetActorLocation(),BeatMark.Origin));
   Task=Gap>0?FString::Printf(TEXT("Move %.2f m"),Gap*.01):
     FString(Fire?TEXT("FIRE   Steady"):TEXT("Wait for gold"));
  }else if(Rule.Path()==L::EPath::Faultline){
   Task=Fire?TEXT("FIRE   Aim at mark"):TEXT("Aim at diamond");
  }else Task=FString::Printf(TEXT("%s  %s"),Fire?TEXT("HIP FIRE"):TEXT("Hip shot"),ANSI_TO_TCHAR(L::Element(Beat.Partner).Label));
  return FString::Printf(TEXT("%s   /   %.2f s"),*Task,Beat.Left);
 }
 if(Beat.Phase==L::EBeat::Lost&&Beat.Feedback>0){
  switch(Beat.Reason){
   case L::ESlip::Lift:return TEXT("Release fire after finish");
   case L::ESlip::Early:return TEXT("Early   /   wait for gold");
   case L::ESlip::Late:return TEXT("Late   /   beat closed");
   case L::ESlip::Move:return TEXT("Move farther before firing");
   case L::ESlip::Sight:return TEXT("Aim down sights first");
   case L::ESlip::Hip:return TEXT("Fire from the hip");
   case L::ESlip::Mark:return TEXT("Beat lost   /   mark gone");
   case L::ESlip::Cover:return TEXT("No clear target");
   case L::ESlip::School:return TEXT("Spell pair changed");
   default:return TEXT("Final beat   /   miss");
  }
 }
 if(Visible>0&&!Message.IsEmpty())return Message;
 if(!Running(F))return {};
 if(Chain.Armed()){
  if(Chain.Wait>0)return FString::Printf(TEXT("Mark closing   /   %.2f s"),Chain.Wait);
  FString Task;
  if(Rule.Path()==L::EPath::Faultline)Task=Rule.Alt()?TEXT("Other foe   2-18 m"):TEXT("Hit same foe now");
  else if(Rule.Path()==L::EPath::Rainmaker)Task=Rule.Alt()?TEXT("Cast either spell"):TEXT("Land a hit");
  else if(Rule.Alt()){
   const double Gap=FMath::Max(0.,Rule.Beat().Travel-FVector::Dist2D(F.GetActorLocation(),Mark.Origin));
   Task=Gap>.01?FString::Printf(TEXT("Move %.1f m"),Gap*.01):FString(TEXT("Land a hit now"));
  }else Task=Chain.Sight?TEXT("Hit from hip"):TEXT("Hit through sight");
  return FString::Printf(TEXT("%s   /   %.1f s"),*Task,Chain.Left);
 }
 if(Chain.Braced>0)return FString::Printf(TEXT("Braced    /    %.1f s"),Chain.Braced);
 if(Chain.Rest>0)return FString::Printf(TEXT("%s    /    %.1f s"),ANSI_TO_TCHAR(L::Name(Rule.Code)),Chain.Rest);
 if(F.OutputCab.Applied.Compact)return {};
 return FString::Printf(TEXT("%s    /    %s"),ANSI_TO_TCHAR(L::Name(Rule.Code)),ANSI_TO_TCHAR(L::Action(Rule.Code)));
}
#endif
