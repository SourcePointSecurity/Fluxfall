#include "Outlands.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "OutlandsPrivate.h"
#include "ArmorShop.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FOutlands::SailTrial(AField& F,APlayerController& PC,float Before)
{
    struct FRun {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UProceduralMeshComponent> Cloak;
        FLinearColor Pair=FLinearColor::Black;
        int32 Frame=-1,Seen=0,Casts=0,Photos=0,Bars=0,Comparisons=0,Changes=0;
        bool Done=false;
    };
    static FRun R;
    if(R.Owner.Get()!=&F){R={};R.Owner=&F;}
    if(R.Done)return;
    auto Require=[&](bool OK,const TCHAR* What){
        ++R.Comparisons;
        if(OK)return true;
        UE_LOG(LogTemp,Error,TEXT("Mainsail FAIL %s frame=%d ready=%d field=%d shots=%d"),
            What,R.Frame,F.Ready,State&&State->Third,R.Photos);
        F.TrialFail=R.Done=true;
        FPlatformMisc::RequestExit(false);
        return false;
    };
    if(!Require(F.Test&&F.TrialMode&&F.P&&!F.Practice&&!F.Automation&&F.Clock<35.f&&
         (F.P->JourneyId==FluxJourney::Outlands||F.P->JourneyId==FluxJourney::Lifeline),
         TEXT("isolated third person")))return;
    auto Cross=[&](float T){return Before<T&&F.Clock>=T;};
    auto Key=[&](float At,FKey Button){
        if(Cross(At)||Cross(At+.069f))
            PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,
                Cross(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    if(Cross(.1f)){
        F.P->Attire.Range();
        F.P->Attire.Mantle=0;
        F.P->Hero=F.Deck.Selected=0;
        F.BadgeSwap();
    }
    Key(.22f,EKeys::Gamepad_FaceButton_Bottom);
    if(F.Clock<.58f)return;
    // Outlands owns a district on entry. Lifeline creates the camera state
    // on the first Frame() after the trial callback and may replace it on deploy.
    if(!Require(F.Ready&&State.IsValid(),TEXT("deployed shoulder state")))return;
    ++R.Frame;
    constexpr int32 Interval=22;
    const int32 Cut=R.Frame/Interval,N=R.Frame%Interval;
    auto& S=*State;
    auto& Gear=F.P->Attire;
    auto& Power=F.Ward.Kit.Weave;
    auto Find=[&]() -> UProceduralMeshComponent* {
        auto* A=S.Rig.Actor();
        if(!A)return nullptr;
        UProceduralMeshComponent* Result=nullptr;
        TInlineComponentArray<UProceduralMeshComponent*> Meshes(A);
        for(auto* C:Meshes)if(C->ComponentHasTag(FName(TEXT("FluxDrape")))){
            if(Result)return nullptr;
            Result=C;
        }
        return Result;
    };
    if(Cut>=FluxAttire::Cuts){
        if(N==0){
            FirstPerson=true;
            R.Cloak=Find();
        }
        if(N==2){
            if(!Require(!S.Third&&R.Cloak.IsValid()&&!R.Cloak->IsVisible(),TEXT("first person concealment")))return;
            FirstPerson=false;
        }
        if(N==5){
            if(!Require(S.Third&&Find()&&Find()==R.Cloak.Get()&&Find()->IsVisible(),TEXT("return to same rig")))return;
            if(!Require(Gear.Set(FluxAttire::Cloak,INDEX_NONE,0,0),TEXT("unequip")))return;
        }
        if(N<8)return;
        if(!Require(!Find()&&!R.Cloak.IsValid()&&R.Seen==20&&R.Casts==12&&R.Changes>=18&&
                 R.Bars==20&&!F.P->SaveRevision()&&!F.TrialFail,TEXT("removal and totals")))return;
        UE_LOG(LogTemp,Display,TEXT("Mainsail complete PASS designs=%d arts=%d stitch=%d moving=%d checks=%d shots=%d writes=0"),
            R.Seen,R.Casts,R.Bars,R.Changes,R.Comparisons,R.Photos);
        R.Done=true;
        FPlatformMisc::RequestExit(false);
        return;
    }
    namespace A=FluxAttire;
    const int32 Item=A::Item(A::Cloak,Cut);
    if(!N){
        F.Tune[6]=Cut==6?0.f:1.f;
        if(!Require(Gear.Set(A::Cloak,Item,Cut%A::Dyes,21),TEXT("equip dyed training cloak")))return;
        Power.Bind(F);
        return;
    }
    if(N==3&&A::Cape(Item)>=0){
        Power.Rest=0.f;
        Power.OnDash(F);
        Power.Release(F);
        if(!Require(Power.Equipped(F)&&Power.Moving&&Power.Color==A::Cape(Item)&&Power.Rest>F.Age,TEXT("cape actuation")))return;
        ++R.Casts;
    }
    if(N!=6&&N!=7&&N!=13)return;
    auto* C=Find();
    if(!Require(C&&C->GetAttachParent()==S.Rig.Actor()->GetRootComponent()&&C->IsRegistered()&&C->IsVisible()&&
        !C->IsSimulatingPhysics()&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
        C->GetNumSections()==1&&C->ComponentHasTag(FName(*FString::Printf(TEXT("suit_gear_%03d"),Item))),
        TEXT("single mesh, correct garment, no collision")))return;
    auto* Paint=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0));
    if(!Require(Paint&&GetNameSafe(Paint->GetMaterial())==TEXT("M_Mainsail"),TEXT("live cloth shader")))return;
    const auto Load=Paint->K2_GetVectorParameterValue(TEXT("LiveLoad"));
    const auto Earlier=Paint->K2_GetVectorParameterValue(TEXT("PriorLoad"));
    if(N==6){
        R.Pair=Load;
        const auto* Layer=C->GetProcMeshSection(0);
        if(!Require(Layer&&Layer->ProcIndexBuffer.Num()>8000,TEXT("detailed geometry")))return;
        bool Ground=false,Stitch=false,Gem=false,Clasp=false;
        for(const auto& V:Layer->ProcVertexBuffer){
            Clasp|=V.Position.Z>=-12.&&V.UV1.Y==0.;
            Ground|=V.UV1.Y>.995;
            Stitch|=V.Color.A==44;
            Gem|=V.Color.A==248;
        }
        if(!Require(Ground&&Stitch&&Gem&&Clasp,TEXT("seams, hem, jewel, skill stitch")))return;
        ++R.Bars;
    }
    if(N==7){
        if(!Require(R.Pair.Equals(Earlier,.0005f),TEXT("temporal motion continuity")))return;
        if(!Load.Equals(Earlier,.00005f))++R.Changes;
        if(Cut==6&&!Require(Load.Equals(FLinearColor::Transparent,.0001f),TEXT("quiet cloth")))return;
    }
    if(N==13){
        const auto Burst=Paint->K2_GetVectorParameterValue(TEXT("Burst"));
        if(!Require((A::Cape(Item)>=0)==(Burst.R+Burst.G+Burst.B>.001f),TEXT("art pulse")))return;
        ++R.Seen;
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                FString::Printf(TEXT("Mainsail%02d.png"),Cut+1),false,false);
            ++R.Photos;
        }
    }
}
#endif
