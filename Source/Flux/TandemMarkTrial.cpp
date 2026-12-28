#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FluxTandemMarkTrial(AField& F,float Previous)
{
    using Rig=FFluxHandRig;
    static TWeakObjectPtr<AField> Owner;
    static bool Done;
    static int32 Views,Checks;
    static TWeakObjectPtr<UProceduralMeshComponent> First;
    if(Previous<=0||Owner.Get()!=&F)
    {
        Owner=&F;Done=false;Views=Checks=0;First.Reset();
    }
    if(Done)return;
    const float T=F.Clock;
    auto End=[&](const TCHAR* Why)
    {
        if(Done)return;
        Done=true;
        if(Why)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("TandemMark FAIL %s at %.3f checks=%d views=%d"),Why,T,Checks,Views);
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("TandemMark complete PASS checks=%d views=%d"),Checks,Views);
        }
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||!F.P||F.TrialFail||T>11||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        End(TEXT("requires disposable rendered trial"));return;
    }
    auto& P=*F.P;
    auto& H=F.Hands;
    auto& D=H.Trophy;
    auto Check=[&](bool Pass,const TCHAR* Why){++Checks;if(!Pass)End(Why);return Pass;};
    auto At=[&](float When){return Previous<When&&When<=T;};
    auto Snap=[&](int32 Id,const TCHAR* What)
    {
        if(Done)return;
        ++Views;
        if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
        if(!Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("capture queue")))return;
        const FString Name=FString::Printf(TEXT("TandemMark%d%s.png"),Id,What);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
    };
    auto Visible=[&](){return D.Part(0)&&D.Part(1)&&D.Part(0)->IsVisible()&&D.Part(1)->IsVisible();};
    F.Ready=true;F.Spawn=999;F.BossPending=false;F.Left=9;F.HP=P.MaxHP();F.ToastTime=0;
    if(At(.05f))
    {
        for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();
        if(!Check(F.HandParts.Num()==Rig::Capacity,TEXT("hand components")))return;
        P.Level=150;P.Owned.AddUnique(0);P.Equipped=0;
        F.Aim=F.Cast=F.Swap=F.Reload=F.Kick=0;
        F.Equip();F.FillMag();F.Swap=0;
        P.PeakWins.SetNumZeroed(3);P.Tandem.Won.SetNumZeroed(3);P.Tandem.Best.SetNumZeroed(3);
        for(int32 I=0;I<3;++I)
        {
            P.PeakWins[I]=4; // Three qualifying wins, then the first Apex team clear.
            P.Tandem.Won[I]=1;
            P.Tandem.Best[I]=11;
        }
        P.PeakCrest=1;P.JourneyId=0;
        H.DebugPose(F,0,0,0);
        if(!Check(!Visible()&&D.Worn()==INDEX_NONE,TEXT("campaign exclusion")))return;
        P.JourneyId=1;P.Tandem.Won[0]=0;
        H.DebugPose(F,0,0,0);
        if(!Check(!Visible()&&D.Worn()==INDEX_NONE,TEXT("needs co-op clear in this zone")))return;
        P.Tandem.Won[0]=1;
    }
    for(int32 I=0;I<6;++I)
    {
        const float Start=.25f+I*1.15f;
        const int32 Z=I%3;
        const auto Gesture=Z==0?Rig::CastOpen:Z==1?Rig::Cup:Rig::Point;
        if(At(Start))
        {
            P.PeakCrest=Z+1;P.Tandem.Best[Z]=I>=3?12:11;
            P.Spec=Z;
            F.Aim=F.Reload=F.Cast=F.Swap=0;
            H.Move(F,0,.01f);
            H.Cue(Gesture);
            H.DebugPose(F,0,.24f,0);
            if(!Check(D.Worn()==I&&Visible(),TEXT("selected finish on extended palm")))return;
            if(!I)First=D.Part(0);
            if(!Check(First.Get()==D.Part(0),TEXT("bounded mesh reuse")))return;
            for(int32 J=0;J<2;++J)
            {
                auto* Part=D.Part(J);
                if(!Check(Part->GetAttachParent()==(J?D.Part(0):F.HandParts[Rig::LeftSleeve].Get())&&
                          !Part->IsCollisionEnabled()&&Part->IsRegistered()&&Part->GetNumSections()>=3,
                          TEXT("paired complete passive rig")))return;
            }
            const double Before=D.Part(1)->GetRelativeRotation().Yaw;
            H.DebugPose(F,0,.399f,0);
            H.DebugPose(F,0,.24f,0);
            if(!Check(FMath::IsNearlyEqual(Before,D.Part(1)->GetRelativeRotation().Yaw,.01),TEXT("timing repeatability")))return;
            F.Aim=1;H.DebugPose(F,0,0,0);
            if(!Check(!Visible(),TEXT("clear sight line")))return;
            F.Aim=0;H.Cue(Gesture);F.Cast=.4f;
        }
        if(At(Start+.17f))
        {
            if(!Check(Visible()&&D.Worn()==I,TEXT("live cast")))return;
            Snap(I,TEXT("Cast"));
        }
        if(At(Start+.48f))
        {
            F.Cast=F.Swap=0;
            F.Ammo=1;
            F.Reload=P.ReloadTime()*.78f;
        }
        if(T>=Start+.48f&&T<Start+.80f)F.Reload=P.ReloadTime()*.78f;
        if(At(Start+.68f))
        {
            if(!Check(Visible()&&D.Worn()==I,TEXT("live Kestrel exchange")))return;
            if(I>=3)Snap(I,TEXT("Feed"));
        }
        if(At(Start+.82f))
        {
            F.Reload=0;F.FillMag();
            F.Weapon->SetVisibility(false,true);H.RestoreVisibility(F);
            if(!Check(!Visible(),TEXT("hide in armory")))return;
            F.Weapon->SetVisibility(true,true);H.RestoreVisibility(F);
            P.PeakCrest=0;H.RestoreVisibility(F);
            if(!Check(!Visible(),TEXT("unequip while paused")))return;
            H.DebugPose(F,0,0,0);
            if(!Check(D.Worn()==INDEX_NONE&&!Visible(),TEXT("remove crest")))return;
        }
    }
    if(T>7.4f&&Check(Views==9,TEXT("all views")))End(nullptr);
}
#endif
