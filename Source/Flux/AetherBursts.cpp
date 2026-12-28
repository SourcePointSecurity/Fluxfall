#include "AetherBursts.h"
#include "Field.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace AetherFX
{
 static const TCHAR* const Tags[]={
  TEXT("Lock"),TEXT("Vent"),TEXT("Receipt"),TEXT("Fence"),TEXT("Parry"),
  TEXT("Press"),TEXT("Anvil"),TEXT("Bank"),TEXT("Shear"),TEXT("Shatter"),
  TEXT("Skip"),TEXT("Crit"),TEXT("Bloom"),TEXT("Spark"),TEXT("Coal"),TEXT("Ice"),
  TEXT("Mote"),TEXT("Brine"),TEXT("Thorn"),TEXT("Sun")
 };
 static_assert(UE_ARRAY_COUNT(Tags)==Count);
 static bool Enabled(const AField& F)
 {
  return F.OutputCab.Applied.Flash==100&&F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0;
 }
}

void FAetherBursts::Load(AField& F)
{
 Clear();Loaded=0;F.AetherArt.Reset();
 if(!FApp::CanEverRender()||!F.GetWorld()||F.GetWorld()->GetNetMode()==NM_DedicatedServer||
    FParse::Param(FCommandLine::Get(),TEXT("nullrhi"))||
    FParse::Param(FCommandLine::Get(),TEXT("ClassicMotes")))return;
 F.AetherArt.Reserve(AetherFX::Count);
 for(const TCHAR* Tag:AetherFX::Tags)
 {
  const FString Path=FString::Printf(TEXT("/Game/Finish/NS_Aether%s.NS_Aether%s"),Tag,Tag);
  UNiagaraSystem* Asset=LoadObject<UNiagaraSystem>(nullptr,*Path,nullptr,LOAD_NoWarn);
  F.AetherArt.Add(Asset);
  if(Asset)++Loaded;
 }
 Active.Reserve(AetherFX::MaxSlots);
}

void FAetherBursts::Release(int32 Slot)
{
 const FLease Item=Active[Slot];
 Active.RemoveAtSwap(Slot,1,EAllowShrinking::No);
 Live-=Item.Cost;
 if(UNiagaraComponent* Component=Item.Component.Get())
 {
  // We hold manual leases and never retain a reference after returning it.
  if(Component->IsActive())Component->DeactivateImmediate();
  if(!IsValid(Component))return;
  if(Component->PoolingMethod==ENCPoolMethod::ManualRelease&&Component->GetWorld())
   Component->ReleaseToPool();
  else if(Component->PoolingMethod==ENCPoolMethod::None)
   Component->DestroyComponent();
 }
}

void FAetherBursts::Clear()
{
 while(!Active.IsEmpty())Release(Active.Num()-1);
 Limit={};Live=0;
}

void FAetherBursts::Tick(AField& F,float Dt)
{
 if(!Loaded)return;
 if(!AetherFX::Enabled(F))
 {
  if(Active.Num())Clear();
  return;
 }
 Limit.Next(Dt);
 for(int32 I=Active.Num()-1;I>=0;--I)
 {
  FLease& Item=Active[I];
  UNiagaraComponent* Part=Item.Component.Get();
  Item.Life-=Dt;
  if(!Part||Item.Life<=0||Part->IsComplete())Release(I);
 }
}

bool FAetherBursts::Emit(AField& F,AetherFX::ECue Cue,const FVector& At,const FVector& Axis)
{
 const int32 Index=int32(Cue);
 if(!Loaded||!F.Eye||!AetherFX::Enabled(F)||!Limit.Allow(Cue,Active.Num(),Live)||
    !F.AetherArt.IsValidIndex(Index)||!F.AetherArt[Index]||At.ContainsNaN()||Axis.ContainsNaN())return false;
 const FVector Ray=At-F.Eye->GetComponentLocation();
 if(!AetherFX::Visible(Ray.SizeSquared(),Ray|F.Eye->GetForwardVector()))return false;
 const FRotator Facing=Axis.IsNearlyZero()?FRotator::ZeroRotator:FRotationMatrix::MakeFromZ(Axis).Rotator();
 UNiagaraComponent* Part=UNiagaraFunctionLibrary::SpawnSystemAtLocation(&F,F.AetherArt[Index],At,Facing,
  FVector::OneVector,false,true,ENCPoolMethod::ManualRelease,true);
 if(!IsValid(Part))return false;
 FLease& Item=Active.AddDefaulted_GetRef();
 Item.Component=Part;Item.Cost=AetherFX::Price(Cue);Item.Life=1.45f;
 Live+=Item.Cost;Limit.Spend(Cue);
 if(Spawned<MAX_int32)++Spawned;
 return true;
}
