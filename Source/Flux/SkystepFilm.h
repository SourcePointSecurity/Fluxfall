#pragma once

#if !UE_BUILD_SHIPPING
#include "CoreMinimal.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Optional offscreen recorder for two isolated movement lessons. Keep the
// screenshot tests independent, and never record normal player sessions.
struct FSkyFilm
{
    int32 Frames=0;
    double Start=-1;
    bool Enabled() const
    {
        const TCHAR* Args=FCommandLine::Get();
        return FParse::Param(Args,TEXT("FluxSkyFilm"))&&FParse::Param(Args,TEXT("FluxTrial"))&&
            FParse::Param(Args,TEXT("RenderOffscreen"))&&!FParse::Param(Args,TEXT("FluxShots"))&&
            FApp::CanEverRender();
    }
    void Capture(double Now)
    {
        if(Frames>=420||!Enabled())return;
        if(Start<0.)Start=Now;
        if(Now-Start+.001<Frames/30.||FScreenshotRequest::IsScreenshotRequested())return;
        const FString Name=FString::Printf(TEXT("Guide_%04d.png"),Frames);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
        ++Frames;
    }
};
#endif
