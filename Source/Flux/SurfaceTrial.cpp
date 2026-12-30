#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"
#include "Engine/Texture2D.h"
#include "TextureWitness.h"
#include "ArsenalMetal.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// Run the real Finish Studio. Compare a fixed profile under two material paths.
void FluxSurfaceTrial(AField& F,float Previous)
{
    const bool ServiceBench=FParse::Param(FCommandLine::Get(),TEXT("ServiceBench"));
    const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicReceivers"));
    const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("NoSurfaceFinish"));
    const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Stop=[&](const TCHAR* Reason)
    {
        if(Reason)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("SurfaceTrial complete FAIL reason=%s frame=%.2f"),Reason,F.Clock);
        }
        else {UE_LOG(LogTemp,Display,TEXT("SurfaceTrial complete PASS rigs=%d views=%d plain=%d"),Highwater::ModelCount,ServiceBench?3:15,int(Plain));}
        FPlatformMisc::RequestExit(false);
    };
    if(!F.Test||!F.TrialMode||F.Practice||!F.P||!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {Stop(TEXT("offscreen trial only"));return;}
    constexpr float Beat=.41f;
    F.Ready=F.Menu=true;
    F.Spawn=999;F.Left=1;F.BossPending=false;F.ToastTime=0;
    for(int32 Model=0; Model<Highwater::ModelCount; ++Model)
    {
        const float Start=.066f+Beat*Model;
        if(Previous<Start && F.Clock>=Start)
        {
            int32 Id=0;
            while(Id<F.P->GunCount() && F.P->Gun(Id).Model!=Model)++Id;
            if(Id>=F.P->GunCount()){Stop(TEXT("no gun"));return;}
            F.P->Owned.AddUnique(Id);
            F.Cursor=F.P->Owned.IndexOfByKey(Id);
            F.P->StyleBits=4095;
            F.InspectYaw=Model%2?-21.f:18.f;
            F.StyleView=(Model*7)%12;
            F.DisplayStyle(Id);
            if(!F.DisplayGun->IsVisible()||F.DisplayGun->GetNumSections()<1)
            {Stop(TEXT("empty preview"));return;}
            int32 Detail=0;
            for(int32 I=0;I<F.DisplayGun->GetNumSections();++I)
            {
                auto* M=Cast<UMaterialInstanceDynamic>(F.DisplayGun->GetMaterial(I));
                if(!M||!FMath::IsNearlyEqual(M->K2_GetScalarParameterValue(TEXT("WorkshopDepth")),1.f))continue;
                auto* Tex=Cast<UTexture2D>(M->K2_GetTextureParameterValue(TEXT("WorkshopTile")));
                const bool Coarse=FParse::Param(FCommandLine::Get(),TEXT("ClassicLacquer"));
                const bool Etched=Arsenal::Handles(Model)&&!FParse::Param(FCommandLine::Get(),TEXT("ClassicAtelier"));
                const int32 Resolution=(Coarse||Etched)?2048:4096;
                const bool Match=Tex&&(Etched?Tex==ArsenalMetal::Family(Model):
                    Tex->GetName()==(Coarse?TEXT("T_Workshop"):TEXT("T_Lacquer")));
                if(!Match||Tex->GetSizeX()!=Resolution||Tex->GetSizeY()!=Resolution||Tex->SRGB)
                {Stop(TEXT("invalid linear texture"));return;}
                if(Detail==0&&!FluxTextureCheck::Record(Tex,TEXT("Weapon"),Model,Resolution))
                {Stop(TEXT("texture residency counters"));return;}
                const FProcMeshSection* Part=F.DisplayGun->GetProcMeshSection(I);
                if(!Part||Part->ProcVertexBuffer.IsEmpty()){Stop(TEXT("empty surface"));return;}
                for(const auto& V:Part->ProcVertexBuffer)
                {
                    if(!V.Tangent.TangentX.IsNormalized()||FMath::Abs(V.Normal|V.Tangent.TangentX)>.0001)
                    {Stop(TEXT("invalid tangent frame"));return;}
                }
                ++Detail;
            }
            UE_LOG(LogTemp,Display,TEXT("SurfaceTrial rig=%d sections=%d material=%d finish=%d"),
                Model,F.DisplayGun->GetNumSections(),Detail,F.StyleView);
            if((Detail==0)!=Plain){Stop(TEXT("unexpected surface fallback"));return;}
        }
        if(Capture&&Previous<Start+.305f&&F.Clock>=Start+.305f&&
            (ServiceBench?(Model>=2&&Model<=4):(Model==0||Model==6||Model==19||Model==26||(Model>=28&&Model<39))))
        {
            if(FScreenshotRequest::IsScreenshotRequested()){Stop(TEXT("capture still busy"));return;}
            const bool Coats=FParse::Param(FCommandLine::Get(),TEXT("FluxCoats"));
            const bool LegacyCoat=FParse::Param(FCommandLine::Get(),TEXT("ClassicLacquer"));
            const TCHAR* Prefix=ServiceBench?(Old?TEXT("BenchOld"):TEXT("Bench")):
                Coats?(LegacyCoat?TEXT("Coarse"):TEXT("Lacquer")):(Plain?TEXT("Plain"):TEXT("Grain"));
            const FString Name=FString::Printf(TEXT("%s%02d.png"),Prefix,Model);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
        }
    }
    constexpr float Wrap=.15f+Highwater::ModelCount*Beat;
    if(F.Clock>Wrap&&!FScreenshotRequest::IsScreenshotRequested())Stop(nullptr);
    else if(F.Clock>Wrap+2.f)Stop(TEXT("surface capture timeout"));
}
#endif
