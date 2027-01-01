#include "Loadout.h"
#include "Field.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace PairingArt
{
 // The first line names a practical use for the operator's power. The
 // second proposes a follow-up. The exact set triggers are listed below.
 struct FTip{const TCHAR* Start;const TCHAR* Follow;};
 static constexpr FTip Tactics[][2]={
  {{TEXT("Use Quickdraw to empty half a mag."),TEXT("Reload for fire, then dash to refill.")},
   {TEXT("Start Quickdraw with a clear sightline."),TEXT("Chain crits, then dash to keep firing.")}},
  {{TEXT("Cast Sanctuary when the pack closes."),TEXT("Dash after a hit to recover and shield.")},
   {TEXT("Recover in Sanctuary between bursts."),TEXT("Dash after a hit, then link your spells.")}},
  {{TEXT("Pull a group into Singularity."),TEXT("Hold aim and land a burning shot.")},
   {TEXT("Strike with Singularity first."),TEXT("Alternate spells while it recharges.")}},
  {{TEXT("Use Firestorm on the front rank."),TEXT("Reload, then burn the ground behind it.")},
   {TEXT("Use Firestorm to keep pressure up."),TEXT("Chain spells around a deep reload.")}},
  {{TEXT("Mark a flank with Phase step."),TEXT("Dash and shoot to earn a second dash.")},
   {TEXT("Mark the boss with Phase step."),TEXT("After a hit, dash and shoot to recover.")}},
  {{TEXT("Send Sun swarm after stragglers."),TEXT("Stagger the front line, dash and shoot.")},
   {TEXT("Send out Sun swarm before aiming."),TEXT("Chain crits to clear incoming bolts.")}},
  {{TEXT("Set Aegis net in the firing lane."),TEXT("Aim past it to stagger the pack.")},
   {TEXT("Catch a volley with Aegis net."),TEXT("Chain crits and dash if a hit gets in.")}},
  {{TEXT("Gather enemies with Tidal well."),TEXT("Link spells and stagger a survivor.")},
   {TEXT("Fight from your Tidal well."),TEXT("Pair spells, then chain critical hits.")}},
  {{TEXT("Use Updraft to land behind the pack."),TEXT("Reload low, dash and fire on landing.")},
   {TEXT("Take a better angle with Updraft."),TEXT("Dash and shoot to earn an escape.")}},
  {{TEXT("Deploy Field Kite near cover."),TEXT("Aim to stagger, dash after taking hits.")},
   {TEXT("Use Field Kite as your firing point."),TEXT("Alternate spells, then dash to recover.")}},
  {{TEXT("Mark grouped foes with Star Loom."),TEXT("Chain spells and reload for a burn.")},
   {TEXT("Mark the boss with Star Loom."),TEXT("Vary spells, then dash and shoot.")}},
  {{TEXT("Use Ward Bell to catch a volley."),TEXT("Hold aim and chain crits to stagger.")},
   {TEXT("Time Ward Bell for a heavy volley."),TEXT("Chain crits and dash after a hit.")}},
  {{TEXT("Record shots, then use Backtrace."),TEXT("Dash to refill and chain critical hits.")},
   {TEXT("Replay your volley with Backtrace."),TEXT("Reload low and aim for a pair of crits.")}},
  {{TEXT("Throw Lodestone through a cluster."),TEXT("Reload for fire, dash to regain health.")},
   {TEXT("Open with a Lodestone strike."),TEXT("Dash after a hit to shield and recover.")}},
  {{TEXT("Meet the rush with Sunsteel."),TEXT("Stagger a survivor, dash after a hit.")},
   {TEXT("Use Sunsteel ahead of a close attack."),TEXT("Reload low, then dash and fire.")}},
  {{TEXT("Lay Waystones across a choke point."),TEXT("Cross, dash and shoot between spells.")},
   {TEXT("Place Waystones along your firing lane."),TEXT("Chain spells, then reload for a burn.")}},
  {{TEXT("Send Slipcut through a group."),TEXT("Dash after a hit, then shoot to refill.")},
   {TEXT("Line up Slipcut with the boss."),TEXT("Chain critical hits and alternate spells.")}},
  {{TEXT("Use Tremor on the advancing pack."),TEXT("Reload for a burn, dash after a hit.")},
   {TEXT("Break armor with Tremor."),TEXT("Reload low and ignite the boss's feet.")}},
  {{TEXT("Send Foxfire across the enemy line."),TEXT("Aim to stagger, dash and shoot.")},
   {TEXT("Use Foxfire to cover a new angle."),TEXT("Chain critical hits and dash to refill.")}},
  {{TEXT("Play Peal as the pack approaches."),TEXT("Chain crits and vary your spells.")},
   {TEXT("Keep time with Peal between shots."),TEXT("Pair spells, then dash after a hit.")}},
  {{TEXT("Open Sunprint on a tight group."),TEXT("Hold aim. Split bright rays with spells.")},
   {TEXT("Cast a spell, then hit a weak point."),TEXT("Alternate spells to power more rays.")}},
  {{TEXT("Face a pack and circle into range."),TEXT("Shoot after a dash. Reload low to burn.")},
   {TEXT("Keep the turbine fed by strafing."),TEXT("Dash after damage, then hit to refill.")}},
  {{TEXT("Sweep a lane with Crosswind."),TEXT("Dash, aim, stagger and refill.")},
   {TEXT("Open Crosswind on a weak spot."),TEXT("Double crit, then dash and shoot.")}},
  {{TEXT("Hit a pack with Pile driver."),TEXT("Reload low. Dash if hit to heal.")},
   {TEXT("Land Pile driver at close range."),TEXT("Double crit, then reload for fire.")}},
  {{TEXT("Use Blue mercy to hold a doorway."),TEXT("Dash after a hit to heal and shield.")},
   {TEXT("Save Blue mercy for the heavy hit."),TEXT("Mix spells. Dodge after taking damage.")}},
  {{TEXT("Spread Hexcast across the room."),TEXT("Aim to stagger between spells.")},
   {TEXT("Keep Hexcast on a single target."),TEXT("Dash and shoot. Vary spells for mana.")}},
  {{TEXT("Brinehook a runner into the pack."),TEXT("Dash after a hit. Reload for fire.")},
   {TEXT("Reel in guards with Brinehook."),TEXT("Aim for a stagger, dash and fire.")}},
  {{TEXT("Open Gale crown in the crowd."),TEXT("Dash, shoot and dash again.")},
   {TEXT("Use Gale crown to find an angle."),TEXT("Hold aim, then land two crits.")}},
  {{TEXT("Slip past the front with Blackout."),TEXT("Dash and shoot, then reload low.")},
   {TEXT("Save Blackout for the counterattack."),TEXT("Chain crits. Dash to recover on hit.")}},
  {{TEXT("Drive Rivet gun into a choke."),TEXT("Aim and chain crits for recovery.")},
   {TEXT("Pin a weak point with Rivet gun."),TEXT("Reload low and hit two crits.")}},
  {{TEXT("Lead the rush with Stillwater."),TEXT("Mix spells. Dash after a hit.")},
   {TEXT("Freeze the guards with Stillwater."),TEXT("Reload low, dash to recover on hit.")}},
  {{TEXT("Fire Crash rail into a tight line."),TEXT("Reload half a mag to spread fire.")},
   {TEXT("Keep space with Crash rail."),TEXT("Dash after a hit and fire to refill.")}},
  {{TEXT("Chill a group with Frostwire."),TEXT("Mix spells to restore mana and time.")},
   {TEXT("Lay Frostwire through a guard line."),TEXT("Vary spells and chain critical hits.")}},
  {{TEXT("Send Moon twins into the flank."),TEXT("Dash and shoot. Chain critical hits.")},
   {TEXT("Set Moon twins on a tough guard."),TEXT("Aim to stagger. Reload low to burn.")}},
  {{TEXT("Raise Glasshouse under pressure."),TEXT("Aim to stagger. Dash after a hit.")},
   {TEXT("Hold Glasshouse through a volley."),TEXT("Vary spells. Dash if you take damage.")}},
  {{TEXT("Direct Needler past the leader."),TEXT("Aim and chain crits for recovery.")},
   {TEXT("Launch Needler from cover."),TEXT("Dash and shoot, then aim to stagger.")}},
  {{TEXT("Mark the leader with Dead reckon."),TEXT("Two crits clear nearby projectiles.")},
   {TEXT("Expose a weak spot with Dead reckon."),TEXT("Aim to stagger, then dash and fire.")}},
  {{TEXT("Cast Flashfall on a cluster."),TEXT("Mix spells. Reload low for fire.")},
   {TEXT("Time Flashfall for a clear lane."),TEXT("Dash and hit. Reload low to ignite.")}},
  {{TEXT("Drop Wake mines on a busy corner."),TEXT("Dash after a hit and fire to refill.")},
   {TEXT("Cover the flanks with Wake mines."),TEXT("Reload low and chain critical hits.")}},
  {{TEXT("Spray Fang mist into the crowd."),TEXT("Alternate spells and reload low.")},
   {TEXT("Place Fang mist on the boss lane."),TEXT("Dash and shoot. Reload for fire.")}},
  {{TEXT("Raise Suncatch to soak a volley."),TEXT("Dash after a hit to heal and shield.")},
   {TEXT("Use Suncatch before a heavy attack."),TEXT("Aim to stagger. Dodge after a hit.")}},
  {{TEXT("Send Pierce sky through a pack."),TEXT("Two crits, then dash and shoot.")},
   {TEXT("Line up Pierce sky with a weak spot."),TEXT("Aim to stagger, then vary spells.")}},
  {{TEXT("Roll Frost wheel through a group."),TEXT("Mix spells. Dash and hit to refill.")},
   {TEXT("Set Frost wheel on an escort."),TEXT("Aim to stagger and land two crits.")}},
  {{TEXT("Cut through the rush with Bore line."),TEXT("Reload low, aim and stagger.")},
   {TEXT("Send Bore line down the center."),TEXT("Reload low. Dash if hit to heal.")}},
  {{TEXT("Gather loose targets with Red tide."),TEXT("Vary spells, then dash and fire.")},
   {TEXT("Pull in the escorts with Red tide."),TEXT("Aim to stagger, dash after damage.")}},
  {{TEXT("Cast Wind relay before the rush."),TEXT("Dash and shoot, then aim to stagger.")},
   {TEXT("Use Wind relay to keep moving."),TEXT("Chain critical hits and vary spells.")}},
  {{TEXT("Start Hot mirror with a full mag."),TEXT("Two crits. Reload low to burn.")},
   {TEXT("Keep Hot mirror on the target."),TEXT("Mix spells and hold aim to stagger.")}},
  {{TEXT("Use Crownflare to steady a push."),TEXT("Chain two crits and vary spells.")},
   {TEXT("Hold Crownflare for a hard volley."),TEXT("Dash after damage and hit to refill.")}},
  {{TEXT("Light the front line with Dawn fan."),TEXT("Reload low and land two crits.")},
   {TEXT("Keep the fan low as it opens."),TEXT("Dash and hit and hold aim to stagger.")}},
  {{TEXT("Stun a close pack with Bell return."),TEXT("Aim for 0.5s and reload low to burn.")},
   {TEXT("Cast past a pack and move across it."),TEXT("Dash after damage and dash and hit to refill.")}},
  {{TEXT("Plant Wellspring beside your cover."),TEXT("Dash after damage and vary spells for mana.")},
   {TEXT("Send spells from a healing well."),TEXT("Land two crits and hold aim to stagger.")}},
  {{TEXT("Hold aim through Scissor rail."),TEXT("Aim for 0.5s and land two crits.")},
   {TEXT("Cross a knot of foes with both rails."),TEXT("Reload low and vary spells for mana.")}},
  {{TEXT("Close Bathysphere over a group."),TEXT("Mix two spells and reload low to burn.")},
   {TEXT("Purge a busy lane at close range."),TEXT("Aim for 0.5s and dash when hurt.")}},
  {{TEXT("Cast Outriders while moving."),TEXT("Dash and hit and hold aim to stagger.")},
   {TEXT("Take the outside path around cover."),TEXT("Land two crits and dash when hurt.")}},
  {{TEXT("Lead the push behind Breakwater."),TEXT("Aim for 0.5s and dash when hurt.")},
   {TEXT("Meet incoming fire head-on."),TEXT("Dash and hit and reload low to burn.")}},
  {{TEXT("Roll Wake drum into a group."),TEXT("Dash and hit and reload low to burn.")},
   {TEXT("Push a crowd back before advancing."),TEXT("Dash after damage and hold aim to stagger.")}},
  {{TEXT("Drop Pin rain on a distant group."),TEXT("Land two crits and reload low to burn.")},
   {TEXT("Sweep burning targets from cover."),TEXT("Aim for 0.5s and vary spells for mana.")}},
  {{TEXT("Circle a close foe with Moon pool."),TEXT("Dash after damage and land two crits.")},
   {TEXT("Carry the orbit through a group."),TEXT("Mix two spells and dash and hit to refill.")}},
  {{TEXT("Advance behind Long convoy."),TEXT("Dash and hit and reload low to burn.")},
   {TEXT("Fire through gaps in the convoy."),TEXT("Aim for 0.5s and land two crits.")}},
  {{TEXT("Bind a narrow lane with Vortex."),TEXT("Mix two spells and hold aim to stagger.")},
   {TEXT("Sight the center of a closing spiral."),TEXT("Land two crits and dash and hit to refill.")}},
 };
 static_assert(UE_ARRAY_COUNT(Tactics)==UE_ARRAY_COUNT(CrewPairings::Deck));
 static constexpr const TCHAR* Grip[]={TEXT("Volley"),TEXT("Sidearm"),TEXT("Scatter"),
  TEXT("Precision"),TEXT("Siege"),TEXT("Channel")};
 static constexpr const TCHAR* PairEffect[]={
  TEXT("Aim 0.5s. Hit a regular foe to stagger."),
  TEXT("Reload half a mag. Hit in 5s to burn."),
  TEXT("Two different spells in 6s return mana."),
  TEXT("Two crits in 4s trim power recovery."),
  TEXT("Dash in 4s after HP loss to heal."),
  TEXT("Dash, hit in 2.5s to refill ammo.")
 };
 static constexpr const TCHAR* FullEffect[]={
  TEXT("Stagger up to 4 foes within 4.5 m."),
  TEXT("Fire spreads in a 4.2 m ring."),
  TEXT("Also trim the first spell's cooldown."),
  TEXT("Also clear up to 3 nearby bolts."),
  TEXT("Gain a shield up to 8% of max HP."),
  TEXT("Also ready your next dash.")
 };
 static_assert(UE_ARRAY_COUNT(PairEffect)==Filigree::Sets&&UE_ARRAY_COUNT(FullEffect)==Filigree::Sets);
}

void FLoadoutMenu::PairDraw(AFluxHUD& Hud,const AField& F,UCanvas& Canvas)const
{
 using CrewPairings::EView;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor BG(.003f,.009f,.019f,.99f),Card(.012f,.029f,.051f),Tile(.02f,.053f,.086f),Line(.08f,.16f,.22f);
 const FLinearColor White(.94f,.99f,1),Muted(.53f,.70f,.81f),Gold(1,.64f,.24f),Mint(.15f,.91f,.78f),Dark(.005f,.016f,.032f);
 const auto Accent=BossPlan?Gold:Mint;
 auto Box=[&](float X,float Y,float W,float Height,FLinearColor Ink){Hud.DrawRect(Ink,X0+X*U,Y0+Y*U,W*U,Height*U);};
 auto Text=[&](const FString& S,float X,float Y,float H,FLinearColor Ink,bool Mid=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,H*U,Ink,Mid);
 };
 auto Fit=[&](const FString& S,float X,float Y,float W,FLinearColor Ink,float Size=19.f){
  const float Pixels=FMath::Clamp(W/(.57f*FMath::Max(S.Len(),1)),14.f,Size);
  Text(S,X,Y+(Size-Pixels)*.5f,Pixels,Ink);
 };
 Hud.DrawRect(BG,0,0,float(Canvas.SizeX),float(Canvas.SizeY));
 if(!F.P||PairOwner.Get()!=F.P.Get()||!CrewPairings::Pilot(PairOffer.Hero)){
  Text(TEXT("No crew fit available.  B / Esc   Back"),640,333,23,White,true);return;
 }
 const auto& P=*F.P;
 const auto& Offer=PairOffer;
 const auto& Kit=Offer.Fit;
 const auto Plan=CrewPairings::Deck[Offer.Hero][int(BossPlan)];
 const auto& Tip=PairingArt::Tactics[Offer.Hero][int(BossPlan)];
 const auto Hue=Crew::Color(Offer.Hero);
 auto Gun=[&](int Id)->FString{return Id>=0&&Id<P.GunCount()?FString(P.Gun(Id).Name):FString(TEXT("None"));};
 const bool Piece=PairPage==EView::Piece,Weapon=PairPage==EView::Gun;
 const FString Locked=FLoadoutRules::Blocked(F);
 const bool Ready=Piece?Offer.CanPin():Weapon?Offer.CanOffer():
  F.LoadoutPreview&&Problem.IsEmpty()&&Locked.IsEmpty()&&Kit.After!=Kit.Worn;
 Text(TEXT("LOADOUTS    /    EXPEDITION    /    CREW FITS"),43,19,16,Accent);
 Fit(FString::Printf(TEXT("%s   /   %s"),Crew::Name(Offer.Hero),Crew::Power(Offer.Hero)),42,42,540,White,35);
 Text(TEXT("Up / Down    Gun guide"),624,28,17,Accent);
 Text(TEXT("Left / Right    Target"),624,56,17,Muted);
 for(int I=0;I<2;++I){
  const bool On=BossPlan==(I==1);
  const float X=839.f+I*202.f;
  Box(X,32,195,50,On?Accent:Tile);
  Text(I?TEXT("Bosses"):TEXT("Packs"),X+97,46,21,On?Dark:White,true);
 }
 Box(42,104,448,310,Card);Box(42,104,448,4,Hue);
 Text(TEXT("IN COMBAT     /     D-pad down or Z   Power"),62,124,16,Hue);
 Fit(Tip.Start,62,154,406,White,20);
 Fit(Tip.Follow,62,181,406,White,20);
 Box(62,219,408,1,Line);
 for(int I=0;I<2;++I){
  const int Set=I?Plan.Other:Plan.Main;
  const bool Full=I&&Plan.Main==Plan.Other;
  const int Need=Full?4:2;
  const bool ActiveFit=Filigree::Tier(Kit.After,Set)>=Need;
  const float Y=235.f+I*86.f;
  Box(62,Y+2,4,18,FInlay::Tint(Set));
  Text(FString::Printf(TEXT("%d  %s"),Need,FInlay::Name(Set)),78,Y,19,White);
  Text(ActiveFit?TEXT("IN FIT"):TEXT("GOAL"),384,Y+1,15,ActiveFit?Mint:Gold);
  Fit(Full?PairingArt::FullEffect[Set]:PairingArt::PairEffect[Set],62,Y+29,406,ActiveFit?White:Muted,18);
 }
 Box(506,104,731,310,Card);
 Text(TEXT("SOCKET"),526,119,16,Muted);
 Text(TEXT("CURRENT"),727,119,16,Muted);
 Text(TEXT("AFTER FIT"),878,119,16,Mint);
 Text(TEXT("GOAL"),1052,119,16,Gold);
 int Imports=1;
 for(int I=0;I<Filigree::Slots;++I){
  const float Y=148+53.f*I;
  const int Before=Filigree::At(Kit.Worn,I),After=Filigree::At(Kit.After,I),Aim=Filigree::At(Kit.Goal,I);
  auto Name=[](int Id){return Filigree::Valid(Id)?FInlay::Name(Filigree::Group(Id)):TEXT("Empty");};
  const bool Own=Filigree::Has(Offer.Bag,Aim);
  if(!(I%2))Box(515,Y,713,51,Tile);
  if(Before!=After)Box(858,Y+9,3,32,Mint);
  Box(524,Y+5,41,41,Dark);
  if(!FInlay::Portrait(Hud,Aim,X0+524*U,Y0+(Y+5)*U,41*U,Own,Imports))
   Box(536,Y+17,17,17,FInlay::Tint(Filigree::Group(Aim)));
  Text(FInlay::SocketName(I),578,Y+13,19,White);
  Text(Name(Before),727,Y+13,19,Muted);
  Text(Name(After),878,Y+13,19,Before==After?White:Mint);
  Text(Name(Aim),1052,Y+13,19,Own?White:Gold);
  Text(Own?TEXT("Owned"):TEXT("Missing"),1156,Y+16,14,Own?Mint:Gold);
 }
 Box(524,366,694,1,Line);
 Fit(FString(TEXT("After fit    /    "))+FInlay::Summary(Kit.After),526,377,684,White);
 auto Panel=[&](float X,bool Chosen){
  Box(X,429,589,118,Chosen?Gold:Line);
  Box(X+2,431,585,114,Chosen?Tile:Card);
 };
 Panel(42,Piece);Panel(648,Weapon);
 Text(FString::Printf(TEXT("ATELIER     /     %d of 4 owned"),Kit.Have),61,441,16,Piece?Gold:Mint);
 Fit(Kit.Missing<0?FString(TEXT("All four goal pieces collected")):
  FString(TEXT("Next    /    "))+FInlay::Item(Kit.Missing),61,466,548,White,23);
 Fit(FString(TEXT("Pin    /    "))+FInlay::Item(Offer.Pin),61,499,548,Muted,16);
 Text(TEXT("Crew > Armor > LT or L   Atelier      X / R   Pin"),61,521,15,Muted);
 Text(FString::Printf(TEXT("DISCOVERY     /     %s    %d of %d"),PairingArt::Grip[Plan.Hand],
  Offer.Guns.Owned,Offer.Guns.Count),666,441,16,Weapon?Gold:Mint);
 FString Next=Offer.Guns.Target>=0?FString(TEXT("Next    /    "))+Gun(Offer.Guns.Target):
  Offer.Guns.NextLevel?FString::Printf(TEXT("Next unlock at level %d"),Offer.Guns.NextLevel):
  FString(TEXT("All regular finds collected"));
 Fit(Next,666,466,548,White,23);
 Fit(Offer.Board?FString(TEXT("Card    /    "))+Gun(Offer.Find):
  FString(TEXT("At an unsigned keep, open Departures > Loadouts.")),666,499,548,Muted,16);
 Text(TEXT("Weapon suggestion only. Any gun can use this fit."),666,521,15,Muted);
 FString Status=Notice;
 if(Status.IsEmpty()){
  if(Piece)Status=FString::Printf(TEXT("Pin %s instead of %s for future Atelier pieces? Your fit stays unchanged."),
   *FInlay::Item(Kit.Missing),*FInlay::Item(Offer.Pin));
  else if(Weapon){
   if(!Offer.Board)Status=TEXT("To choose an offer, open Loadouts from Departures at an unsigned keep.");
   else if(Offer.Guns.Target<0)Status=TEXT("No new eligible gun in this group. Your current Discovery card stays.");
   else if(!Offer.CanOffer())Status=TEXT("Already on the board. Sign Discovery to pursue this gun.");
   else Status=FString::Printf(TEXT("Offer %s on the unsigned Discovery card? Sign the route separately. No gear changes."),*Gun(Offer.Guns.Target));
  }else if(!Problem.IsEmpty())Status=Problem;
  else if(!Locked.IsEmpty())Status=Locked;
  else if(Armed)Status=TEXT("Equip the pieces under AFTER FIT? Your gun, skills, target and saved slots stay unchanged.");
  else if(Kit.After!=Kit.Worn)Status=TEXT("Review AFTER FIT before equipping. The goal column shows what to collect next.");
  else if(Kit.Have==4)Status=TEXT("Fit complete. Switch targets to see another way to play this operator.");
  else Status=TEXT("Keep your current bonuses. Use R3 / G for a target or visit the Atelier to choose any piece.");
 }
 const bool Confirming=Armed||Piece||(Weapon&&Ready);
 Box(42,563,1195,56,Confirming?Gold:Tile);Box(42,563,4,56,Confirming?White:Accent);
 Fit(Status,62,580,1153,Confirming?Dark:White);
 Box(42,637,1195,1,Line);
 Text(Piece?TEXT("A / Enter   Confirm pin"):Weapon?TEXT("A / Enter   Set offer"):
  Armed?TEXT("A / Enter   Confirm fit"):TEXT("A / Enter   Review fit"),45,657,18,Ready?Mint:Muted);
 Text(TEXT("R3 / G   Cycle targets"),377,657,18,Gold);
 Text(TEXT("Up / Down   Gun guide"),703,657,18,White);
 Text((Armed||Piece||Weapon)?TEXT("B / Esc   Cancel"):TEXT("B / Esc   Loadouts"),1036,657,18,White);
}
