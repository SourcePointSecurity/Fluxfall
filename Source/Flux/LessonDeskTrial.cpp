#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

// Exercise the real menu input paths on the range's detached Spell Garden
// profile. Playback must never bind a spell, spend points or switch pets.
void FluxLessonDesk(AField& F,APlayerController& PC,float Before)
{
 using E=FluxLesson::EPage;
 struct FRun{
  TWeakObjectPtr<UFluxSave> Original;
  TArray<uint8> Old,Loan;
  int Opened=0,Checks=0;
  bool Done=false;
 };
 static FRun R;
 if(R.Done)return;
 const auto* Args=FCommandLine::Get();
 const bool Media=FParse::Param(Args,TEXT("FluxVerifyLessons"));
 auto Finish=[&](bool Ok,const TCHAR* Why){
  R.Done=true;F.TrialFail|=!Ok;
  UE_LOG(LogTemp,Display,TEXT("LessonDesk complete %s %s t=%.3f checks=%d opened=%d media=%d decoded=%d menu=%d school=%d node=%d pet=%d reel=%d"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Why,F.Clock,R.Checks,R.Opened,Media,F.Reel.Decoded,
   F.Menu,F.School,F.Node,F.PetDesk.Pet,F.Reel.Active);
  FPlatformMisc::RequestExit(false);
 };
 auto Check=[&](bool OK,const TCHAR* Text){++R.Checks;if(!OK)Finish(false,Text);return OK;};
 if(!Check(F.Test&&F.TrialMode&&!F.Automation&&!F.Showcase&&F.P&&F.Clock<17.f+1.05f*FieldPet::Count&&
     !F.TrialFail&&!F.SaveFail&&!F.P->SaveRevision()&&F.P->GetOuter()==GetTransientPackage()&&
     FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&
     !FReel::Filming(),TEXT("isolated menu trial required")))return;
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 auto Snap=[](UFluxSave* P){
  TArray<uint8> Data;
  if(P)UGameplayStatics::SaveGameToMemory(P,Data);
  return Data;
 };
 auto Clean=[&](){return F.Proof.GardenActive()&&!F.ProofPending&&R.Loan==Snap(F.P.Get())&&
    R.Original.IsValid()&&R.Old==Snap(R.Original.Get());};
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](FKey Button,float T){
  if(At(T)||At(T+.06f))PC.InputKey(FInputKeyEventArgs(nullptr,Device,Button,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](const auto& Rect,float T,bool Wide=false){
  if(!At(T))return;
  F.Pointer.Synthetic=true;F.Pointer.Width=Wide?1920:1280;F.Pointer.Height=720;
  F.Pointer.Px=Rect.X+Rect.W*.5f+(Wide?320.f:0.f);F.Pointer.Py=Rect.Y+Rect.H*.5f;
  F.Pointer.Inject=true;
 };
 auto Shot=[&](const TCHAR* Name){
  if(FParse::Param(Args,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Lesson"))+Name+TEXT(".png")),false,false);
 };
 auto Decode=[&](FName KeyName){
  return !Media||(F.Reel.Playing==KeyName&&F.Reel.Count()==84&&F.Reel.Frame>=0&&F.Reel.Surface.IsValid());
 };
 auto Watching=[&](FName KeyName){
  ++R.Opened;
  return F.Reel.Active&&F.Reel.Chosen==KeyName&&Decode(KeyName)&&!F.Reel.Hint.IsEmpty()&&Clean();
 };
 if(At(.16f)){
  R.Original=F.P.Get();R.Old=Snap(F.P.Get());F.Proof.Enter(F,true);
  if(!Check(F.Proof.Active&&F.Proof.Console&&F.Proof.Loan&&F.P!=F.Story&&!R.Old.IsEmpty(),TEXT("isolated loan")))return;
 }
 const auto Back=EKeys::Gamepad_FaceButton_Right;
 Key(EKeys::G,.34f);Key(Back,.52f);Key(EKeys::G,.77f);
 if(At(.99f)){
  R.Loan=Snap(F.P.Get());
  if(!Check(Clean()&&F.Tree&&F.Menu&&F.Node==60,TEXT("Garden spellbook")))return;
 }
 float Lift=0;
 auto Inspect=[&](E Page,int I,float Base,bool Pet){
  const auto KeyName=Pet?FReel::Pet(I):FReel::Spell(I);
  const int Selected=(I+1)%9;
  if(At(Base+.23f)){
   if(!Check(Decode(KeyName)&&Clean()&&!F.Reel.Active,TEXT("thumbnail before opening")))return false;
   if(Pet&&I==2)Shot(TEXT("Pets"));
   if(!Pet&&I==2)Shot(TEXT("Spells"));
  }
  if(I%3==0){
   if(F.Clock>=Base+.31f&&F.Clock<Base+.98f)Lift=.9f;
   Key(EKeys::Gamepad_FaceButton_Bottom,Base+.31f);
  }else if(I%3==1)Key(EKeys::J,Base+.31f);
  else Click(FluxLesson::Bounds(Page),Base+.31f,true);
  if(At(Base+.46f)){
   if(!Check(Watching(KeyName),Pet?TEXT("watch pet"):TEXT("watch spell")))return false;
   const FString Note=Pet?FString(ANSI_TO_TCHAR(FieldPet::Talent(I+1,I*3%FieldPet::Nodes).Label)):
                             FString(F.P->SpellNode(I,Selected).Name);
   if(!Check(F.Reel.Hint.Contains(Note),TEXT("matching selected skill")))return false;
   if(Pet&&I==4)Shot(TEXT("Art"));
   if(!Pet&&I==5)Shot(TEXT("Recast"));
  }
  Key(EKeys::Gamepad_DPad_Right,Base+.55f);
  if(At(Base+.69f)&&!Check(F.Reel.Active&&(!Media||F.Reel.Paused)&&Clean(),TEXT("step in preview")))return false;
  Key(Back,Base+.78f);
  if(At(Base+.93f)){
   const bool Restored=Pet?F.PetDesk.Active&&F.PetDesk.Pet==I+1&&F.PetDesk.Index==I*3%FieldPet::Nodes:
                  F.Tree&&F.Node==60+Selected&&F.School==I;
   if(!Check(!F.Reel.Active&&Restored&&Clean(),TEXT("held stick cannot reopen and no edit")))return false;
  }
  return true;
 };
 for(int I=0;I<UFluxSave::SchoolCount;++I){
  const float Base=1.15f+1.05f*I;
  Click(SpellDesk::School(I),Base,I%2==0);
  Click(SpellDesk::Perk((I+1)%9),Base+.12f);
  if(!Inspect(E::Book,I,Base,false))return;
 }
 Click(SpellDesk::Foci,9.62f);
 Click(SpellDesk::Focus(4),9.80f,true);
 if(At(9.95f)){if(!Check(F.Rituals.Open&&F.Rituals.Row==4,TEXT("focus row")))return;Shot(TEXT("Focus"));}
 Click(FluxLesson::Bounds(E::Foci),10.06f);
 if(At(10.22f)&&!Check(Watching(FReel::Spell(4)),TEXT("focus cast")))return;
 Key(Back,10.34f);
 Click(SpellDesk::Sigils,10.56f);
 Click(SpellDesk::Rune(6),10.75f,true);
 if(At(10.91f)){if(!Check(F.Insignia.Open&&F.Insignia.School==6,TEXT("sigil school")))return;Shot(TEXT("Sigil"));}
 Click(FluxLesson::Bounds(E::Sigils),11.04f);
 if(At(11.20f)&&!Check(Watching(FReel::Spell(6)),TEXT("sigil cast")))return;
 Key(Back,11.32f);
 Click(SpellDesk::Back,11.54f);
 Click(SpellDesk::Back,11.77f);
 Click(SpellDesk::Forms,12.01f);
 Click(SpellDesk::Form(2),12.19f,true);
 if(At(12.35f)){if(!Check(F.Bonds.Open&&F.Bonds.Row==2,TEXT("summon form")))return;Shot(TEXT("Wolf"));}
 Click(FluxLesson::Bounds(E::Moonwell),12.47f,true);
 if(At(12.64f)&&!Check(Watching(FReel::Spell(3)),TEXT("Moonwell summon")))return;
 Key(Back,12.77f);
 Click(SpellDesk::Back,12.98f,true);
 Click(SpellDesk::Skills,13.18f);
 Key(EKeys::P,13.40f);
 if(At(13.64f)&&!Check(F.PetDesk.Active&&F.Node==0&&Clean(),TEXT("Pets from base skills")))return;
 for(int I=0;I<FieldPet::Count;++I){
  const float Base=13.8f+1.05f*I;
  const int N=I*3%FieldPet::Nodes;
  Click(FieldPet::RosterTab(I+1),Base,true);
  Click(FluxLesson::FRect{351.f+187*(N/5),216.f+72*(N%5),177,56},Base+.12f);
  if(!Inspect(E::Pet,I,Base,true))return;
 }
 PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightY,Lift,F.Clock-Before,1,FPlatformTime::Cycles64()));
 constexpr float DoneAt=13.8f+1.05f*FieldPet::Count;
 Key(Back,DoneAt+.13f);
 if(At(DoneAt+.32f)&&!Check(!F.PetDesk.Active&&F.Tree&&Clean(),TEXT("return to base skills")))return;
 Key(Back,DoneAt+.49f);Key(Back,DoneAt+.76f);
 Key(EKeys::M,DoneAt+1.03f);Key(EKeys::BackSpace,DoneAt+1.32f);
 if(At(DoneAt+1.60f))Finish(R.Opened==UFluxSave::SchoolCount+FieldPet::Count+3&&!F.Proof.Active&&!F.Practice&&!F.Story&&!F.Reel.Active&&
   F.P.Get()==R.Original.Get()&&R.Old==Snap(F.P.Get()),TEXT("all menu previews and untouched profile"));
}
#endif
