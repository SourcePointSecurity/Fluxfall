#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

void FluxPetMenuTrial(AField& F,float Previous)
{
 struct FRun{
  TWeakObjectPtr<AField> Owner;
  int Checks=0,Views=0,Before=-1;
  bool Finished=false;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
 if(S.Finished)return;
 const float T=F.Clock;
 auto* PC=Cast<APlayerController>(F.GetController());
 auto& M=F.PetDesk;
 auto End=[&](bool Good){
  S.Finished=true;F.TrialFail|=!Good;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("PetMenu complete FAIL checks=%d t=%.2f"),S.Checks,T);}
  else{UE_LOG(LogTemp,Display,TEXT("PetMenu complete PASS checks=%d views=%d pets=5 saves=0"),S.Checks,S.Views);}
  FPlatformMisc::RequestExit(false);
 };
 const auto* Flags=FCommandLine::Get();
 if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||
    F.Dead||T>15||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
    !FParse::Param(Flags,TEXT("FluxPetMenu"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
    !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
 auto& P=*F.P;
 auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
 auto Check=[&](bool OK,const TCHAR* Label){
  ++S.Checks;
  if(!OK){
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("PetMenu FAIL %s t=%.2f open=%d neutral=%d page=%d node=%d pet=%d prompt=%d"),
    Label,T,M.Active,M.Neutral,M.Pet,M.Index,P.PetSlot,int(M.Prompt));
  }
 };
 auto Snap=[&](const TCHAR* Name){
  ++S.Views;
  if(FParse::Param(Flags,TEXT("FluxShots")))
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(TEXT("PetMenu"))+Name+TEXT(".png")),false,false);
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
 auto Spent=[&](int Id){return FieldPet::Spent(FieldPet::Code(P,Id));};
 if(At(.19f)){
  Check(!F.Ready&&P.PetSlot==0,TEXT("untouched starter"));
  for(int Id=1;Id<=FieldPet::Count;++Id)Check(FPetDesk::Picture(Id)!=nullptr,TEXT("companion portrait"));
  F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=7;
  FieldPet::Repair(P);P.PetXP.Init(FieldPet::MaxXP,FieldPet::Count);
  F.Sector();F.Spawn=999;F.Anomaly=0;
  for(auto& V:F.Bots)V.Stun=55;
  S.Before=P.Points(0);
 }
 Key(.43f,Up);
 if(At(.74f)){Check(F.Tree&&F.Menu&&!M.Active,TEXT("Skills"));Snap(TEXT("Skills"));}
 Key(.98f,EKeys::Gamepad_RightTrigger,.17f);
 if(At(1.23f)){Check(M.Active&&M.Pet==1&&!P.PetSlot,TEXT("open without equip"));Snap(TEXT("Start"));}
 Key(1.30f,Y);Key(1.54f,A);Key(1.78f,A);
 if(At(1.96f))Check(Spent(1)==2&&F.Pets.Id==1&&P.PetSlot==1,TEXT("called and learned"));
 Key(2.08f,Down);Key(2.08f,A);
 if(At(2.24f))Check(Spent(1)==2&&M.Index==1,TEXT("browse has priority"));
 Key(2.37f,A);Key(2.65f,A);Key(3.f,Down);Key(3.24f,A);
 if(At(3.5f)){Check(Spent(1)==4&&!FieldPet::Rank(FieldPet::Code(P,1),2),TEXT("fork exclusion"));Snap(TEXT("Fork"));}
 Key(3.67f,Down);Key(3.94f,A);Key(4.21f,Down);Key(4.45f,A);
 if(At(4.68f)){Check(Spent(1)==6&&FieldPet::Rank(FieldPet::Code(P,1),4),TEXT("finisher"));Snap(TEXT("Faro"));}
 Key(4.91f,Down);Key(5.14f,X);
 if(At(5.37f)){
  Check(Spent(1)==6&&M.Prompt==FPetDesk::EPrompt::Refund&&FieldPet::Spent(M.Preview)==4,TEXT("preview cascading refund"));
  Snap(TEXT("Return"));
 }
 Key(5.5f,B);
 if(At(5.69f))Check(Spent(1)==6&&M.Prompt==FPetDesk::EPrompt::None,TEXT("cancel refund"));
 Key(5.84f,X);Key(6.07f,A);
 if(At(6.29f))Check(Spent(1)==4&&!FieldPet::Rank(FieldPet::Code(P,1),4),TEXT("finisher also released"));
 Key(6.49f,EKeys::BackSpace);Key(6.85f,EKeys::Enter);
 if(At(7.08f))Check(!Spent(1),TEXT("reset branch"));
 Key(7.27f,Next);Key(7.51f,Y);
 if(At(7.77f)){Check(M.Pet==2&&P.PetSlot==2,TEXT("called Gasket"));Snap(TEXT("Gasket"));}
 Key(8.01f,EKeys::Gamepad_DPad_Right);Key(8.25f,A);
 Click(8.48f,FieldPet::RosterTab(FieldPet::Nori).X+55,FieldPet::RosterTab(FieldPet::Nori).Y+16);Click(8.80f,177,579);
 if(At(9.03f)){
  Check(M.Pet==3&&P.PetSlot==3&&Spent(2)==1&&!Spent(3),TEXT("mouse switches partner"));
  Snap(TEXT("Nori"));
 }
 Click(9.23f,762,244);Click(9.53f,131,679);
 if(At(9.79f))Check(M.Index==10&&Spent(3)==1&&Spent(2)==1,TEXT("mouse spends own point"));
 Key(10.02f,EKeys::E);Key(10.29f,EKeys::C);
 if(At(10.57f)){Check(P.PetSlot==4&&M.Pet==4,TEXT("keyboard calls Cirrus"));Snap(TEXT("Cirrus"));}
 Key(10.79f,Next);Key(11.01f,Y);
 if(At(11.28f)){Check(P.PetSlot==5&&M.Pet==5,TEXT("called Tock"));Snap(TEXT("Tock"));}
 Key(11.53f,Y);Key(11.84f,B);
 if(At(12.08f)){
  Check(!P.PetSlot&&!F.Pets.Id&&F.Tree&&F.Menu&&!M.Active&&P.Points(0)==S.Before,TEXT("independent points and dismissal"));
 }
 Click(12.31f,1138,57);
 if(At(12.53f))Check(M.Active&&M.Pet==1,TEXT("mouse opens from Skills"));
 Key(12.70f,Y);Key(12.98f,EKeys::Gamepad_Special_Right);
 if(At(13.35f)){
  Check(!F.Menu&&!M.Active&&!F.Tree&&F.Ready&&P.PetSlot==1&&P.Spec==0&&Spent(3)==1&&Spent(2)==1,TEXT("combat resume"));
  End(S.Views==9);
 }
}
#endif
