#include "Stronghold.h"
#include "Campaign.h"
#include "Field.h"
#include "RelicRules.h"
#include "WardenCrest.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace CarillonRack { UTexture2D* Image(int Id); }

namespace DriftboundDesk
{
 const TCHAR* Trigger(int What)
 {
  switch(What){
   case Driftbound::Close:return TEXT("Hit within 10 m");
   case Driftbound::Distance:return TEXT("Hit from 13 m+");
   case Driftbound::Precision:return TEXT("Land a critical hit");
   default:return TEXT("Cast any spell");
  }
 }
 const TCHAR* Tip(int What)
 {
  switch(What){
   case Driftbound::Close:return TEXT("Close in and hit the warden from 10 m or less.");
   case Driftbound::Distance:return TEXT("Step back and hit the warden from at least 13 m.");
   case Driftbound::Precision:return TEXT("Hit a weak point or score a weapon critical.");
   default:return TEXT("Cast either equipped spell while the warden is alive.");
  }
 }
}

FString FStronghold::Title(const AField& F)const
{
 if(F.IsleRun.Active())return TEXT("BRASS ISLES");
 if(F.Redoubt.Active())return F.Redoubt.Title();
 if(F.Passage.Active())return F.Passage.Name(F.Passage.Area);
 if(F.Opera.Active())return TEXT("Flooded Theatre");
 if(F.Estuary.Active())return TEXT("Hanging Estuary");
 if(F.Lantern.Active())return TEXT("The Last Signal");
 if(F.Dungeon.Active())return F.Dungeon.Title();
 if(F.Summit.Active())return F.Summit.Title();
 const int N=F.P?F.P->Wave:1;
 return FString::Printf(TEXT("CH %d  /  KEEP %d/3"),Driftbound::Trip(N),Driftbound::Leg(N)+1);
}

FString FStronghold::Aim(const AField& F)const
{
 if(F.IsleRun.Active())return F.IsleRun.Aim(F);
 if(F.Redoubt.Active())return F.Redoubt.Direction(F);
 if(F.Passage.Active())return F.Passage.Direction(F);
 if(F.Opera.Active())return F.Opera.Direction(F);
 if(F.Estuary.Active())return F.Estuary.Direction(F);
 if(F.Lantern.Active())return F.Lantern.Direction(F);
 if(F.Dungeon.Active())return F.Dungeon.Aim(F);
 if(F.Summit.Active())return F.Summit.Aim(F);
 if(!F.P||!Driftbound::Signed(*F.P))return TEXT("Choose your warden and a permanent prize.");
 const UFluxSave& P=*F.P;
 const int Id=P.TrekGun;
 if(!F.Chart){
  const int Study=ReserveStudy::Read(P);
  if(Study>=0)return FString::Printf(TEXT("Reserve   /   %s   +180 XP and 200 per seal"),P.Gun(Study).Name);
 }
 const bool Replace=P.TrekLane==Driftbound::Collection&&P.Owned.Contains(Id);
 if(Replace){
  // A normal drop may arrive first. Project the same selector as TrekPay,
  // without polling hundreds of owned guns on every chart frame.
  if(PreviewLevel!=P.Level||PreviewOwned!=P.Owned.Num()){
   PreviewLevel=P.Level;PreviewOwned=P.Owned.Num();PreviewFind=Driftbound::Scout(P);
  }
  return PreviewFind>=0?FString::Printf(TEXT("If cleared now   /   %s"),P.Gun(PreviewFind).Name):
    FString::Printf(TEXT("%s   /   +100 XP per spell"),P.Gun(Id).Name);
 }
 if(F.Chart)return FString::Printf(TEXT("%s   /   %s"),P.TrekLane==Driftbound::Collection?TEXT("Discovery"):TEXT("Mastery"),P.Gun(Id).Name);
 return FString::Printf(TEXT("%s   /   %s"),FluxRun::Name(Boss(P.TrekLane)),P.Gun(Id).Name);
}

FString FStronghold::Brief(const AField& F)const
{
 if(F.Redoubt.Active())return F.Redoubt.Task();
 if(F.Passage.Active())return F.Passage.Task(F);
 if(F.Opera.Active())return F.Opera.Task(F);
 if(F.Estuary.Active())return F.Estuary.Task();
 if(F.Lantern.Active())return F.Lantern.Task();
 if(F.Dungeon.Active())return F.Dungeon.Brief(F);
 if(F.Summit.Active())return F.Summit.Brief(F);
 if(!F.Chart&&(F.Clear||F.OutputCab.Applied.Compact)){
  if(const auto Signal=Arch.Hint(F);!Signal.IsEmpty())return Signal;
 }
 if(F.Clear)return F.HasBoss?TEXT("Keep secured"):TEXT("District clear");
 if(F.Dead)return TEXT("Retry this sector");
 const int Task=Objective(*F.P);
 if(F.HasBoss){
  if(!F.Bots.ContainsByPredicate([](const FHostile& B){return B.Boss()&&B.HP>0;}))return TEXT("Warden down");
  if(F.Age<Progress.OpenUntil)return FString::Printf(TEXT("Open  +10%%   %.1fs"),Progress.OpenUntil-F.Age);
  return FString(TEXT("Break   /   "))+DriftboundDesk::Trigger(Task);
 }
 if(Progress.Score>=Driftbound::Need(Task)){
  if(F.Chart&&Arch.Run.Count()>0)return FString::Printf(TEXT("Seal + %d springs on clear"),Arch.Run.Bank());
  return TEXT("Clear to bank seal");
 }
 return FString::Printf(TEXT("%s  %d/%d"),DriftboundDesk::Trigger(Task),Progress.Score,Driftbound::Need(Task));
}

FString FStronghold::EncorePrompt(const AField& F)const
{
 using WardenEncore::EStage;
 const auto Stage=Encore.Read(F.Age);
 if(Stage==EStage::Inactive||F.Clear||F.Dead||F.HP<=0||!RegularWarden(F))return {};
 const bool JustSpent=Encore.SpentOnce&&Encore.Due-F.Age>WardenEncore::FWindow::Rest-1.2f;
 if(!F.Chart&&Stage==EStage::Waiting&&!JustSpent)return {};
 if(!F.Bots.ContainsByPredicate([&](const FHostile& B){return B.Type==F.BossType&&B.Boss()&&B.HP>0;}))return {};
 const bool Open=F.Age<Progress.OpenUntil;
 if(F.Chart){
  if(Stage==EStage::Charged)return Open?TEXT("Bonus ready. Hit the open warden."):TEXT("Bonus held. Open the guard, then hit.");
  if(Stage==EStage::Waiting)return TEXT("After 7s, Nova or cast. Hit an open guard.");
  if(!Open&&Objective(*F.P)==Driftbound::Arcana)return TEXT("Cast to open. Nova or cast again for bonus.");
  return TEXT("Nova (RB / F) or cast. Hit an open guard.");
 }
 if(JustSpent)return TEXT("Bonus hit landed");
 if(Stage==EStage::Charged)return Open?TEXT("Bonus  /  Hit now"):TEXT("Bonus  /  Open guard");
 if(F.SpellAim)return TEXT("Bonus  /  Cast LB or RB");
 return F.Pulse<=0?TEXT("Bonus  /  RB, F or cast"):TEXT("Bonus  /  Cast or wait");
}

FString FStronghold::Hint(const AField& F)const
{
 if(F.IsleRun.Active()&&F.Chart)return FString::Printf(TEXT("Island %d/2    /    %s"),Plan.Room,*F.IsleRun.Boss());
 if(F.Redoubt.Active())return F.Redoubt.Brief(F);
 if(F.Passage.Active())return F.Passage.Brief(F);
 if(F.Opera.Active())return FString::Printf(TEXT("%d points   /   %d finds"),Playbill::Points(F.Opera.Pass.Stage,F.Opera.Pass.Hard,F.P->OperaFound,F.P->OperaFast),Playbill::Number(F.P->OperaFound));
 if(F.Estuary.Active())return FString::Printf(TEXT("Circuit %d    /    %d of 3 paid"),F.P->EstuaryCycle,EstuaryBook::Total(F.P->EstuaryPaid));
 if(F.Lantern.Active())return FString::Printf(TEXT("Last Signal   /   %d of 4"),F.Lantern.Ticket.Stage+1);
 if(F.Dungeon.Active())return F.Dungeon.Hint(F);
 if(F.Summit.Active()||F.Summit.Feedback(F))return F.Summit.Hint(F);
 if(const FString Prompt=EncorePrompt(F);!Prompt.IsEmpty())return Prompt;
 if(Crown.Active()){const auto Call=Crown.Hint(F);if(!Call.IsEmpty())return Call;}
 if(!F.Clear&&!F.Chart&&!F.OutputCab.Applied.Compact){
  if(const auto Signal=Arch.Hint(F);!Signal.IsEmpty())return Signal;
 }
 const int Marks=Driftbound::Count(F.P->TrekSeals);
 if(F.HasBoss)return FString::Printf(TEXT("Guard -15%%   /   Open %ds"),Driftbound::Seconds(Marks));
 if(F.Chart){
  const int Study=ReserveStudy::Read(*F.P);
  if(Study>=0)return FString::Printf(TEXT("Seals %d/3   /   Reserve   %s   +%d XP"),Marks,F.P->Gun(Study).Name,ReserveStudy::XP(Marks));
 }
 return FString::Printf(TEXT("District %d/3   /   Seals %d/3"),Plan.Room+1,Marks);
}

void FStronghold::Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const
{
 if(Routes.Open){Routes.Draw(Hud,F,C);return;}
 const auto& P=*F.P;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),X0=(C.SizeX-1280*U)*.5f,Y0=(C.SizeY-720*U)*.5f;
 const FLinearColor Ink(.004f,.009f,.019f),Base(.013f,.025f,.043f),Line(.054f,.11f,.15f),
  Selected(.017f,.052f,.073f),Pale(.91f,.97f,1),Grey(.53f,.68f,.78f),Gold(1,.65f,.24f),Mint(.14f,.96f,.81f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){Hud.DrawRect(Color,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false){
  FluxText(&C,S,X0+X*U,Y0+Y*U,Size*U,Color,Center);
 };
 Hud.DrawRect(FLinearColor(.002f,.005f,.012f,.94f),0,0,float(C.SizeX),float(C.SizeY));
 Label(TEXT("PVE EXPEDITION     /     DRIFTBOUND"),66,17,16,Mint);
 Label(TEXT("Choose your contract"),64,41,39,Pale);
 F.IsleRun.DrawOffer(Hud,F,C);
 const int Extra=Driftbound::Extra(Driftbound::End(Room));
 if(Room>=Driftbound::ForecastStart&&!Plan.Room&&!F.Vigil.SelectedTier()&&F.Anomaly&&
    Driftbound::FreshAssignments(P)){
  // Both ordinary routes visit the same districts. Keep the Warden
  // health line visible and stop forecasting when scoring is selected.
  for(int I=0;I<3;++I){
   const int Effect=Driftbound::Anomaly(uint32(P.CampaignSeed),Room+I);
   const float X=511+131.f*I;
   Box(X,20,126,28,Selected);
   Box(X,46,126,2,I?Line:Mint);
   Label(FString::Printf(TEXT("%d  %s"),I+1,FluxRun::Event(Effect)),X+63,26,14.f,I?Pale:Mint,true);
  }
 }else Label(Room==1?TEXT("3 districts + warden unlock sector 5."):TEXT("Three districts, then the warden."),526,28,18,Grey);
 Label(Extra?FString::Printf(TEXT("Locked to clear    /    +%d%% Warden HP"),Extra):FString(TEXT("Route locks until victory. Seals are optional.")),526,56,16,Grey);
 Label(Title(F),1053,34,23,Pale,true);
 for(int I=0;I<Driftbound::Gates;I++)Box(922.f+float(I)*91.f,72,84,6,I<=Driftbound::Leg(Room)?Mint:Line);

 if(SummitRules::Junction(P)){
  bool Parked=false;
  for(int Z=0;Z<3;++Z)Parked|=FDungeonTrail::Checkpoint(P,Z)!=nullptr;
  // Leave one lane for each desk even at the longest parcel count.
  const FString Hints[]={TEXT("Menu / M    Route atlas"),Parked?TEXT("View / V    Resume"):TEXT("View / V    Dungeons"),
   F.Vigil.Preview(),F.Zenith.Hint(P),SummitRules::Unlocked(P.Wave,0)?TEXT("X / R    Summit"):TEXT("X / R    Preview Summit")};
  for(int I=0;I<5;I++){
   const float X=65+232.f*I;
   Box(X,99,222,46,!I?Mint:Selected);Box(X,99,3,46,I<3?Mint:Gold);
   if(!I){
    const bool Marked=Confluence::Preview(P).Marked>=0;
    Label(Marked?TEXT("Menu / M   Atlas   1/2"):TEXT("Menu / M    Atlas"),X+111,103,17,Ink,true);
    Label(TEXT("then LT / L   Departures"),X+111,124,16,Ink,true);
    continue;
   }
   const float Size=FMath::Min(17.f,210.f/(.53f*FMath::Max(1,Hints[I].Len())));
   Label(Hints[I],X+111,122-Size*.5f,Size,!I?Ink:I<3?Mint:Gold,true);
  }
 }
 const bool Options=Find<0&&Reserve.Count>0&&!Reserve.Changed(P,Find);
 const int Study=Options&&Lane==Driftbound::Collection?Reserve.Pick():-1;
 const FLinearColor Lilac(.84f,.66f,1.f);
 for(int Side=1;Side<=2;Side++){
  const bool IsFind=Side==Driftbound::Collection,Focus=Lane==Side;
  const auto Color=IsFind?Mint:Gold;
  const float X=IsFind?65.f:653.f;
  const int Warden=Boss(Side),Core=FluxRelic::Core(Warden),Id=Target(P,Side);
  Box(X,162,562,337,Focus?Color:Line);
  Box(X+2,164,558,333,Focus?Selected:Base);
  Box(X+2,164,558,4,Focus?Color:Line);
  Label(IsFind?(Study>=0?TEXT("01    /    DISCOVERY   +   RESERVE"):TEXT("01    /    DISCOVERY")):TEXT("02    /    MASTERY"),X+25,184,20,Color);
  if(Focus){
   Box(X+405,178,132,32,Color);
   Label(TEXT("SELECTED"),X+471,184,17,Ink,true);
  }
  Label(FluxRun::Name(Warden),X+23,225,32,Pale);
  const int Carved=WardenCrest::Read(P,Core);
  if(F.Vigil.SelectedTier()>0){
   const bool Event=Room>=21&&Driftbound::End(Room)%12==0;
   Label(Event?TEXT("Scored   /   No crests, medals or Prizewind"):TEXT("Scored   /   No crests or pet medals"),X+25,270,16,Gold);
  }
  else if(SummitRules::Junction(P))
   Label(FString::Printf(TEXT("Open its guard    /    Crest %d of 6"),WardenCrest::Count(Carved)),X+25,270,17,Grey);
  else Label(TEXT("Open its guard"),X+25,270,17,Grey);
  Label(DriftboundDesk::Trigger(Plan.Rule(Side)),X+24,294,23,Color);
  if(!F.Vigil.SelectedTier()&&!Plan.Room&&Room>=Driftbound::ForecastStart){
   const FString Court=Crownfall::Preview(P,Side);
   if(!Court.IsEmpty())Label(Court,X+25,322,14.f,Lilac);
  }
  if(auto* Icon=CarillonRack::Image(Core))
   Hud.DrawTexture(Icon,X0+(X+390)*U,Y0+210*U,132*U,132*U,0,0,1,1);
  Box(X+25,345,512,2,Line);
  if(IsFind&&Study>=0){
   const auto Q=ReserveStudy::Quote(P,Study);
   Label(FString::Printf(TEXT("RESERVE    %d / %d%s"),Reserve.Slot+1,Reserve.Count,
    P.Roll(Study).Favorite?TEXT("     PINNED"):TEXT("")),X+25,354,17,Lilac);
   for(int I=0;I<Reserve.Count;++I)Box(X+232+32.f*I,361,26,4,Reserve.Slot==I?Lilac:Line);
   Label(FString::Printf(TEXT("%s   MK %d"),P.RarityName(Study),Q.Mk),X+449,354,17,Grey,true);
   Label(P.Gun(Study).Name,X+24,375,25,Pale);
   const FString Action=P.WeaponBehavior(Study);
   Label(Action.IsEmpty()?P.SignatureText(Study,false):Action,X+25,405,17,Grey);
   Label(TEXT("+180 XP on victory   /   +200 per seal"),X+25,431,19,Lilac);
   const FString Points=Q.High>Q.Current?
    FString::Printf(TEXT("Talent points    %d now    /    %s with reward"),Q.Current,
      *(Q.Low==Q.High?FString::FromInt(Q.High):FString::Printf(TEXT("%d to %d"),Q.Low,Q.High))):
    FString::Printf(TEXT("Next talent at MK %d    /    %d XP to go"),Q.Next,Q.Short);
   Label(Points,X+25,460,18,Pale);
   continue;
  }
  const bool Owned=P.Owned.Contains(Id);
  Label(!Owned?TEXT("HUNT A NEW GUN   /   EPIC OR BETTER"):IsFind?TEXT("STUDY   /   EPIC OR BETTER"):TEXT("TRAIN   /   EPIC OR BETTER"),X+25,363,17,Grey);
  const FString Name=P.Gun(Id).Name;
  Label(Name,X+24,389,Name.Len()>27?22.f:28.f,Pale);
  if(Owned)Label(FString::Printf(TEXT("%s  MK %d"),P.RarityName(Id),P.GunLevel(Id)),X+443,366,16,Color,true);
  if(IsFind&&Options){
   Label(TEXT("100-340 gun XP   /   25-70 Alloy   /   +100 per spell if no find"),X+25,426,17,Pale);
   Box(X+22,454,518,31,Line);
   Label(Focus?FString::Printf(TEXT("LEFT    Reserve    /    Train another gun    (%d %s)"),
    Reserve.Count,Reserve.Count==1?TEXT("pick"):TEXT("picks")):FString(TEXT("Choose Discovery, then LEFT for Reserve")),X+33,459,18,Lilac);
   continue;
  }
  Label(IsFind?TEXT("100 to 340 gun XP     /     25 to 70 Alloy"):TEXT("260 to 500 gun XP     /     25 to 70 Alloy"),X+25,438,19,Color);
  Label(IsFind?(Owned?TEXT("No eligible finds left? +100 XP per active spell."):TEXT("Found early? Another gun or 100 XP per active spell.")):TEXT("Both traits improve up to their caps. All parts stay."),X+25,466,17,Grey);
 }
 const auto Accent=Lane==Driftbound::Collection?Mint:Gold;
 Box(65,509,570,110,Base);Box(65,509,4,110,Accent);
 Label(DriftboundDesk::Tip(Plan.Rule(Lane)),80,514,17,Pale);
 Label(TEXT("Guard  -15%   /   Break for +10% damage for 4s."),80,540,17,Grey);
 Label(Study>=0?TEXT("Discovery per seal    +1s    +80 gun XP    +15 Alloy"):
  TEXT("Each seal adds 1s, 80 gun XP and 15 Alloy."),80,565,17,Grey);
 Label(Study>=0?TEXT("Extra training. Keep your gun and your Discovery reward."):
  TEXT("Wake   /   Cast, then dash within 6s. Trail 5s. Rest 12s."),80,590,16,Study>=0?Lilac:Mint);
 Wake.Draw(Hud,F,C);
 if(Study>=0){
  Label(Reserve.PinCount?TEXT("LB / RB  or  Q / E    Browse Reserve       Y / F    Next pin       LEFT    Study only       RIGHT    Mastery"):
    TEXT("LB / RB  or  Q / E    Browse Reserve       No eligible pins       LEFT    Study only       RIGHT    Mastery"),640,632,18,Grey,true);
  Label(TEXT("A / Enter    Sign with Reserve              RT / H    Caravan hunts              B / Esc    Skip Reserve"),640,664,21,Accent,true);
  return;
 }
 Label(TEXT("Left / Right    Choose        LB / RB  or  Q / E    Owned gun        Up / Down    Skip 10        Y / F    Next pin"),640,632,18,Grey,true);
 if(F.IsleRun.Offer(F)){
  const bool Sign=F.Pointer.Over(60,652,422,46),Back=F.Pointer.Over(920,652,306,46);
  Box(60,652,422,46,Sign?Accent:Selected);
  Label(F.IsleRun.Selected?TEXT("A / Enter    Sign with Brass Isles"):TEXT("A / Enter    Commit to route"),271,664,19,Sign?Ink:Accent,true);
  Label(TEXT("RT / H    Caravan hunts"),700,664,19,Grey,true);
  Box(920,652,306,46,Back?Pale:Base);
  Label(TEXT("B / Esc    Back to title"),1073,664,19,Back?Ink:Pale,true);
 }else Label(TEXT("A / Enter    Commit to route              RT / H    Caravan hunts              B / Esc    Back to title"),640,664,21,Accent,true);
}
