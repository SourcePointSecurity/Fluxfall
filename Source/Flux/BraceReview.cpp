#include "Outlands.h"
#if !UE_BUILD_SHIPPING
#include "OutlandsPrivate.h"
#include "Field.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "ProceduralMeshComponent.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Exact projected triangle distance for the nonshipping shoulder study.
// The runtime uses the cheap envelope and collision probes, never this scan.
namespace BraceReview
{
static double Segment(FVector2D A,FVector2D B)
{
    const FVector2D E=B-A;
    const double Size=E.SizeSquared();
    const double T=Size<1.e-12?0.:FMath::Clamp(-(E|A)/Size,0.,1.);
    return (A+E*T).SizeSquared();
}
static double Triangle(FVector2D A,FVector2D B,FVector2D C)
{
    const double AB=A^B,BC=B^C,CA=C^A;
    if((AB>0.&&BC>0.&&CA>0.)||(AB<0.&&BC<0.&&CA<0.))return 0.;
    return FMath::Min3(Segment(A,B),Segment(B,C),Segment(C,A));
}
static double Space(AActor& Rig,const FMinimalViewInfo& Camera,FVector AimAt,int64& Faces)
{
    const FVector Origin=Camera.Location;
    const auto Turn=(AimAt-Origin).Rotation().Quaternion().Inverse();
    const double Zoom=.5/FMath::Tan(double(Camera.FOV)*PI/360.);
    double Best=1.;
    TInlineComponentArray<UProceduralMeshComponent*> Parts(&Rig);
    TArray<FVector2D> XY;
    for(auto* Part:Parts)
    {
        if(!Part||!Part->IsVisible()||Part->bHiddenInGame)continue;
        const FTransform World=Part->GetComponentTransform();
        for(int32 K=0;K<Part->GetNumSections();++K)
        {
            const auto* Section=Part->GetProcMeshSection(K);
            if(!Section||!Section->bSectionVisible)continue;
            XY.Reset(Section->ProcVertexBuffer.Num());
            for(const auto& V:Section->ProcVertexBuffer)
            {
                const FVector X=Turn.RotateVector(World.TransformPosition(FVector(V.Position))-Origin);
                XY.Emplace(X.Y/FMath::Max(X.X,1.),X.Z/FMath::Max(X.X,1.));
            }
            const auto& FacesAt=Section->ProcIndexBuffer;
            for(int32 I=2;I<FacesAt.Num();I+=3)
            {
                ++Faces;
                Best=FMath::Min(Best,Triangle(XY[FacesAt[I-2]],XY[FacesAt[I-1]],XY[FacesAt[I]]));
            }
        }
    }
    return FMath::Sqrt(Best)*Zoom;
}
}

void FOutlands::ReviewBrace(AField& F,APlayerController& PC)
{
    auto& S=*State;
    auto& P=*F.P;
    struct FCase
    {
        TWeakObjectPtr<AField> Owner;
        int32 Tick=0,Shots=0,Blocked=0,Close=0,Pairs=0,Casts=0,Arches=0,Mask=0;
        int64 Faces=0;
        double Worst=1.,Gap=0.,Wide=0.;
        int32 Pilot=-1,Key=-1;
        bool Stop=false;
    };
    static FCase R;
    if(R.Owner.Get()!=&F){R=FCase{};R.Owner=&F;}
    if(R.Stop)return;
    const int N=R.Tick%24;
    const int I=R.Tick/24;
    auto Need=[&](bool OK,const TCHAR* Why)
    {
        if(OK)return true;
        F.TrialFail=R.Stop=true;
        UE_LOG(LogTemp,Error,TEXT("BraceReview FAIL %s pilot=%d sample=%d pairs=%d gap=%.4f worst=%.6f id=%d key=%d blocked=%d close=%d"),
            Why,I,N,R.Pairs,R.Gap,R.Worst,R.Pilot,R.Key,R.Blocked,R.Close);
        FPlatformMisc::RequestExit(false);
        return false;
    };
    const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicSightline"));
    const bool Photos=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    if(I==60)
    {
        if(FScreenshotRequest::IsScreenshotRequested())return;
        if(!Need(R.Pairs==60*21&&R.Casts==180&&R.Arches==360&&R.Faces>2000000&&
            !P.SaveRevision()&&R.Shots==(Photos?12:0)&&R.Mask==15&&
            (Original||(R.Blocked==0&&R.Close==0&&R.Wide>.05)),TEXT("full-body grip and sight margins")))return;
        R.Stop=true;
        UE_LOG(LogTemp,Display,TEXT("BraceReview complete PASS classic=%d pilots=60 stances=1440 paired=%d casts=%d swaps=%d faces=%lld min=%.6f id=%d key=%d gap=%.5f blocked=%d near=%d adjustment=%.2f shots=%d writes=0"),
            int(Original),R.Pairs,R.Casts,R.Arches,(long long)R.Faces,R.Worst,R.Pilot,R.Key,R.Gap,R.Blocked,R.Close,R.Wide,R.Shots);
        FPlatformMisc::RequestExit(false);
        return;
    }
    F.HP=P.MaxHP();
    F.Fire=F.Kick=F.Swap=F.Rebound=F.Reload=F.Cast=F.ToastTime=0;
    F.Aim=(N<4||N>=20)?0.f:1.f;
    F.BlockTrigger=true;
    if(N==0)
    {
        P.Hero=I;
        P.QuickEnabled=false;
        S.Clearance=0.;
        S.Arm=1.;
        S.FocusInverse=0.;
        S.Relief=FVector2D::ZeroVector;
    }
    const double Pitch=N<2?0.:N==2?36.:N==3?-31.:N==6||N==16?-23.:N==7||N==17?27.:0.;
    const float Load=N>15&&N<21?(N-15)*.17f:0.f;
    const float Cast=N>20?N==22?1.f:.45f:0.f;
    const float Duck=N==20?1.f:0.f;
    const bool Arc=N>=8&&N<14;
    if(Arc)++R.Arches;
    S.Shoulder=N<8?1.:N>=14?-1.:FMath::Cos((N-7)*PI/7.);
    S.Duck=Duck;
    S.CameraDt=1.f/30.f;
    const FRotator Direction(Pitch,F.GetControlRotation().Yaw,0.);
    PC.SetControlRotation(Direction);
    const FVector Feet=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const FVector Travel=Direction.RotateVector(FVector(N==2?370.:0.,N==3?-320.:0.,0));
    S.Rig.Pose(F,I,P.Gun().Model,Feet,Direction,Travel,1.f/30.f,Duck,F.Aim,Load,N==6?.8f:0.f,Cast,false,N==20);
    bool Both=false;
    if(!Need(S.Rig.Gloves(R.Gap,Both)&&Both==(Cast==0.f),TEXT("palm and trigger contacts")))return;
    if(Both)++R.Pairs;else ++R.Casts;
    FMinimalViewInfo V,Again;
    F.CalcCamera(1.f/30.f,V);
    F.CalcCamera(1.f/30.f,Again);
    if(!Need(!S.RigHidden&&V.Location.Equals(Again.Location,.005)&&V.Rotation.Equals(Again.Rotation,.005)&&
        (F.GetControlRotation().Vector()|(S.AimAt-F.Eye->GetComponentLocation()).GetSafeNormal())>.9999,
        TEXT("stable converged camera")))return;
    R.Wide=FMath::Max(R.Wide,S.Clearance);
    // Measure the stationary sight on each shoulder, plus both points where
    // the operator settles the stock and reaches for the magazine.
    if(N==1||N==5||N==15||N==19)
    {
        const double Margin=BraceReview::Space(*S.Rig.Actor(),V,S.AimAt,R.Faces);
        if(!Need(FMath::IsFinite(Margin),TEXT("measurable geometry")))return;
        R.Mask|=N==1?1:N==5?2:N==15?4:8;
        if(Margin<R.Worst){R.Worst=Margin;R.Pilot=I;R.Key=N;}
        R.Blocked+=int(Margin<.0001);
        R.Close+=int(Margin<.009);
        if(Margin<.025)UE_LOG(LogTemp,Display,TEXT("BraceReview close pilot=%d sample=%d margin=%.6f adjust=%.2f"),I,N,Margin,S.Clearance);
    }
    if(Photos&&((N==5&&(I==0||I==1||I==3||I==13||I==22||I==49))||
        (N==15&&(I==5||I==37||I==59))||(N==19&&I==11)||(N==22&&I==47)||(N==20&&I==56)))
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
             FString::Printf(TEXT("Brace%02d_%02d.png"),I,N),false,false);
        ++R.Shots;
    }
    ++R.Tick;
}
#endif
