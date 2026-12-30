#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "LootLens.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
namespace LensProof
{
 struct FTrace
 {
  TWeakObjectPtr<AField> Field;
  TWeakObjectPtr<UFluxSave> Owner;
  bool Closed=false;
  int Purchases=0,Requests=0,Skipped=0,Awards=0,Views=0,Checks=0,Controls=0,Initial=0;
 };
}
void FluxLootLensTrial(AField& F,APlayerController& PC,float Was)
{
 using namespace FluxLootLens;
 static LensProof::FTrace R;
 if(Was<=0||R.Field.Get()!=&F){R={};R.Field=&F;R.Owner=F.P.Get();}
 if(R.Closed)return;
 auto& V=F.ArmoryDesk;auto& D=V.Lens;
 const auto* Args=FCommandLine::Get();
 auto At=[&](float T){return Was<T&&F.Clock>=T;};
 auto Key=[&](float T,FKey K,float Duration=.072f){
  if(At(T)||At(T+Duration))PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Click=[&](float X,float Y){
  auto& M=F.Pointer;M.Synthetic=M.Inject=true;M.Width=1920;M.Height=720;M.Px=X+320;M.Py=Y;
 };
 auto View=[&](const TCHAR* Name){
  ++R.Views;
  if(!FParse::Param(Args,TEXT("FluxShots")))return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Priorities%s.png"),Name),false,false);
 };
 auto End=[&](bool OK){
  R.Closed=true;F.TrialFail|=!OK;
  UE_LOG(LogTemp,Display,TEXT("LootPriorities complete %s paid=%d quiet=%d controls=%d views=%d checks=%d writes=%d"),
    F.TrialFail?TEXT("FAIL"):TEXT("PASS"),R.Awards,R.Skipped,R.Controls,R.Views,R.Checks,F.P?int(F.P->SaveRevision()):-1);
  FPlatformMisc::RequestExit(false);
 };
 auto Must=[&](bool Value,const TCHAR* Why){
  ++R.Checks;
  if(!Value){
   UE_LOG(LogTemp,Error,TEXT("LootPriorities FAIL %s t=%.3f menu=%d vault=%d history=%d lens=%d row=%d ask=%d route=%d flags=%d style=%d changes=%d offset=%d awards=%d skipped=%d msg=%s"),
    Why,F.Clock,F.Menu,V.Active,V.Timeline,D.Open,D.Row,D.Ask,D.Draft.Study,D.Draft.Flags,D.Draft.Mode,D.Dirty(),D.Offset,
    R.Awards,R.Skipped,*F.Toast);
   End(false);
  }
  return Value;
 };
 if(!Must(F.Test&&F.TrialMode&&!F.Dead&&!F.TrialFail&&!F.SaveFail&&!F.Automation&&!F.Practice&&!F.Proof.Active&&
    F.P&&F.P.Get()==R.Owner.Get()&&F.P->GetOuter()==GetTransientPackage()&&!F.P->SaveRevision()&&
    FParse::Param(Args,TEXT("FluxLootLens"))&&FParse::Param(Args,TEXT("FluxTrial"))&&FParse::Param(Args,TEXT("NoGamepad"))&&
    FParse::Param(Args,TEXT("RenderOffscreen"))&&F.Clock<20,TEXT("isolated trial")))return;
 auto& P=*F.P;auto& S=P.Priorities;
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right;
 const auto LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
 if(At(.23f)){
  F.Ready=F.Menu=true;F.Tree=F.Chart=F.HeroPage=false;
  F.Left=999;F.Spawn=999;F.BossPending=false;F.Cursor=F.LootFilter=F.LootSort=0;V.Reset();P.Findings={};
  P.CampaignSeed=757;P.Level=26;P.Wave=17;P.PetSlot=FieldPet::Alone;P.EquipSpell(0,0);P.EquipSpell(1,1);
  for(int I=0;I<P.GunCount();++I)P.Owned.AddUnique(I);
  for(int I=0;I<32;++I)P.RollLoot(I%5==0,I%5==0?VaultTrail::ESource::Cache:VaultTrail::ESource::Foe);
  if(!Must(S.Read().Same(FPolicy{})&&!S.Credit&&P.Findings.Count==24,TEXT("existing notices unchanged")))return;
  R.Initial=P.Equipped;
 }
 Key(.41f,EKeys::End);
 if(At(.62f)){
  if(!Must(V.Active&&V.Timeline&&!D.Open,TEXT("timeline by End")))return;
  View(TEXT("Recent"));++R.Controls;
 }
 Key(.74f,LB);
 if(At(.96f)){
  if(!Must(D.Open&&D.Neutral&&D.Pad&&!D.Dirty()&&D.Row==0,TEXT("LB opens settings")))return;
  View(TEXT("Classic"));++R.Controls;
 }
 Key(1.05f,Right);Key(1.24f,Down);Key(1.42f,A);Key(1.63f,A);
 if(At(1.87f)){
  if(!Must(D.Dirty()&&D.Draft.Mode==Priority&&D.Draft.Study==Edge&&S.Route==Off&&D.Row==1,TEXT("draft only")))return;
  View(TEXT("Blade"));++R.Controls;
 }
 Key(1.95f,RB);
 if(At(2.10f)&&!Must(D.Offset==1,TEXT("controller page")))return;
 Key(2.17f,X);
 if(At(2.32f)&&!Must(D.OnlyMatches&&!D.Offset,TEXT("matching receipts only")))return;
 Key(2.41f,B);
 if(At(2.59f)){
  if(!Must(D.Ask&&D.Open&&!S.Route,TEXT("confirm before dropping draft")))return;
  ++R.Controls;View(TEXT("Discard"));
 }
 Key(2.68f,B);Key(2.95f,Y);
 if(At(3.18f)){
  if(!Must(D.Open&&!D.Dirty()&&!D.Ask&&S.Route==Edge&&S.Display==Priority,TEXT("pad applies")))return;
  ++R.Controls;
 }
 Key(3.26f,EKeys::Down);Key(3.41f,EKeys::Left);
 if(At(3.58f)){
  if(!Must(D.Draft.Floor==3&&S.Grade==4,TEXT("keyboard steps rarity")))return;
  Click(428,151);
 }
 if(At(3.77f)){
  if(!Must(D.Draft.Mode==Quiet&&D.Draft.Study==Edge,TEXT("letterbox mouse steps mode")))return;
  Click(445,148+42*7);
 }
 if(At(3.97f)){
  if(!Must(D.Draft.Has(Affinity)&&D.Row==7&&!S.Read().Has(Affinity),TEXT("class fit draft")))return;
  ++R.Controls;View(TEXT("Class"));
 }
 Key(4.06f,EKeys::Home);
 if(At(4.24f)&&!Must(!D.Dirty()&&!D.Ask,TEXT("undo without losing existing settings")))return;
 Key(4.30f,EKeys::Escape);
 if(At(4.47f)){
  if(!Must(!D.Open&&V.Active&&V.Timeline,TEXT("return to timeline")))return;
  Click(1003,48);
 }
 Key(4.7f,EKeys::Right);Key(4.86f,EKeys::Down);Key(5.04f,EKeys::Right);Key(5.23f,EKeys::F);
 if(At(5.46f)){
  if(!Must(D.Open&&!D.Dirty()&&S.Route==One&&S.Display==Quiet,TEXT("keyboard apply after mouse enter")))return;
  ++R.Controls;View(TEXT("Spell"));
  Click(1100,649);
 }
 Key(5.63f,EKeys::Escape);
 if(At(5.82f)){
  if(!Must(!V.Active&&!D.Open&&F.Menu&&P.Equipped==R.Initial,TEXT("close without equipping")))return;
  F.Menu=false;F.Anomaly=0;F.Spawn=999;
  for(auto& Enemy:F.Bots){Enemy.Stun=99;Enemy.Attack=222;}
  S.Reasons=0;
  const auto XP=P.SpellCareerXP(P.SpellSlot(0));
  const auto Cash=P.Alloy;
  // Use real drops. Once both trait caps are reached, an ordinary
  // repeat has a two-credit return and must not erase other notices.
  for(auto& Roll:P.Rolls){Roll.FirstValue=Roll.SecondValue=28;Roll.Quality=11;}
  F.Message(TEXT("Existing objective notice"),-1);
  const int ID=P.RollLoot(false,VaultTrail::ESource::Foe);
  F.Prize(ID,FVector(491,70,89));
  if(!Must(F.Toast==TEXT("Existing objective notice")&&S.Credit==2&&!S.Awards&&
     P.Findings.At(0)->Steps==2&&P.Alloy>=Cash+3&&P.Owned.Contains(ID)&&
     !P.Findings.At(0)->Training,TEXT("quiet still grants receipt, alloy and two steps")))return;
  ++R.Skipped;
  const int Paid=P.RollLoot(false,VaultTrail::ESource::Foe);
  F.Prize(Paid,FVector(529,-71,89));
  if(!Must(F.Toast.Contains(TEXT("REPEAT"))&&F.Cabinet.DropLine.Contains(TEXT("+12 XP"))&&S.Awards==1&&
    !S.Credit&&P.SpellCareerXP(P.SpellSlot(0))==XP+12&&P.Findings.At(0)->Training==12,TEXT("quiet cannot hide spell training")))return;
  ++R.Awards;
 }
 if(At(6.28f)){View(TEXT("Award"));}
 if(At(6.62f)){
  S.Route=Firearm;S.Reasons=1<<Threshold;
  const int Next=P.RollLoot(false,VaultTrail::ESource::Foe);
  F.Prize(Next,FVector(480.,40.,80.));
  if(!Must(F.Toast.StartsWith(TEXT("* "))&&S.Credit==2&&S.Awards==1&&
    !P.Findings.At(0)->Training,TEXT("first matched repeat, no premature grant")))return;
  const int Start=P.GunXP[R.Initial];
  const int Last=P.RollLoot(false,VaultTrail::ESource::Foe);
  F.Prize(Last,FVector(525.,92.,80.));
  auto* Paid=P.Findings.At(0);
  if(!Must(Paid&&Paid->Subject==R.Initial&&Paid->Training==60&&S.Awards==2&&!S.Credit&&F.Toast.StartsWith(TEXT("* "))&&
    P.GunXP[R.Initial]==Start+60+(Last==R.Initial?Paid->XP:0)&&P.Equipped==R.Initial,TEXT("base reward and exactly one training bonus")))return;
  ++R.Awards;
 }
 if(At(7.05f))View(TEXT("Star"));
 if(At(7.43f)){F.Menu=true;F.Tree=false;}
 Key(7.56f,EKeys::End);
 if(At(7.84f)){
  if(!Must(V.Active&&V.Timeline&&V.Selection==0&&P.Findings.At(0)->Training==60,TEXT("review latest training award")))return;
  ++R.Controls;View(TEXT("Review"));
 }
 Key(7.96f,EKeys::L);Key(8.21f,Right);Key(8.43f,B);Key(8.66f,A);
 if(At(8.91f)){
  if(!Must(!D.Open&&V.Active&&S.Route==Firearm&&S.Display==Quiet&&S.Awards==2&&P.Equipped==R.Initial,TEXT("discard draft and keep all live progress")))return;
  ++R.Controls;
  End(R.Controls==9&&R.Views==9&&R.Skipped==1&&R.Awards==2);
 }
}
#endif
