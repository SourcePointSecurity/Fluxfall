#pragma once

#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "FrameSamples.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"

int32 FluxRenderEstimate();

// Diagnostics for disposable, offscreen editor scenarios only. Sampling the
// previous tick avoids a render flush. The GPU counters can trail by more.
namespace FluxRunMetrics
{
inline void Tick(const AField& F,float Previous)
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("FluxPlayMetrics"))&&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&
        !FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    if(!On||!FApp::CanEverRender()||!F.Test||!F.P||!F.TrialMode)return;
    static uint32 Number=0;
    static double Last=0.;
    static int32 LastScale=INDEX_NONE;
    const double Now=FPlatformTime::Seconds();
    if(Previous<=0.0f||Last<=0.)
    {
        Number=0;
        LastScale=INDEX_NONE;
        Last=Now;
        int32 W=0,H=0;
        if(auto* PC=Cast<APlayerController>(F.GetController()))PC->GetViewportSize(W,H);
        const auto Setting=[](const TCHAR* Key){
            const auto* Entry=IConsoleManager::Get().FindConsoleVariable(Key);
            return Entry?Entry->GetFloat():-1.f;
        };
        UE_LOG(LogTemp,Display,TEXT("FluxPlayClock width=%d height=%d scale=%.2f aa=%.0f effects=%.0f pool=%.0f"),
            W,H,Setting(TEXT("r.ScreenPercentage")),Setting(TEXT("r.AntiAliasingMethod")),
            Setting(TEXT("sg.EffectsQuality")),Setting(TEXT("r.Streaming.PoolSize")));
        return;
    }
    const double Gap=(Now-Last)*1000.;
    Last=Now;
    ++Number;
    // Dynamic resolution can change independently from the requested screen
    // percentage. Record changes without adding a log line every frame.
    const int32 Scale=FluxRenderEstimate();
    if(Scale!=LastScale)
    {
        UE_LOG(LogTemp,Log,TEXT("FluxPlayScale %u %d"),Number,Scale);
        LastScale=Scale;
    }
    const int32 State=!F.Ready?0:F.Practice?1:(F.Menu||F.Settings)?2:(F.Wait>0||F.Dead||F.Clear)?3:4;
    // Keep per-frame records in the private engine log. There is no
    // gameplay history or machine identifier in the exported report.
    UE_LOG(LogTemp,Log,TEXT("FluxPlayFrame %u %.4f %d %d %d %.4f %.4f %.4f %.4f %u %u"),
        Number,F.Clock,F.P->Wave,State,F.Bots.Num(),Gap,
        FPlatformTime::ToMilliseconds(GGameThreadTime),
        FPlatformTime::ToMilliseconds(GRenderThreadTime),
        FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),
        uint32(GNumDrawCallsRHI[0]),uint32(GNumPrimitivesDrawnRHI[0]));
}
}
// Optional short, uncropped, fixed-step sequence for a motion review. The
// caller supplies a private, empty user directory for every take.
struct FFluxMotionReview
{
    const AField& F;
    ~FFluxMotionReview()
    {
        static const bool Selected=FParse::Param(FCommandLine::Get(),TEXT("FluxSequence"));
        if(!Selected||!F.Test||!F.TrialMode||!F.P||F.TrialFail)return;
        static int32 Start=0,Count=0,Tick=0;
        static bool Permit=false;
        if(Tick++==0)
        {
            FString User;
            Permit=FApp::CanEverRender()&&FApp::IsUnattended()&&
                FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&
                FParse::Param(FCommandLine::Get(),TEXT("UseFixedTimeStep"))&&
                !FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))&&
                !FParse::Param(FCommandLine::Get(),TEXT("FluxPlayMetrics"))&&
                FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User)&&!User.IsEmpty()&&
                FParse::Value(FCommandLine::Get(),TEXT("SequenceFirst="),Start)&&
                FParse::Value(FCommandLine::Get(),TEXT("SequenceCount="),Count)&&
                Start>=1&&Start<=144000&&Count>0&&Count<=360;
            if(!Permit)
            {
                UE_LOG(LogTemp,Error,TEXT("FluxSequence rejected. Check flags and frame range."));
                return;
            }
        }
        const int32 Index=Tick-Start;
        if(!Permit||Index<0||Index>=Count)return;
        const FString File=FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Sequence%05d.png"),Index);
        if(FScreenshotRequest::IsScreenshotRequested()||IFileManager::Get().FileExists(*File))
        {
            Permit=false;
            UE_LOG(LogTemp,Error,TEXT("FluxSequence blocked at %d. Busy queue or existing file."),Index);
            return;
        }
        FScreenshotRequest::RequestScreenshot(File,false,false);
        if(Index==0||Index+1==Count)
            UE_LOG(LogTemp,Display,TEXT("FluxSequence frame=%d of=%d time=%.4f"),Index+1,Count,F.Clock);
    }
};

#endif

