#include "Field.h"
#include "PetLaurel.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

void FluxPetPairTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  int Checks=0,Views=0,Before=-1;
  bool Finished=false;
  int Fired=0;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& M=F.PetDesk;
 auto End=[&](bool Good){
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("PetPair complete FAIL checks=%d t=%.2f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("PetPair complete PASS checks=%d views=%d pets=%d abilities=%d saves=0"),S.Checks,S.Views,FieldPet::Count,S.Fired);}
  FPlatformMisc::RequestExit(false);
 };
 const auto* Flags=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||
    F.Dead||T>7.f+FieldPet::Count*(1.38f+.97f*FieldPet::Trees)||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxPetPair"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool OK,const TCHAR* Label){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("PetPair FAIL %s t=%.2f open=%d neutral=%d page=%d node=%d pet=%d prompt=%d"),
    Label,T,M.Active,M.Neutral,M.Pet,M.Index,P.PetSlot,int(M.Prompt));
  }
 };
 auto Snap=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("PetPair"))+Name+TEXT(".png")),false,false);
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
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Up=EKeys::Gamepad_DPad_Up,Right=EKeys::Gamepad_DPad_Right,Next=EKeys::Gamepad_RightShoulder;
 auto Spent=[&](int Id){return FieldPet::Spent(FieldPet::Code(P,Id));};
 const auto Open=EKeys::Gamepad_LeftThumbstick;
 if(At(.19f)){
  Check(!F.Ready&&P.PetSlot==0,TEXT("untouched starter"));
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=12;
  FieldPet::Repair(P);P.PetXP.Init(FieldPet::MaxXP,FieldPet::Count);
  P.PetMedals={1,8,20,48,100};PetLaurel::Repair(P);
  for(int Id=FieldPet::Rime;Id<=FieldPet::Count;++Id)P.PetMedals[Id-1]=100;
  F.Sector();F.Spawn=999;F.Anomaly=0;
  for(auto& V:F.Bots){V.Attack=88.f;V.Stun=55.f;}
  S.Before=P.Points(0);
 }
 Key(.43f,Up);Key(.79f,EKeys::Gamepad_RightTrigger,.14f);
 Key(1.19f,Y);Key(1.46f,Open,.15f);
 if(At(1.73f)){
  Check(M.Pairs&&M.PairReady&&M.Pair==0&&M.PairCode==PetLaurel::Plan(1,0,12)&&!Spent(1),TEXT("plan preview"));
  Snap(TEXT("Faro"));
 }
 Key(1.82f,Right);Key(1.82f,A);
 if(At(2.03f))Check(M.Pairs&&M.Pair==0&&!Spent(1),TEXT("confirm and move rejected"));
 Key(2.16f,Right,.27f);
 if(At(2.54f))Check(M.Pairs&&M.Pair==1&&!Spent(1),TEXT("held navigation does not fit"));
 Key(2.66f,B);
 if(At(2.86f))Check(!M.Pairs&&M.Active&&!Spent(1)&&P.PetSlot==1,TEXT("cancel preview"));
 for(int Pet=1;Pet<=FieldPet::Count;++Pet){
  const float AtPet=3.1f+(Pet-1)*1.38f;
  const int Expected=Pet%3;
  if(Pet>1)Key(AtPet,Next);
  if(Pet==2)Click(AtPet+.29f,1019,48);
  else Key(AtPet+.29f,Open);
  if(At(AtPet+.47f))Check(M.Pairs&&M.Pet==Pet&&M.Pair==0&&!Spent(Pet),TEXT("fresh preview"));
  if(Pet==2)Click(AtPet+.58f,1040,162);
  else if(Expected)Key(AtPet+.58f,Expected==1?Right:EKeys::Gamepad_DPad_Left);
  if(At(AtPet+.82f)){
   Check(M.Pairs&&M.Pair==Expected&&M.PairCode==PetLaurel::Plan(Pet,Expected,12)&&!Spent(Pet),TEXT("selected without spending"));
   FString Label=FString::Printf(TEXT("Plan%d"),Pet);Snap(*Label);
  }
  if(Pet==2)Click(AtPet+.94f,806,672);
  else Key(AtPet+.94f,A);
  if(At(AtPet+1.22f)){
   Check(!M.Pairs&&M.Active&&M.Pet==Pet&&P.PetSlot==1&&F.Pets.Id==1&&Spent(Pet)==12&&
       PetLaurel::Route(FieldPet::Code(P,Pet))==Expected&&P.Points(0)==S.Before,TEXT("isolated pair applied"));
  }
 }
 constexpr float IndexEnd=3.1f+FieldPet::Count*1.38f;
 Key(IndexEnd+.1f,Open);
 if(At(IndexEnd+.35f)){
  Check(M.Pair==FieldPet::Count%3&&M.Pairs,TEXT("restore active pair"));
  P.PetMedals[FieldPet::Count-1]=98;
 }
 if(At(IndexEnd+.57f))Check(!M.Pairs&&M.Active&&P.PetMedals[FieldPet::Count-1]==98,TEXT("stale preview dismissed"));
 Key(IndexEnd+.68f,EKeys::Gamepad_Special_Right);
 if(At(IndexEnd+.96f))Check(!F.Menu&&!M.Active&&!F.Firing,TEXT("resume without firing"));
 constexpr int Routes=FieldPet::Count*FieldPet::Trees;
 for(int I=0;I<Routes;++I){
  const int Pet=1+I/3,Route=I%3;
  const float Start=IndexEnd+1.2f+I*.97f;
  if(At(Start)){
   F.Ready=true;P.PetSlot=Pet;
   P.PetTrees[Pet-1]=PetLaurel::Plan(Pet,Route,12);P.PetMedals[Pet-1]=100;
   if(I==0){F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;}
   if(F.Bots.Num()!=1){End(false);return;}
   auto& V=F.Bots[0];
   V.Pos=V.Prev=F.Nav.OnFloor(FVector(860,0,0));V.Attack=88.f;V.Stun=55.f;
   V.HP=V.Max=95000;V.Turn=180;F.Anim(V,.016f,0);
   F.HP=P.MaxHP()*.64f;F.Shield=0;F.Magic.Mana=0;F.Ammo=3;
   F.Pets.Reset(F);F.Pets.Cooldown=.11f;F.Pets.Period=.11f;
  }
  if(At(Start+.61f)){
   const auto& Team=F.Pets;
   const auto& Gift=PetLaurel::Gift(Pet,Route);
   Check(Team.Id==Pet&&Team.Assists==1&&Team.Contacts>0&&Team.Pair==Route&&
    Team.Trigger.Read(Gift.Effect)+.0001f>=5*Gift.Step&&
    Team.Result==ANSI_TO_TCHAR(Gift.Name)&&F.Ammo<=P.Magazine()&&F.HP<=P.MaxHP(),TEXT("live pair benefit"));
   ++S.Fired;
   if(I==2||I==14){FString Label=FString::Printf(TEXT("Field%d"),Pet);Snap(*Label);}
  }
 }
 constexpr float Last=IndexEnd+1.49f+Routes*.97f;
 if(At(Last)){
  if(F.Bots.Num()!=1){End(false);return;}
  P.PetSlot=FieldPet::Faro;
  auto& Team=F.Pets;Team.Reset(F);Team.Cooldown=0;
  P.CaravanPaid=0;
  F.Bots[0].HP=1;F.Bots[0].Wind=1;F.Bots[0].Caravan.Kind=1;F.Bots[0].Caravan.Earned=false;
  Team.Tick(F,.016f);
  Check(!Team.Pending.IsValid()&&!Team.Charge&&!Team.Assists&&!Team.Contacts,TEXT("skip protected windup"));
  Team.Pending=F.Bots[0].Actor;Team.Charge=.01f;Team.Cooldown=0;
  Team.Tick(F,.016f);
  Check(!Team.Assists&&!Team.Contacts&&Team.Cooldown<=.39f&&F.Bots[0].HP==1,TEXT("protect during telegraph"));
  F.AddBot(0);
  if(F.Bots.Num()!=2){End(false);return;}
  auto& Other=F.Bots[1];
  Other.Pos=Other.Prev=F.Nav.OnFloor(FVector(854,226,0));Other.Attack=88.f;Other.Stun=55.f;
  Other.HP=Other.Max=90000;Other.Turn=180;F.Anim(Other,.016f,0);
  Team.Cooldown=0;Team.Tick(F,.016f);
  Check(Team.Pending.Get()==Other.Actor,TEXT("valid second target ahead of protected"));
  Team.Pending=F.Bots[0].Actor;Team.Charge=.01f;
  Team.Tick(F,.016f);
  Check(Team.Assists==1&&Team.Contacts==1&&Other.HP<90000&&F.Bots[0].HP==1,TEXT("redirect in flight"));
  F.Bots[0].Caravan={};F.Bots[0].Wind=0;
 }
 if(At(Last+.2f))End(S.Fired==Routes&&S.Views==FieldPet::Count+3&&!F.SaveFail&&!P.SaveRevision());
}
#endif
