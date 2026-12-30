#include "Broadside.h"
#include "Field.h"
#include "BlastCue.h"
#include "RailArt.h"
#include "AudioFX.h"
#include "Type.h"
#include "StormPennantClock.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace FluxContact {bool Path(AField*,FVector,FVector);}

void FBroadside::Begin(AField& F,FHostile& B)
{
    if(!F.P||B.Type!=F.BossType||!Broadside::Eligible(F.P->Wave,F.P->JourneyId,F.Opening.Siege.Enabled,F.HasBoss))return;
    Drive.Begin(uint32(F.LayoutSeed),B.Type);
    Previous=F.GetActorLocation();
    const float Rated=F.P->DPSFor(F.P->Equipped);
    B.HP=B.Max=Broadside::OpeningHull(F.P->JourneyId,B.Max,Rated);
    // Actor-owned parts follow their host through remove-at-swap and sector
    // teardown. A failed cosmetic load keeps all input, damage and HUD intact.
    if(!IsValid(B.Actor)||!B.Actor->GetRootComponent())return;
    for(int I=0;I<2;++I){
        auto* Part=NewObject<UProceduralMeshComponent>(B.Actor);
        Part->SetupAttachment(B.Actor->GetRootComponent());
        Part->SetAbsolute(true,true,true);
        Part->SetVisibility(false);
        Part->SetWorldLocation(B.At(120));
        Part->ComponentTags.Add(TEXT("BroadsideVane"));
        auto* Light=RailArt::Load(Part,TEXT("broadside_vane"),FLinearColor(.16f,.60f,.61f),0,false);
        if(!Light){Part->DestroyComponent();continue;}
        Part->RegisterComponent();
        Wings[I]=Part;Lamps[I]=Light;
    }
}

float FBroadside::Hit(const AField& F,float Damage,float HullHP)
{
    // Live combat timers are set at the source of a shot, swing, Nova,
    // cast or operator power. Passive damage cannot loop the heat bonus.
    return Drive.Power(Damage,HullHP,F.Fire>0||F.Blades.Applying||F.InNova||F.Cast>0||F.LastCast>0);
}

void FBroadside::Finish()
{
    // The detached death pose can outlive this fight. Retire absolute mounts
    // before the body is handed to the wreck animation.
    for(auto& Wing:Wings){
        if(Wing.IsValid())Wing->DestroyComponent();
        Wing.Reset();
    }
    for(auto& Light:Lamps)Light.Reset();
}

void FBroadside::Tick(AField& F,const FHostile& B,float Dt)
{
    if(!Drive.Enabled||!F.Eye)return;
    const FVector Here=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation();
    const FVector Ray=B.At(116)-Eye;
    const bool Sight=!B.Cloaked&&!B.Actor->IsHidden()&&(F.Eye->GetForwardVector()|Ray.GetSafeNormal())>.54&&
        (FluxContact::Path(&F,Eye,B.At(116))||FluxContact::Path(&F,Eye,B.At(154)));
    const FVector Right=F.Eye->GetRightVector().GetSafeNormal2D();
    const float Delta=float((Here-Previous)|Right);
    Previous=Here;
    const int Phase=Drive.Round;
    const bool Trigger=Drive.Advance(Dt,B.HP/FMath::Max(1.f,B.Max),Sight,Delta);
    const bool Call=Sight&&!Drive.Prompted&&!Drive.Spent()&&Drive.Open<=0;
    if(Call){
        Drive.Prompted=true;
        FluxSoundAtGain(F.GetWorld(),Drive.Side()<0?1160:1161,.57f);
    }
    if(Trigger){
        FluxSoundAtGain(F.GetWorld(),1162,.55f);
        if(F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>=100){
            for(const auto& Piece:Wings)if(Piece.IsValid()&&Piece->IsVisible())
                F.Flare(Piece->GetComponentLocation(),FLinearColor(.12f,1.6f,1.4f),96,.26f,2,1.15f);
        }
    }else if(Phase!=Drive.Round&&Sight&&!Call)FluxSoundAtGain(F.GetWorld(),1163,.38f);
    Pose(F,B);
}

void FBroadside::Pose(AField& F,const FHostile& B)
{
    const auto Mount=StormPennantMotion::Socket(B.Type);
    const FVector Eye=F.Eye->GetComponentLocation(),Hub=B.At(Mount.Height);
    const FVector To=Hub-Eye,Across=FVector::CrossProduct(FVector::UpVector,To.GetSafeNormal2D());
    const float Range=float(To.Size2D());
    const float Unit=FMath::Min(1.45f,FMath::Min(.91f*B.Scale,.00088f*Range));
    const bool Still=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<100;
    const bool Open=Drive.Open>0.f;
    const int Desired=Open?2:Drive.Spent()||FluxContact::Crossing(F)?0:Drive.Side();
    for(int I=0;I<2;++I){
        const int Sign=I?1:-1;
        auto* Part=Wings[I].Get();
        if(!Part)continue;
        const bool On=Open||Sign==Desired;
        if(Desired!=Lit&&Lamps[I].IsValid())Lamps[I]->SetVectorParameterValue(TEXT("Color"),
            Open?FLinearColor(.075f,1.71f,1.43f):On?FLinearColor(2.58f,1.34f,.19f):FLinearColor(.08f,.18f,.21f));
        const float Phase=Still?0.f:F.Age*2.9f;
        const float Bob=Still?0.f:FMath::Sin(Phase);
        const float Spread=Still?0.f:Open?18.f:7.f*FMath::Cos(Phase);
        const FVector Point=Hub+Across*Sign*(Mount.Span*B.Scale+Unit*(24.f+Spread))+FVector(0,0,Bob*7.f);
        const bool Show=Drive.Shown&&On&&Range>555&&
            FluxContact::Path(&F,Eye,Point)&&FluxContact::Path(&F,Hub,Point);
        if(Part->IsVisible()!=Show)Part->SetVisibility(Show);
        if(!Show)continue;
        // The authored vane points along local +Y. A half turn about X
        // reflects the chevrons without negative scales or mirrored normals.
        const float Roll=(I?180.f:0.f)+Sign*(Open?32.f:0.f)+Sign*Bob*8.f;
        const FQuat Facing=(Eye-Point).Rotation().Quaternion()*FRotator(0,0,Roll).Quaternion();
        Part->SetWorldLocationAndRotation(Point,Facing);
        Part->SetWorldScale3D(FVector(Unit*(Open?.88f:1.f)));
    }
    Lit=Desired;
}

void FBroadside::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
    if(!Drive.Enabled||F.Chart||!Drive.Shown||F.HP<=0)return;
    const bool Open=Drive.Open>0.f;
    const bool Hot=Drive.Hot();
    if(!Open&&Drive.Spent()&&!Hot)return;
    // Avoid contradicting the immediate direction out of the attack.
    if(!Open&&!Drive.Spent()&&FluxContact::Crossing(F))return;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    if(U<=0)return;
    const float Centre=Canvas.SizeX/(2.f*U);
    const float Y=177.f;
    const FLinearColor Ink(.004f,.014f,.03f,.92f),Gold(1.f,.67f,.19f),Ice(.13f,1.f,.84f),Grey(.28f,.42f,.51f);
    const auto Tint=Open||Drive.Spent()?Ice:Gold;
    auto Box=[&](float X,float V,float W,float H,FLinearColor C){
        HUD.DrawRect(C,(Centre+X)*U,(Y+V)*U,W*U,H*U);
    };
    const float Ratio=Open?Drive.Open/Broadside::Breach:Drive.Shift/Broadside::Travel;
    Box(-220,0,440,33,Ink);
    for(int I=0;I<3;++I){
        const bool Achieved=(Drive.Mask&(1<<I))!=0;
        Box(-206+13*I,12,9,8,Achieved?Ice:I==Drive.Round?Tint:Grey);
        if(!Achieved)Box(-204+13*I,14,5,4,Ink);
    }
    if(!Open&&!Drive.Spent()){
        const float Dir=float(Drive.Side());
        for(int I=0;I<2;++I){
            const float X=Centre+190.f+Dir*(I*12.f-4.f);
            for(int J:{-1,1})HUD.DrawLine((X-Dir*6.f)*U,(Y+15.f+J*6.f)*U,X*U,(Y+15.f)*U,Tint,3.f*U);
        }
    }
    FString Text;
    if(Open)Text=FString::Printf(TEXT("BROADSIDE   +%d%% DAMAGE   /   %.1fs"),Broadside::Bonus,Drive.Open);
    else if(Drive.Spent())Text=TEXT("HOT ARMOR   /   KEEP HITTING");
    else{
        Text=Drive.Side()<0?TEXT("HIT + STRAFE LEFT"):TEXT("HIT + STRAFE RIGHT");
        if(Hot)Text+=TEXT("   /   HOT ARMOR");
        else Text+=TEXT("   /   OPEN ARMOR");
    }
    FluxText(&Canvas,Text,Centre*U,(Y+5.f)*U,15.f*U,Tint,true);
    if(Ratio>0.f)Box(!Open&&Drive.Side()<0?220.f-440.f*Ratio:-220.f,30,440.f*Ratio,3,Tint);
}
