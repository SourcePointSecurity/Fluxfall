#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

void FluxTalentTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  int Checks=0,Views=0,Before=-1,Ammo=0,Jumps=0;
  float Fraction=0,Heal=0,Nova=0,Reload=0,Fire=0;
  bool Finished=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& M=F.TalentDesk;
 auto End=[&](bool Good){
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Talent complete FAIL checks=%d t=%.2f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("Talent complete PASS checks=%d views=%d trees=6 jumps=12 saves=0"),S.Checks,S.Views);}
  FPlatformMisc::RequestExit(false);
 };
 const auto* Flags=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||
    F.Dead||T>32||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxTalent"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 using namespace FluxTalent;
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool OK,const TCHAR* Label){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("Talent FAIL %s t=%.2f open=%d neutral=%d edit=%d item=%d node=%d draft=%d"),
    Label,T,M.Active,M.Neutral,int(M.Editing),M.Index,M.Target,M.Plan.Draft);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("Talent"))+Name+TEXT(".png")),false,false);
 };
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Key=[&](float Stamp,FKey K,float Hold=.075f){
  if(At(Stamp)||At(Stamp+Hold))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(Stamp)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float Stamp,float X,float Y){
  if(!At(Stamp))return;
  F.Pointer.Synthetic=F.Pointer.Inject=true;F.Pointer.Width=1600;F.Pointer.Height=720;
  F.Pointer.Px=X+160;F.Pointer.Py=Y;
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Up=EKeys::Gamepad_DPad_Up,Down=EKeys::Gamepad_DPad_Down,Next=EKeys::Gamepad_RightShoulder;

 const auto LT=EKeys::Gamepad_LeftTrigger,RT=EKeys::Gamepad_RightTrigger;
 auto VerifyHeld=[&](){
  Check(FMath::IsNearlyEqual(F.HP/P.MaxHP(),S.Fraction,.0002f),TEXT("relative health"));
  Check(FMath::IsNearlyEqual(F.Heal/P.Cooldown(),S.Heal,.0002f)&&FMath::IsNearlyEqual(F.Pulse/P.Cooldown(),S.Nova,.0002f),TEXT("relative skill timers"));
  Check(FMath::IsNearlyEqual(F.Reload/P.ReloadTime(),S.Reload,.0002f)&&FMath::IsNearlyEqual(F.Fire/P.IntervalFor(P.Equipped),S.Fire,.0002f),TEXT("relative weapon timers"));
  Check(F.Ammo==S.Ammo&&P.Points(0)==S.Before&&P.PetSlot==0,TEXT("no reload or legacy skill spend"));
 };
 if(At(.19f)){
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=605;P.Shards=22;
  P.Owned.AddUnique(448);P.Equipped=448;P.GunXP[448]=29000;P.Hero=21;P.Spec=0;
  P.PlateStock.Init(UndertowPlate::Need[10],UndertowPlate::Count);P.FitPlate(7,0);
  for(int Id=0;Id<8;++Id)P.AwardSpellXP(Id,52000);
  FieldPet::Repair(P);FluxTalent::Repair(P);
  Check(P.Plate==7&&P.SpellMK(0)>=30,TEXT("equipped fixture"));
  F.Sector();F.Spawn=999;F.Anomaly=0;
  for(auto& V:F.Bots)V.Stun=55;
  S.Before=P.Points(0);
 }
 Key(.4f,Up);
 if(At(.67f)){
  Check(F.Menu&&F.Tree&&F.Node==0&&!M.Active,TEXT("Skills"));
  F.HP=P.MaxHP()*(S.Fraction=.387f);F.Heal=(S.Heal=3.63f)*P.Cooldown();F.Pulse=(S.Nova=6.21f)*P.Cooldown();
  F.Ammo=S.Ammo=9;F.Reload=(S.Reload=.54f)*P.ReloadTime();F.Fire=(S.Fire=.52f)*P.IntervalFor(P.Equipped);
  Snap(TEXT("Skills"));
 }
 Key(.82f,LT,.21f);
 if(At(1.16f)){Check(M.Active&&!M.Editing&&!M.Index,TEXT("LT opens index"));Snap(TEXT("Room"));}
 Key(1.30f,A);
 if(At(1.58f)){Check(M.Editing&&M.Plan.PageId==Specialization&&M.Plan.Allowance==10,TEXT("class tree"));Snap(TEXT("Blank"));}
 Key(1.66f,Up);
 if(At(1.86f)){Check(M.Target==12&&M.Route.Added==8&&!M.Plan.Dirty(),TEXT("show entire path"));Snap(TEXT("Route"));}
 Key(2.f,A);
 if(At(2.2f)){Check(Spent(M.Plan.Draft)==8&&!Read(P,Specialization,0),TEXT("unapplied capstone"));Snap(TEXT("Pending"));}
 Key(2.34f,B);
 if(At(2.5f)){Check(M.Editing&&M.Discard,TEXT("no accidental discard"));Snap(TEXT("Caution"));}
 Key(2.6f,X);
 if(At(2.78f))Check(!M.Discard&&!M.Plan.Draft&&M.Plan.Undoable,TEXT("clear preview"));
 Key(2.88f,EKeys::Gamepad_Special_Left);
 if(At(3.06f))Check(Spent(M.Plan.Draft)==8&&!P.ClassTraining[0],TEXT("undo clear"));
 Key(3.2f,Y);Key(3.43f,Y);
 if(At(3.61f))Check(M.Plan.Draft==Recipe(1,10)&&M.Recipe==1&&!P.ClassTraining[0],TEXT("balanced preset previews"));
 Key(3.72f,RT,.25f);
 if(At(4.12f)){
  Check(!M.Plan.Dirty()&&P.ClassTraining[0]==Recipe(1,10)&&P.Skills().Health>1.1f,TEXT("class commit"));
  VerifyHeld();Snap(TEXT("Class"));
 }
 Key(4.25f,Next);Key(4.50f,Y);
 Click(4.73f,138,550);
 if(At(4.91f)){Check(M.Plan.PageId==Operator&&M.Plan.Subject==21&&M.Target==12,TEXT("operator finisher"));Snap(TEXT("Operator"));}
 Key(5.01f,EKeys::P);
 Key(5.26f,EKeys::E);Key(5.51f,EKeys::C);Key(5.74f,EKeys::C);Key(5.97f,EKeys::C);
 if(At(6.17f)){Check(P.OperatorTraining[21]==Recipe(0,10)&&M.Plan.PageId==Weapon&&M.Plan.Draft==Recipe(2,10),TEXT("weapon preview"));Snap(TEXT("Firearm"));}
 Click(6.28f,926,681);
 if(At(6.47f)){
  Check(P.WeaponTraining[448]==Recipe(2,10)&&!P.WeaponTraining[0]&&!P.WeaponTraining[1],TEXT("per-gun commit"));
  VerifyHeld();
 }
 Click(6.63f,1130,63);Click(6.85f,354,672);Click(7.07f,239,544);Click(7.27f,916,668);
 if(At(7.44f)){
  Check(M.Plan.PageId==Spell&&M.Target==12&&P.SpellTraining[0]==Recipe(0,10),TEXT("mouse spell awakening"));
  Snap(TEXT("Chain"));
 }
 Key(7.56f,Next);Key(7.81f,Y);Key(8.04f,EKeys::P);
 if(At(8.23f)){
  Check(P.SpellTraining[1]==Recipe(0,10)&&M.Index==4,TEXT("second spell persists"));
  Snap(TEXT("Fireball"));
 }
 Key(8.37f,Next);Key(8.66f,Y);Key(8.88f,EKeys::P);
 if(At(9.10f)){
  Check(P.ArmorTraining[7]==Recipe(0,10)&&M.Index==5,TEXT("armor training"));
  VerifyHeld();Snap(TEXT("Armor"));
 }
 Key(9.21f,X);Key(9.45f,B);Key(9.68f,B);
 if(At(9.88f))Check(M.Active&&!M.Editing&&M.Index==5&&P.ArmorTraining[7]==Recipe(0,10),TEXT("discard preview only"));
 Key(10.02f,EKeys::Gamepad_DPad_Right);Key(10.02f,A);
 if(At(10.22f))Check(M.Active&&!M.Editing&&M.Index==11,TEXT("navigation wins simultaneous accept"));
 Key(10.31f,EKeys::Gamepad_DPad_Right);Key(10.52f,Down);
 if(At(10.68f))Check(M.Index==12,TEXT("quick link targeting"));
 Key(10.79f,A);
 if(At(10.98f)){Check(F.PetDesk.Active&&!M.Active&&F.Tree&&!P.PetSlot,TEXT("pet shortcut"));Snap(TEXT("PetLink"));}
 Key(11.09f,B);Click(11.36f,684,58);
 if(At(11.59f))Check(M.Active&&!M.Editing&&F.Tree,TEXT("mouse shortcut from skills"));
 // Every tile is exercised through the real pointer path, at a different
 // aspect ratio from the framebuffer. Return only sets up the next case.
 for(int J=0;J<12;++J){
  const float Start=11.76f+J*.47f;
  if(At(Start)){
   F.Technique.Board=F.Builds.Active=F.Ward.Active=F.Paths.Active=F.HeroPage=F.PetDesk.Active=false;
   F.Menu=F.Tree=true;F.Node=0;
   M.Enter(F,*PC);
  }
  const int N=J+6;
  Click(Start+.15f,116+402*(N/6),170+78*(N%6));
  if(At(Start+.34f)){
   const bool Right=N<11?F.Tree&&F.Node==(N-6)*15:N==11?F.Technique.Board:N==12?F.PetDesk.Active:
    N==13?F.HeroPage:N==14?F.Paths.Active:N==15?F.Ward.Active:N==16?F.Builds.Active:
    F.Menu&&!F.HeroPage&&!F.Tree&&F.Cursor==P.Owned.IndexOfByKey(P.Equipped);
   if(Right&&!M.Active)++S.Jumps;
   Check(Right&&!M.Active,TEXT("shortcut dispatch"));
   if(N==15)Snap(TEXT("ArmorLink"));
  }
 }
 Key(17.54f,EKeys::K);Key(17.78f,EKeys::U);Key(18.02f,EKeys::Enter);
 if(At(18.22f)){Check(M.Editing&&S.Jumps==12,TEXT("all links"));VerifyHeld();}
 Key(18.33f,EKeys::Gamepad_Special_Right);
 if(At(18.59f)){
  Check(!F.Menu&&!F.Tree&&!M.Active&&F.Ready&&!F.Firing&&!F.SaveFail&&!P.SaveRevision(),TEXT("release cleanly"));
  End(S.Views==14&&S.Jumps==12);
 }
}
#endif
