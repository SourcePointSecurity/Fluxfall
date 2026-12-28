#include "Dossier.h"
#include "DossierIntel.h"
#include "Field.h"
#include "Campaign.h"
#include "Tactics.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#if __has_include("FlankRules.h")
#include "FlankRules.h"
#endif

namespace BattalionBook
{
 static UTexture2D* Portrait(int Slot)
 {
  static TStrongObjectPtr<UTexture2D> Art[Count];
  static int Tried=0;
  if(!(Tried&Bit(Slot))){
   Tried|=Bit(Slot);
   const FString File=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Battalion%d.png"),Types[Slot]);
   if(FPaths::FileExists(File))Art[Slot].Reset(FImageUtils::ImportFileAsTexture2D(File));
  }
  return Art[Slot].Get();
 }
}

void FBattleDossier::Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const
{
 if(!HUD||!Canvas||!F.P)return;
 using namespace BattalionBook;
 const auto R=Record(*F.P);
 const int Selected=Page.Pick(),Type=Types[Selected],Flag=Bit(Selected),Wins=R.Wins(Selected);
 const int Top=Page.Cursor/Rows*Rows;
 const bool Pinned=R.Pin==Selected+1,Pending=Wins<3&&!!(Defeated&Flag)&&F.P->Wave>R.Through;
 const auto& File=Intel[Selected];
 float Warning=FluxTactics::Warning(Type);
 bool Paired=false;
#if __has_include("FlankRules.h")
 Paired=F.SupportLine.Enabled&&F.SupportLine.Working&&FlankRules::Family(Type);
 if(Paired)Warning=FMath::Max(Warning,FlankRules::Warning(Type));
#endif
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float Left=(Canvas->SizeX-1160*U)*.5f,Upper=(Canvas->SizeY-646*U)*.5f;
 const FLinearColor Black(.002f,.006f,.013f,.95f),Night(.008f,.019f,.037f),Panel(.018f,.043f,.073f),
  Stripe(.043f,.093f,.138f),Pale(.59f,.77f,.84f),Snow(.95f,.98f,1),Ice(.14f,.94f,.84f),
  Gold(1,.66f,.18f),Orange(1,.39f,.22f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Tint){HUD->DrawRect(Tint,Left+X*U,Upper+Y*U,W*U,H*U);};
 auto Line=[&](float X,float Y,float A,float B,float Size,FLinearColor Tint){HUD->DrawLine(Left+X*U,Upper+Y*U,Left+A*U,Upper+B*U,Tint,Size*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor Tint,bool Center=false){
  FluxText(Canvas,S,Left+X*U,Upper+Y*U,Size*U,Tint,Center);
 };
 HUD->DrawRect(Black,0,0,Canvas->SizeX,Canvas->SizeY);
 Box(0,0,1160,646,Night);Box(0,0,1160,4,Ice);
 Text(TEXT("Field dossier"),25,18,37,Snow);
 Text(FString::Printf(TEXT("%d / %d    SEEN        %d / %d    STUDIED"),Tally(R.Seen|Observed),Count,Tally(R.Studied),Count),355,30,17,Ice);
 Text(R.Pin?FString(TEXT("PINNED    /    "))+FluxRun::Name(Types[R.Pin-1]):FString(TEXT("NO TARGET PINNED")),881,30,17,Gold);
 if(F.Trek.Mode(F))Text(TEXT("Y / H    Caravan hunts"),705,31,16,Gold);
 Box(24,73,1112,2,Stripe);
 Text(TEXT("IN SECTOR FIRST"),26,89,16,Pale);
 Text(FString::Printf(TEXT("%d    /    3"),Top/Rows+1),244,89,16,Ice);
 for(int I=0;I<Rows;I++){
  const int Slot=Page.Order[Top+I],B=Bit(Slot);
  const bool Sel=Selected==Slot;
  const float Y=120+I*76.f;
  Box(24,Y,303,69,Sel?Ice:Panel);
  if(R.Pin==Slot+1)Box(24,Y,6,69,Gold);
  Text(FluxRun::Name(Types[Slot]),39,Y+7,23,Sel?Night:Snow);
  const TCHAR* Tag=Live&B?TEXT("IN SECTOR"):Defeated&B?TEXT("DOWN"):Recent&B?TEXT("NEW"):R.Seen&B?TEXT("SEEN"):TEXT("UNSEEN");
  Text(Tag,40,Y+39,15,Sel?Night:Live&B?Orange:Recent&B?Gold:Pale);
  if(R.Pin==Slot+1)Text(TEXT("PIN"),161,Y+39,15,Sel?Night:Gold);
  if(R.Wins(Slot)==3)Text(TEXT("STUDIED"),235,Y+38,15,Sel?Night:Ice);
  else for(int J=0;J<3;++J)Box(234+J*25,Y+45,20,5,J<R.Wins(Slot)?(Sel?Night:Ice):
    J==R.Wins(Slot)&&(Defeated&B)?Gold:Sel?FLinearColor(.055f,.52f,.50f):Stripe);
 }
 Box(349,88,787,287,Panel);
 Box(365,104,248,253,Night);
 for(int I=0;I<7;I++){
  Line(381+36*I,121,381+36*I,337,1,Panel);Line(381,121+36*I,597,121+36*I,1,Panel);
 }
 for(int I=0;I<4;I++){
  const float X=I%2?606:372,Y=I<2?111:350;
  Line(X,Y,X+(I%2?-15:15),Y,2,Ice);Line(X,Y,X,Y+(I<2?15:-15),2,Ice);
 }
 if(auto* Image=Portrait(Selected))HUD->DrawTexture(Image,Left+370*U,Upper+110*U,238*U,238*U,0,0,1,1);
 else Text(FluxRun::Name(Type),489,210,28,Pale,true);
 Text(FluxRun::Name(Type),636,100,34,Snow);
 Text(FString::Printf(TEXT("%s    /    %.2f s base warning"),ANSI_TO_TCHAR(File.Role),double(Warning)),636,144,17,Pale);
 Text(TEXT("WATCH FOR"),636,185,16,Orange);
 Text(Paired&&Type==10?TEXT("A green line marks the chosen patient."):ANSI_TO_TCHAR(File.Tell),636,209,19,Snow);
 Text(Paired&&Type==10?TEXT("A broken link cancels this repair."):
      Paired&&Type==19?TEXT("The ring binds you for 1.7 s on a hit."):ANSI_TO_TCHAR(File.Follow),636,233,19,Snow);
 Text(TEXT("COUNTER"),636,279,16,Ice);
 Text(ANSI_TO_TCHAR(File.Answer),636,303,19,Snow);
 Text(Paired&&Type==18?TEXT("A still target draws a single circle."):
      Paired&&Type==19?TEXT("Dodge its ring to cancel the snare."):ANSI_TO_TCHAR(File.Reason),636,327,19,Snow);
 Box(349,384,787,44,Stripe);
 int Variants=0;
 for(const auto& B:F.Bots)if(B.Type==Type&&B.Variant>=1&&B.Variant<=3)Variants|=1<<B.Variant;
 const TCHAR* Effect=Variants&8?TEXT("PLATED    /    -25% damage unless hit critically or stunned."):
   Variants&4?TEXT("FRENZY    /    Attack timers recharge faster. Keep a path to cover."):
   Variants&2?TEXT("SWIFT    /    Faster movement. Lead your shots further."):
   Paired?TEXT("AMBER LINK    /    Stagger or kill the leader to stop the next attack."):
   Type>=27?TEXT("SPECIALIST    /    Appears from sector 4. Hunt these foes for spell foci."):
   TEXT("VARIANTS    /    Swift moves faster. Frenzy attacks faster. Plated resists body hits.");
 Text(Effect,366,395,17,Pale);
 Box(349,438,787,131,Panel);
 Text(FString::Printf(TEXT("FIELD STUDY     /     %d OF 3 SECTORS"),Wins),366,451,17,Wins==3?Ice:Gold);
 for(int I=0;I<3;++I)Box(907+I*71,459,65,6,Wins>I?Ice:Wins==I&&Pending?Gold:Stripe);
 if(Wins==3){
  Text(TEXT("Study complete. Reward already banked."),366,483,21,Snow);
  Text(TEXT("Choose another species for your next study."),366,525,18,Pale);
 }else{
  Text(Pending?TEXT("Defeated here. Clear this sector to secure one mark."):
    TEXT("Kill this type and clear the sector. Earn one mark per type per sector."),366,483,19,Snow);
  Text(Pinned?TEXT("Third mark    /    3 Sparks and 10 alloy with pin. Storage limits apply."):
   TEXT("Third mark    /    2 Sparks and 10 alloy. Pin for 1 extra Spark. Storage limits apply."),366,525,17,Pinned?Gold:Pale);
 }
 Box(24,592,1112,2,Stripe);
 Text(TEXT("Up / Down    Select"),25,610,17,Pale);
 Text(TEXT("LB / RB   or   Left / Right    Page"),221,610,17,Pale);
 Text(Wins==3?TEXT("Study complete"):Pinned?TEXT("A / Enter    Unpin"):R.Pin?TEXT("A / Enter    Move pin"):TEXT("A / Enter    Pin"),552,610,17,Ice);
 Text(TEXT("B / Esc    Map"),817,610,17,Snow);
 Text(TEXT("Menu / Tab    Exit"),966,610,17,Snow);
}
