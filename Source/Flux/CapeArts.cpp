#include "CapeArts.h"
#include "Field.h"
#include "AudioFX.h"
#include "Wildhunt.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace CapeFlight
{
namespace Cloth
{
 static bool RealTime(const AField& F)
 {
  if(!F.P||!F.Eye||!F.Ready||F.Dead||F.HP<=0||F.Clear||F.Menu||F.Wait>0||F.Showcase||
    F.Trek.Choosing(F)||F.Swarm.Resting(F)||F.AirGate.Open||F.Proof.Leaving)return false;
  if(!F.Proof.Active)return true;
  if(F.P==F.Story||F.Proof.Console||F.Proof.Pending)return false;
  return F.Proof.GardenActive()||F.Proof.Exercise.Enabled||(!F.Proof.Current.Interrupted&&!F.Proof.Current.Done);
 }
 static bool Major(const FHostile& B)
 {
  return B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind||B.StitchProtected;
 }
 static bool Open(AField& F,const FHostile& B)
 {
  return B.HP>0&&B.Max>0&&IsValid(B.Actor)&&!B.Cloaked&&!B.Moon.Active&&B.Pos.Z> -1400&&
   !(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave);
 }
 static void Brand(AField& F,FHostile& B,int Index,float Scale,int32 Gun)
 {
  const float Size=Major(B)?.28f:1.f;
  switch(Index){
   case 0:{
    const float Heat=(6.f+.39f*F.P->Level)*Scale;
    // The cape can refresh a weaker effect. A better burn retains its owner
    // and tick cadence so an old gun cannot claim a new weapon's kills.
    if(B.Burn<=0||B.HeatDamage<Heat){
     B.Burn=FMath::Max(B.Burn,1.94f);B.HeatSource=Gun;B.HeatDamage=Heat;
    }
    break;
   }
   case 1:
    B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+1.95f*Scale);
    B.Stun=FMath::Max(B.Stun,.61f*Size*Scale);break;
   case 2:
    B.ArcUntil=FMath::Max(B.ArcUntil,F.Age+1.55f*Scale);
    B.Stun=FMath::Max(B.Stun,.23f*Size*Scale);break;
   case 3:
    B.SoakedUntil=FMath::Max(B.SoakedUntil,F.Age+4.f*Scale);
    B.Stun=FMath::Max(B.Stun,.28f*Size*Scale);break;
   case 6:B.Stun=FMath::Max(B.Stun,.76f*Size*Scale);break;
   case 11:
    B.ArcUntil=FMath::Max(B.ArcUntil,F.Age+1.72f);
    // A field boss keeps its signature. Ordinary gunners lose the
    // advertised windup and have to aim again after the short jam.
    if(!Major(B))B.Disrupt=FMath::Max(B.Disrupt,1.55f);
    break;
   default:break;
  }
 }
}
FLinearColor Gleam(int Index)
{
 static const FLinearColor C[]={
  {1.f,.218f,.034f},{.29f,.79f,1.f},{.48f,.37f,1.f},{.036f,.945f,.804f},
  {1.f,.7f,.24f},{.412f,1.f,.376f},{1.f,.16f,.37f},{.813f,.45f,1.f},
  {.14f,.86f,1.f},{1.f,.31f,.16f},{.66f,1.f,.82f},{.65f,.41f,1.f}
 };
 static_assert(UE_ARRAY_COUNT(C)==FluxAttire::Capes);
 return C[FMath::Clamp(Index,0,FluxAttire::Capes-1)];
}

bool FWeave::Equipped(const AField& F)const
{
 return F.P&&Bearer.Get()==F.P.Get()&&Stage==F.P->Wave&&Actor==F.P->Hero&&Range==F.Proof.Active&&
  Worn==F.P->Attire.At(FluxAttire::Cloak);
}
void FWeave::Clear()
{
 if(Mesh.IsValid())Mesh->DestroyComponent();
 *this=FWeave{};
}
void FWeave::Bind(AField& F)
{
 if(Equipped(F))return;
 const bool Same=F.P&&Bearer.Get()==F.P.Get()&&Range==F.Proof.Active&&Stage==F.P->Wave;
 const auto End=Same?Rest:0.f;
 const int Count=Casts,Direct=Hits,Uses=Spends,Reached=Connects;
 Clear();
 if(!F.P)return;
 Worn=F.P->Attire.At(FluxAttire::Cloak);Bearer=F.P.Get();Stage=F.P->Wave;
 Actor=F.P->Hero;Range=F.Proof.Active;Rest=End;
 if(Same){Casts=Count;Hits=Direct;Spends=Uses;Connects=Reached;}
}
void FWeave::OnDash(AField& F)
{
 Bind(F);Held=-1;
 const int N=FluxAttire::Cape(Worn);
 if(N<0||Rest>F.Age||!Cloth::RealTime(F))return;
 Held=N;From=F.Age;
}
void FWeave::Prime(AField& F,int Key,int Bonus)
{
 Bind(F);
 if(Key<0||Key>=5||!Cloth::RealTime(F))return;
 Rank[Key]=uint8(FMath::Clamp(Bonus,1,2));
 Charge[Key]=F.Age+5.f;
}

void FWeave::Touch(AField& F,const FHostile& B,bool Blade)
{
 if(!Equipped(F))return;
 if(Blade){
  if(HookUntil<=F.Age&&Charge[4]<=F.Age)return;
 }else if(Charge[0]<=F.Age&&Charge[1]<=F.Age&&Charge[2]<=F.Age&&Charge[3]<=F.Age)return;
 if(!Cloth::RealTime(F)||!Cloth::Open(F,B))return;
 Seen=Blade?1:0;Stamp=F.Clock;Contact=B.Actor;
}
uint8 FWeave::Mark(AField& F,FHostile& B,float& Damage)
{
 if(Seen<0)return 0;
 const bool Melee=Seen==1;Seen=-1;
 if(Stamp!=F.Clock||Contact.Get()!=B.Actor||Melee!=F.Blades.Applying||!Equipped(F)||
    !(Damage>0)||!FMath::IsFinite(Damage)||!Cloth::Open(F,B)||!Cloth::RealTime(F)||
    F.Pets.Releasing||F.Calling.Resolving||F.Duets.Issuing||F.GunTrack.Resolving||F.Proof.SpellContact)return 0;
 const auto& Now=F.P->Attire.Current;
 uint8 Bits=0;
 float Extra=0;
 for(int K=Melee?4:0;K<(Melee?5:4);++K){
  const int Bonus=FMath::Min(int(Rank[K]),Now.Bonus(K==4?14:8+K));
  if(Charge[K]<=F.Age||Bonus<=0)continue;
  Extra+=Bonus*(Melee?.18f:.12f);Bits|=uint8(1<<K);
 }
 if(Melee&&HookUntil>F.Age){Extra+=.18f;Bits|=32;}
 // One additive cap, applied ahead of boss armor and phase limits.
 Damage*=1.f+FMath::Min(.36f,Extra);
 return Bits;
}
void FWeave::Settle(AField& F,FHostile& B,uint8 Bits,float Loss)
{
 if(!Bits||!(Loss>0)||!FMath::IsFinite(Loss)||!Equipped(F))return;
 ++Spends;
 for(int K=0;K<5;++K){
  if(!(Bits&(1<<K)))continue;
  const float Strength=FMath::Min(int(Rank[K]),F.P->Attire.Current.Bonus(K==4?14:8+K))>1?1.36f:1.f;
  Charge[K]=0;Rank[K]=0;
  if(K!=4&&B.HP>0)Cloth::Brand(F,B,K,Strength,F.P->Equipped);
  const int Tint=K==4?6:K;
  F.Flare(Wildhunt::Body(B),Gleam(Tint),29,.21f,1,3);
  FluxSoundAtGain(F.GetWorld(),1718+Tint,.27f);
 }
 if(Bits&32)HookUntil=0;
}
void FWeave::Tick(AField& F)
{
 if(!Equipped(F))Bind(F);
 if(!Cloth::RealTime(F)){Held=-1;Seen=-1;return;}
 for(int K=0;K<5;++K){
  if(Charge[K]<=0)continue;
  const int Count=F.P->Attire.Current.Bonus(K==4?14:8+K);
  if(!Count||Charge[K]<=F.Age){Charge[K]=0;Rank[K]=0;}
  else Rank[K]=uint8(FMath::Min(Count,int(Rank[K])));
 }
 if(Held<0)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||Held!=FluxAttire::Cape(Worn)||Rest>F.Age||F.Age-From>.47f){Held=-1;return;}
 const auto Down=[&](FKey Key){return !F.Quick.Blocked(Key)&&PC->IsInputKeyDown(Key);};
 if(!Down(EKeys::Gamepad_FaceButton_Right)&&!Down(EKeys::LeftControl)&&!Down(EKeys::RightControl)&&!Down(EKeys::I)){
  Held=-1;return;
 }
 if(F.Age-From>=.21f)Release(F);
}
void FWeave::Release(AField& F)
{
 namespace A=FluxAttire;
 const int N=Held;Held=-1;
 if(N<0||N>=A::Capes||!Equipped(F)||A::Cape(Worn)!=N||!Cloth::RealTime(F)||Rest>F.Age)return;
 ++Casts;Color=N;Started=F.Age;Rest=F.Age+A::CapeRest[N];Moving=true;
 const auto Origin=F.Eye->GetComponentLocation();
 Path=F.Eye->GetForwardVector().GetSafeNormal2D();
 if(Path.IsNearlyZero())Path=F.GetActorForwardVector().GetSafeNormal2D();
 const auto Tint=Gleam(N);
 const auto Loc=F.GetActorLocation();
 if(N==0||N==1||N==2||N==3||N==6||N==11){
  struct FPick{int Key;float Order;FVector Spot;};
  TArray<FPick,TInlineAllocator<48>> Found;
  const float Radius=N==0?790.f:N==1?1920.f:N==2?1540.f:N==3?1080.f:N==11?1280.f:925.f;
  for(int K=0;K<F.Bots.Num();++K){
   const auto& B=F.Bots[K];
   if(!Cloth::Open(F,B))continue;
   const auto Spot=Wildhunt::Body(B);
   const auto Toward=Spot-Origin;
   const float Distance=float(Toward.Size());
   if(Distance>Radius||Distance<=1.f)continue;
   const float Forward=float(Toward.GetSafeNormal2D().Dot(Path));
   if((N==1&&Forward<.32f)||(N==6&&Forward<.1f)||(N==11&&Forward<.52f))continue;
   Found.Add({K,N==1?-Distance:Distance,Spot});
  }
  Found.Sort([](const FPick& A1,const FPick& B1){
   return A1.Order==B1.Order?A1.Key<B1.Key:A1.Order<B1.Order;
  });
  FVector Chain=Origin;
  int Paid=0;
  for(const auto& T:Found){
   auto& B=F.Bots[T.Key];
   // Only one trace for a ring target. Forks also need a clear
   // line from the last jump. The check includes mobile barricades.
   if(!F.Calling.Visible(F,Origin,T.Spot,B.Actor))continue;
   if(N==2&&Paid&&!F.Calling.Visible(F,Chain,T.Spot,B.Actor))continue;
   Cloth::Brand(F,B,N,1.25f,-1);
   F.Flare(T.Spot,Tint,42,.37f,N==0?1:2,3.f);
   if(N==2||N==6||N==11)F.TraceLight(Paid&&N==2?Chain:Origin+Path*82.-FVector(0,0,54),T.Spot,N==6?0:1,1.82f,.18f);
   ++Hits;Chain=T.Spot;
   if(++Paid>=(N==2?4:N==1?3:N==11?5:6))break;
  }
  if(N==6)HookUntil=F.Age+4.f;
 }else if(N==4){
  F.Shield=FMath::Max(F.Shield,.16f*F.P->MaxHP());
 }else if(N==5){
  F.Pets.Cooldown=FMath::Max(0.f,F.Pets.Cooldown-3.5f);
  F.Turbo=FMath::Max(F.Turbo,2.75f);
 }else if(N==8){
  int Saved=0;
  for(int I=F.Bolts.Num()-1;I>=0&&Saved<4;--I){
   const auto& Bolt=F.Bolts[I];
   const auto Gap=Loc-Bolt.Pos;
   if(Bolt.StitchProtected||Bolt.BossStrike||Bolt.Thunder||Bolt.Life<=0||
      Gap.SizeSquared()>530.*530.||(Bolt.Velocity|Gap)<=0||
      F.GetWorld()->LineTraceTestByChannel(Loc,Bolt.Pos,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
   F.Burst(Bolt.Pos,4,true);
   if(Bolt.Orb)F.Recycle(Bolt.Orb);
   F.Bolts.RemoveAtSwap(I);++Saved;++Hits;
  }
  const int Mag=F.P->Magazine();
  if(F.Ammo<Mag&&F.Reload<=0&&F.Swap<=0){
   F.Ammo=FMath::Min(Mag,F.Ammo+FMath::Max(1,FMath::RoundToInt(.12f*Mag)));
   F.Mags.Add(F.P->Equipped,F.Ammo);
  }
 }else if(N==9){
  F.Turbo=FMath::Max(F.Turbo,2.95f);
  F.HeroCD=FMath::Max(0.f,F.HeroCD-2.2f);
 }else if(N==10){
  const float Max=F.P->MaxHP();
  F.HP=FMath::Min(Max,F.HP+.07f*Max);
  F.Shield=FMath::Max(F.Shield,.08f*Max);
 }else{
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+18.f);
  int Former=-1;
  for(int K=0;K<2;++K){
   const int School=F.P->SpellSlot(K);
   if(School<0||School==Former||School>=int(UE_ARRAY_COUNT(F.Magic.Cooldown)))continue;
   Former=School;auto& CD=F.Magic.Cooldown[School];CD=FMath::Max(0.f,CD-1.45f);
  }
 }
 F.Flare(Loc-FVector(0,0,77),Tint,61,.48f,2,4.2f,true);
 FluxSoundAtGain(F.GetWorld(),N>=8?A::Sound(N+A::Page,1):1710+N,.57f);
 auto& Kit=F.Ward.Kit;
 Kit.Notice=FString::Printf(TEXT("%s    /    CAPE ART"),ANSI_TO_TCHAR(A::Arts[N]));
 Kit.Until=F.Age+1.7f;
}
FString FWeave::Strip(const AField& F)const
{
 if(!F.P)return {};
 const int K=FluxAttire::Cape(F.P->Attire.At(FluxAttire::Cloak));
 if(K<0)return {};
 if(Held==K)return TEXT("HOLD   /   UNFURL");
 const float Cool=FMath::Max(0.f,Rest-F.Age);
 if(Cool>0&&F.DashCD>0)return FString::Printf(TEXT("DASH %.1f  CAPE %.1f"),F.DashCD,Cool);
 if(Cool>0)return FString::Printf(TEXT("B / CTRL   CAPE %.1f"),Cool);
 if(F.DashCD>0)return FString::Printf(TEXT("DASH + CAPE   %.1f"),F.DashCD);
 return TEXT("HOLD B / CTRL   CAPE");
}
void FWeave::Display(AField& F)
{
 if(Held>=0&&(!Equipped(F)||!Cloth::RealTime(F)))Held=-1;
 if(!Moving)return;
 const float T=(F.Age-Started)/.73f;
 if(!Equipped(F)||T>=1.f||T<0||!Cloth::RealTime(F)){
  if(Mesh.IsValid())Mesh->SetVisibility(false);
  Moving=false;
  return;
 }
 Shade(F,Color,T);
}
}
