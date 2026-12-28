#include "Dossier.h"
#include "Field.h"
#include "AudioFX.h"
#include "Campaign.h"
#include "TempestRules.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace BattalionBook
{
 static bool Earn(const AField& F){
  return Campaign(F.Ready,F.Practice,F.Proof.Active||F.Proof.Leaving,F.Test||F.TrialMode||F.Showcase,F.Automation);
 }
 static void Commit(UFluxSave& P,const FRecord& R){
  P.DossierSeen=R.Seen;P.DossierFirst=R.First;P.DossierSecond=R.Second;
  P.DossierStudied=R.Studied;P.DossierPin=R.Pin;P.DossierThrough=R.Through;
 }
}
BattalionBook::FRecord FBattleDossier::Record(const UFluxSave& P)
{
 BattalionBook::FRecord R{P.DossierSeen,P.DossierFirst,P.DossierSecond,P.DossierStudied,P.DossierPin,P.DossierThrough};
 R.Repair(P.Wave);
 return R;
}
void FBattleDossier::Repair(UFluxSave& P){BattalionBook::Commit(P,Record(P));}
int32 UFluxSave::GrantStudySparks(int32 Amount)
{
 auto Draft=TempestDraft();
 const int32 Added=Tempest::Grant(Draft,Amount);
 WriteTempest(Draft);
 return Added;
}
BattalionBook::FGrant FBattleDossier::Credit(UFluxSave& P,int32 Bits,bool Eligible)
{
 auto R=Record(P);
 if(!Eligible||P.Wave<=R.Through)return {};
 auto G=R.Resolve(P.Wave,Bits,true);
 BattalionBook::Commit(P,R);
 G.Sparks=P.GrantStudySparks(G.Sparks);
 G.Alloy=FMath::Min(G.Alloy,MAX_int32-FMath::Max(P.Alloy,0));
 P.GrantAlloy(G.Alloy);
 return G;
}
void FBattleDossier::Identify(AField& F,int32 Bit)
{
 if(!Bit||(Observed&Bit))return;
 Observed|=Bit;
 if(F.P->DossierSeen&Bit)return;
 Recent|=Bit;
 if(!BattalionBook::Earn(F))return;
 F.P->DossierSeen|=Bit;
 // Existing sector, kill or quit checkpoints store sightings. Avoid a disk write per sightline.
 if(Chime<=0&&!F.Firing&&F.Hurt<=0&&F.ToastTime<=0){
  FluxSound(F.GetWorld(),240);
  Chime=5;
 }
}
void FBattleDossier::Defeat(AField& F,int32 Type)
{
 if(!F.Ready||F.Practice||F.Proof.Active||F.Proof.Leaving||!F.P)return;
 const int32 B=BattalionBook::Bit(BattalionBook::Index(Type));
 Defeated|=B;
 Identify(F,B);
}
void FBattleDossier::Sight(AField& F,float Dt)
{
 if(!F.Ready||F.Practice||F.Proof.Active||F.Proof.Leaving||F.Dead||F.Clear||F.Menu||!F.P)return;
 Chime-=Dt;Scan-=Dt;
 if(Scan>0)return;
 Scan=.22f;
 const FVector Origin=F.GetPawnViewLocation(),Forward=F.GetControlRotation().Vector();
 // Check only unknown species. Cap collision work on high-density waves.
 const int32 Count=F.Bots.Num();
 int32 Traces=0;
 for(int32 N=0;N<Count&&Traces<3;++N){
  SightCursor=SightCursor>=Count?0:SightCursor;
  const auto& B=F.Bots[SightCursor++];if(B.Pursuit.Kind||B.Patrol.Kind||(B.Caravan.Kind||B.Court.Kind))continue;
  const int32 Flag=BattalionBook::Bit(BattalionBook::Index(B.Type));
  if(!Flag||((F.P->DossierSeen|Observed)&Flag)||B.HP<=0)continue;
  const FVector Aim=B.At(103),To=Aim-Origin;
  if(To.SizeSquared()>3200.*3200.||(To.GetSafeNormal()|Forward)<.91)continue;
  ++Traces;
  FCollisionQueryParams Params(NAME_None,false,&F);
  if(B.Actor)Params.AddIgnoredActor(B.Actor);
  if(!F.GetWorld()->LineTraceTestByChannel(Origin,Aim,ECC_Visibility,Params))Identify(F,Flag);
 }
}
void FBattleDossier::Resolve(AField& F)
{
 if(!F.Clear||F.Dead||!F.P||!BattalionBook::Earn(F))return;
 auto G=Credit(*F.P,Defeated,true);
 const int32 Count=BattalionBook::Tally(G.New);
 if(Count){
  FString Who=FString::Printf(TEXT("%d studies"),Count);
  if(Count==1)for(int I=0;I<BattalionBook::Count;++I)
   if(G.New&BattalionBook::Bit(I))Who=FluxRun::Name(BattalionBook::Types[I]);
  Receipt=FString::Printf(TEXT("%s   /   %s   +%d Sparks   +%d alloy%s"),G.Pinned?TEXT("PIN BONUS"):TEXT("STUDIED"),*Who,G.Sparks,G.Alloy,
    G.Alloy<Count*10||G.Sparks<2*Count+int(G.Pinned)?TEXT("   CAP"):TEXT(""));
  FluxSound(F.GetWorld(),242);
 }else if(G.Advanced){
  Receipt=FString::Printf(TEXT("Field dossier    /    Study marks +%d     /     Map, then Down / L"),BattalionBook::Tally(G.Advanced));
 }
}
bool FBattleDossier::Available(const AField& F)const
{
 return F.Ready&&F.Chart&&F.Menu&&F.P&&!F.Settings&&!F.Practice&&!F.Proof.Active&&!F.Proof.Leaving&&
  !F.Dead&&!F.Clear&&F.Wait<=0&&!F.Foundry.Panel&&!F.Soundings.Panel&&!F.TrailHunt.Details;
}
bool FBattleDossier::TryOpen(AField& F,APlayerController& PC)
{
 if(!Available(F)||(!PC.WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down)&&!PC.WasInputKeyJustPressed(EKeys::L)))return false;
 Live=0;
 for(const auto& B:F.Bots)if(B.HP>0&&!B.Patrol.Kind&&!(B.Caravan.Kind||B.Court.Kind)&&!B.Pursuit.Kind)Live|=BattalionBook::Bit(BattalionBook::Index(B.Type));
 // Chart already plots all hostiles. A live label alone cannot grant a sighting.
 Page.Open(Live,F.P->DossierPin);
 Active=true;return true;
}
void FBattleDossier::Input(AField& F,APlayerController& PC)
{
 if(!Available(F)){Active=false;return;}
 auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
 const bool Next=Tap(EKeys::Gamepad_RightShoulder)||Tap(EKeys::Right)||Tap(EKeys::Gamepad_DPad_Right);
 const bool Prev=Tap(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Left)||Tap(EKeys::Gamepad_DPad_Left);
 const bool Up=Tap(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Up);
 const bool Down=Tap(EKeys::Gamepad_DPad_Down)||Tap(EKeys::Down);
 using BattalionBook::EInput;
 const auto Action=BattalionBook::Intent(Tap(EKeys::Escape)||Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::L),
   Tap(EKeys::Tab)||Tap(EKeys::Gamepad_Special_Right)||Tap(EKeys::M),Next||Prev||Up||Down,
   Tap(EKeys::Gamepad_FaceButton_Bottom)||Tap(EKeys::Enter));
 if(Action==EInput::Back||Action==EInput::Leave){
  Active=false;
  if(Action==EInput::Leave)F.Chart=F.Menu=false;
  F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);return;
 }
 if(F.Trek.Hunts.FromField(F,PC))return;
 if(Action==EInput::Browse){Page.Move(int(Next)-int(Prev),int(Down)-int(Up));return;}
 if(Action!=EInput::Pin)return;
 auto R=Record(*F.P);
 if(!R.Toggle(Page.Pick()))return;
 // A disposable trial may rehearse the pin, never a reward or disk checkpoint.
 if(BattalionBook::Earn(F)){
  F.P->DossierPin=R.Pin;
  F.Store();
 }else if(F.Test&&F.TrialMode&&!F.Story)F.P->DossierPin=R.Pin;
 else return;
 FluxSound(F.GetWorld(),241);
}
FString FBattleDossier::MapHint(const UFluxSave& P)const
{
 const auto R=Record(P);
 const FString Info=R.Pin?FString::Printf(TEXT("Tracking %s    %d / 3"),FluxRun::Name(BattalionBook::Types[R.Pin-1]),R.Wins(R.Pin-1)):
  FString::Printf(TEXT("Counters    /    %d of %d seen"),BattalionBook::Tally(R.Seen|Observed),BattalionBook::Count);
 return FString(TEXT("D-PAD DOWN / L     Field dossier      /      "))+Info;
}
