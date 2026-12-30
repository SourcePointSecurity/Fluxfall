#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Fieldcraft.h"
#include "ShotCredit.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace FluxLessonTrial
{
 struct FState
 {
  TWeakObjectPtr<AField> Owner;
  TWeakObjectPtr<UFluxSave> Original;
  TWeakObjectPtr<UProceduralMeshComponent> Prior;
  TArray<uint8> Archive;
  int Checks=0,Views=0,Paths=0,Combos=0,Taps=0,Kit=0,Shield=0,Menu=0,Bot=0,Mode=0,Rank=0;
  int XPGun=0,XPEdge=0,XPSpell=0,Step=0;
  float From=0,After=0;
  bool Over=false;
 };
 static TArray<uint8> Bytes(UFluxSave* P){
  TArray<uint8> Result;
  if(P)UGameplayStatics::SaveGameToMemory(P,Result);
  return Result;
 }
 static void Place(AField& F,int First,int Page){
  for(int I=First;I<First+4;++I){
   auto& Enemy=F.Bots[I];
   const int Index=I-First;
   const float X=Page==1?157.f:662.f;
   const FVector At=Index==0?FVector(X,0,0):Index==1?FVector(X+135,111,0):Index==2?FVector(X+365,-176,0):FVector(X+760,0,0);
   Enemy.Pos=Enemy.Prev=F.Nav.OnFloor(At);
   Enemy.HP=Enemy.Max=100000;Enemy.Stun=80;Enemy.Attack=120;Enemy.Turn=180;
   F.Anim(Enemy,.016f,0);
  }
 }
}
void FluxFieldcraftTrial(AField& F,APlayerController& PC,float Was)
{
 using namespace FluxFieldcraft;
 using namespace FluxLessonTrial;
 static FState R;
 if(R.Owner.Get()!=&F||Was<=0){R=FState{};R.Owner=&F;R.Original=F.P.Get();}
 if(R.Over)return;
 auto& T=F.Craft;auto& Desk=T.Desk;auto& Room=F.Proof;const auto* Args=FCommandLine::Get();
 const bool Render=FApp::CanEverRender()&&!FParse::Param(Args,TEXT("NullRHI"));
 const float Time=F.Clock;
 auto End=[&](bool OK){
  R.Over=true;F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("Fieldcraft complete %s groups=%d choices=%d hits=%d safety=%d range=%d controls=%d checks=%d views=%d writes=%d"),
   F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.Paths,R.Combos,R.Taps,R.Shield,R.Kit,R.Menu,R.Checks,R.Views,F.P?int(F.P->SaveRevision()):-1);
  FPlatformMisc::RequestExit(false);
 };
 auto Must=[&](bool OK,const TCHAR* Where){
  ++R.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("Fieldcraft FAIL %s t=%.3f screen=%d tree=%d node=%d open=%d page=%d choice=%d ready=%d study=%d tag=%u step=%d mode=%d issued=%d tuned=%d lock=%d score=%d reload=%.3f bullets=%d primed=%.1f rec=%.2f uses=%d impacts=%d waves=%d alive=%d rank=%d"),
    Where,Time,int(F.Menu),int(F.Tree),F.Node,int(Desk.Open),Desk.Page,Desk.Node,int(Desk.Ready),F.P?F.P->FieldStudy.Active:-1,
    T.Focus,R.Step,R.Mode,T.Windows,T.Hits,int(T.Timer.Stage),T.Timer.Score,F.Reload,F.Ammo,T.Timer.Life,T.Timer.RestLeft,
    T.Clears,T.Marks,T.Events,int(T.Halo.IsValid()),R.Rank);
   End(false);
  }
  return OK;
 };
 if(!Must(F.Test&&F.TrialMode&&F.P&&F.P->GetOuter()==GetTransientPackage()&&F.Eye&&!F.Showcase&&
    !F.P->ReadOnly()&&!F.P->SaveRevision()&&!F.SaveFail&&!F.TrialFail&&!F.Dead&&!F.Automation&&Time<59&&
    ((!Room.Active&&F.P.Get()==R.Original.Get()&&!F.Story)||(Room.Active&&F.P!=F.Story&&F.Story.Get()==R.Original.Get()))&&
    FParse::Param(Args,TEXT("FluxTrial"))&&FParse::Param(Args,TEXT("FluxFieldcraft"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
    FParse::Param(Args,TEXT("RenderOffscreen")),TEXT("transient trial")))return;
 auto& P=*F.P;
 auto& Study=P.FieldStudy;
 const auto D=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Was<When&&Time>=When;};
 auto Press=[&](FKey K,bool Down){
  PC.InputKey(FInputKeyEventArgs(nullptr,D,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Key=[&](FKey K,float When,float For=.065f){if(At(When)||At(When+For))Press(K,At(When));};
 auto Axis=[&](FKey K,float X){PC.InputKey(FInputKeyEventArgs(nullptr,D,K,X,Time-Was,1,FPlatformTime::Cycles64()));};
 auto PickAt=[&](float X,float Y){
  auto& M=F.Pointer;
  M.Inject=M.Synthetic=true;M.Width=1920;M.Height=720;M.Px=X+320;M.Py=Y;
 };
 auto Image=[&](FString Name){
  ++R.Views;
  if(!Render||!FParse::Param(Args,TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Fieldcraft")+Name+TEXT(".png")),false,false);
 };
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right;
 auto Face=[&](){PC.SetControlRotation((Wildhunt::Body(F.Bots[R.Bot])-F.Eye->GetComponentLocation()).Rotation());};
 if(R.Mode==0){
  if(At(.19f)){
   if(!Must(!Study.Active&&!Study.Word()&&!Study.Steady&&Study.Lessons==FIntVector::ZeroValue&&
     Study.Branches==FIntVector::ZeroValue&&!FFluxShotCredit::Capture(F).CraftTag,TEXT("no change to default reload")))return;
   for(int Id=0;Id<Schools;++Id){
    for(int Slot=0;Slot<Nodes;++Slot){
     FFieldStudy Local;
     const int TierIndex=Slot/2;
     Local.Lessons[Id]=Required[TierIndex];
     const int Bits=Change(Slot%2?0:Mask(TierIndex+1),Slot,Required[TierIndex]);
     const int CodeWord=Code(Id,Bits);
     if(!Must(Local.Choose(CodeWord)&&Local.Word()==CodeWord&&
        Local.Bits(Id)==Bits&&Pick(Bits,TierIndex)==(Slot&1),TEXT("both sides at all ranks")))return;
     if(TierIndex>0){
      Local.Lessons[Id]=Required[TierIndex]-1;
      const int NextBit=Code(Id,Bits|(1<<TierIndex));
      if(!Must(!Local.Choose(NextBit)&&Local.Choose(NextBit,true)&&Local.Bits(Id,true)!=Local.Bits(Id),
        TEXT("loaned finale and actual rank differ")))return;
     }
     ++R.Combos;
    }
    ++R.Paths;
   }
   FFieldStudy Mal;
   Mal.Active=8192;Mal.Lessons=FIntVector(73,-1,INT_MAX);Mal.Branches=FIntVector(2048,-3,256);Mal.Repair();
   if(!Must(!Mal.Word()&&Mal.Lessons==FIntVector::ZeroValue&&Mal.Branches==FIntVector::ZeroValue&&
      !Mal.Choose(-1)&&!Mal.Choose(12)&&!Mal.Choose(128),TEXT("repair refuses fabricated mastery")))return;
   ++R.Shield;
   F.Ready=true;F.Seed=P.CampaignSeed=757;P.Level=25;P.Wave=1;P.Equipped=0;P.Hero=0;P.Spec=0;
   P.QuickEnabled=false;P.PetSlot=FieldPet::Alone;P.Edges.Layout=0;P.EquipSpell(0,0);P.EquipSpell(1,1);
   F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Node=0;F.Tune[6]=1;F.OutputCab.Applied.Flash=100;
   F.Aim=F.Fire=F.Reload=F.Kick=F.Swap=0;F.Ammo=P.Magazine();
   R.Bot=F.Bots.Num();
   for(int I=0;I<4;++I)F.AddBot(0);
   if(!Must(F.Bots.Num()==R.Bot+4&&P.SpellSlot(0)==0,TEXT("targets and paid spell available")))return;
   for(int I=0;I<R.Bot;++I){
    auto& E=F.Bots[I];E.Pos=E.Prev=F.Nav.OnFloor(FVector(1890.,1200.+I*125.,0));
    E.Stun=90;E.Attack=120;E.HP=E.Max=100000;F.Anim(E,.016f,0);
   }
   Place(F,R.Bot,Gunnery);Face();
  }
  Key(EKeys::Gamepad_DPad_Up,.46f);
  if(At(.67f)){
   if(!Must(F.Menu&&F.Tree&&F.Node==0&&!Desk.Open,TEXT("core by controller")))return;
   Image(TEXT("Skills"));++R.Menu;
  }
  if(Time<1.42f)Axis(EKeys::Gamepad_RightY,Time>.77f&&Time<.98f?-.99f:0.f);
  if(At(1.16f)){
   if(!Must(Desk.Open&&Desk.Page==0&&Desk.Ready&&Desk.Node==0&&!Study.Word(),TEXT("preview only by right stick")))return;
   Image(TEXT("Gunnery"));++R.Menu;
  }
  Key(Down,1.26f);Key(Right,1.43f);Key(A,1.62f);
  if(At(1.82f)){
   if(!Must(Desk.Node==3&&!Study.Word()&&Desk.Feedback>Time,TEXT("locked preview and no shortcut")))return;
   Image(TEXT("Locked"));++R.Menu;
  }
  Key(EKeys::Gamepad_RightShoulder,1.90f);Key(Right,2.08f);Key(A,2.24f);Key(Y,2.42f);
  if(At(2.62f)){
   if(!Must(Desk.Page==1&&Desk.Node==1&&Study.Word()==Code(1,1)&&Study.Steady,TEXT("blade and steady enabled by pad")))return;
   Image(TEXT("Blade"));++R.Menu;
   PickAt(1092,151);
  }
  if(At(2.82f)){
   if(!Must(Desk.Page==2&&Desk.Node==0&&Study.Active==2,TEXT("widescreen tab does not equip")))return;
   Study.Lessons.Z=72;PickAt(545,552);
  }
  if(At(3.03f))PickAt(247,645);
  if(At(3.25f)){
   if(!Must(Desk.Node==9&&Study.Word()==Code(2,16)&&Study.Steady,TEXT("widescreen spell finale")))return;
   Image(TEXT("Spell"));++R.Menu;
   auto Memory=Bytes(&P);auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Memory));
   if(!Must(Copy&&Copy->FieldStudy.Word()==Study.Word()&&Copy->FieldStudy.Steady&&
      Copy->FieldStudy.Branches==Study.Branches&&Copy->FieldStudy.Lessons==Study.Lessons,TEXT("independent profiles, memory save round trip")))return;
   Copy->FieldStudy.Active=0;
   if(!Must(Study.Active==3,TEXT("no aliased characters")))return;
   ++R.Shield;
  }
  Key(X,3.34f);Key(B,3.53f);
  if(At(3.71f)){
   if(!Must(!Desk.Open&&!Study.Word()&&Study.Steady&&F.Menu&&F.Tree,TEXT("disable and exit to tree")))return;
   ++R.Menu;
  }
  Key(EKeys::L,3.82f);Key(EKeys::Enter,4.00f);Key(EKeys::T,4.19f);Key(EKeys::Tab,4.36f);
  if(At(4.56f)){
   if(!Must(!Desk.Open&&Study.Word()==1&&!Study.Steady&&F.Menu&&F.Tree&&!F.Reel.Active,TEXT("keyboard without learning core")))return;
   ++R.Menu;F.Menu=F.Tree=false;
   Study.Lessons=FIntVector::ZeroValue;Study.Branches=FIntVector::ZeroValue;Study.Active=1;
   R.Mode=1;R.From=Time;F.Ammo=P.Magazine()-3;Face();
  }
  return;
 }
 if(R.Mode==1){
  // Press too early, let the real reload finish. There is no penalty.
  Key(X,R.From+.2f,.058f);
  if(F.Reload>0&&F.Reload/P.ReloadTime()>.76f&&T.Timer.Released&&R.Step==0){
   Press(X,true);R.Step=1;R.After=Time;
  }
  if(R.Step==1&&Time>=R.After+.06f){Press(X,false);R.Step=2;}
  if(R.Step==2&&F.Reload<=0){
   if(!Must(!T.Hits&&!T.Marks&&F.Ammo==P.Magazine()&&T.Timer.Stage==Rest&&Study.Marks(0)==0,TEXT("miss reloaded normally")))return;
   ++R.Shield;R.Mode=2;R.From=Time;R.Step=0;R.Rank=0;
  }
  return;
 }
 if(R.Mode==2){
  const int Page=R.Rank%3;
  const bool High=R.Rank>=3;
  if(R.Step==0){
   T.Clear();
   if(!Must(!R.Prior.IsValid(),TEXT("retired halo freed")))return;
   F.Magic.Reset(F);F.Magic.Mana=F.Magic.MaxMana;
   F.Aim=F.Fire=F.Kick=F.Reload=F.Swap=0;
   F.Ammo=P.Magazine()-3;
   F.Spawn=999;
   F.Shield=0;
   Study.Active=Page+1;Study.Branches[Page]=High?31:0;Study.Lessons[Page]=High?72:1;
   Study.Steady=High;
   Place(F,R.Bot,Page);Face();
   R.From=Time;R.Step=1;R.After=0;
   R.XPGun=P.GunXP[0];R.XPEdge=P.Edges.Marks(EdgeLaw::Family(P.Edges.Worn()));R.XPSpell=P.SpellCareerXP(P.SpellSlot(0));
   return;
  }
  if(!Must(Time<R.From+8.5f&&F.Bots.Num()>=R.Bot+4,TEXT("live sequence within bounds")))return;
  const auto Button=High?EKeys::R:X;
  if(R.Step==1){
   Face();
   Key(Button,R.From+.24f);
   if(T.Timer.Stage==Loading&&F.Reload>0&&1.f-F.Reload/P.ReloadTime()>=.497f){
    if(!Must(!T.Token(F,Page)&&T.Timer.Released&&T.Timer.Band.Lo==(High?.14f:Gate(P.ReloadTime(),false).Lo),
       TEXT("press window, no premature contact")))return;
    if(!R.Rank)Image(TEXT("Tap"));
    Press(Button,true);R.After=Time;R.Step=2;
   }
   return;
  }
  if(R.Step==2){
   if(Time<R.After+.075f)return;
   Press(Button,false);
   if(!Must(T.Timer.Score==2&&T.Timer.Stage==Tuned&&!T.Token(F,Page),TEXT("center press during animation")))return;
   R.Step=3;return;
  }
  if(R.Step==3){
   Face();
   if(T.Timer.Stage!=Primed)return;
   const auto Ticket=T.Token(F,Page);
   if(!Must(Ticket&&T.Hits==1&&F.Ammo==P.Magazine()&&!T.Token(F,(Page+1)%3)&&
     Study.Marks(Page)==(High?72:1)&&FFluxShotCredit::Capture(F).CraftTag==(Page==0?Ticket:0),TEXT("one usable ticket matching branch")))return;
   T.Land(F,Page,Ticket-1,0,Wildhunt::Body(F.Bots[R.Bot]));
   T.Land(F,Page,Ticket,-1,Wildhunt::Body(F.Bots[R.Bot]));
   T.Land(F,(Page+1)%3,Ticket,0,Wildhunt::Body(F.Bots[R.Bot]));
   if(!Must(T.Token(F,Page)==Ticket&&!T.Clears&&!T.Marks,TEXT("reject stale or mismatched hits")))return;
   R.Step=4;R.After=Time;
   if(Page==0)Image(High?TEXT("Wide"):TEXT("Primed"));
   return;
  }
  if(R.Step==4){
   Face();
   const float Delay=Time-R.After;
   if(Page==Gunnery)Axis(EKeys::Gamepad_RightTriggerAxis,Delay<.16f?.99f:0.f);
   else if(Page==Bladework)Key(EKeys::Gamepad_RightThumbstick,R.After+.055f,.077f);
   else{
    if(High)Key(EKeys::One,R.After+.08f);
    else{
     Axis(EKeys::Gamepad_LeftTriggerAxis,Delay<.344f?.96f:0.f);
     Key(EKeys::Gamepad_LeftShoulder,R.After+.15f,.085f);
    }
   }
   if(T.Clears&&T.Events>0&&T.Marks){
    R.From=Time;
    if(!Must(T.Clears==1&&!T.Token(F,Page)&&T.Timer.RestLeft>0&&!T.Resolving&&
     T.Lessons==(High?0:2)&&Study.Marks(Page)==(High?72:3)&&(!Render||(T.Halo.IsValid()&&T.Halo->IsVisible()&&
     T.Halo->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!T.Halo->GetGenerateOverlapEvents()&&T.Halo->GetNumSections()==1)),
     TEXT("earned following a direct hit with collision-free footprint")))return;
    R.Step=5;
    return;
   }
   if(!Must(Delay<3.4f,TEXT("activated by real direct contact")))return;
   return;
  }
  if(R.Step==5){
   // A second axis event in the same frame accumulates into that poll.
   // Deliver a separate physical return to neutral on the next poll.
   Axis(EKeys::Gamepad_RightTriggerAxis,0);Axis(EKeys::Gamepad_LeftTriggerAxis,0);
   if(At(R.From+.018f)){
    if(Page==Bladework)Press(EKeys::Gamepad_RightThumbstick,false);
    if(Page==Spellwork)Press(High?EKeys::One:EKeys::Gamepad_LeftShoulder,false);
   }
   if(At(R.From+(High?.79f:.075f)))Image(FString::Printf(TEXT("Impact%d"),R.Rank+1));
   if(Time<R.From+1.34f)return;
   const int Progression=Page==Gunnery?P.GunXP[0]-R.XPGun:Page==Bladework?
    P.Edges.Marks(EdgeLaw::Family(P.Edges.Worn()))-R.XPEdge:P.SpellCareerXP(P.SpellSlot(0))-R.XPSpell;
   if(!Must(T.Clears==1&&T.Events==(High?3:1)&&Progression>=(Page==0?14:Page==1?3:7)&&
    T.Timer.RestLeft>=6.f&&!T.Cast.Live()&&(!Render||!T.Halo->IsVisible())&&
    !T.Timer.Begin(1.f,true),TEXT("one award per paid hit, maximum three pulses, nine second recovery")))return;
   R.Prior=T.Halo;
   ++R.Taps;R.Step=0;
   if(++R.Rank==6)R.Mode=3;
   return;
  }
  return;
 }
 if(R.Mode==3){
  T.Clear();F.Magic.Reset(F);
  Study.Active=1;Study.Branches.X=0;Study.Lessons.X=3;Study.Steady=false;
  F.Ammo=P.Magazine()-2;F.Reload=P.ReloadTime();T.Begin(F);T.Timer.Released=true;
  if(!Must(T.Timer.Input(.52f,true,true),TEXT("stale pending test")))return;
  Study.Active=2;T.Update(F,.017f);Study.Active=1;F.Reload=0;
  T.Finish(F,true);
  if(!Must(!T.Token(F,0)&&!T.Hits&&!T.Halo.IsValid(),TEXT("swapping study cancels pending hit")))return;
  ++R.Shield;
  F.Ammo=P.Magazine()-2;F.Reload=P.ReloadTime();T.Begin(F);T.Timer.Released=true;
  T.Timer.Input(.5f,true,true);F.Reload=0;T.Finish(F,true);
  const auto Serial=T.Token(F,0);
  T.Update(F,7.f);
  if(!Must(Serial&&!T.Token(F,0)&&!T.Timer.Use(Serial)&&!T.Clears,TEXT("unspent token expires after six seconds")))return;
  ++R.Shield;
  P.FieldStudy.Lessons=FIntVector(3,0,12);P.FieldStudy.Branches=FIntVector::ZeroValue;
  F.Ammo=P.Magazine();R.Archive=Bytes(&P);
  if(!Must(!R.Archive.IsEmpty()&&!R.Prior.IsValid(),TEXT("range entrance archive")))return;
  R.Mode=4;R.From=Time;R.Step=0;
  Room.Enter(F,false);
  return;
 }
 if(R.Mode==4){
  if(Time<R.From+.34f)return;
  const bool Loan=R.Kit!=0;
  if(R.Step==0){
   if(!Must(Room.Active&&Room.Console&&Room.Loan==Loan&&P.Bench.Loan==Loan&&
     Study.Choose(Code(1,31),Loan)==Loan&&Bytes(F.Story.Get())==R.Archive,TEXT("range choice gated by actual or loaned marks")))return;
   if(!Loan)Study.Choose(Code(0,0));
   Room.Console=F.Menu=false;
   if(!Must(!F.Bots.IsEmpty()&&T.Allowed(F),TEXT("live range permits Fieldcraft")))return;
   F.Ammo=P.Magazine()-3;F.Reload=P.ReloadTime();T.Begin(F);
   T.Timer.Released=true;T.Timer.Input(.52f,true,true);F.Reload=0;T.Finish(F,true);
   const auto Prior=P.GunXP;
   const auto Blade=P.Edges.XP;
   const auto PriorStudy=P.FieldStudy.Lessons;
   const int Id=Loan?Bladework:Gunnery;
   T.Land(F,Id,T.Token(F,Id),Loan?P.Edges.Worn():P.Equipped,Wildhunt::Body(F.Bots[0]));
   if(!Must(T.Clears==1&&T.Lessons==0&&P.FieldStudy.Lessons==PriorStudy&&P.Edges.XP==Blade&&P.GunXP==Prior&&Bytes(F.Story.Get())==R.Archive,
    TEXT("range grants no marks or XP")))return;
   ++R.Kit;
   R.From=Time;R.Step=1;return;
  }
  Room.Leave(F);
  if(!Must(!Room.Active&&!F.Practice&&F.P.Get()==R.Original.Get()&&Bytes(F.P.Get())==R.Archive&&
    !T.Token(F,0)&&!T.Timer.RestLeft&&!T.Cast.Live(),TEXT("archived character restored exactly")))return;
  if(R.Kit==1){R.Step=0;R.From=Time;Room.Enter(F,true);return;}
  End(R.Kit==2&&R.Taps==6&&R.Paths==3&&R.Combos==30&&R.Shield==5&&R.Menu==7&&R.Views==14);return;
 }
}
#endif
