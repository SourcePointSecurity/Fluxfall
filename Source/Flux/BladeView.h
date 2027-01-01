#pragma once
#include "CoreMinimal.h"
#include "ArmatureRig.h"

class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USceneComponent;

// All attachments belong to AField and use camera-local coordinates (cm).
// Playback spans one attack, including recovery. Tick on inactive frames too.
struct FFluxBladeView
{
 // Remove the previous presentation offset before sockets feed gameplay.
 void RestoreWeapon(AField& Field);
 void Tick(AField& Field,float Dt,int32 Id,float Playback,int32 ComboIndex,bool Heavy,bool Active);
 static const TCHAR* Asset(int32 Id);
 static constexpr float Contact(bool Heavy){return Heavy?.58f:.42f;}
 bool Visible()const{return Drawn;}
 bool Holstered()const{return !Hidden.IsEmpty();}
 int32 Model()const{return Current;}
#if !UE_BUILD_SHIPPING
 bool CheckArmature(int Id,bool Shaded)const;
 int LinkCount()const{return Links.Count;}
 int32 Prepared=0,Cancelled=0;
 double PrepareMS=0,FirstMS=0;
#endif
private:
 Armature::FRig Links;
 TWeakObjectPtr<UProceduralMeshComponent> Body,Fist,Cuff,Wake,Lowered;
 TWeakObjectPtr<UMaterialInstanceDynamic> Lamp,Trail,GloveLight,CuffLight;
 FTransform Baseline,Presented;
 TArray<TWeakObjectPtr<USceneComponent>> Hidden;
 int32 Current=INDEX_NONE,Serial=INDEX_NONE,FirstHits=0;
 int32 Watch=INDEX_NONE,Preparing=INDEX_NONE,PrepareStep=0;
 float Quiet=0;
 bool ReplaceHands=true;
 bool Drawn=false,Linked=false,ContactSampled=false;
 void ShowWeapon();
 void Stow(AField& Field,float Phase,float Motion,bool Continue);
 void Hide(AField& Field);
 bool Bind(AField& Field,int32 Id,bool OnePiece=false);
 void Prepare(AField& Field,float Dt);
 void RenderWake(int32 Id,float Phase,int32 Combo,bool Heavy,float Motion,float Flash,bool Impact);
};
