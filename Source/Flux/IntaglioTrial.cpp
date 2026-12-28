#include "Intaglio.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "UObject/Package.h"

void FluxIntaglioTrial(AField& F,float Previous)
{
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        int32 Checks=0,Views=0,Count=0,Award=INDEX_NONE,Serial=0,Uses=0,Peak=0;
        bool Over=false;
        TWeakObjectPtr<UProceduralMeshComponent> Initial;
        float HP=0;
    };
    static FRun S;
    if(S.Owner.Get()!=&F||Previous<=0){S={};S.Owner=&F;}
    if(S.Over)return;
    const auto* Flags=FCommandLine::Get();
    const float T=F.Clock;
    const bool Simple=FParse::Param(Flags,TEXT("SimpleDrops"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto End=[&](bool Good)
    {
        S.Over=true;
        F.TrialFail|=!Good;
        if(F.TrialFail)
        {
            UE_LOG(LogTemp,Error,TEXT("Intaglio complete FAIL checks=%d views=%d t=%.2f"),S.Checks,S.Views,T);
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("Intaglio complete PASS checks=%d views=%d receivers=%d peak=%d simple=%d saves=0"),
                S.Checks,S.Views,S.Count,S.Peak,int(Simple));
        }
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Good,const TCHAR* Why)
    {
        ++S.Checks;
        if(!Good)
        {
            UE_LOG(LogTemp,Error,TEXT("Intaglio FAIL %s t=%.3f peak=%d count=%d"),Why,T,S.Peak,S.Count);
            F.TrialFail=true;
        }
        return Good;
    };
    if(!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||F.TrialFail||!PC||!F.P||
       F.Dead||T>18||F.P->GetOuter()!=GetTransientPackage()||F.P->ReadOnly()||F.P->SaveRevision()||F.SaveFail||
       !FParse::Param(Flags,TEXT("FluxIntaglio"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
       !FParse::Param(Flags,TEXT("RenderOffscreen"))){End(false);return;}
    auto At=[&](float Stamp){return Previous<Stamp&&T>=Stamp;};
    auto Photo=[&](const TCHAR* Label)
    {
        ++S.Views;
        if(FParse::Param(Flags,TEXT("FluxShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                (FString(TEXT("Intaglio"))+Label+TEXT(".png")),false,false);
    };
    auto& P=*F.P;
    if(At(.18f))
    {
        F.Ready=true;P.CampaignSeed=F.Seed=757;P.Level=22;P.Wave=1;
        F.Sector();F.Spawn=999;F.Anomaly=0;F.ToastTime=0;F.Aim=0;
        for(auto& B:F.Bots)B.Stun=88;
        PC->SetControlRotation(FRotator(-7,0,0));
        S.HP=F.HP;
        F.OutputCab.Applied.Flash=100;
        Check(FIntaglio::Enabled()!=Simple&&F.Trails.IsEmpty(),TEXT("initial configuration"));
        Check(!F.Mint.Print(F,FVector::ZeroVector,-1)&&!F.Mint.Print(F,FVector::ZeroVector,P.GunCount()),TEXT("invalid"));
    }
    if(T<.25f)return;
    int32 Present=0;
    for(auto& Stamp:F.Mint.Slots)
    {
        auto* M=Stamp.Shape.Get();
        if(!M){Check(!Stamp.Serial,TEXT("no orphaned display"));continue;}
        if(!Check(!Simple&&M->IsRegistered()&&!M->IsCollisionEnabled()&&!M->GetGenerateOverlapEvents()&&
            !M->GetComponentTransform().ContainsNaN()&&!M->CanEverAffectNavigation(),TEXT("render only")))return;
        if(!M->IsVisible()){Check(!Stamp.Serial,TEXT("returned to pool"));continue;}
        ++Present;
        if(!Check(M->GetNumSections()==2&&Stamp.Serial&&Stamp.Dial.IsValid()&&Stamp.Enamel.IsValid()&&
            M->GetMaterial(0)==Stamp.Enamel.Get()&&M->GetMaterial(1)==Stamp.Dial.Get()&&
            Stamp.Enamel->GetBaseMaterial()->GetName()==TEXT("M_Intaglio")&&
            Stamp.Dial->GetBaseMaterial()->GetName()==TEXT("M_AssayDial"),TEXT("two materials")))return;
        const auto* Part=M->GetProcMeshSection(0);
        if(!Check(Part&&!Part->bEnableCollision&&Part->ProcVertexBuffer.Num()<=672&&
            Part->ProcIndexBuffer.Num()<=4128&&Part->ProcIndexBuffer.Num()>12,TEXT("geometry budgets")))return;
        const auto* Found=F.Trails.FindByPredicate([&](const auto& Item){return Item.Serial==Stamp.Serial;});
        if(!Check(Found&&Found->Shown&&Stamp.Receiver==Found->Receiver,TEXT("matches receipt")))return;
        FLinearColor Tint,Phase;
        Check(Stamp.Enamel->GetVectorParameterValue(FMaterialParameterInfo(TEXT("AlloyTint")),Tint)&&
            Tint.Equals(Found->Tint),TEXT("correct rarity color"));
        Check(Stamp.Dial->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Progress")),Phase)&&
            Phase.R>=0&&Phase.R<=1&&Phase.B==Found->Tier&&Phase.G>=0&&Phase.G<=1,TEXT("bounded life"));
    }
    S.Peak=FMath::Max(S.Peak,Present);
    if(At(.41f))
    {
        S.Award=P.RollLoot(true,VaultTrail::ESource::Furnaceback,4);
        if(!Check(S.Award>=0&&P.Owned.Contains(S.Award),TEXT("real hunt drop")))return;
        F.Prize(S.Award,{455,-98,82});
        S.Serial=P.Findings.Count;S.Uses=P.Owned.Num();
    }
    if(At(.86f))
    {
        if(!Check(Present==int(!Simple)&&F.Trails.Num()==1&&F.Trails[0].Id==S.Award,TEXT("drop in front")))return;
        S.Initial=F.Mint.Slots[0].Shape;
        Photo(TEXT("01Award"));
    }
    if(At(1.41f))Photo(TEXT("02Etch"));
    PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftTriggerAxis,
        T>=1.54f&&T<2.11f?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
    if(At(1.98f))
        Check(F.Aim>.78f&&!Present&&!F.Trails.IsEmpty()&&P.Owned.Contains(S.Award),TEXT("clear sight during active receipt"));
    if(At(3.37f))
    {
        Check(!Present&&F.Trails.IsEmpty()&&P.Owned.Contains(S.Award),TEXT("animation expiry retains weapon"));
        for(int I=0;I<4;++I)
        {
            P.Rolls[I].Quality=I*3+2;
            F.Mint.Print(F,FVector(618,-299+187*I,52+(I%2)*53),I);
        }
    }
    if(At(3.97f))
    {
        Check(Present==(Simple?0:4)&&F.Mint.Slots[0].Shape==S.Initial,TEXT("reused four slots"));
        Photo(TEXT("03Tiers"));
    }
    if(At(4.22f))F.OutputCab.Applied.Flash=0;
    if(At(4.52f))
    {
        for(auto& Stamp:F.Mint.Slots)if(Stamp.Serial)
        {
            FLinearColor Phase;
            Check(Stamp.Dial->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Progress")),Phase)&&Phase.G==0,TEXT("quiet option"));
        }
        Photo(TEXT("04Quiet"));
        F.Trails.Reset();
    }
    if(At(4.97f))
    {
        F.OutputCab.Applied.Flash=100;
        for(int32 J=0;J<16;++J)F.Mint.Print(F,{509.,-85.,71.},0);
        Check(!F.Mint.Print(F,{501.,0.,80.},0)&&F.Mint.Print(F,{501.,0.,80.},3)&&F.Trails.Num()==16,
            TEXT("rarity priority when full"));
    }
    if(At(5.27f))
    {
        Check(Present==(Simple?0:4)&&(Simple||F.Trails.Last().Shown),TEXT("highest rarity survived"));
        F.Trails.Reset();
        F.Mint.Print(F,{-465.,0.,83.},2);
        F.Mint.Print(F,F.GetActorLocation(),3);
    }
    if(At(5.53f))
    {
        Check(!Present,TEXT("near plane and rear frustum"));
        F.Trails.Reset();
        F.Prize(1,{554.,-113.,83.});
        F.Prize(2,{554.,-113.,84.});
    }
    if(At(6.14f))
    {
        Check(Present==(Simple?0:2)&&F.Trails.Num()==2&&FVector::Dist(F.Trails[0].Location,F.Trails[1].Location)>78.,
              TEXT("simultaneous pair"));
        Photo(TEXT("05Pair"));
    }
    if(T<6.82f)return;
    if(S.Count>0&&!Check(Present==int(!Simple)&&(Simple||F.Mint.Slots[0].Receiver==S.Count-1),TEXT("all receiver casts")))return;
    F.Trails.Reset();
    if(S.Count<62)
    {
        F.Mint.Print(F,{624.,-159.,84.},S.Award);
        F.Trails.Last().Receiver=S.Count++;
        return;
    }
    if(!Check(P.Owned.Num()==S.Uses&&P.Findings.Count==S.Serial&&P.Findings.At(0)&&P.Findings.At(0)->Id==S.Award&&P.Owned.Contains(S.Award)&&F.HP==S.HP,
        TEXT("no pickup economy or damage side effects")))return;
    F.Sector();
    Check(F.Trails.IsEmpty()&&!S.Initial.IsValid(),TEXT("retired on travel"));
    End(S.Views==5&&!P.SaveRevision());
}
#endif
