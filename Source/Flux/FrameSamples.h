#pragma once
#if !UE_BUILD_SHIPPING
#include "CoreMinimal.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"

// Read the previous completed frame's counters, as the engine's unit stats do.
// These sensors are delayed by the renderer. Use only in long stationary shots
// after warmup. A zero sample means the driver did not supply a timing.
struct FFluxFrameSamples
{
 TArray<double> Game, Render, Gpu, DrawCalls, Triangles;
 void Reset(){ Game.Reset(); Render.Reset(); Gpu.Reset(); DrawCalls.Reset(); Triangles.Reset(); }
 void Add()
 {
  Game.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
  Render.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
  Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
  DrawCalls.Add(double(GNumDrawCallsRHI[0]));
  Triangles.Add(double(GNumPrimitivesDrawnRHI[0]));
 }
 void Report(const TCHAR* Trial,int32 Mode,const TCHAR* Shot)
 {
  auto Write=[&](TArray<double>& Values,const TCHAR* Key){
   if(!Values.Num())return;
   Values.Sort();
   const auto Percentile=[&](int32 Percent){
    return Values[FMath::Clamp((Percent*Values.Num()+99)/100-1,0,Values.Num()-1)];
   };
   int32 Missing=0;for(double Value:Values)if(Value<=0)++Missing;
   UE_LOG(LogTemp,Display,TEXT("FluxTiming trial=%s mode=%d shot=%s counter=%s samples=%d unavailable=%d p50=%.4f p95=%.4f p99=%.4f"),
    Trial,Mode,Shot,Key,Values.Num(),Missing,Percentile(50),Percentile(95),Percentile(99));
  };
  Write(Game,TEXT("GameMs"));Write(Render,TEXT("RenderMs"));Write(Gpu,TEXT("GpuMs"));
  Write(DrawCalls,TEXT("DrawCalls"));Write(Triangles,TEXT("Primitives"));
 }
};
#endif

