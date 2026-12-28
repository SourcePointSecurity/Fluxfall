#include "SpellUI.h"
#include "SpellPairs.h"
#include "HudLayout.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"

void AField::GrantTome(FVector Location,bool Elite){
 const FString Result=P->RollTome(Elite);
 if(Result.IsEmpty())return;
 Magic.Drop(*this,Location,P->LastTomeSchool,P->LastTomeGrade);
 SavePending=true;
 // Let an immediately following drop coexist with a legendary announcement.
 if(TomeTime>0 && DropGrade>P->LastTomeGrade)return;
 DropGrade=P->LastTomeGrade;TomeTime=DropGrade==3?5.f:3.2f;TomeMessage=Result;
 FluxSound(GetWorld(),DropGrade==3?16:17);
}

void AField::UseSpell(int32 Slot){
 const int Id=P->SpellSlot(Slot);
 if(Id<0||Id>=UFluxSave::SchoolCount)return;
 const int OldMK=P->SpellMK(Id);
 const auto S=P->Spell(Id);
 SpellNoteTime=0;
 if(Magic.Cast(*this,Id)){
  if(P->SpellMK(Id)>OldMK){
   SpellNote=FString::Printf(TEXT("%s    /    MK %d    %s"),P->SpellName(Id),P->SpellMK(Id),P->SpellMK(Id)<=12?TEXT("+1 POINT"):TEXT("DAMAGE UP"));
   SpellNoteTime=2.3f;
  }
  return;
 }
 if(Magic.Cooldown[Id]>0)SpellNote=FString::Printf(TEXT("%s    /    %.1fs"),P->SpellName(Id),FMath::Max(.1f,Magic.Cooldown[Id]));
 else if(Magic.Mana<S.Cost)SpellNote=FString::Printf(TEXT("Need %d mana"),FMath::CeilToInt(S.Cost));
 else SpellNote=SpellPairs::CastHint(Id,Magic.TideTime()>0,Magic.GateTime()>0&&Magic.GateLeft()>0);
 SpellNoteTime=1.1f;
}

void AField::BookInput(APlayerController* PC,bool Accept,bool BindLeft,bool BindRight){
 auto Press=[&](FKey Pad,FKey Key){return PC->WasInputKeyJustPressed(Pad)||PC->WasInputKeyJustPressed(Key);};
 if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::C)){
  School=(School+1)%UFluxSave::SchoolCount;Node=60;FluxSound(GetWorld(),13);return;
 }
 const int X=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const int Y=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
 const int N=FMath::Clamp(Node-60,0,8);
 Node=60+((N%3+3+X)%3)+3*((N/3+3+Y)%3);
 bool Changed=false;
 if(BindLeft||BindRight) Changed=P->EquipSpell(BindLeft?0:1,School);
 else if(Accept)Changed=P->SpellLearn(School,Node-60);
 else if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::R))Changed=P->SpellRefund(School,Node-60);
 else if(Press(EKeys::Gamepad_LeftShoulder,EKeys::Z))Changed=P->SpellReset(School);
 else if(Press(EKeys::Gamepad_RightShoulder,EKeys::V))Changed=P->CycleCatalyst(School);
 if(Changed){
  if(BindLeft||BindRight||Press(EKeys::Gamepad_RightShoulder,EKeys::V))Insignia.Changed();
  Store();FluxSound(GetWorld(),17);
 }
}

namespace FluxBook {
const FLinearColor Tint[]={{.65f,.44f,1},{1,.33f,.105f},{.20f,.79f,1},{.31f,1,.63f},{.09f,.92f,.88f},{.61f,.44f,1},{.59f,.95f,.22f},{1.f,.73f,.20f}};
static_assert(UE_ARRAY_COUNT(Tint)==UFluxSave::SchoolCount);
const FLinearColor Grade[]={{.46f,.6f,.7f},{.17f,.64f,1},{.74f,.41f,1},{1,.58f,.12f}};
const FLinearColor Ink(.004f,.008f,.018f),Card(.017f,.031f,.055f),Grey(.46f,.64f,.73f),White(.94f,.98f,1),Gold(1,.58f,.13f);
struct FPanel {
 AFluxHUD* H;
 UCanvas* C;
 float U,X0,Y0;
 FPanel(AFluxHUD* HUD,UCanvas* Canvas):H(HUD),C(Canvas){
  U=FMath::Min(C->SizeX/1280.f,C->SizeY/720.f);X0=.5f*(C->SizeX-U*1280);Y0=.5f*(C->SizeY-U*720);
 }
 void Box(float X,float Y,float W,float A,FLinearColor Color){H->DrawRect(Color,X0+X*U,Y0+Y*U,W*U,A*U);}
 void Line(float X,float Y,float ToX,float ToY,FLinearColor Color,float Size=2){
  H->DrawLine(X0+X*U,Y0+Y*U,X0+ToX*U,Y0+ToY*U,Color,Size*U);
 }
 void Text(const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false){
  FluxText(C,S,X0+X*U,Y0+Y*U,Size*U,Color,Center);
 }
 void Rune(int Id,float X,float Y,float R,FLinearColor Color){
  auto Edge=[&](float A,float B,float D,float E){Line(X+A*R,Y+B*R,X+D*R,Y+E*R,Color,FMath::Max(1.4f,.108f*R));};
  if(Id==0){
   Edge(.31f,-1,-.61f,.09f);Edge(-.61f,.09f,.61f,-.09f);Edge(.61f,-.09f,-.31f,1);
   Edge(-.31f,1,-.04f,.30f);Edge(.31f,-1,.04f,-.30f);
  }else if(Id==1){
   Edge(0,-1,-.4f,-.03f);Edge(-.4f,-.03f,-.68f,-.31f);Edge(-.68f,-.31f,-.77f,.39f);
   Edge(-.77f,.39f,-.36f,.88f);Edge(-.36f,.88f,.36f,.88f);Edge(.36f,.88f,.78f,.39f);
   Edge(.78f,.39f,.65f,-.35f);Edge(.65f,-.35f,0,-1);
   for(int I:{-1,1})Edge(.35f*I,.88f,0,.12f);
  }else if(Id==2){
   for(int I=0;I<6;I++){
    float A=PI*I/3.f,L=FMath::Sin(A),V=FMath::Cos(A);
    Edge(0,0,L,V);for(int J:{-1,1}) Edge(.48f*L,.48f*V,.72f*L+V*.23f*J,.72f*V-L*.23f*J);
   }
  }else if(Id==4){
   for(float V:{-.26f,.45f}){
    Edge(-.98f,V+.24f,-.55f,V-.17f);Edge(-.55f,V-.17f,.21f,V+.15f);
    Edge(.21f,V+.15f,.61f,V+.09f);Edge(.61f,V+.09f,.97f,V-.34f);
   }
   Edge(-.56f,-.67f,-.18f,-.92f);Edge(-.18f,-.92f,.18f,-.53f);
  }else if(Id==5){
   Edge(.24f,-1,-.58f,-.66f);Edge(-.58f,-.66f,-.79f,.13f);Edge(-.79f,.13f,-.37f,.82f);
   Edge(-.37f,.82f,.36f,.92f);Edge(.36f,.92f,.92f,.4f);Edge(.92f,.4f,.21f,.34f);
   Edge(.21f,.34f,-.15f,-.26f);Edge(-.15f,-.26f,.24f,-1);Edge(.48f,-.42f,.94f,-.42f);
   Edge(.71f,-.65f,.71f,-.19f);
  }else if(Id==6){
   Edge(0,1,0,-1);
   for(int J:{-1,1}){
    Edge(0,.60f,J*.73f,.02f);Edge(J*.73f,.02f,J*.90f,-.63f);
    Edge(J*.90f,-.63f,J*.23f,-.30f);Edge(J*.23f,-.30f,0,.05f);
    Edge(J*.65f,.84f,0,.55f);
   }
  }else if(Id==7){
   for(int J:{-1,1}){
    Edge(0,-1,J*.52f,0);Edge(J*.52f,0,0,1);
    Edge(J*.77f,-.45f,J*.97f,0);Edge(J*.97f,0,J*.77f,.45f);
   }
   Edge(-.16f,0,.16f,0);Edge(0,-.20f,0,.20f);
  }else for(int I:{-1,1}){
   Edge(0,1,.74f*I,.21f);Edge(.74f*I,.21f,.92f*I,-.91f);Edge(.92f*I,-.91f,.31f*I,-.52f);
   Edge(.31f*I,-.52f,0,-.52f);Edge(.50f*I,-.05f,.21f*I,.13f);Edge(.21f*I,.13f,0,.65f);
  }
 }
};
}

namespace FluxBook
{
#include "BondPage.inl"
#include "SigilPage.inl"
static bool DrawFocusArt(FPanel& D,int School,float X,float Y,float Edge)
{
 // Match operator portraits: one immutable texture per item, loaded on first visit.
 static TStrongObjectPtr<UTexture2D> Art[UFluxSave::SchoolCount];
 static bool Tried[UFluxSave::SchoolCount]={};
 if(School<0||School>=UFluxSave::SchoolCount)return false;
 if(!Tried[School])
 {
  Tried[School]=true;
  const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Focus%d.png"),School+1);
  if(FPaths::FileExists(Path))Art[School].Reset(FImageUtils::ImportFileAsTexture2D(Path));
 }
 if(!Art[School].IsValid())return false;
 D.H->DrawTexture(Art[School].Get(),D.X0+X*D.U,D.Y0+Y*D.U,Edge*D.U,Edge*D.U,0,0,1,1);
 return true;
}

void DrawRituals(AFluxHUD* HUD,AField* F,UCanvas* Canvas)
{
 FPanel D(HUD,Canvas);
 const auto* P=F->P.Get();
 const int K=FMath::Clamp(F->Rituals.Row,0,UFluxSave::SchoolCount-1);
 const auto Accent=Tint[K];
 const bool Owned=P->RitualOwned(K),Selected=Owned?P->RitualSlot==K:P->RitualTarget==K;
 const bool Trophy=K==3;
 const TCHAR* Sources[]={TEXT("Prism"),TEXT("Weevil"),TEXT("Sentry"),TEXT("Original trio"),TEXT("Scorpion"),TEXT("Hornet"),TEXT("Harvester"),TEXT("Specter")};
 const TCHAR* Style[]={TEXT("Split the chain"),TEXT("Set an ambush"),TEXT("Carry the storm"),TEXT("Hunt the windup"),TEXT("Haul them in"),TEXT("Faster orbits"),TEXT("Hold your ground"),TEXT("Snap focus")};
 const TCHAR* Effect[][3]={
  {TEXT("Lightning forks through groups and seeks"),TEXT("out projecting Prisms. Same target limit."),TEXT("+30% jump range     /     -15% damage")},
  {TEXT("Fireballs stick on impact. Enemies trip the"),TEXT("trap, or it bursts after 1.8 seconds."),TEXT("+20% damage     /     -20% blast radius")},
  {TEXT("Ice Storm follows you. Keep moving after"),TEXT("a Sentry locks on. Same pulse count."),TEXT("+20% pulse rate     /     -30% radius")},
  {TEXT("Wolves favor enemies preparing attacks."),TEXT("Interrupts stun non-bosses twice as long."),TEXT("+35% leash range     /     -20% damage")},
  {TEXT("A stronger tide draws ground troops into"),TEXT("your line. Each leg crosses in 1.05s."),TEXT("+75% pull     /     -14% damage")},
  {TEXT("Recall blades sooner. Launch lock drops"),TEXT("to 0.25s. Dark Moon slashes faster too."),TEXT("-22% return or orbit time   /   -12% damage")},
  {TEXT("Plant much closer, up to 6.5 m away."),TEXT("Stand behind the pods to catch bolts."),TEXT("+30% blast radius   /   -18% damage")},
  {TEXT("Aim briefly and release for a fast shot."),TEXT("Also speeds up automatic beams."),TEXT("-37% charge time   /   -20% damage")}
 };
 static_assert(UE_ARRAY_COUNT(Effect)==UFluxSave::SchoolCount&&UE_ARRAY_COUNT(Sources)==UFluxSave::SchoolCount&&UE_ARRAY_COUNT(Style)==UFluxSave::SchoolCount);
 const bool BonusReady=P->RitualBonusWave!=P->Wave;
 HUD->DrawRect(FLinearColor(.001f,.003f,.009f,.92f),0,0,Canvas->SizeX,Canvas->SizeY);
 D.Box(32,25,1216,670,Ink);D.Box(32,25,1216,3,Accent);
 D.Text(TEXT("LEGENDARY FOCI"),56,43,31,White);
 D.Text(FString(TEXT("EQUIPPED    /    "))+P->RitualName(P->RitualSlot),486,55,16,Gold);
 D.Text(FString(TEXT("HUNT    /    "))+P->RitualName(P->RitualTarget),892,55,16,Grey);
 D.Text(TEXT("One focus changes how a spell works. Keep your tome, catalyst and skill ranks."),56,99,18,Grey);
 D.Text(TEXT("Y / C     Vanguard sigils"),939,99,18,Gold);
 for(int I=0;I<UFluxSave::SchoolCount;++I)
 {
  const int Y=148+53*I,Total=I==3?3:4,Done=P->RitualProgress(I);
  const bool On=I==K;
  const auto Color=Tint[I];
  const auto TextColor=On?Ink:Color;
  D.Box(56,Y,500,48,On?Color:Card);D.Box(56,Y,4,48,Color);
  D.Box(64,Y+2,44,44,Ink);
  if(!DrawFocusArt(D,I,65,Y+3,42))D.Rune(I,86,Y+24,16,Color);
  D.Text(P->RitualName(I),121,Y+2,19,On?Ink:White);
  D.Text(P->SpellName(I),121,Y+25,15,TextColor);
  if(P->RitualOwned(I))
   D.Text(P->RitualSlot==I?TEXT("EQUIPPED"):TEXT("OWNED"),435,Y+13,16,TextColor,true);
  else
  {
   D.Text(FString::Printf(TEXT("%s   %d / %d"),P->RitualTarget==I?TEXT("TRACKED"):TEXT("HUNT"),Done,Total),441,Y+5,15,TextColor,true);
   for(int J=0;J<Total;++J)D.Box(373+J*36,Y+31,31,6,J<Done?TextColor:On?FLinearColor(.2f,.27f,.28f,.4f):Ink);
  }
 }
 D.Box(580,148,644,419,Card);D.Box(580,148,644,3,Accent);
 DrawFocusArt(D,K,1070,153,128);
 D.Text(P->SpellName(K),607,173,18,Accent);
 D.Text(Style[K],607,209,31,White);
 D.Text(Effect[K][0],607,283,20,White);D.Text(Effect[K][1],607,313,20,White);
 D.Text(Effect[K][2],607,355,19,Accent);
 D.Box(607,391,588,1,Grey);
 if(Owned)
 {
  const bool Bound=P->SpellSlot(0)==K||P->SpellSlot(1)==K;
  D.Text(Selected?TEXT("Equipped for future casts"):TEXT("Ready to equip"),607,415,23,Gold);
  D.Text(Bound?TEXT("This spell is in your loadout."):TEXT("Bind the spell in your spellbook to use it."),607,467,18,White);
  D.Text(TEXT("Switch freely. Active spells keep their original effect."),607,507,17,Grey);
 }
 else if(Trophy)
 {
  D.Text(TEXT("Complete the original hunts"),607,415,23,Gold);
  D.Text(TEXT("Earn Prism Fork, Ember Snare and Squall."),607,467,18,White);
  D.Text(TEXT("The collection is permanent across operators."),607,507,17,Grey);
 }
 else
 {
  D.Text(FString(TEXT("Hunt   /   "))+Sources[K],607,415,23,Gold);
  D.Text(P->RitualClaimed(K)?TEXT("First kill credited. Return next sector."):
      TEXT("First kill of this type each sector adds one step."),607,467,18,White);
  D.Text(!BonusReady?TEXT("Hunt bonus earned. Next bonus in a new sector."):
      P->RitualClaimed(K)?TEXT("Track a different hunt for this sector's bonus."):
      Selected?TEXT("Next kill or first boss reward adds a bonus step."):
      TEXT("Track to earn a bonus from this enemy or a boss."),607,507,17,Grey);
 }
 const bool Disabled=(F->Practice&&(!F->Proof.Active||!Owned))||(Trophy&&!Owned);
 const TCHAR* Hint=F->Proof.Active?TEXT("Proofroom    /    Try any owned focus. Changes last until exit."):
                   F->Practice?TEXT("Practice    /    Return to campaign to earn or equip foci."):
     F->SaveFail?TEXT("Save failed. Selection active in this session."):
     TEXT("One shared hunt bonus per sector. Retrying keeps earned steps and completed hunts.");
 D.Text(Hint,57,597,17,Gold);
 D.Box(56,632,1168,1,Card);
 D.Text(TEXT("UP / DOWN    Browse"),56,653,16,White);
 D.Text(Owned?TEXT("A / ENTER    Equip"):TEXT("A / ENTER    Track"),352,653,16,!Disabled&&!Selected?Accent:Grey);
 D.Text(Owned?TEXT("X / R    Unequip"):TEXT("X / R    Untrack"),654,653,16,!Disabled&&Selected?White:Grey);
 D.Text(TEXT("B / TAB    Spellbook"),1010,653,16,White);
}
}

namespace FluxBook
{
 struct FBookRows
 {
  int Start=226,Step=96,Height=76;
  float Hint=501;
  float Panel=334,Title=195,Effect=228,Need=252,Rule1=277;
  float Aim=287,Stats=313,Area=341,Rule2=367;
  float Tome=378,Core=408,Modifier=436,Cycle=477;
 };

 static void PairStrip(FPanel& D,const UFluxSave& P,int K,const FFluxSpellStats& Pick)
 {
  using namespace SpellPairs;
  const int Left=P.SpellSlot(0),Right=P.SpellSlot(1);
  const auto* Current=ArcPair::Rule(Left,Right);
  if(!Current)return;
  const float A=Left==K?Pick.Cost:P.Spell(Left).Cost;
  const float B=Right==K?Pick.Cost:P.Spell(Right).Cost;
  D.Text(TEXT("SPELL PAIRS"),55,530,17,Gold);
  D.Text(TEXT("Hit one enemy with both spells within 3s. Bonus on second hit."),184,530,16,White);
  D.Text(TEXT("Combat    LT + LB / RB   or   1 / 2"),680,530,16,White);
  D.Text(TEXT("VIEW / BACKSPACE    Foci + sigils"),945,530,16,Gold);
  auto CardBase=[&](float X,FLinearColor Edge){
   D.Box(X,555,384,83,Card);D.Box(X,555,4,83,Edge);
  };
  auto Pair=[&](float X,const ArcPair::FRule& Rule,float Total){
   D.Text(Rule.Name,X+15,584,21,White);
   D.Text(FString::Printf(TEXT("%.1f mana total"),Total),X+243,587,16,Grey);
   D.Text(Rule.Effect,X+15,612,17,White);
  };
  CardBase(55,Gold);
  D.Text(TEXT("EQUIPPED"),70,561,16,Gold);
  D.Text(FString::Printf(TEXT("%s + %s"),P.SpellName(Left),P.SpellName(Right)),183,561,16,White);
  Pair(55,*Current,A+B);
  for(int Slot=0;Slot<2;++Slot){
   const auto Result=Project(Left,Right,K,Slot,A,B,Pick.Cost);
   const float X=447.f+392.f*Slot;
   if(Result.Change==EBind::Replace&&Result.Rule){
    const int Partner=Slot?Left:Right;
    CardBase(X,Tint[K]);
    D.Text(Slot?TEXT("RT / P    Bind right"):TEXT("LT / U    Bind left"),X+15,561,17,Tint[K]);
    D.Text(FString(TEXT("Keep "))+P.SpellName(Partner),X+197,562,16,White);
    Pair(X,*Result.Rule,Result.Cost);
   }else{
    // Both bindings keep this pairing. Show which side will move rather
    // than repeating the same effect on all three cards.
    const int Id=Slot?Right:Left;
    CardBase(X,Tint[Id]);
    D.Text(Slot?TEXT("RIGHT SLOT"):TEXT("LEFT SLOT"),X+15,561,16,Tint[Id]);
    D.Text(Slot?TEXT("LT + RB   /   2"):TEXT("LT + LB   /   1"),X+243,561,16,White);
    D.Text(P.SpellName(Id),X+15,584,21,White);
    D.Text(FString::Printf(TEXT("%.1f mana"),Slot?B:A),X+243,587,16,Grey);
    if(Result.Change==EBind::Swap){
     D.Text(Slot?TEXT("RT / P    Swap sides"):TEXT("LT / U    Swap sides"),X+15,612,17,Tint[K]);
    }else D.Text(TEXT("Selected spell is already here"),X+15,612,17,Grey);
   }
  }
 }
}

void DrawSpellbook(AFluxHUD* HUD,AField* F,UCanvas* Canvas){
 if(F->Bonds.Open){FluxBook::DrawBonds(HUD,F,Canvas);return;}
 if(F->Rituals.Open&&F->Insignia.Open){FluxBook::DrawSigils(HUD,F,Canvas);return;}
 if(F->Rituals.Open){FluxBook::DrawRituals(HUD,F,Canvas);return;}
 using namespace FluxBook;
 FPanel D(HUD,Canvas);
 const auto* P=F->P.Get();
 const int K=FMath::Clamp(F->School,0,UFluxSave::SchoolCount-1),N=FMath::Clamp(F->Node-60,0,8),G=P->TomeGrade(K);
 const auto Bright=Tint[K];
 const auto S=P->Spell(K);
 FBookRows Rows;
#if !UE_BUILD_SHIPPING
 const bool Reference=SpellPairs::Before(*F);
 if(Reference)Rows={232, 107, 82, 534, 391, 198, 237, 267, 302, 315, 345, 377, 416, 428, 464, 495, 536};
#endif
 const int Cata=P->Catalyst(K);
 const TCHAR* Books[]={TEXT("NO TOME"),TEXT("RARE"),TEXT("EPIC"),TEXT("LEGENDARY")};
 const TCHAR* Counts[]={TEXT("targets"),TEXT("orbs"),TEXT("pulses"),TEXT("in pack"),TEXT("wave"),TEXT("blades"),TEXT("pods"),TEXT("beams")};
 const TCHAR* Aim[]={TEXT("Aim at one enemy to arc through a group."),TEXT("Launch an explosive volley along your aim."),TEXT("Call a freezing storm over a target area."),TEXT("Summon a hunting pack to chase enemies."),
  TEXT("Pull foes inward. The end bursts for 65%."),
  S.Mode==1?TEXT("Auto slash near you instead of launching."):TEXT("Direct gun hits send a blade at that foe."),
  TEXT("Pods burst on foes or block one bolt."),
  S.Mode==1?TEXT("Hold aim to fire at full charge."):TEXT("Hold aim to charge. Release to fire.")};
 static_assert(UE_ARRAY_COUNT(Aim)==UFluxSave::SchoolCount&&UE_ARRAY_COUNT(Counts)==UFluxSave::SchoolCount);
 HUD->DrawRect(FLinearColor(.001f,.003f,.009f,.84f),0,0,Canvas->SizeX,Canvas->SizeY);
 D.Box(32,25,1216,670,FLinearColor(.004f,.009f,.020f,.96f));D.Box(32,25,1216,3,Bright);
 D.Text(TEXT("SPELLBOOK"),55,39,32,White);
 D.Text(TEXT("Y / C    Change school"),298,49,17,Bright);
 D.Text(TEXT("L3 / T    Base skills"),531,49,17,Grey);
 D.Text(TEXT("R3 / N    Moonwell"),740,49,17,BondColor[2]);
 D.Text(P->Spec==2?TEXT("Arcanist    /    Lower mana and CD"):TEXT("Cast to earn school points"),1084,49,16,Gold,true);
 for(int I=0;I<UFluxSave::SchoolCount;I++){
  const int X=55+147*I;const bool On=K==I;
  const auto Accent=Tint[I];
  D.Box(X,91,141,79,On?Accent:Card);
  D.Rune(I,X+17,112,11,On?Ink:Accent);
  D.Text(P->SpellName(I),X+34,101,I==0?13.f:15.f,On?Ink:White);
  const int Bound=I==P->SpellSlot(0)?1:I==P->SpellSlot(1)?2:0;
  const TCHAR* Status[]={TEXT("FREE"),TEXT("LT+LB / 1"),TEXT("LT+RB / 2")};
  D.Text(FString::Printf(TEXT("MK%02d  %s"),P->SpellMK(I),Status[Bound]),X+8,136,14,On?Ink:Accent);
 }
 const int Need=P->SpellNeed(K),Progress=P->SpellProgress(K);
 D.Text(FString::Printf(TEXT("%d POINT%s"),P->SpellPoints(K),P->SpellPoints(K)==1?TEXT(""):TEXT("S")),55,188,22,Gold);
 D.Text(Need>0?FString::Printf(TEXT("%d / %d XP TO NEXT MK"),Progress,Need):FString(TEXT("MAX MASTERY")),219,193,16,Grey);
 D.Box(479,199,263,6,Card);D.Box(479,199,263*(Need>0?FMath::Clamp(float(Progress)/Need,0.f,1.f):1.f),6,Bright);
 for(int I=0;I<9;I++){
  const auto& Perk=P->SpellNode(K,I);
  const int X=55+232*(I%3),Y=Rows.Start+Rows.Step*(I/3),Rank=P->SpellRank(K,I),Max=P->SpellMax(I);
  const bool Focus=N==I;
  const bool Open=Rank>0||P->SpellRequirement(K,I).IsEmpty();
  if(I>=3)D.Line(X+111,Y-(Rows.Step-Rows.Height),X+111,Y,Rank>0?Bright:FLinearColor(.07f,.13f,.20f),3);
  D.Box(X,Y,223,Rows.Height,Focus?Bright:Card);
  D.Text(Perk.Name,X+14,Y+10,19,Focus?Ink:Open?White:Grey);
  D.Text(FString::Printf(TEXT("%d / %d"),Rank,Max),X+14,Y+46,17,Focus?Ink:Open?Bright:Grey);
  for(int J=0;J<Max;J++)D.Box(X+187-30*(Max-1-J),Y+52,23,8,J<Rank?(Focus?Ink:Bright):(Focus?FLinearColor(.14f,.16f,.23f):FLinearColor(.07f,.13f,.2f)));
 }
 if(K==3)D.Text(FString::Printf(TEXT("Moonwell    /    %s    /    %s     R3 or N to compare forms"),FCompanionMenu::FormName(S.Form),FCompanionMenu::GiftName(S.Form,S.Gift)),55,Rows.Hint,16,Bright);
 else if(K==6)D.Text(S.Mode==1?TEXT("Look along a lane to plant a row. Each blast pulses twice."):TEXT("Face a group or aim down to cover a doorway with pods."),55,Rows.Hint,16,Bright);
 else if(K==7)D.Text(S.Mode==1?TEXT("Keep aiming to stream beams. Release aim to conserve them."):TEXT("Charge above the notch, then release aim. A full bar deals full damage."),55,Rows.Hint,16,Bright);
 else if(K>=4)D.Text(S.Focused?Aim[K]:K==4?TEXT("Ground wave    /    Cast on clear terrain to line up the crowd."):
   S.Mode==1?TEXT("Close orbit    /    Step within range of the nearest group."):TEXT("Aim for a durable foe. A killing shot can waste a blade."),55,Rows.Hint,16,Bright);
#if !UE_BUILD_SHIPPING
 else if(Reference)D.Text(TEXT("Follow one column to a capstone. Pair two different spells within 3s."),55,Rows.Hint,16,Grey);
#endif
 else D.Text(TEXT("Follow a column to its capstone. Each enemy has a 2s cooldown after a combo."),55,Rows.Hint,16,Grey);
 D.Box(765,186,458,Rows.Panel,Card);
 D.Text(P->SpellNode(K,N).Name,787,Rows.Title,26,Bright);
 D.Text(P->SpellNode(K,N).Effect,787,Rows.Effect,K>=4?17:19,White);
 const auto NeedText=P->SpellRequirement(K,N);
 D.Text(NeedText.IsEmpty()?TEXT("A / ENTER     Learn for 1 point"):NeedText,787,Rows.Need,17,Gold);
 D.Box(785,Rows.Rule1,412,1,Grey);
 D.Text(S.Focused?FString(TEXT("FOCUS   /   "))+P->RitualName(K):FString(Aim[K]),787,Rows.Aim,17,S.Focused?Gold:White);
 if(K==3)D.Text(FString::Printf(TEXT("%.0f BITE     %.1fs CD     %.1f MANA"),S.Damage*MoonBond::Bite(S.Form),S.Cooldown,S.Cost),787,Rows.Stats,20,Bright);
 else D.Text(FString::Printf(TEXT("%.0f DMG     %.1fs CD     %.1f MANA"),S.Damage,S.Cooldown,S.Cost),787,Rows.Stats,20,Bright);
 if(K==4)D.Text(FString::Printf(TEXT("%.1f m travel   /   %.1f m radius   /   %.2fs stun"),S.Reach*.01,S.Radius*.01,S.Stun),787,Rows.Area,16,Grey);
 else if(K==7)D.Text(FString::Printf(TEXT("%d beams   /   %.2fs charge   /   %.1fs active"),S.Count,S.Interval,S.Duration),787,Rows.Area,16,Grey);
 else if(K==5)D.Text(FString::Printf(TEXT("%d blades   /   %d %s   /   %.1f m   /   %.1fs"),S.Count,S.Budget,S.Mode==1?TEXT("sweeps"):TEXT("shots"),.01*(S.Mode==1?S.Radius:S.Reach),S.Duration),787,Rows.Area,16,Grey);
 else D.Text(FString::Printf(TEXT("%d %s     /     %.1f m     /     %.2fs %s"),S.Count,Counts[K],S.Radius/100.f,K<2?S.Stun:S.Duration,K<2?TEXT("stun"):TEXT("duration")),787,Rows.Area,16,Grey);
 D.Box(785,Rows.Rule2,412,1,Grey);
 const FString Book=G?FString::Printf(TEXT("%s TOME    /    RANK %d"),Books[G],P->TomeRank(K)):FString(TEXT("Find tomes on kills and in caches"));
 D.Text(Book,787,Rows.Tome,18,Grade[G]);
 int Found=0;for(int I=1;I<UFluxSave::CatalystCount;I++)Found+=P->CatalystOwned(K,I)?1:0;
 D.Text(FString::Printf(TEXT("CATALYST    %d/8     %s"),Found,P->CatalystName(Cata)),787,Rows.Core,18,White);
 D.Text(P->CatalystText(Cata),787,Rows.Modifier,17,Grey);
 D.Text(Found?TEXT("RB / V     Cycle equipped catalyst"):TEXT("A first drop equips its catalyst"),787,Rows.Cycle,16,Bright);
#if !UE_BUILD_SHIPPING
 if(Reference){
  // Match the pre-release layout only for the isolated A/B trial.
  if(const auto* Combo=ArcPair::Rule(P->SpellSlot(0),P->SpellSlot(1)))
   D.Text(FString(TEXT("EQUIPPED PAIR    /    "))+Combo->Name+TEXT("    /    ")+Combo->Effect,55,560,17,Bright);
  D.Box(55,592,1168,43,Card);
  D.Text(TEXT("LT / U   Bind left"),73,604,17,Bright);
  D.Text(TEXT("RT / P   Bind right"),277,604,17,Bright);
  D.Text(TEXT("LT + LB / RB    Cast    /    1 or 2"),509,604,16,White);
  D.Text(TEXT("VIEW / BACKSPACE    Foci + sigils"),894,604,17,Gold);
 }else
#endif
 PairStrip(D,*P,K,S);
 D.Text(TEXT("D-PAD / ARROWS   Move"),56,654,16,Grey);
 D.Text(TEXT("A / ENTER   Learn"),314,654,16,White);
 D.Text(TEXT("X / R   Refund"),523,654,16,White);
 D.Text(TEXT("LB / Z   Reset school"),712,654,16,White);
 D.Text(TEXT("B / TAB   Armory"),1040,654,16,Grey);
}


void DrawCasting(AFluxHUD* HUD,AField* F,UCanvas* Canvas){
 using namespace FluxBook;
 FPanel D(HUD,Canvas);
 const auto* P=F->P.Get();
 const auto& Magic=F->Magic;
 const float Base=720+D.Y0/D.U;
 const FLinearColor Dark(.004f,.012f,.023f,.94f),Ice(.13f,.94f,.88f),ManaColor(.46f,.56f,1.f);
 D.Box(360,Base-129,372,31,Dark);
 D.Text(FString::Printf(TEXT("%d  MANA"),FMath::FloorToInt(Magic.Mana)),372,Base-124,16,ManaColor);
 D.Box(478,Base-116,242,6,Card);D.Box(478,Base-116,242*FMath::Clamp(Magic.Mana/Magic.MaxMana,0.f,1.f),6,ManaColor);
 D.Box(737,Base-129,183,31,Dark);
 D.Text(F->DashCD>0?FString::Printf(TEXT("EVADE   %.1f s"),F->DashCD):TEXT("B / CTRL   EVADE"),828,Base-124,16,F->DashCD>0?Grey:Ice,true);
 for(int I=0;I<2;I++){
  const int Id=P->SpellSlot(I);
  if(Id<0||Id>=UFluxSave::SchoolCount)continue;
  const float T=Magic.Cooldown[Id],Cost=P->Spell(Id).Cost,X=I?643:475;
  const bool Ready=T<=0&&Magic.Mana>=Cost;
  const auto Color=Tint[Id];
  D.Box(X,Base-94,162,66,Dark);
  if(P->RitualSlot==Id)D.Box(X,Base-94,3,60,Gold);
  if(F->SpellAim)D.Box(X,Base-94,162,2,Color);
  D.Rune(Id,X+17,Base-75,10,Color);
  D.Text(Id==3?FCompanionMenu::FormName(P->WolfForm()):P->SpellName(Id),X+34,Base-86,16,Ready?White:Grey);
  D.Text(I?TEXT("LT+RB / 2"):TEXT("LT+LB / 1"),X+9,Base-58,14,Color);
  FString Info=T>0?FString::Printf(TEXT("%.1fs"),T):FString::Printf(TEXT("%.1f MP"),Cost);
  const bool Thorn=Id==6&&Magic.ActiveRoots()>0,Lens=Id==7&&Magic.SunSeconds()>0.f;
  if(Thorn)Info=FString::Printf(TEXT("%d live"),Magic.ActiveRoots());
  if(Lens)Info=FString::Printf(TEXT("%.1fs"),Magic.SunSeconds());
  D.Text(Info,X+128,Base-58,T>0?14:13,Thorn||Lens?Color:T<=0&&!Ready?Gold:White,true);
  D.Box(X,Base-33,162,5,Card);
  float Fill=T>0?1-T/FMath::Max(.001f,Magic.Duration[Id]):Magic.Mana/FMath::Max(.01f,Cost);
  D.Box(X,Base-33,162*FMath::Clamp(Fill,0.f,1.f),5,Ready?Color:Grey);
  const float SupportT=I?F->Pulse:F->Heal,SX=I?811:360;
  D.Box(SX,Base-94,109,66,Dark);
  D.Text(I?TEXT("RB / F   NOVA"):TEXT("LB / E   HEAL"),SX+54,Base-84,14,F->SpellAim?Grey:White,true);
  D.Text(SupportT>0?FString::Printf(TEXT("%.1fs"),SupportT):TEXT("READY"),SX+54,Base-59,16,SupportT>0?Grey:Ice,true);
  D.Box(SX,Base-33,109,5,Card);
  D.Box(SX,Base-33,109*FMath::Clamp(1-SupportT/((I?10:14)*P->Cooldown()),0.f,1.f),5,Ice);
 }
 if(F->SpellNoteTime>0){
  D.Box(448,Base-204,384,30,Dark);
  D.Text(F->SpellNote,640,Base-198,16,White,true);
 }else if(!F->Dead&&!F->Clear){
  const auto& Sig=F->Insignia;
  const bool Primed=Sig.Prime.Live(F->Age);
  if(Primed||Sig.Flash>0){
   const FLinearColor C=Primed?InkColor[Sig.Prime.Kind-1]:Ice;
   D.Box(448,Base-204,384,30,Dark);
   D.Text(Sig.Prompt(*F),640,Base-199,16,C,true);
   if(Primed){
    const float Remaining=FMath::Clamp((Sig.Prime.Until-F->Age)/Sig.Prime.Span,0.f,1.f);
    D.Box(448,Base-176,384*Remaining,2,C);
   }
  }
 }
 if(Magic.SunSeconds()>0&&!F->Dead&&!F->Clear){
  // Separate half-bars leave the vertical range marks and center free.
  const float Fraction=Magic.SunCharge(),Y=435.f;
  const bool Full=Fraction>.999f;
  const float Need=Magic.LensAuto()?1.f:GlassGarden::Trigger;
  if(Fraction>0&&F->Aim>.24f){
   for(int Sign:{-1,1}){
    const float Start=640.f+Sign*14.f;
    D.Box(Sign>0?Start-1:Start-42,Y-2,43,7,Ink);
    D.Box(Sign>0?Start:Start-40*Fraction,Y,40*Fraction,3,Fraction>=Need?Tint[7]:Grey);
    D.Box(Start+Sign*40*Need-1,Y-1,2,5,White);
   }
  }
  if(Magic.SunCharge()>0||!F->OutputCab.Applied.Compact){
   const TCHAR* Prompt=Magic.LensAuto()?TEXT("HOLD AIM"):Fraction>=Need?TEXT("RELEASE"):TEXT("CHARGE");
   D.Box(563,447,154,22,Dark);
   D.Text(FString::Printf(TEXT("%s   /   %d"),Prompt,Magic.SunShots()),640,450,14,Full?White:Tint[7],true);
  }
 }
 if(Magic.GateTime()>0||Magic.TideTime()>0){
  FString Active;
  if(Magic.TideTime()>0)Active=FString::Printf(TEXT("TIDE %.1fs   "),Magic.TideTime());
  if(Magic.GateTime()>0)Active+=FString::Printf(TEXT("MOON %.1fs   %d LEFT  %s"),Magic.GateTime(),Magic.GateLeft(),Magic.AutoGate()?TEXT("AUTO"):Magic.GateReady()?TEXT("GO"):TEXT("..."));
  const float Y=Base-187-(Magic.WolfTime>0||Magic.StormTime>0?105:0);
  D.Box(938+D.X0/D.U,Y,312,31,Dark);
  D.Text(Active,1094+D.X0/D.U,Y+6,15,Ice,true);
 }
 if(Magic.WolfTime>0||Magic.StormTime>0){
  FString Active;
  if(Magic.WolfTime>0){
   const int Kind=Magic.Form();
   if(Kind==1)Active=FString::Printf(TEXT("GUARD %d%s  %.1fs    "),Magic.GuardLeft(),Magic.Primed()?TEXT(" +"):TEXT(""),Magic.WolfTime);
   else Active=FString::Printf(TEXT("%s  %.1fs    "),Kind==2?(Magic.Rushing()?TEXT("RUSH"):TEXT("HART")):TEXT("PACK"),Magic.WolfTime);
  }
  if(Magic.StormTime>0)Active+=FString::Printf(TEXT("STORM   %.1fs"),Magic.StormTime);
  D.Box(938+D.X0/D.U,Base-187,312,31,Dark);
  D.Text(Active,1094+D.X0/D.U,Base-181,16,Ice,true);
 }
 const auto Layout=CampaignHud::Measure(*F);
 if(F->TomeTime>0){
  const float X=888+D.X0/D.U,T=float(Layout.TomeTop)-D.Y0/D.U;
  const auto Color=Grade[F->DropGrade];
  D.Box(X,T,362,48,Dark);
  D.Box(X,T,3,48,Color);
  D.Text(TEXT("TOME ACQUIRED     /     LT + UP  or  G"),X+14,T+4,14,Color);
  D.Text(F->TomeMessage,X+14,T+23,F->TomeMessage.Len()>42?13.f:15.f,White);
 }
 if(F->Rituals.Until>F->Age){
  const float X=888+D.X0/D.U,Y=float(Layout.AwardTop)-D.Y0/D.U;
  D.Box(X,Y,362,48,Dark);D.Box(X,Y,3,48,Gold);
  D.Text(F->Rituals.Title,X+14,Y+4,14,Gold);D.Text(F->Rituals.Detail,X+14,Y+23,17,White);
 }else if(F->Bonds.Flash&&!F->Practice&&!F->Proof.Active&&!F->Clear&&!F->Dead){
  const int Kind=F->Bonds.Flash,Count=P->Bond().Marks(Kind);
  const float X=888+D.X0/D.U,Y=float(Layout.AwardTop)-D.Y0/D.U;
  const auto Color=BondColor[Kind];
  const TCHAR* Unlock=Count==2?TEXT("FORM UNLOCKED"):Count==4?(P->SpellMK(3)>=3?TEXT("GIFTS OPEN"):TEXT("GIFTS AT MK 3")):TEXT("MARK FOUND");
  D.Box(X,Y,362,48,Dark);D.Box(X,Y,3,48,Color);
  D.Text(TEXT("MOONWELL   /   LT + UP or G    then    R3 / N"),X+14,Y+4,14,Color);
  D.Text(FString::Printf(TEXT("%s   %d/4    %s"),FCompanionMenu::FormName(Kind),Count,Unlock),X+14,Y+23,16,White);
 }else if(F->Insignia.Notice&&!F->Practice&&!F->Proof.Active&&!F->Clear&&!F->Dead){
  const int Kind=F->Insignia.Notice;
  const float X=888+D.X0/D.U,Y=float(Layout.AwardTop)-D.Y0/D.U;
  D.Box(X,Y,362,48,Dark);D.Box(X,Y,3,48,InkColor[Kind-1]);
  D.Text(TEXT("SPELLBOOK   /   VIEW or BACKSPACE    then Y / C"),X+14,Y+4,14,InkColor[Kind-1]);
  D.Text(FString::Printf(TEXT("%s    /    %s"),P->CatalystName(Kind+4),
   F->Insignia.Result==2?TEXT("ETCHED SIGIL"):TEXT("SIGIL FOUND")),X+14,Y+23,17,White);
 }
}

