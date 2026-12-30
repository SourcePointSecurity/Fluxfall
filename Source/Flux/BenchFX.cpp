#include "BenchDesk.h"
#include "Field.h"
#include "Type.h"
#include "AudioFX.h"
#include "Counterpoint.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

void FBenchFX::Tick(AField& F,float Dt)
{
 const auto& Save=*F.P;
 if(F.Ready&&!F.Menu&&!F.Proof.Console&&!F.Dead){
  const auto* Movement=F.GetCharacterMovement();
  Timing.Tick(F.Age,F.Evade>0,Movement&&Movement->IsFalling());
 }
 if(F.Ready&&!F.Menu&&!F.Proof.Console&&Visible>0&&F.SpellNoteTime<=0&&F.Insignia.Flash<=0&&
    !F.Insignia.Prime.Live(F.Age)&&F.Blades.DropTime<=0&&F.Aim<=.55f)Visible=FMath::Max(0.f,Visible-Dt);
 int Indices[FWorkshopRig::Count]{};
 const int64 Code=Save.Bench.Get(Save.Equipped);
 static_assert(int(FWorkshopRig::Count)==int(BenchRules::Optic)&&FWorkshopRig::Variants==BenchRules::Items);
 if(Code)for(int I=0;I<FWorkshopRig::Count;I++)Indices[I]=BenchRules::Read(Code,I);
 const int Charm=BenchRules::Read(Code,BenchRules::Charm);
 Pendant.Bind(Save.Equipped,Charm);
 F.WorkshopRig.Tick(F,Dt,Save.Gun().Model,Code?Indices:nullptr,Charm,Pendant.Live(Save.Equipped,Charm,F.Age));
}
void FBenchFX::Credit(AField& F,bool Major,bool Officer)
{
 if(F.Practice||F.Proof.Active||!F.Ready||F.Dead||F.Clear||F.HP<=0)return;
 auto& P=*F.P;
 const FPartFind Drop=P.Bench.Claim(P,F.Seed,Major,Officer);
 if(!Drop.Found())return;
 Last=Drop;Visible=Drop.Higher()?3.6f:2.2f;++Finds;F.SavePending=true;
 FluxSoundAtGain(F.GetWorld(),1127+Drop.Tier,Drop.Higher()?.51f:.25f);
}
void FBenchFX::Report(AField& F,int Sound)
{
 ++Shots;
 if(BenchRules::Has(F.P->Bench.Stats(F.P->Equipped).Effects,BenchRules::Quiet)){
  const int Choice=F.P->Gun().Model%8;
  FluxSoundAtGain(F.GetWorld(),1144+Choice*2+(Shots&1),.49f);
 }else FluxSound(F.GetWorld(),Sound);
}
float FBenchFX::Contact(AField& F,FHostile& B,const FFluxOffense& Shot,bool Critical,float Distance,int Ammo,bool InHands,bool& Paid)
{
 using namespace BenchRules;
 if(B.HP<=0||!F.P||F.Dead||F.HP<=0)return 1.f;
 const unsigned Mask=Shot.BenchMask;
 auto On=[Mask](EEvent E){return Has(Mask,E);};
 const bool Burning=B.Burn>0,Cold=B.ChilledUntil>F.Age,Arc=B.ArcUntil>F.Age;
 const bool Mark=On(Predator)&&(B.Flying()||B.Marked>0||B.FresnelUntil>F.Age||
    (F.Pets.MarkTime>0&&F.Pets.Marked.IsValid()&&F.Pets.Marked.Get()==B.Actor));
 float Scale=Shot.CharmId?TokenHit(F,B,Shot,Critical,InHands,!Paid):1.f;
 Scale+=.01f*BenchTiming::Impact(Mask,Ammo,Shot.Mag,Distance,B.Wind>0,Mark);
 if(On(Close)&&Distance<800)Scale+=.18f;
 if(On(Far)&&Distance>=1800)Scale+=.18f;
 if(On(Head)&&Critical)Scale+=.16f;
 if(On(Finish)&&B.HP<B.Max*.35f)Scale+=.20f;
 if(On(SteadyHands)&&Shot.BenchStill)Scale+=.12f;
 if(On(Duel)&&B.Boss())Scale+=.18f;
 if(On(Tempo)&&Ammo*3<Shot.Mag)Scale+=.15f;
 if(On(Cut)&&Shot.BenchRiposte)Scale+=.24f;
 if(On(Shatter)&&(Cold||Burning))Scale+=.22f;
 if(On(Scorch)&&Burning)Scale+=.10f;
 if(On(Frost)&&(Cold||B.Stun>0))Scale+=.10f;
 if(On(Spark)&&Arc)Scale+=.14f;
 if(On(Scorch)){
  const float Power=6.f+.41f*Shot.Level;
  if(!Burning||B.HeatDamage<=Power){
   B.Burn=FMath::Max(B.Burn,1.9f);B.HeatDamage=Power;B.HeatSource=Shot.Id;
  }
 }
 if(On(Frost)){
  if(!Cold&&!F.Proof.Active&&!B.Boss()&&!B.Pursuit.Kind)B.Stun=FMath::Max(B.Stun,.32f);
  B.ChilledUntil=F.Age+1.75f;
 }
 if(On(Spark))B.ArcUntil=F.Age+1.35f;
 if(Paid)return Scale;
 Paid=true;
 // One effect burst per trigger. Status checks still apply on every enemy.
 if(F.Age>=ImpactUntil&&(On(Scorch)||On(Frost)||On(Spark))){
  ImpactUntil=F.Age+.096f;
  const FVector At=B.At(114);
  const int First=On(Spark)?0:On(Scorch)?1:2,LastSchool=On(Frost)?2:On(Scorch)?1:0;
  Counterpoint::Impact(F,At,First,LastSchool);
  if(On(Scorch))F.Flare(At,FLinearColor(3.9f,.52f,.1f),33,.24f,0,1.65f);
  if(On(Frost))F.Flare(At,FLinearColor(.28f,1.45f,2.3f),44,.32f,2,1.7f);
  if(On(Spark)){
   F.TraceLight(At+FVector(-18,-55,48),At,1,2.f,.11f);
   F.TraceLight(At,At+FVector(12,94,31),1,2.f,.09f);
  }
  ++Links;
 }
 // Do not let fast pellets mint resources per target. The character clock
 // persists across swaps, and the former gun cannot heal its replacement.
 if(!InHands||F.Age<AidUntil)return Scale;
 const bool Brake=BenchTiming::Discharge(Mask,Critical,Arc,F.DashCD);
 const bool Abilities=Brake||On(Steal)||On(Surge)||On(Summon)||(On(Mercy)&&F.HP<F.P->MaxHP()*.5f)||(On(Guard)&&Critical);
 if(!Abilities)return Scale;
 AidUntil=F.Age+.85f;
 if(Brake)F.DashCD=FMath::Max(0.f,F.DashCD-.6f);
 if(On(Steal))F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+4);
 if(On(Surge))for(float& Time:F.Magic.Cooldown)Time=FMath::Max(0.f,Time-.3f);
 if(On(Guard)&&Critical)F.Shield=FMath::Max(F.Shield,.06f*F.P->MaxHP());
 if(On(Mercy)&&F.HP<F.P->MaxHP()*.5f)F.HP=FMath::Min(F.P->MaxHP(),F.HP+F.P->MaxHP()*.04f);
 if(On(Summon))F.Pets.Cooldown=FMath::Max(0.f,F.Pets.Cooldown-.8f);
 return Scale;
}
void FBenchFX::Status(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
 if(F.Menu||F.Dead||!F.Ready||F.Proof.Active||F.Clear||F.Wait>0||Visible<=0||!Last.Found()||
     F.SpellNoteTime>0||F.Insignia.Flash>0||F.Insignia.Prime.Live(F.Age)||F.Blades.DropTime>0||
     F.OutputCab.Applied.Compact||F.Aim>.55f)return;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f),X=Canvas.SizeX*.5f,Y=Canvas.SizeY*.5f+155*U;
 const int S=Last.Index/BenchRules::Items,I=Last.Index%BenchRules::Items+1;
 const bool Token=Last.Charm>0&&Last.Rank>Last.Previous;
 const FString Line=Token?FString::Printf(TEXT("%s  /  %s %s    +%d springs   LT + RIGHT / N"),Last.Previous?TEXT("UPGRADE"):TEXT("CHARM"),BenchText::Grade(Last.Rank),BenchText::Token(Last.Charm),Last.Salvage):
   FString::Printf(TEXT("%s  /  %s   +%d spring%s      LT + RIGHT / N"),Last.Tracked?TEXT("TRACKED"):Last.New()?TEXT("NEW PART"):Last.Higher()?TEXT("UPGRADE"):TEXT("PART"),*BenchText::Name(S,I),Last.Salvage,Last.Salvage==1?TEXT(""):TEXT("s"));
 const float Fade=FMath::Min(Visible*4.f,1.f);
 auto C=BenchText::Color(Token?Last.Rank:Last.Tier);C.A=Fade;
 HUD.DrawRect({.004f,.011f,.018f,.82f*Fade},X-(Token?291:244)*U,Y,(Token?582:488)*U,28*U);
 FluxText(&Canvas,Line,X,Y+5*U,15*U,C,true);
}
