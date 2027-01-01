#include "ArmorShop.h"
#include "Field.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"

void FAttireCombat::Trigger(AField& F,ETrigger Act)
{
 namespace A=FluxAttire;
 if(!F.P||F.HP<=0||F.Dead||F.Clear||!F.Ready||F.Menu||F.Proof.Pending)return;
 const auto& P=*F.P;const auto& Now=P.Attire.Current;
 if(Act==Dash)Weave.OnDash(F);
 if(Now.Worn<3){if(Relay.Link.Pending)Relay.Cancel();return;}
 static_assert(UE_ARRAY_COUNT(A::Triggers)==A::Cuts&&UE_ARRAY_COUNT(A::Cooldowns)==A::Cuts);
 const float Max=P.MaxHP();
 for(int I=0;I<A::Cuts;++I){
  const int Bonus=Now.Bonus(I);
  if(int(Act)!=A::Triggers[I]||!Bonus||Next[I]>F.Age)continue;
  bool Paid=false;
  auto Restore=[&](float& Value,float Amount,float Cap){
   if(Value>=Cap)return;
   Value=FMath::Min(Cap,Value+Amount);Paid=true;
  };
  auto Reduce=[&](float& Timer,float Delta){
   if(Timer<=0)return;
   Timer=FMath::Max(0.f,Timer-Delta);Paid=true;
  };
  switch(I){
   case 0:{
    const float Floor=Max*(Bonus==1?.03f:.05f);
    if(F.Shield<Floor){F.Shield=Floor;Paid=true;}
    break;
   }
   case 1:Restore(F.HP,Max*.02f*Bonus,Max);break;
   case 2:case 6:Restore(F.Magic.Mana,3.f*Bonus,F.Magic.MaxMana);break;
   case 3:case 16:{
    const int Mag=P.Magazine();
    if(F.Ammo>=Mag||F.Reload>0||F.Swap>0)break;
    F.Ammo=FMath::Min(Mag,F.Ammo+FMath::Max(1,FMath::RoundToInt(Mag*(I==16?.06f:.05f)*Bonus)));
    F.Mags.Add(P.Equipped,F.Ammo);Paid=true;break;
   }
   case 4:Reduce(F.DashCD,.45f*Bonus);break;
   case 5:
    for(int Slot=0;Slot<2;++Slot){
     const int School=P.SpellSlot(Slot);
     if(School>=0&&School<int(UE_ARRAY_COUNT(F.Magic.Cooldown)))Reduce(F.Magic.Cooldown[School],.30f*Bonus);
    }
    break;
   case 7:Reduce(F.HeroCD,.60f*Bonus);break;
   case 8:case 9:case 10:case 11:case 14:{
    const int K=I==14?4:I-8;
    Weave.Prime(F,K,Bonus);Paid=Weave.Charge[K]>F.Age;
    break;
   }
   case 12:{
    const float Floor=Max*(Bonus==1?.04f:.07f);
    if(F.Shield<Floor){F.Shield=Floor;Paid=true;}
    break;
   }
   case 13:Reduce(F.Pets.Cooldown,1.2f*Bonus);break;
   case 15:{
    int Former=-1;
    for(int Slot=0;Slot<2;++Slot){
     const int School=P.SpellSlot(Slot);
     if(School!=Former&&School>=0&&School<int(UE_ARRAY_COUNT(F.Magic.Cooldown))){
      Reduce(F.Magic.Cooldown[School],.40f*Bonus);Former=School;
     }
    }
    break;
   }
   case 17:{
    const float Span=1.25f*Bonus;
    if(F.Turbo<Span){F.Turbo=Span;Paid=true;}
    break;
   }
   case 18:Restore(F.HP,Max*.015f*Bonus,Max);break;
   case 19:Reduce(F.DashCD,.50f*Bonus);break;
   default:break;
  }
  if(!Paid)continue;
  // Time belongs to this ability on the field, never the piece. Replacing
  // gear, swapping loadouts or opening a menu cannot refresh a proc.
  Next[I]=F.Age+A::Cooldowns[I];++Procs;Last=I;
  F.Flare(F.GetActorLocation()-FVector(0,0,72),I<8?FluxDressing::Dye(1+I):CapeFlight::Gleam(I-8),26,.31f,2,2.7f,true);
  if(F.Age>=Until){
   Until=F.Age+1.17f;
   Notice=FString::Printf(TEXT("%s    /    %d-PC EFFECT"),ANSI_TO_TCHAR(A::Sets[I]),Bonus*3);
   FluxSoundAtGain(F.GetWorld(),I>=A::PriorCuts?A::Sound(I,0):90,.27f);
  }
 }
 Relay.Trigger(F,int32(Act));
}

void FAttireCombat::Credit(AField& F,bool Major)
{
 if(!F.P||F.Practice||F.Proof.Active||!F.Ready||F.Dead||F.Clear||F.HP<=0)return;
 auto& P=*F.P;auto& G=P.Attire;
 const auto Before=G.Current;
 const auto Award=G.Award(F.Seed,P.Kills,P.Level,Major);
 if(Award.Ranks||Award.Id>=0){
  F.HP*=G.Current.Gain(FluxAttire::Health)/Before.Gain(FluxAttire::Health);
  if(F.Reload>0)F.Reload*=Before.Gain(FluxAttire::Reload)/G.Current.Gain(FluxAttire::Reload);
 }
 Trigger(F,Kill);
 if(Award.Id>=0){
  ++Rolls;F.SavePending=true;F.Ward.Shop.Recent=Award.Id;
  const auto& Grade=FluxAttire::Grade[Award.Tier];
  Notice=FString::Printf(TEXT("%s   /   %s %s"),Award.First?TEXT("NEW"):Award.Improved?TEXT("UP"):TEXT("XP"),
     ANSI_TO_TCHAR(Grade),*FluxDressing::Name(Award.Id));
  Until=F.Age+(Major?4.f:2.4f);
  const int Effect=Award.Id>=FluxAttire::Prior&&Award.First?FluxAttire::Sound(FluxAttire::Set(Award.Id),2):1127+Award.Tier+1;
  FluxSoundAtGain(F.GetWorld(),Effect,Major?.39f:.27f);
 }else if(Award.Ranks&&Until<=F.Age){
  Until=F.Age+2.15f;
  Notice=FString::Printf(TEXT("ARMOR   /   %d %s leveled up"),Award.Ranks,Award.Ranks==1?TEXT("piece"):TEXT("pieces"));
 }
}

void FAttireCombat::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 Relay.Draw(H,F,C,Until>F.Age&&!Notice.IsEmpty());
 if(Until<=F.Age||Notice.IsEmpty()||F.OutputCab.Applied.Compact||F.Aim>.46f||F.SpellNoteTime>0||
    F.BenchFX.Visible>0||F.Blades.DropTime>0||F.BossReportTime>0)return;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float X=30*U,Y=C.SizeY-U*((F.PowerTime>0||F.Mobility.Launch)?296.f:266.f);
 const auto Color=FluxDressing::Color(FMath::Max(0,F.P->Attire.Tier(F.Ward.Shop.Recent)));
 H.DrawRect(FLinearColor(.006f,.017f,.029f,.84f),X,Y,318*U,31*U);H.DrawRect(Color,X,Y,3*U,31*U);
 FluxText(&C,Notice,X+9*U,Y+6*U,(Notice.Len()>35?14.f:15.f)*U,Color);
}
