#include "FluxGlassHUD.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "LensAssembly.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UnrealClient.h"

void FluxGlassTrial(AField& F,float Previous)
{
    struct FRun
    {
        TWeakObjectPtr<AField> Field;
        bool Done=false;
        int Checks=0,Near=0,Far=0,Shots=0,Ammo=0;
    };
    static FRun Run;
    if(Run.Field.Get()!=&F||Previous<=0){Run={};Run.Field=&F;}
    if(Run.Done)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const auto* Flags=FCommandLine::Get();
    const bool Classic=FOpticMount::Classic();
    static constexpr int Frames[]={1,0,5,1,0,5,0,5,1,0};
    constexpr int N=UE_ARRAY_COUNT(Frames);
    constexpr float Start=.35f,Period=1.88f,Wrap=Start+.01f+Period*N;
    auto End=[&](bool Good){
        Run.Done=true;F.TrialFail|=!Good;
        if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("Glass complete FAIL checks=%d t=%.2f"),Run.Checks,F.Clock);}
        else{UE_LOG(LogTemp,Display,TEXT("Glass complete PASS checks=%d near=%d far=%d shots=%d classic=%d"),
            Run.Checks,Run.Near,Run.Far,Run.Shots,Classic);}
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Automation||F.Story||F.Practice||F.Proof.Active||!PC||!F.P||!F.Eye||
        F.P->GetOuter()!=GetTransientPackage()||F.P->SaveRevision()||F.P->ReadOnly()||F.SaveFail||F.Dead||
        F.Clock>Wrap+1.f||F.TrialFail||!FParse::Param(Flags,TEXT("FluxGlass"))||
        !FParse::Param(Flags,TEXT("NoGamepad"))||!FParse::Param(Flags,TEXT("RenderOffscreen")))
    {End(false);return;}
    auto& P=*F.P;
    auto& Zoom=F.Optic;
    auto At=[&](float T){return Previous<T&&F.Clock>=T;};
    auto Check=[&](bool Good,const TCHAR* Label){
        ++Run.Checks;
        if(!Good)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Glass FAIL %s t=%.2f model=%d aim=%.4f view=%.4f high=%d fitted=%d"),
                Label,F.Clock,P.Gun().Model,F.Aim,Zoom.View,Zoom.Ring.High,FluxGlass::Selected(P,P.Equipped));
        }
        return Good;
    };
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Button=[&](FKey Key,float T){
        if(At(T)||At(T+.073f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(T)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](FKey Key,bool On){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,On?1.f:0.f,F.Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Snap=[&](int Id,const TCHAR* Stage){
        ++Run.Shots;
        if(FParse::Param(Flags,TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                FString::Printf(TEXT("Glass%02d%s.png"),Id,Stage),false,false);
    };
    F.Ready=true;F.Spawn=999;F.Left=99;F.BossPending=F.HasBoss=false;
    if(At(.16f))
    {
        P.CampaignSeed=F.Seed=757;P.PrismMask=255;P.Level=19;P.PetSlot=0;
        F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Tune[5]=0;
        if(!Check(F.Bots.Num()>0,TEXT("live lane")))return;
        auto& Target=F.Bots[0];
        Target.Stun=99;Target.Attack=99;Target.HP=Target.Max=1.e6f;
        Target.Pos=Target.Prev=F.Nav.OnFloor(FVector(920,0,0));
        Target.Turn=180;F.Anim(Target,.016f,0);
    }
    auto Mounted=[&](int Scope,int Rail,const FColor* Lamp=nullptr){
        TInlineComponentArray<UProceduralMeshComponent*> Pieces;
        F.GetComponents(Pieces);
        const auto& Plan=FluxGlass::Assemblies[Scope-1];
        UProceduralMeshComponent *Housing=nullptr,*Index=nullptr;
        for(auto* Piece:Pieces)
        {
            if(!Piece->IsVisible()||!Piece->GetNumSections())continue;
            const bool Hand=Piece->ComponentHasTag(TEXT("OutriderIndex"));
            if(!Hand&&!Piece->ComponentHasTag(TEXT("OutriderSight")))continue;
            const auto* Section=Piece->GetProcMeshSection(0);
            const int32 Faces=Hand?Plan.Total-Plan.Fixed:728+(Rail?0:Plan.Fixed);
            if(!Section||Section->ProcIndexBuffer.Num()!=3*Faces||Piece->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
                Piece->CastShadow||Piece->GetGenerateOverlapEvents()||Piece->GetAttachParent()!=F.Weapon.Get())return false;
            if(Lamp&&!Section->ProcVertexBuffer.ContainsByPredicate([&](const auto& V){return V.Color==*Lamp;}))return false;
            if(Hand)Index=Piece;else Housing=Piece;
        }
        if(!Housing||Rail)return Housing&&!Index;
        if(!Index||Index->IsFirstPersonRelevant()!=Housing->IsFirstPersonRelevant())return false;
        const auto Offset=Index->GetRelativeLocation()-Housing->GetRelativeLocation();
        const double Fraction=F.Tune[6]>.01f?FluxOptics::Ease(Zoom.Ring.Mix):(Zoom.Ring.High?1.:0.);
        const double Roll=Index->GetRelativeRotation().Roll;
        if(Plan.Travel<0.)return Offset.IsNearlyZero(.001)&&FMath::Abs(Roll-Plan.Travel*Fraction)<.01;
        return Offset.Size2D()<.001&&FMath::Abs(Roll)<.001&&
            (Fraction<.001?FMath::Abs(Offset.Z)<.001:Offset.Z>.25*Fraction&&Offset.Z<1.8*Fraction);
    };
    static_assert(UE_ARRAY_COUNT(FluxGlass::Assemblies)==FluxGlass::Count);
    for(int I=0;I<N;++I)
    {
        const float T=Start+Period*I;
        const int Scope=I<8?I+1:I==8?2:8;
        const int Pattern=I<8?I+1:I==8?7:1;
        const int Tint=I<8?((I+2)%8)+1:I==8?1:5;
        const int Rail=I<8?0:I==8?1:3;
        if(At(T))
        {
            int Id=INDEX_NONE;
            for(int Gun=0;Gun<P.GunCount();++Gun)if(P.Gun(Gun).Model==Frames[I]){Id=Gun;break;}
            if(!Check(Id!=INDEX_NONE&&F.Bots.Num()>0,TEXT("weapon available")))return;
            P.Owned.AddUnique(Id);P.Equipped=Id;
            if(P.PrismKit(Id)!=Rail)P.PrismFit(Id,Rail);
            if(!Check(FluxGlass::TrialFit(P,Id,Scope,Pattern,Tint)&&
                FluxGlass::Selected(P,Id)==Scope&&FluxGlass::Pattern(P,Id)==Pattern&&FluxGlass::Color(P,Id)==Tint,
                TEXT("fit through Gunsmith")))return;
            F.Equip();F.FillMag();Run.Ammo=F.Ammo;
            F.Aim=F.Swap=F.Cast=F.Kick=F.Reload=F.Fire=F.Landing=0.f;
            F.Drift=F.Stick=FVector2D::ZeroVector;
            PC->SetControlRotation((F.Bots[0].At(121)-F.Eye->GetComponentLocation()).Rotation());
            Check(!Zoom.Ring.High&&P.PrismKit(Id)==Rail,TEXT("fresh zoom and rail"));
        }
        if(F.Clock<T||F.Clock>=T+1.85f)continue;
        const float U=F.Clock-T;
        Axis(EKeys::Gamepad_LeftTriggerAxis,U>.15f&&U<1.41f);
        Axis(EKeys::Gamepad_RightTriggerAxis,I==1&&U>1.25f&&U<1.31f);
        Button(I%2?EKeys::T:EKeys::Gamepad_LeftThumbstick,T+.72f);
        const bool Before=At(T+.62f),After=At(T+1.15f);
        if(Before||After)
        {
            Check(F.Aim>.992f&&!F.Menu&&!F.PadFeel.Sprinting&&Zoom.Ring.High==(After&&!Classic)&&
                F.Sights.Ready()!=Classic&&F.Ammo==Run.Ammo,TEXT("input reaches optics"));
            if(!Classic)
            {
                const auto& Lens=FluxGlass::Objective(Scope);
                const double Wanted=After?Lens.High:Lens.Low;
                const double Actual=FluxGlass::Apparent(F.Eye->FieldOfView);
                Check(FMath::Abs(Actual-Wanted)<.03*Wanted,TEXT("true optical power"));
                const auto Position=F.Eye->GetComponentTransform().InverseTransformPosition(F.Sights.Center());
                const auto Radius=(F.Sights.Rim()-F.Sights.Center()).Size();
                Check(Position.X>8.&&FMath::Sqrt(Position.Y*Position.Y+Position.Z*Position.Z)<.2*Radius,
                    TEXT("aperture centered"));
                Check(Mounted(Scope,Rail),TEXT("correct sight housing, calibrated moving indicator, no shadow or collision"));
                if(Lens.Range)
                {
                    const float Meter=FluxGlass::Meter(F);
                    Check(Meter>6.f&&Meter<10.f,TEXT("visible target distance"));
                }
            }
            if(Before)++Run.Near;else ++Run.Far;
            Snap(I+1,Before?TEXT("Near"):TEXT("Far"));
        }
        if(I==4&&At(T+1.25f))
        {
            AActor* Wall=F.GetWorld()->SpawnActor<AActor>();
            if(!Check(IsValid(Wall),TEXT("cover fixture")))return;
            auto* Block=NewObject<UBoxComponent>(Wall);
            Wall->SetRootComponent(Block);
            Block->SetBoxExtent(FVector(20,600,480));
            Block->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Block->SetCollisionResponseToAllChannels(ECR_Ignore);
            Block->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Block->SetGenerateOverlapEvents(false);Block->RegisterComponent();
            Wall->SetActorLocation(FVector(425,0,145));
            const float Meter=FluxGlass::Meter(F);
            Wall->Destroy();
            Check(Meter>3.9f&&Meter<4.3f,TEXT("range stops at first wall"));
        }
        if(At(T+1.80f))
        {
            Check(F.Aim<.02f&&FMath::Abs(F.Eye->FieldOfView-94.f)<1.1f,TEXT("return to hip"));
            Check(I==1?F.Ammo<Run.Ammo:F.Ammo==Run.Ammo,TEXT("only intended trigger consumes ammo"));
            if(I==1&&!Classic)
            {
                // Change a sight, then only its lamp. No Equip or render
                // update between Apply and inspection. Preserve a live reload.
                const int Gun=P.Equipped,Remaining=F.Ammo;
                const int64 Original=P.Bench.Get(Gun);
                const float Load=F.Reload=P.ReloadTime()*.52f;
                const float Fire=F.Fire=P.IntervalFor(Gun)*.35f;
                F.BenchDesk.Gun=Gun;
                F.ReloadMag->SetVisibility(true);
                const auto Sniper=BenchRules::Set(Original,BenchRules::Optic,8);
                F.BenchDesk.Apply(F,Sniper);
                Check(Mounted(8,0)&&F.Sights.Ready(),TEXT("same receiver now carries scope"));
                const FColor Gold(255,161,9,229);
                F.BenchDesk.Apply(F,BenchRules::Set(Sniper,BenchRules::Tint,2));
                Check(Mounted(8,0,&Gold),TEXT("new pigment reaches physical sight"));
                F.BenchDesk.Apply(F,Original);
                Check(Mounted(Scope,0)&&P.Equipped==Gun&&Remaining==F.Ammo&&F.ReloadMag->IsVisible()&&
                    F.ReloadMag->GetNumSections()>0&&F.Swap<=0&&FMath::IsNearlyEqual(F.Reload,Load)&&
                    FMath::IsNearlyEqual(F.Fire,Fire),TEXT("reinstall preserves reload, fire timer and magazine"));
                F.Reload=F.Fire=0;
            }
        }
    }
    if(At(Wrap))End(Run.Near==N&&Run.Far==N&&Run.Shots==2*N);
}
#endif
