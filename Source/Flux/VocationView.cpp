#include "VocationDesk.h"
#include "VocationPages.h"
#include "VocationAspects.h"
#include "VocationShapes.h"
#include "VocationEchoes.h"
#include "VocationRoute.h"
#include "Field.h"
#include "Type.h"
#include "Hero.h"
#include "Armor.h"
#include "EdgeFight.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

void FClassDesk::Draw(AFluxHUD& H,AField& F,UCanvas& Canvas)
{
 namespace C=FluxClasses;
 namespace VA=FluxArts;
 namespace T=FluxTalents;
 namespace M=FluxMastery;
 using S=T::EStat;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.008f,.016f),Base(.007f,.017f,.031f),Sheet(.016f,.037f,.062f),
  Line(.044f,.083f,.119f),White(.93f,.97f,1),Soft(.54f,.70f,.81f),Dull(.32f,.45f,.55f),
  Gold(1,.67f,.22f),Mint(.2f,.98f,.8f),Red(1,.38f,.3f);
 auto Name=[](const char* Str){return FString(ANSI_TO_TCHAR(Str));};
 auto Tone=[](int I){
  const unsigned V=C::Roster[I].Color;
  return FLinearColor::FromSRGBColor(FColor((V>>16)&255,(V>>8)&255,V&255));
 };
 const auto Accent=Tone(Id);
 auto Wash=[&](FLinearColor Color,float How){return FMath::Lerp(Sheet,Color,How);};
 const auto Pick=Wash(Accent,.17f);
 const bool Modal=Prompt!=EPrompt::None;
 auto Box=[&](float X,float Y,float W,float Height,FLinearColor Color){
  H.DrawRect(Color,X0+X*U,Y0+Y*U,W*U,Height*U);
 };
 auto Text=[&](FString Str,float X,float Y,float Size,FLinearColor Color,bool Center=false){
  FluxText(&Canvas,Str,X0+X*U,Y0+Y*U,Size*U,Color,Center);
 };
 auto Wrap=[&](FString Str,float X,float Y,float Size,FLinearColor Color,int Width){
  TArray<FString> Words;Str.ParseIntoArrayWS(Words);FString Row;
  for(auto& Word:Words){
   if(!Row.IsEmpty()&&Row.Len()+Word.Len()+1>Width){Text(Row,X,Y,Size,Color);Y+=Size+4;Row.Reset();}
   if(!Row.IsEmpty())Row+=TEXT(" ");
   Row+=Word;
  }
  if(!Row.IsEmpty())Text(Row,X,Y,Size,Color);
 };
 auto Icon=[&](int I,float X,float Y,float Size){
  const bool Sea=FluxSeas::Active(I);
  const int Cell=Sea?I-FluxSeas::First:I,Cols=Sea?6:12,Rows=Sea?4:8;
  auto* Atlas=Sea?SeaMarks.Get():Marks.Get();
  if(Atlas)H.DrawTexture(Atlas,X0+X*U,Y0+Y*U,Size*U,Size*U,(Cell%Cols)/float(Cols),(Cell/Cols)/float(Rows),1.f/Cols,1.f/Rows);
  else Text(FString::Printf(TEXT("%02d"),I+1),X+Size/2,Y+Size*.29f,Size*.4f,Tone(I),true);
 };
 auto Button=[&](int X,int Y,int W,int Height,FString Str,FLinearColor A,bool Primary=false){
  const bool Over=F.Pointer.Over(X,Y,W,Height);
  Box(X,Y,W,Height,Over?Wash(A,.27f):Primary?Wash(A,.13f):Sheet);
  if(Primary||Over)Box(X,Y+Height-3,W,3,A);
  Text(Str,X+W*.5f,Y+(Height-18)*.45f,18,A,true);
 };
 const auto& P=*F.P;
 const auto& R=C::Roster[Id];
 const int Points=P.ClassPoints(Id),Spent=C::Spent(Draft);
 const int Grade=P.ClassRank(Id);
 const int Progress=P.Bench.Loan?M::Full:P.Vocation.XP(Id);
 const int Step=Progress-M::Target(Grade),Need=M::Cost(Grade);
 const bool Current=Id==P.Calling(),Edited=Dirty();
 const int Pilot=!F.Ready&&Crew::Valid(F.Deck.Selected)?F.Deck.Selected:P.Hero;
 const auto ActiveName=Name(R.Name);
 const float Lifetime=R.Duration*(1+.01f*T::Stat(Id,Draft,S::Life,true));
 const float Rest=R.Cooldown*(1-.01f*T::Stat(Id,Draft,S::Haste,true))*(1-.03f*M::Crest(Grade,P.Attunement(Id).Total()));
 H.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(48,28,5,47,Accent);
 if(Editing)Icon(Id,63,20,55);
 Text(Editing?ActiveName.ToUpper():FString(TEXT("CLASSES")),Editing?128:68,18,32,White);
 Text(Editing?TEXT("WATCH     Y + LB / X / RB     or     4 / 5 / 6"):TEXT("D-PAD / STICK     Browse      LB / RB     Next"),Editing?129:69,58,15,Soft);
 Text(Editing?FString::Printf(TEXT("%s   /   RANK %d   %s"),Crew::Name(Pilot),Grade,Edited?TEXT("   DRAFT"):TEXT("")):
  FString::Printf(TEXT("%s     /     %s"),Crew::Name(Pilot),*P.CallingName()),448,26,21,Edited&&Editing?Gold:White);
 const bool Extended=Editing&&Index>=C::Nodes;
 Text(Extended?FString(TEXT("MASTERY     /     1 POINT PER 3 CLASS RANKS")):Editing&&!P.Bench.Loan?Milestone(F):P.Bench.Loan?FString(TEXT("RANGE LOAN     /     FULL TRAINING")):F.Practice?FString(TEXT("PRACTICE     /     TEMPORARY COPY")):
  FString::Printf(TEXT("OPERATOR LEVEL %d     /     APPLIED CLASS"),P.Level),448,57,14,Soft);
 const int Capacity=Extended?C::EchoPoints(Grade):Points,Used=Extended?C::Used(Draft):Spent;
 Text(FString::Printf(TEXT("%d / %d     %s FREE"),Capacity-Used,Capacity,Extended?TEXT("MASTERY"):TEXT("POINTS")),820,28,18,Extended?Gold:Accent);
 for(int I=0;I<(Extended?C::MaxEcho:C::Budget);++I)Box(820+I*(Extended?24:12),60,Extended?20:9,7,I<Used?Extended?Gold:Accent:I<Capacity?Dull:Sheet);
 Button(1087,30,144,43,TEXT("B / Esc   Back"),Soft);
 if(Editing)Box(48,94,1183,1,Line);else Box(829,109,402,1,Line);
 Box(829,117,402,494,Base);Box(829,117,402,3,Accent);
 if(!Editing){
  const int First=CallingPages::Start(Id);
  Text(TEXT("LT / RT     PgUp / PgDn"),237,29,15,Mint);
  for(int J=0;J<C::Pages;++J){
   const int X=CallingPages::TabLeft(J),W=CallingPages::TabWidth,Y=CallingPages::TabY,Tall=CallingPages::TabH;
   const bool On=CallingPages::Page(Id)==J,Over=!Modal&&F.Pointer.Over(X,Y,W,Tall);
   Box(X,Y,W,Tall,On?Wash(Accent,.16f):Over?Pick:Base);
   if(On||Over)Box(X,Y+Tall-2,W,2,On?Accent:Soft);
   Text(FString::Printf(TEXT("%d    %s"),J+1,ANSI_TO_TCHAR(CallingPages::Names[J])),X+W*.5f,Y+4,15,On?Accent:Over?White:Soft,true);
  }
  for(int I=First;I<First+C::PageSize;++I){
   const auto& Card=C::Roster[I];const auto A=Tone(I);
   const int X=CallingPages::Left(I),Y=CallingPages::Top(I);
   const bool Hover=!Modal&&F.Pointer.Over(X,Y,181,74);
   const bool Here=Id==I,Equipped=P.Calling()==I;
   Box(X,Y,181,74,Here?Pick:Hover?Wash(A,.09f):Sheet);
   if(Here||Hover)Box(X,Y,4,74,A);
   if(Here){Box(X+4,Y,177,2,A);Box(X+4,Y+72,177,2,A);Box(X+179,Y+2,2,70,A);}
   Icon(I,X+9,Y+14,46);
   const FString Label=Name(Card.Name);
   Text(Label,X+60,Y+16,FMath::Min(18.f,18.f*116.f/FMath::Max(1.f,FluxTextWidth(Label,18.f))),Here?A:White);
   const int Num=C::Spent(P.Vocation.Code(I));
   const FString Status=Equipped?FString(TEXT("EQUIPPED")):Num>0?FString::Printf(TEXT("%d TRAINED"),Num):Name(Card.Style);
   Text(Status,X+60,Y+42,FMath::Min(14.f,14.f*116.f/FMath::Max(1.f,FluxTextWidth(Status,14.f))),Equipped?Mint:Num>0?A:Soft);
  }
  Text(FString::Printf(TEXT("%02d / %02d      ALL CLASSES AVAILABLE"),Id+1,int(C::Count)),830,84,15,Mint);
  if(Equipment){
   for(int I=0;I<18;++I)Box(830+I*22,121,22,143,Wash(Accent,.068f*(1-I/18.f)));
   Icon(Id,846,142,98);
   Text(ActiveName,958,154,ActiveName.Len()>11?27:30,White);
   Text(Need?FString::Printf(TEXT("RANK %d      %d / %d XP"),Grade,Step,Need):FString(TEXT("RANK 30      MAX")),959,200,16,Accent);
   Box(959,233,248,4,Line);
   Box(959,233,248*(Need>0?float(Step)/Need:1.f),4,Accent);
  }
  if(Equipment){
   const auto& Kit=M::Kits[Id];
   const auto Match=P.Attunement(Id);
   const int Matches=Match.Total(),Buff=M::Affinity(Grade),Guard=M::Protection(Grade);
   Text(FString::Printf(TEXT("EQUIPMENT    /    %d OF 4 MATCH"),Matches),852,275,16,Accent);
   auto Entry=[&](int Row,FString Label,FString Item,bool Fits,int Bonus,bool Armor=false){
    const int Y=304+Row*55;
    Box(852,Y+3,3,39,Fits?Mint:Line);
    Text(Label,865,Y,15,Soft);
    const float Pt=FMath::Min(17.f,17.f*340.f/FMath::Max(1.f,FluxTextWidth(Item,17.f)));
    Text(Item,865,Y+20,Pt,Fits?Mint:White);
    const auto Amount=Bonus?FString::Printf(TEXT("%s%d%%"),Armor?TEXT("-"):TEXT("+"),Bonus):FString(TEXT("Rank 2"));
    const auto FitState=FString::Printf(TEXT("%s   /   %s"),Fits?TEXT("Match"):TEXT("No match"),*Amount);
    Text(FitState,1206.f-FluxTextWidth(FitState,15.f),Y,15,Fits?Mint:Soft);
   };
   Entry(0,TEXT("Gun damage"),Name(M::ArmNames[Kit.Main])+TEXT(" or ")+Name(M::ArmNames[Kit.Alt]),Match.Weapon,Buff);
   Entry(1,TEXT("Melee damage"),FString(EdgeText::Tab(Kit.Edge))+TEXT(" / ")+EdgeText::Tab(M::Companion(Id))+TEXT(" / ")+EdgeText::Tab(M::Armature(Id))+TEXT(" / ")+EdgeText::Tab(M::TideBlade(Id)),Match.Strike,Buff);
   Entry(2,TEXT("Incoming damage"),FFluxArmor::Name(Kit.Plate),Match.Plate,Guard,true);
   Entry(3,TEXT("Spell damage"),FString(P.SpellName(Kit.Spell))+TEXT(" or ")+P.SpellName(Kit.Second),Match.Spell,Buff);
   Box(852,525,355,1,Line);
   const int Crest=M::Crest(Grade,Matches);
   Text(Name(Kit.Mark)+FString::Printf(TEXT("    /    +%d%% power"),M::Strength(Grade)),852,539,17,White);
   Text(Crest?FString::Printf(TEXT("Crest %d    /    -%d%% class cooldown"),Crest,3*Crest):FString(TEXT("Rank 5 and two matches unlock a crest.")),852,571,16,Crest?Mint:Soft);
  }else{
   if(!F.Reel.Draw(H,Canvas,F,FReel::Signature(Id),X0+844*U,Y0+129*U,370*U)){
    Box(844,129,370,208,Sheet);Icon(Id,957,141,146);
   }
   const bool Over=F.Pointer.Over(844,129,370,208);
   Box(851,298,185,29,Over?Pick:Base);
   Text(TEXT("L3 / J    Full preview"),863,303,16,Over?White:Mint);
   const auto SignatureTitle=Name(R.Power);
   Text(SignatureTitle,851,349,FMath::Min(24.f,24.f*257.f/FMath::Max(1.f,FluxTextWidth(SignatureTitle,24.f))),White);
   Text(TEXT("LT + Y / 3"),1120,354,17,Accent);
   if(C::Extended(Id)){
    const auto& Chain=FluxAspects::Rule(Id);
    Wrap(Name(R.Summary),851,379,16,Soft,42);
    const auto Gift=T::GiftText({Chain.Gift,Chain.Amount});
    const bool PetNeeded=FluxAspects::NeedsPet(Id)&&!FieldPet::Valid(P.PetSlot);
    const FString Tip=PetNeeded?FString::Printf(TEXT("Equip a pet    /    %s"),ANSI_TO_TCHAR(Chain.Prompt)):
     FString::Printf(TEXT("%s   /   %s"),ANSI_TO_TCHAR(Chain.Prompt),ANSI_TO_TCHAR(Gift.c_str()));
    const float Pt=FMath::Min(16.f,16.f*354.f/FMath::Max(1.f,FluxTextWidth(Tip,16.f)));
    Text(Tip,851,438,Pt,PetNeeded?Gold:Mint);
   }else Wrap(Name(R.Summary),851,384,17,Soft,42);
   Text(FString::Printf(TEXT("%.1fs active     /     %.1fs cooldown"),Lifetime,Rest),851,457,16,Accent);
   Box(851,483,357,1,Line);
   Icon(Id,846,496,53);
   Text(ActiveName,912,493,22,White);
   Text(Need?FString::Printf(TEXT("RANK %d     %d / %d XP"),Grade,Step,Need):FString(TEXT("RANK 30      MAX")),913,524,15,Accent);
   Box(913,549,292,4,Line);
   Box(913,549,292*(Need>0?float(Step)/Need:1.f),4,Accent);
   Text(FString::Printf(TEXT("%s    /    %d ranks    /    %d mastery"),*Name(C::Roster[R.Base].Name),Spent,C::Used(Draft)),851,573,16,Soft);
  }
  Button(48,634,388,50,FString::Printf(TEXT("A / Enter     Train %s"),*ActiveName),White);
  Button(444,634,358,50,Equipment?TEXT("Y / G    Class power"):TEXT("Y / G    Equipment matches"),Gold);
 }else{
#include "VocationMap.inl"
 }
 if(!Notice.IsEmpty()&&!Editing){
  Box(844,577,372,32,Base);
  Text(Notice.IsEmpty()?Cost(F):Notice,851,580,16,Notice.IsEmpty()?Soft:Gold);
 }
 const FString Apply=Current&&!Edited?FString(TEXT("Start / F    Done")):
  FString::Printf(TEXT("Start / F    %s %s"),Current?TEXT("Apply"):TEXT("Equip"),*ActiveName);
 Button(829,634,402,50,Apply,Accent,true);
}
