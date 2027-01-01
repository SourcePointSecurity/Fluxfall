#pragma once
#include "Field.h"
#include "FluxWeakspot.h"
#include "AudioFX.h"
#include "ShotMarks.h"
#include "Hero.h"
#include "StormWarden.h"
#include "Engine/World.h"

// One trigger pull, including every pellet or a delayed launcher contact.
// Capture the shot's weapon for art, signature and ammo effects after swapping.
struct FFluxShotCredit : FFluxShotMarks {
 // Projectiles can meet a turned shield after their shooter has moved.
 FVector Incoming=FVector::ZeroVector;
 int32 BodySlot=INDEX_NONE;
 int PrismPower=0;

 static FFluxOffense Capture(AField& F){
   auto* P=F.P.Get();
   FFluxOffense O=P->Offense();
   O.BenchMask=P->Bench.Stats(P->Equipped).Effects;
   F.BenchFX.Stamp(F,O);
   O.BenchStill=F.GetVelocity().Size2D()<80;
   O.BenchRiposte=F.BenchFX.CutUntil>F.Age;
   O.EdgeShot=F.Blades.Ranged(F);
   O.SlipLaunch=F.Slip.Shot();
   if(F.SkySteps.Lesson)O.RangeTread=F.SkySteps.Release(F);
   O.MoonSerial=F.Magic.GateSerial();
   O.FurnaceSerial=F.Furnace.Serial;
   O.LensSerial=F.Technique.Stamp(F);
   O.LoomStamp=F.Loom.Clock.Shot();
   O.PatternStamp=F.Patterns.Press.Ticket();
   F.GunTrack.Stamp(F,O);
   O.CraftTag=F.Craft.Token(F,FluxFieldcraft::Gunnery);
   O.BrandEpoch=F.Brands.Stamp(F);
   O.InlayStamp=F.Inlay.Ticket(F);
   O.PrismShot=F.Prism.Shot;
   O.SigilMark=F.Insignia.Release(F);
   O.RelicId=P->Relic;O.RelicGrade=P->RelicRank(O.RelicId);
   O.RelicSeal=F.Vault.Seal;O.RelicSent=F.Age;
   if(!F.Proof.Active)O.RelicScale=F.Vault.Scale(O.RelicId,O.Id,F.Age);
   O.Talent1=Crew::Rank(P,1);O.Talent2=Crew::Rank(P,2);
   O.Talent3=Crew::Rank(P,3);O.Talent5=Crew::Rank(P,5);
   O.Powered=F.PowerTime>0;
   if(O.Powered&&F.ActiveCrew.Hero==O.Hero){
    if(O.Hero==3){O.BurnScale=F.ActiveCrew.Hit;O.Talent2=F.ActiveCrew.Rank(2);O.Talent3=F.ActiveCrew.Rank(3);}
    if(O.Hero==0)O.Talent2=F.ActiveCrew.Rank(2);
    if(O.Hero==7)O.Talent3=F.ActiveCrew.Rank(3);
   }
   O.Low=F.HP<.4f*P->MaxHP();
   F.Paths.Capture(F,O);
   return O;
 }

 float Multiplier(AField& F,FHostile& Bot,int32 Id,bool Crit,float Aim,float Range,int32 ShotAmmo,const FFluxSkills& S,const FFluxOffense* Shot=nullptr,bool Technique=false){
   auto* P=F.P.Get();
   F.Constellation.Paint(F,Bot);
   const bool InHands=P->Equipped==Id;
   TGuardValue<int32> Source(P->Equipped,Id);
   if(!F.Proof.Active&&PrecisionPaid<3&&(Crit||Range>1600)){
    int PreviousRank=P->PrecisionRank(P->Equipped);
    P->AwardPrecision(Crit,Range,&PrecisionPaid);
    if(PreviousRank!=P->PrecisionRank(P->Equipped))F.SavePending=true;
   }
   // Delayed shots bind offensive stats at launch. Defense and contact stay live.
   const FFluxOffense O=Shot?*Shot:Capture(F);
   bool Linked=false;
   float GunBoost=O.HitBonus(Crit,Bot.Boss(),Bot.Stun>0,Bot.HP/Bot.Max,Aim,Range,ShotAmmo,Technique,&Linked);
   if(Technique&&UFluxSave::CanTemper(Id)&&P->Rolls.IsValidIndex(Id)&&P->Owned.Contains(Id)){
    const KilnGrowth::FContact Contact{Id,O.Id,O.Temper,Technique,Linked,InHands,
        !F.Practice&&!F.Proof.Active,Bot.HP>0&&F.HP>0&&!F.Dead&&!F.Clear,F.Age,O.Refract,O.Matched};
    if(BrassBook::Gun(Id)&&Contact.Campaign&&Contact.Live&&InHands)Bot.DrillTag.Stamp(Id,F.Age,true);
    const int BeforeLoad=F.Ammo;
    if(TemperCredit.Resolve(Contact,P->Rolls[Id].TemperHits,F.Magic.Mana,F.Magic.MaxMana,F.TemperReadyAt,F.Magic.Cooldown,
        F.Reload<=0?&F.Ammo:nullptr,BrassBook::Gun(Id)?P->Magazine():0,UE_ARRAY_COUNT(F.Magic.Cooldown)))
   {
     F.SavePending=true;
     if(StarKit::Gun(Id)&&P->TemperRank(Id)==3)FluxSound(F.GetWorld(),213);
   }
    if(F.Ammo!=BeforeLoad)F.Mags.Add(Id,F.Ammo);
   }else if(Crit&&BrassBook::Gun(Id)&&InHands&&!F.Practice&&!F.Proof.Active&&Bot.HP>0&&F.HP>0&&!F.Dead&&!F.Clear){
    Bot.DrillTag.Stamp(Id,F.Age,true);
   }
   F.Slip.Confirm(F,Bot,O.SlipLaunch);
   if(Bot.Pursuit.Kind&&Crit&&!Cracked&&F.Pursuers.Cut(F,Bot,BodySlot))Cracked=true;
   if(Bot.Pursuit.Quick&&Crit&&BodySlot==0)GunBoost*=Thunder::EyeBoost(Bot.Pursuit);
   if(Bot.Moon.Active&&Crit&&!Cracked&&F.Aviary.Strike(F,Bot,BodySlot))Cracked=true;
   if(Bot.Mael){
    if(Crit&&!Cracked&&Maelstrom::Cut(F,Bot,BodySlot))Cracked=true;
    if(Bot.Surge.Open>0)GunBoost*=1.30f;
   }
   if(Bot.Beacon){
    if(Crit&&!Cracked&&TitanBeam::Cut(F,Bot,BodySlot))Cracked=true;
    if(Bot.Exposure>0)GunBoost*=1.28f;
   }
   if(Bot.CrownFight&&Crit&&!Cracked&&SummitCombat::Cut(F,Bot,BodySlot))Cracked=true;
   if(Bot.Court.Kind&&Crit&&!Cracked&&GunBoost>0&&FoldedCourt::Cut(F,Bot,BodySlot))Cracked=true;
   if(Bot.Bloom){
    // Only the directly struck live socket can cut a bud. All pellets
    // and blades from this trigger share the same mark allowance.
    if(Crit&&!Cracked&&Rootwake::Cut(F,Bot,BodySlot))Cracked=true;
    if(Bot.Exposure>0)GunBoost*=1.40f;
   }
   if(Bot.Chimes){
    if(Crit&&!Cracked&&Carillon::Ring(F,Bot))Cracked=true;
    if(Bot.Exposure>0)GunBoost*=1.44f;
   }
   if(Bot.Type==DriftOrrery::Type)GunBoost*=F.Meridian.HitScale(F,Bot,Crit,Cracked);
   else if(Bot.Type==25||Bot.Type==26)GunBoost*=StormWarden::Impact(F,Bot,Crit,Cracked,Incoming);
   if(Bot.Type==24&&Bot.Armor>0){
    if(Crit&&!Cracked){Cracked=true;Bot.Armor=FMath::Max(0.f,Bot.Armor-.34f);if(Bot.Armor<=0){
     Bot.Exposure=5;F.Burst(Bot.At(122),30,true);F.Message(TEXT("PLATES DOWN   /   +35% DAMAGE"),15);
    }}else if(!Crit)GunBoost*=.55f;
   }else if(Bot.Type==24&&Bot.Exposure>0)GunBoost*=1.35f;
   if(O.Hero==7&&O.Powered&&Bot.Disrupt>0)GunBoost*=1+.12f*O.Talent3;
   if(!Bot.Maneuver.Custom()&&Bot.Type==15&&Bot.Guard>0&&!Crit&&Bot.Stun<=0)GunBoost*=.32f;
   GunBoost*=F.Paths.Action.Exposure(F,Bot,O.Hero);
   if(Bot.Marked>0&&O.Hero==4)GunBoost*=1.3f+.12f*O.Talent2;
   if(O.Hero==3){
    if(Bot.Burn>0)GunBoost*=1+.15f*O.Talent1;
    if(O.Powered){Bot.HeatSource=Id;Bot.Burn=2.f+O.Talent2;Bot.HeatDamage=(11+.8f*O.Level)*O.BurnScale*(1+.2f*O.Talent3);}
   }
   if(!Bot.Maneuver.Custom()&&Bot.Type==7&&!Crit&&Bot.Stun<=0)GunBoost*=.55f;
   if(O.Hero==0){if(Crit)GunBoost*=1+.08f*O.Talent3;if(O.Powered)GunBoost*=1+.12f*O.Talent2;}
   if(O.Hero==2&&Bot.Stun>0)GunBoost*=1+.12f*O.Talent5;
   GunBoost*=O.RelicScale*O.EdgeShot;
   if((O.BenchMask||O.CharmId)&&GunBoost>0)GunBoost*=F.BenchFX.Contact(F,Bot,O,Crit,Range,ShotAmmo,InHands,BenchPaid);
   if(InHands&&GunBoost>0&&Bot.HP>0&&O.FireClass==P->Calling())
    GunBoost*=F.Calling.Gun(F,Bot,Crit,Range,!PrismUsed);
   if(InHands&&GunBoost>0&&Bot.HP>0)F.Summit.Contact(F,Aim,Range);
   if(GunBoost>0)F.Vault.Contact(F,Bot,O,Crit,RelicUsed);
   if(GunBoost>0)F.Paths.Contact(F,Bot,O,Crit,Aim,Range,PathUsed);
   if(GunBoost>0)GunBoost*=F.Technique.Contact(F,Bot,O.LensSerial,LensHit);
   const float Mult=GunBoost*(Crit?1.8f*S.Crit:1)*(Bot.Stun>0?S.Stunned:1)*(Bot.HP<.4f*Bot.Max?S.Finisher:1)*(O.Low?S.LowHP:1);
   if(Crit&&!Returned&&O.Refund){
    Returned=true;
    if(InHands){
     F.Ammo=FMath::Min(F.Ammo+1,P->Magazine());
     F.Mags.Add(Id,F.Ammo);
    }else if(auto* Stored=F.Mags.Find(Id)){
     *Stored=FMath::Min(*Stored+1,P->Magazine());
    }
   }
   // One direct-contact pulse per actual release. Pellets and blades in
   // the same volley share the pulse but never advance the meter twice.
   if(!PrismUsed&&Mult>0){
    if(InHands)F.Pets.Shot(F,Bot,Crit,O.BenchMask);
    if(F.Proof.Exercise.Enabled)F.Proof.Exercise.Mark(F,Bot);
    if(F.SkySteps.Lesson)F.SkySteps.Contact(F,O.RangeTread);
    PrismUsed=true;PrismPower=F.Prism.Contact(F,Bot,Id,O.PrismShot);}
   if(InHands&&Mult>0&&O.LoomStamp)F.Loom.Hit(F,Bot,O.LoomStamp,Id,Aim,LoomUsed);
   if(!MoonTried&&Mult>0){MoonTried=true;F.Magic.MoonContact(F,Bot,O.MoonSerial);}
   if(!RecordedEcho&&Mult>0&&O.Hero==Crew::Echo){
    RecordedEcho=true;F.After.Record(F,Bot,BodySlot,Id);
   }
   if(Mult>0&&!SigilUsed&&O.SigilMark.Epoch)F.Insignia.Contact(F,Bot,O.SigilMark,Crit,Range,InHands,SigilUsed);
   if(InHands&&Mult>0&&O.PatternStamp)F.Patterns.Hit(F,Bot,O.PatternStamp,Id,PatternUsed,Aim,Range,Technique);
   if(InHands&&Mult>0&&O.InlayStamp&&!InlayUsed){InlayUsed=true;F.Inlay.Hit(F,Bot,O.InlayStamp,Crit);}
   if(Crit&&InHands&&Mult>0&&!StitchUsed){
    if(F.P->Plate==UndertowPlate::Harrier)F.Ward.Cue(F,UndertowPlate::EEvent::Critical);
    StitchUsed=true;F.Stitch.Hit(F,Bot,Id,O.PrismShot.Session);
   }
   if(!BrandUsed&&Mult>0&&InHands&&O.BrandEpoch){
    BrandUsed=true;
    BrandBoost=F.Brands.Strike(F,Bot,Id,O.BrandEpoch,Crit);
   }
   const float Direct=Prism::Extra(Mult,PrismPower)*
      ((InHands&&O.BrandEpoch==F.Brands.Epoch)?BrandBoost:1.f);
   if(Direct>0&&InHands)F.Ward.Kit.Weave.Touch(F,Bot,false);
   if(Direct>0&&O.LegacySerial&&!LegacyUsed)F.GunTrack.Contact(F,Bot,O,InHands,LegacyUsed,Aim);
   if(Direct>0&&O.CraftTag&&InHands)F.Craft.Gun(F,Bot,O);
   if(Direct>0&&O.Hero==Crew::Orris&&Bot.HP>0)F.Firefly.Contact(F,O.RelicSent,Crit);
   if(Direct>0&&O.Hero==Crew::Suri&&Bot.HP>0)F.PilotRites.Contact(F,Bot,O.RelicSent);
   if(Direct>0&&InHands&&F.FieldPosts.Merit.Active())F.FieldPosts.Mark(F,Bot,Crit,MeritUsed);
   if(Direct>0&&(O.Hero==Crew::Juno||O.Hero==Crew::Cairn)&&!FurnaceUsed)
    return Direct*F.Furnace.Contact(F,Bot,O.Hero,O.FurnaceSerial,FurnaceUsed);
   return Direct;
 }

 static void Chain(AField& F,FVector From,int32 Id,float Power,int32 Grade=1){
   // Fix the target set before Damage, which can destroy or swap actors.
   TArray<TWeakObjectPtr<AActor>,TInlineAllocator<16>> Targets;
   for(int32 K=F.Bots.Num()-1;K>=0;K--){
    const FVector End=FluxWeakspot::Center(F.Bots[K],120);
    const FVector D=End-From;
    if(D.Size()<=5||D.Size()>=650)continue;
    if(F.GetWorld()->LineTraceTestByChannel(From,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
    Targets.Emplace(F.Bots[K].Actor);
   }
   const float ArcScale=FluxRelic::Rule(FluxRelic::Storm,FMath::Max(1,Grade)).Amount;
   for(const auto& Target:Targets){
    if(!Target.IsValid())continue;
    const int K=F.Bots.IndexOfByPredicate([&](const FHostile& B){return B.Actor==Target.Get()&&B.HP>0;});
    if(K==INDEX_NONE)continue;
    const FVector D=FluxWeakspot::Center(F.Bots[K],120)-From;
    F.Particle(From+D*.5,D.GetSafeNormal(),FVector(D.Size(),3,3),.12f,true);
    F.Damage(K,Power*ArcScale,false,Id);
   }
 }
};
