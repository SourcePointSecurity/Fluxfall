#include "PetTeam.h"
#include "Field.h"
#include "HudLayout.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Camera/CameraComponent.h"

namespace WildDuetHints
{
 // When the shield shares the strip, teach one step at a time. A spell
 // primes both systems, so the duet hint must survive the spell link.
 static FString ShortGoal(int Role,bool Ready)
 {
  using K=WildDuet::Encore::K;
  using Q=WildDuet::Encore::Q;
  using W=FluxTalents::EWhen;
  if(!Ready){
   switch(FluxAspects::Rule(Role).First){
    case W::Cast:return TEXT("Cast spell");
    case W::Dash:return TEXT("Evade");
    case W::Heal:return TEXT("Heal");
    case W::Hurt:return TEXT("Take a hit");
    case W::Reload:return TEXT("Finish reload");
    case W::Assist:return TEXT("Wait for assist");
    default:break;
   }
  }
  const auto& L=WildDuet::Encore::Read(Role);
  const FString Verb=L.Contact==K::Gun?TEXT("Shoot"):L.Contact==K::Crit?TEXT("Crit"):
   L.Contact==K::Blade?TEXT("Melee"):TEXT("Hit");
  switch(L.Test){
   case Q::Half:return Verb+TEXT(" <=50% mag");
   case Q::Soak:return Verb+TEXT(" wet foe");
   case Q::Burn:return Verb+TEXT(" burning foe");
   case Q::Charge:return Verb+TEXT(" charged foe");
   case Q::Chill:return Verb+TEXT(" chilled foe");
   case Q::Shield:return Verb+TEXT(" with shield");
   case Q::Early:return Verb+TEXT(" first 2s");
   case Q::Late:return Verb+TEXT(" last 2s");
   case Q::Beat:return Verb+TEXT(" on beat");
   case Q::Aim:return FString(TEXT("Aim + "))+Verb;
   case Q::Far:return Verb+TEXT(" 10 m+");
   case Q::Near:return Verb+TEXT(" <=6 m");
   case Q::Middle:return Verb+TEXT(" 6 to 10 m");
   case Q::Moving:return FString(TEXT("Move + "))+Verb;
   case Q::Still:return FString(TEXT("Stop + "))+Verb;
   case Q::Wounded:return Verb+TEXT(" foe <=50%");
   case Q::Finish:return TEXT("Kill or foe <=40%");
   case Q::Bound:return Verb+TEXT(" bound foe");
   case Q::Patch:return Verb+TEXT(" in grove");
   case Q::Duel:return Verb+TEXT(" rival");
   case Q::Partner:return Verb+TEXT(" pet's foe");
   case Q::Pack:return TEXT("Shoot into trio");
   default:return Verb;
  }
 }
}

void FPetTeam::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
{
 if(!F.P||F.Menu||((F.Practice||F.Proof.Active)&&!F.Proof.PowersActive())||F.Dead||F.Clear||!F.Ready||F.Wait>0)return;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),Y=C.SizeY/U-151;
 const bool District=F.P->JourneyId==FluxJourney::Outlands;
 const bool SharedView=District||F.P->JourneyId==FluxJourney::Lifeline;
 // The shield in Outlands sits inside its own HP panel. Keep the full
 // partner status visible while it absorbs a hit.
 const bool Narrow=F.Shield>0&&!District;
 const FLinearColor Night(.004f,.012f,.023f,.94f),Paper(.92f,.97f,1),Gold(1,.68f,.2f);
 if(!FieldPet::Valid(Id)){
  if(!F.OutputCab.Applied.Compact&&F.Age>5&&F.Age<16&&
     !F.P->PetXP.ContainsByPredicate([](int Score){return Score>0;})){
   const bool Small=Narrow;
   HUD.DrawRect(Night,(Small?176:30)*U,Y*U,(Small?164:310)*U,31*U);
   FluxText(&C,Small?TEXT("Pets   Up/K   RT/P"):TEXT("Up / K    Skills     then RT / P    Pets"),(Small?184:44)*U,(Y+6)*U,(Small?14:16)*U,Gold);
  }
  return;
 }
 const float X=Narrow?176.f:30.f,W=340-X;

 const auto Color=Ink(Id);
 const auto& Card=FieldPet::Card(Id);
 const bool Mark=MarkTime>0&&Marked.IsValid();
 const bool Primed=Link.Live(Id),Linked=AnswerTime>0;
 const bool Bonus=Primed?FieldPet::Suits(Id,Link.School):Linked&&Matched;
 const int Bond=FieldPet::Level(FieldPet::XP(*F.P,Id));
 const bool Charged=Art.Active()||Art.Meter.Ready();
 const auto& Move=FieldPet::Arts::Card(Id);
 const FString Tag=FString(ANSI_TO_TCHAR(Card.Name)).ToUpper();
 // Brief in-world identification also works when the shield occupies the
 // usual text column. Never draw through cover, in a scope or on the reticle.
 if(!F.OutputCab.Applied.Compact&&F.Aim<.1f&&F.Eye&&
    !Charged&&((!SharedView&&LabelTime<(F.P->Wave<=3?6.f:3.4f))||Primed||Linked)&&F.Shock<=0&&Playing(F)){
  const FVector Mouth=F.PetEscort.Source(F);
  const FVector To=Mouth-F.Eye->GetComponentLocation();
  if(!Mouth.IsNearlyZero()&&(To|F.Eye->GetForwardVector())>155.){
   const FVector Q=HUD.Project(Mouth+FVector::UpVector*49.);
   const float PX=float(Q.X)/U,PY=float(Q.Y)/U-17;
   const float Wc=C.SizeX/U,Hc=C.SizeY/U;
   const bool Outside=FMath::Abs(PX-.5f*Wc)>115;
   if(Q.Z>0&&PX>108&&PX<Wc-108&&PY>147&&PY<Hc-246&&Outside){
    const FString Note=Linked?FString(ANSI_TO_TCHAR(FieldPet::Reply(Id))).ToUpper()+(Bonus?TEXT(" +"):TEXT("")):
       Primed?Bonus?TEXT("SPELL BONUS"):TEXT("SPELL LINK"):Tag+TEXT("   /   ")+FString(ANSI_TO_TCHAR(FieldPet::Role(Id))).ToUpper();
    const float Width=FMath::Clamp(Note.Len()*8.3f+20,108.f,202.f);
    // Flying pets can put the caption behind the relay objective. Nudge
    // a shallow overlap, and hide deeply covered labels until they clear.
    auto Rail=CampaignHud::Measure(F);
    const bool Event=CampaignHud::EventCard(F);
    if(Event)Rail.LeftFloor=278;
    if(F.LineOps.Present||F.LineOps.Rewards>0){
     const int Top=CampaignHud::RelayTop(false,F.Anomaly!=0,Event);
     Rail.LeftFloor=FMath::Max(Rail.LeftFloor,Top+(F.LineOps.Present&&F.LineOps.Claim<=0?36:60));
    }
    const float Fit=CampaignHud::Tag(Rail,Wc,Hc,PX,PY,Width*.5f,33.f,F.HasBoss||F.ToastTime>0,false,28.f);
    if(Fit>=0){
     HUD.DrawRect(Night,(PX-Width*.5f)*U,Fit*U,Width*U,24*U);
     HUD.DrawRect(Color,(PX-Width*.5f)*U,(Fit+23)*U,Width*U,2*U);
     FluxText(&C,Note,PX*U,(Fit+4)*U,14*U,Linked?Gold:Color,true);
     for(int Side:{-1,1})HUD.DrawLine((PX+Side*5)*U,(Fit+28)*U,PX*U,(Fit+32)*U,Color,1.5f*U);
    }
   }
  }
 }
 // Two short tracks fit between the art ticks and the right edge of the
 // partner strip even when the shield is up. Words duplicate the color cues.
 int Urgent=-1,Second=-1,Recent=-1,Armed=-1;
 for(int I=0;I<FieldPet::Trees;++I){
  if(!Training.Knows(I))continue;
  const auto& Tr=Training.Tracks[I];
  if(Tr.Left>0){
   if(Urgent<0||Tr.Left<Training.Tracks[Urgent].Left){Second=Urgent;Urgent=I;}
   else Second=I;
  }
  if(Tr.Notice>0)Recent=I;
  if(Tr.Loaded)Armed=I;
 }
 auto Next=[&](int Tree){
  const auto& Tech=PetTraining::Rule(Id,Tree);
  return FString::Printf(TEXT("%s %d"),ANSI_TO_TCHAR(PetTraining::Prompt(Tech.End)),FMath::CeilToInt(Training.Tracks[Tree].Left));
 };
 const bool Teaching=Urgent>=0||Recent>=0||Armed>=0;
 FString State;
 const bool Duet=F.Duets.Cue()&&!Art.Winding()&&!Art.Paid&&Toast<=0&&!Primed&&!Linked;
 if(Art.Aiming())State=TEXT("SHOOT");
 else if(Urgent>=0)State=Next(Urgent);
 else if(Duet)State=F.Duets.Label();
 else if(Recent>=0)State=FString::Printf(TEXT("%s +"),ANSI_TO_TCHAR(PetTraining::Rule(Id,Recent).Cue));
 else if(Armed>=0)State=TEXT("LOADED");
 else if(Art.Winding())State=TEXT("CHARGE");
 else if(Art.Paid)State=FString(ANSI_TO_TCHAR(Move.Name)).ToUpper();
 else if(Toast>0)State=FString::Printf(TEXT("BOND %d  +1"),LastLevel);
 else if(Primed)State=FString::Printf(TEXT("%s %.1f"),Bonus?TEXT("BONUS"):TEXT("LINK"),Link.Left);
 else if(Linked&&(Narrow||Bonus))State=Bonus?TEXT("BONUS"):TEXT("LINKED");
 else if(Charge>0)State=TEXT("READY");
 else if(Follow>0)State=TEXT("ECHO");
 else if(Mark)State=FString::Printf(TEXT("+%.0f%%  %.1fs"),MarkScale*100,MarkTime);
 else if(Cooldown<=.15f)State=TEXT("WATCH");
 else State=FString::Printf(TEXT("%.1fs"),Cooldown);
 HUD.DrawRect(Night,X*U,Y*U,W*U,31*U);
 const float Bar=Period>.01f?1.f-FMath::Clamp(Cooldown/Period,0.f,1.f):1.f;
 HUD.DrawRect(Color,X*U,(Y+28)*U,W*Bar*U,3*U);
 if(!Link.Ready())HUD.DrawRect(Gold,X*U,Y*U,W*(1.f-Link.Rest/FieldPet::FSpellLink::Recovery)*U,2*U);
 if(F.Duets.Clock.Rest>0||F.Duets.Clock.Primed()){
  const auto& Time=F.Duets.Clock;
  const float Left=Time.Primed()?float(Time.Left/WildDuet::Window):float(1.-Time.Rest/WildDuet::Recovery);
  HUD.DrawRect(Time.Primed()?Paper:FLinearColor(.50f,.56f,1.f),(X+W-83)*U,(Y+3)*U,78*Left*U,2*U);
 }
 const bool Detail=!Narrow&&!F.OutputCab.Applied.Compact;
 if(Training.Mask){
  const FLinearColor Rail(.10f,.15f,.20f),Mint(.18f,.96f,.82f),Spent(.49f,.59f,.69f);
  const float Span=Narrow?40.f:54.f;
  float Start=X+W-6.f;
  for(int I=FieldPet::Trees-1;I>=0;--I){
   if(!Training.Knows(I))continue;
   const auto& Tr=Training.Tracks[I];
   Start-=Span;
   const float Fraction=Tr.Left>0?Tr.Left/PetTraining::Window:Tr.Loaded?1.f:1.f-Tr.Rest/PetTraining::Recovery;
   HUD.DrawRect(Rail,Start*U,(Y+23)*U,Span*U,3*U);
   HUD.DrawRect(Tr.Left>0?Gold:Tr.Loaded?Paper:Tr.Ready()?Mint:Spent,Start*U,(Y+23)*U,Span*Fraction*U,3*U);
   if(Tr.Left>0||Tr.Loaded)HUD.DrawRect(Paper,(Start+Span*Fraction-1)*U,(Y+22)*U,2*U,5*U);
   Start-=5;
  }
 }
 const FString Name=Detail?FString::Printf(TEXT("%s  %d"),*Tag,Bond):Tag;
 if(Bond>=FieldPet::Arts::Unlock){
  const FLinearColor Empty(.085f,.13f,.16f,.95f);
  const FLinearColor Fill=Art.Meter.Ready()?Gold:Color;
  for(int I=0;I<FieldPet::Arts::Capacity;++I){
   const bool JustFilled=Art.ChargeCue>0&&I+1==Art.Meter.Points&&F.OutputCab.Applied.Flash>25&&F.Tune[6]>=.5f;
   const float D=JustFilled?float(1.5*FMath::Sin(PI*Art.ChargeCue/.52)):0;
   HUD.DrawRect(I<Art.Meter.Points?Fill:Art.Paid?Gold:Empty,
    (X+(Detail?29:8)+I*15)*U,(Y+23-D)*U,12*U,(2.6f+D)*U);
  }
 }
 const auto& Duo=F.Duets;
 const int Role=Duo.Clock.Plan.Role;
 if(Duo.Cue()&&Duo.Clock.Plan.Col==WildDuet::Signature&&FluxClasses::Extended(Role)&&
    !Art.Active()&&Urgent<0&&Toast<=0&&(Duo.Clock.Primed()||Duo.ExtraPaid)){
  // Reuse the existing text row. All cooldown, technique and bond bars
  // remain visible, including in compact mode. Never overdraw the shield.
  const bool Waiting=Duo.Clock.Primed();
  const bool Ready=!WildDuet::Encore::Setup(Role)||WildDuet::Encore::Prepared(Role,F.Calling.Sequence);
  const auto& Line=WildDuet::Encore::Read(Role);
  const FString Lead=Waiting?FString::Printf(TEXT("%s%.1fs"),Narrow?TEXT(""):TEXT("DUET  "),Duo.Clock.Left):
   FString(Narrow?TEXT("+"):TEXT("IN SYNC"));
  const float Space=Narrow?(Waiting?41.f:20.f):94.f;
  FString Goal;
  if(Waiting){
   Goal=ANSI_TO_TCHAR(Line.Hint);
   const int Split=Goal.Find(TEXT(" > "));
   if(Ready&&Split>=0)Goal=Goal.RightChop(Split+3);
   if(Narrow||FluxTextWidth(Goal,14.f)>W-Space-6)Goal=WildDuetHints::ShortGoal(Role,Ready);
   if(Ready&&Line.Test==WildDuet::Encore::Q::Beat){
    const float T=F.Calling.Elapsed;
    if(FMath::Abs(T-FMath::RoundToInt(T/.75f)*.75f)<=.155f)
     Goal=Line.Contact==WildDuet::Encore::K::Gun?TEXT("Shoot now"):TEXT("Hit now");
   }
  }else Goal=ANSI_TO_TCHAR(WildDuet::Encore::Share(Role).Label);
  const float Size=FMath::Min(15.f,15.f*(W-Space-6)/FMath::Max(1.f,FluxTextWidth(Goal,15.f)));
  FluxText(&C,Lead,(X+6)*U,(Y+6)*U,(Narrow?14:15)*U,Waiting?Color:Gold);
  FluxText(&C,Goal,(X+Space)*U,(Y+6)*U,Size*U,Waiting&&!Ready?Gold:Paper);
  return;
 }
 if(Detail){
  if(auto* Pic=FPetDesk::Picture(Id))HUD.DrawTexture(Pic,(X+2)*U,(Y+2)*U,25*U,25*U,0,0,1,1);
 }
 FluxText(&C,Name,(X+(Detail?29:8))*U,(Y+6)*U,(Narrow?14:15)*U,Color);
 if(Detail){
  const bool Learn=Bond<4&&F.P->Wave<=3;
  FString Center;
  if(Art.Aiming())Center=TEXT("High dive mark");
  else if(Second>=0)Center=Next(Second);
  else if(Urgent>=0&&Recent>=0)Center=FString::Printf(TEXT("%s +"),ANSI_TO_TCHAR(PetTraining::Rule(Id,Recent).Cue));
  else if(Urgent>=0)Center=ANSI_TO_TCHAR(PetTraining::Name(Id,Urgent));
  else if(Duet)Center=F.Duets.Detail();
  else if(Recent>=0)Center=TEXT("TECHNIQUE");
  else if(Armed>=0)Center=TEXT("Next assist");
  else if(Art.Winding())Center=ANSI_TO_TCHAR(Move.Name);
  else if(Art.Paid)Center=TEXT("BOND ART");
  else if(Toast>0)Center=TEXT("Up/K then RT/P");
  else if(Primed||Linked)Center=ANSI_TO_TCHAR(FieldPet::Reply(Id));
  else if(Focus>0&&Pair>=0)Center=Result;
  else if(TrailLive())Center=TEXT("Fire trail");
  else if(Art.Meter.Full())Center=Art.Meter.Ready()?FString(ANSI_TO_TCHAR(Move.Name)):
    FString::Printf(TEXT("Art in %.1fs"),Art.Meter.Recovery);
  else if(Learn&&TravelTime>4.f&&TravelTime<10.f)Center=TEXT("Cast to link");
  else if(Learn&&TravelTime>=10.f&&TravelTime<16.f)Center=TEXT("Up/K then RT/P");
  else Center=ANSI_TO_TCHAR(Card.Signature);
  FluxText(&C,Center,(X+163)*U,(Y+7)*U,(Center.Len()>13?13:14)*U,Teaching||Primed||Linked||Charged?Gold:Paper,true);
 }
 FluxText(&C,State,(340-(Narrow?47:44))*U,(Y+6)*U,(Narrow||State.Len()>9||Art.Active()?14.f:16.f)*U,Teaching||Toast>0||Primed||Linked||Art.Active()?Gold:Mark?Color:Paper,true);
}
