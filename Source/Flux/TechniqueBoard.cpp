#include "Technique.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

namespace LensPanel
{
 struct FOption {const TCHAR* Name;const TCHAR* Line;const TCHAR* Detail;};
 static constexpr const TCHAR* Names[]={TEXT("CROSSFIRE"),TEXT("SANCTUARY"),TEXT("PARALLAX")};
 static constexpr const TCHAR* Actions[]={TEXT("Land gun hit"),TEXT("Finish reload"),TEXT("Evade"),TEXT("Cast spell"),TEXT("Ready")};
 static constexpr const TCHAR* Stages[]={TEXT("Charge"),TEXT("Release"),TEXT("Sustain"),TEXT("Capstone")};
 static constexpr FOption Data[3][4][2]={
  {
   {{TEXT("Drill"),TEXT("Hit > reload > hit"),TEXT("Finish a manual or automatic reload.")},
    {TEXT("Outrider"),TEXT("Hit > evade > hit"),TEXT("Evade between two gun hits.")}},
   {{TEXT("Quickstep"),TEXT("Evade recovers 2 s"),TEXT("On release, trim 2 s off evade.")},
    {TEXT("Stripper clip"),TEXT("Load 20% of a mag"),TEXT("On release, if not reloading.")}},
   {{TEXT("Fresh belt"),TEXT("Reload to extend"),TEXT("First full reload adds 1.5 s.")},
    {TEXT("Spell engine"),TEXT("Cast to extend"),TEXT("First spell adds 1.5 s.")}},
   {{TEXT("Zero in"),TEXT("Stay on one target"),TEXT("Repeat hits gain +22% total.")},
    {TEXT("Enfilade"),TEXT("Alternate targets"),TEXT("Switch targets for +22% total.")}}
  },{
   {{TEXT("Triage"),TEXT("Hit > spell > hit"),TEXT("Cast either equipped school.")},
    {TEXT("Rescue run"),TEXT("Hit > evade > hit"),TEXT("Evade between two gun hits.")}},
   {{TEXT("Quickstep"),TEXT("Evade recovers 2 s"),TEXT("On release, trim 2 s off evade.")},
    {TEXT("Infusion"),TEXT("Restore 16 mana"),TEXT("On release, up to your mana limit.")}},
   {{TEXT("Field kit"),TEXT("Reload to reinforce"),TEXT("First reload adds 5% max HP to ward.")},
    {TEXT("Transfusion"),TEXT("Cast to reinforce"),TEXT("First spell adds 5% max HP to ward.")}},
   {{TEXT("Holdfast"),TEXT("Stay within 5 m"),TEXT("Stay near your release point.")},
    {TEXT("Lifeline"),TEXT("Move beyond 5 m"),TEXT("Leave your release point behind.")}}
  },{
   {{TEXT("Counterpoint"),TEXT("Spell > hit > spell"),TEXT("Both spells may be the same school.")},
    {TEXT("Spellsteel"),TEXT("Hit > spell > reload"),TEXT("Finish reloading after a spell.")}},
   {{TEXT("Mend"),TEXT("Heal recovers 2 s"),TEXT("First spell trims 2 s off Heal.")},
    {TEXT("Halo"),TEXT("Raise a 6% shield"),TEXT("First spell sets a 6% max HP floor.")}},
   {{TEXT("Refrain"),TEXT("Hits recover spell"),TEXT("Each thread trims that spell by 0.5 s.")},
    {TEXT("Life thread"),TEXT("Hits restore health"),TEXT("Each thread heals 2.5% max HP.")}},
   {{TEXT("Glass lock"),TEXT("Stun with threads"),TEXT("Each thread stuns non-bosses for 0.55 s.")},
    {TEXT("Deep well"),TEXT("Gain extra mana"),TEXT("Each thread adds 4 more mana.")}}
  }
 };
}
const TCHAR* FTechnique::Choice(int Spec,int R,int Side)
{
 return Lens::Valid(Spec)&&Lens::Row(R)&&Side>=1&&Side<=2?LensPanel::Data[Spec][R][Side-1].Name:TEXT("Off");
}
FString FTechnique::Hint(const AField& F)const
{
 if(!F.P||F.Proof.Active||F.Dead||F.Clear||F.Wait>0)return {};
 if(!Enabled(F)){
  if(F.P->Level>=8&&F.Age<IntroUntil&&!F.Practice)return TEXT("UP / K  >  VIEW   Lens");
  return {};
 }
 const float T=F.Age;
 if(Live(F)){
  if(Run.Spec==1){
   if(Run.BankedEvade)return FString::Printf(TEXT("Evade -2s   %.1fs"),Run.End-T);
   const int Cap=Lens::Pick(Run.Code,3);
   const bool Near=FVector::DistSquared(Origin,F.GetActorLocation())<=500.*500.;
   const TCHAR* Zone=!Cap?TEXT("Ward"):((Cap==1)==Near?TEXT("65%"):Cap==1?TEXT("Closer"):TEXT("Farther"));
   return FString::Printf(TEXT("%s   %d HP   %.1fs"),Zone,FMath::CeilToInt(Run.Guard*F.P->MaxHP()),Run.End-T);
  }
  if(Run.Spec==2){
   if(Run.School<0)return FString::Printf(TEXT("Cast spell   %.1fs"),Run.End-T);
   return FString::Printf(TEXT("%d threads   %.1fs"),Run.Threads,Run.End-T);
  }
  const int Cap=Lens::Pick(Run.Code,3);
  return FString::Printf(TEXT("%s   %.1fs"),!Cap?TEXT("Crossfire"):Cap==1?TEXT("Same target"):TEXT("Change foe"),Run.End-T);
 }
 if(Run.Step==3){
  const bool Heal=Run.Spec==1;
  const float Timer=FMath::Max(Run.Unlock-T,Heal?F.Heal:F.Pulse);
  if(Timer>0)return FString::Printf(TEXT("3/3   %s   %.1fs"),Heal?TEXT("Heal"):TEXT("Nova"),Timer);
  if(F.SpellAim)return Heal?TEXT("Release LT, tap LB"):TEXT("Release LT, tap RB");
  return Heal?TEXT("READY  LB / E   Heal"):TEXT("READY  RB / F   Nova");
 }
 return FString::Printf(TEXT("%d/3    %s"),Run.Step,LensPanel::Actions[Lens::Need(Run.Spec,Run.Code,Run.Step)]);
}
void FTechnique::Open(AField& F)
{
 if(!F.P||!F.Menu||!F.Tree||F.Node>=60)return;
 Change(F);Board=true;Row=0;Col=FMath::Max(0,Lens::Pick(Run.Code,0)-1);Note.Reset();
}
void FTechnique::Input(AField& F,APlayerController& PC,bool Accept)
{
 if(!F.P||!F.Menu||!F.Tree||F.Node>=60||!F.Ready){Board=false;return;}
 auto Tap=[&](FKey A,FKey B){return PC.WasInputKeyJustPressed(A)||PC.WasInputKeyJustPressed(B);};
 if(Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||
    Tap(EKeys::Gamepad_Special_Right,EKeys::Tab)||PC.WasInputKeyJustPressed(EKeys::RightMouseButton)){
  Board=false;Note.Reset();return;
 }
 const int Y=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up));
 const int X=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left));
 if(X||Y){Row=(Row+Y+4)%4;Col=(Col+X+2)%2;Note.Reset();return;}
 if(Tap(EKeys::Gamepad_FaceButton_Top,EKeys::C)){Note=TEXT("Return to Skills to change specialization with Y / C.");return;}
 const bool Remove=Tap(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 const bool Select=Accept||Tap(EKeys::Enter,EKeys::LeftMouseButton);
 if(Select==Remove)return;
 if(F.Proof.Active){Note=TEXT("Preview only in the training range.");return;}
 auto& P=*F.P;
 if(P.Level<Lens::Thresholds[Row]){Note=FString::Printf(TEXT("Reach level %d to unlock this row."),Lens::Thresholds[Row]);return;}
 if(Select&&Row&&!Lens::Pick(Run.Code,0)){Note=TEXT("Choose a charge route first. Both paths unlock all later choices.");return;}
 if(!P.LensSelect(Row,Select?Col+1:0)){Note=Remove?TEXT("This row is empty."):TEXT("Already selected.");return;}
 Change(F);
 if(!F.Practice)F.Store();
 Note=F.SaveFail?TEXT("Save failed. Retry before leaving the session."):
  Remove&&Row==0?TEXT("Technique off. Later choices retained."):
   FString::Printf(TEXT("%s   /   %s.   Charge cleared. Recovery timer retained."),LensPanel::Stages[Row],Choice(P.Spec,Row,Select?Col+1:0));
}
void FTechnique::Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const
{
 if(!HUD||!Canvas||!F.P||!Board||!Lens::Valid(F.P->Spec))return;
 using namespace LensPanel;
 const auto& P=*F.P;
 const int S=P.Spec,C=P.LensCode(S),Core=Lens::Pick(C,0);
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f),OX=(Canvas->SizeX-1280*U)/2,OY=(Canvas->SizeY-720*U)/2;
 const FLinearColor Colors[]={{1,.57f,.19f},{.21f,1,.66f},{.75f,.55f,1}};
 const auto Accent=Colors[S];
 const FLinearColor Ink(.006f,.012f,.026f),Card(.02f,.038f,.065f),Edge(.10f,.16f,.22f),Dim(.46f,.61f,.72f),White(.95f,.98f,1),Gold(1,.68f,.29f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){HUD->DrawRect(Color,OX+U*X,OY+U*Y,W*U,H*U);};
 auto Text=[&](FString Line,float X,float Y,float Size,FLinearColor Color,bool Center=false){FluxText(Canvas,Line,OX+U*X,OY+U*Y,Size*U,Color,Center);};
 HUD->DrawRect(FLinearColor(.001f,.004f,.008f,.8f),0,0,float(Canvas->SizeX),float(Canvas->SizeY));
 Box(32,24,1216,672,Ink);Box(32,24,1216,4,Edge);Box(32,24,410,4,Accent);
 Text(FString::Printf(TEXT("LENS    /    %s    /    LV %d"),*FString(P.SpecName()).ToUpper(),P.Level),57,46,17,Accent);
 Text(Names[S],55,72,36,White);
 Text(F.Proof.Active?TEXT("PREVIEW ONLY"):F.Practice?TEXT("SESSION ONLY"):Core?TEXT("EQUIPPED"):TEXT("OFF"),455,81,20,Core?Accent:Dim);
 Text(TEXT("Build charge in order. No time limit."),794,45,19,White);
 Text(S==1?TEXT("Spend on Heal    /    LB or E"):TEXT("Spend on Nova    /    RB or F"),794,78,21,Accent);
 Box(56,122,1168,1,Edge);
 for(int R=0;R<4;R++){
  const bool Open=P.Level>=Lens::Thresholds[R];
  const float Y=145+105.f*R;
  Text(Stages[R],56,Y+14,18,R==Row?Accent:White);
  Text(FString::Printf(TEXT("LV %d"),Lens::Thresholds[R]),56,Y+44,16,Open?Dim:Gold);
  for(int J=0;J<2;J++){
   const auto& D=Data[S][R][J];
   const bool Hot=R==Row&&J==Col,Chosen=Lens::Pick(C,R)==J+1;
   const float X=168+300.f*J;
   if(R>0)Box(X+137,Y-22,2,22,Chosen&&Core?Accent:Edge);
   Box(X,Y,282,83,Hot?Accent:Edge);Box(X+2,Y+2,278,79,Hot?Accent:Card);
   const auto Strong=Hot?Ink:Chosen?Accent:Open?White:Dim,Soft=Hot?Ink:Dim;
   Text(D.Name,X+15,Y+12,21,Strong);
   Text(D.Line,X+15,Y+47,17,Soft);
   Text(!Open?TEXT("LOCK"):Chosen?(Core?TEXT("ON"):TEXT("SET")):TEXT(""),X+223,Y+15,15,Strong);
  }
 }
 Box(776,145,448,398,Card);Box(776,145,4,398,Accent);
 Text(TEXT("ON RELEASE"),800,162,16,Accent);
 if(S==0){
  Text(TEXT("Direct weapon hits gain 12% for 5 s."),800,191,20,White);
  Text(TEXT("Fire after Nova to claim the bonus."),800,223,17,Dim);
  Text(TEXT("Extra pellets share one target bonus."),800,248,17,Dim);
 }else if(S==1){
  Text(TEXT("Ward 40% of HP damage for 7 s."),800,191,20,White);
  Text(TEXT("Absorbs up to 14% of max HP after"),800,223,17,Dim);
  Text(TEXT("shields and armor. Unused guard expires."),800,248,17,Dim);
 }else{
  Text(TEXT("Cast within 7 s for 16 mana back."),800,191,20,White);
  Text(TEXT("That spell recovers 1.25 s. Then up to"),800,223,17,Dim);
  Text(TEXT("3 gun hits return 3 mana each before expiry."),800,248,17,Dim);
 }
 Box(800,288,394,1,Edge);
 const auto& D=Data[S][Row][Col];
 Text(D.Name,800,307,24,White);
 Text(D.Detail,800,347,17,White);
 if(Row==1&&S==1&&Col==0){
  Text(TEXT("If Heal resets evade, the first evade"),800,374,17,Dim);
  Text(TEXT("during the ward gets the 2 s trim."),800,398,17,Dim);
 }else if(Row==3&&S==1){
  Text(TEXT("In position, block 65% instead. The first"),800,374,17,Dim);
  Text(TEXT("such block adds 6% max HP to the ward."),800,398,17,Dim);
 }else{
  Text(Row==0?TEXT("Spell means a school cast, not Heal or Nova."):Row==3?TEXT("One capstone active at a time."):TEXT("Requires an equipped charge route."),800,374,17,Dim);
  Text(Row==0?TEXT("Misses never remove a completed step."):TEXT("Pick either side regardless of earlier choices."),800,398,17,Dim);
 }
 Text(Row?TEXT("EQUIPPED ROUTE"):TEXT("ROUTE PREVIEW"),800,443,15,Accent);
 const int Example=Row?C:Lens::Set(C,0,Col+1);
 for(int I=0;I<3;I++){
  const bool Done=Example==C&&Core&&Run.Step>I;
  Box(800+134.f*I,478,125,39,Done?Accent:Ink);
  Text(Lens::Pick(Example,0)?Actions[Lens::Need(S,Example,I)]:TEXT("Off"),862+134.f*I,488,16,Done?Ink:White,true);
 }
 Text(Note.IsEmpty()?TEXT("Free changes end the active effect and clear charge. Recovery lasts 16 s from release."):Note,56,568,17,White);
 Text(P.Level<Lens::Thresholds[Row]?TEXT("LOCKED   /   PREVIEW"):Core?TEXT("ONE PER ROW"):TEXT("SELECT A ROUTE"),990,568,16,Accent);
 Text(TEXT("After the effect ends, charge again during recovery. Switch specialization on the Skills page."),56,598,16,Dim);
 Box(56,630,1168,1,Edge);
 Text(TEXT("D-PAD / ARROWS    Move"),56,652,18,White);
 Text(TEXT("A / ENTER    Select"),352,652,18,Accent);
 Text(!Row?TEXT("X / R    Disable"):TEXT("X / R    Clear row"),610,652,18,White);
 Text(TEXT("B / ESC    Skills"),1020,652,18,White);
}
