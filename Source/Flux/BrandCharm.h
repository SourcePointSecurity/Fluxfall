#pragma once
#include "CoreMinimal.h"
#include "TallyKinematics.h"
class AField;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

// A fixed five-part accessory on the main receiver. The active weapon
// controls visibility, including both frames of the dual-pistol setup.
struct FBrandCharm
{
    void Suspend(){if(Kind)Hide();}
    void Pose(AField& F,float Dt);
#if !UE_BUILD_SHIPPING
    bool Valid(const AField& F) const;
    bool Shown() const;
    const UProceduralMeshComponent* Component(int32 I)const;
    int32 Marks()const{return Rank;}
    int32 MountMode()const{return Configuration;}
    WeatherTally::FReading Motion()const{return PoseNow;}
#endif
private:
    TWeakObjectPtr<UProceduralMeshComponent> Part[5];
    TWeakObjectPtr<UMaterialInstanceDynamic> Lamp[3],Band[3];
    WeatherTally::FPendulum Swing;
    WeatherTally::FReading PoseNow;
    int32 Kind=0,Rank=0,Receiver=INDEX_NONE,Configuration=INDEX_NONE,WeaponId=INDEX_NONE;
    uint32 Epoch=0;
    double Lit=-1;
    bool Complete=false,Dim=false;
    void Fit(AField& F,int32 Next);
    void Hide();
};
