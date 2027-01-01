#include "StudioProjection.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "SceneView.h"
#include "UnrealClient.h"

namespace StudioProjection
{
double At(int32 Width,int32 Height,double Fov,double Aspect,EAspectRatioAxisConstraint Axis,bool Fixed)
{
 if(Width<=0||Height<=0){ Width=1280; Height=720; }
 if(!FMath::IsFinite(Aspect)||Aspect<=0.)Aspect=16./9.;
 if(!FMath::IsFinite(Fov)||Fov<=0.||Fov>=180.)Fov=80.;
 const FIntRect Viewport(0,0,Width,Height);
 const double PixelScale=FMath::Min(Width/1280.,Height/720.);
 // Use the same calculation as the view family. A horizontal design lens
 // on a MaintainY camera becomes a different horizontal FOV after resize.
 // This also respects the project's projection compatibility settings.
 FMinimalViewInfo View;
 View.FOV=float(Fov);
 View.AspectRatio=float(Aspect);
 View.bConstrainAspectRatio=Fixed;
 FSceneViewProjectionData Data;
 Data.SetViewRectangle(Viewport);
 const FIntRect Gate=Fixed?FViewport::CalculateViewExtents(View.AspectRatio,
      float(Width)/float(Height),Viewport,FIntPoint(Width,Height)):Viewport;
 FMinimalViewInfo::CalculateProjectionMatrixGivenViewRectangle(View,Axis,Gate,Data);
 const double Span=Gate.Width()*Data.ProjectionMatrix.M[0][0];
 if(!(Span>0.)||!FMath::IsFinite(Span))return FMath::Tan(FMath::DegreesToRadians(.5*Fov))/640.;
 return 2.*PixelScale/Span;
}

double Slope(const UCameraComponent* Eye,APlayerController* PC,double Fov)
{
 int32 W=0,H=0;
 if(PC)PC->GetViewportSize(W,H);
 const ULocalPlayer* Player=PC?PC->GetLocalPlayer():nullptr;
 const auto Axis=Eye&&Eye->bOverrideAspectRatioAxisConstraint?Eye->AspectRatioAxisConstraint.GetValue():
   Player?Player->AspectRatioAxisConstraint.GetValue():AspectRatio_MaintainYFOV;
 return At(W,H,Fov,Eye?Eye->AspectRatio:16./9.,Axis,Eye&&Eye->bConstrainAspectRatio);
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxStudioProjectionTest,"Flux.Studio.ViewportFit",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxStudioProjectionTest::RunTest(const FString&)
{
 const FIntPoint Sizes[]={{1280,720},{1920,1080},{1600,1200},{1680,720},{3440,1440},
                          {3840,2160},{1200,1600},{1024,1024},{2560,1080},{1440,900}};
 int Cases=0;
 for(const auto& D:Sizes)for(double Lens:{56.,80.})
  for(auto Axis:{AspectRatio_MaintainYFOV,AspectRatio_MaintainXFOV,AspectRatio_MajorAxisFOV})
   for(bool Fixed:{false,true}){
    const double Aspect=16./9.;
    const double U=FMath::Min(D.X/1280.,D.Y/720.);
    const double Step=StudioProjection::At(D.X,D.Y,Lens,Aspect,Axis,Fixed);
    const bool KeepX=Axis==AspectRatio_MaintainXFOV||(Axis==AspectRatio_MajorAxisFOV&&D.X>D.Y);
    const double Pixels=Fixed?FMath::Min(double(D.X),double(FMath::RoundToInt(D.Y*Aspect))):
                        KeepX?double(D.X):D.Y*Aspect;
    const double Focal=.5*Pixels/FMath::Tan(FMath::DegreesToRadians(Lens*.5));
    // Project a visor, base and bench socket back to design space with
    // an independent analytic focal length. Half a pixel covers letterboxing.
    for(const auto P:{FVector2D(316.,201.),FVector2D(316.,-129.),FVector2D(-362.,-138.)}){
     const double Error=(P*(Step*Focal)-P*U).Size();
     if(!FMath::IsFinite(Error)||Error>.51){
      AddError(FString::Printf(TEXT("Studio %dx%d lens %.0f axis %d fixed %d drift %.4f px"),
               D.X,D.Y,Lens,int(Axis),int(Fixed),Error));
      return false;
     }
     ++Cases;
    }
   }
 TestEqual(TEXT("Projected reference points"),Cases,360);
 TestTrue(TEXT("Empty startup viewport"),FMath::IsNearlyEqual(
    StudioProjection::Slope(nullptr,nullptr,56.),FMath::Tan(FMath::DegreesToRadians(28.))/640.,1.e-8));
 UE_LOG(LogTemp,Display,TEXT("StudioProjection viewports=10 lenses=2 axes=3 gates=2 points=%d"),Cases);
 return true;
}
#endif
