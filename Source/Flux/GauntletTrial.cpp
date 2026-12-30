#include "Field.h"
#include "Argent.h"
#include "TextureWitness.h"
#include "Misc/App.h"
#include "Materials/MaterialInstanceDynamic.h"
#if !UE_BUILD_SHIPPING
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

void FluxGauntletTrial(AField& F,float Previous)
{
    using R=FFluxHandRig;
    static TWeakObjectPtr<AField> Owner;
    static int32 Views,Audits;
    static float LastDt;
    static bool Done;
    if(Previous<=0||Owner.Get()!=&F){Owner=&F;Views=Audits=0;Done=false;}
    if(Done)return;
    const float T=F.Clock;
    const float PreviousDt=LastDt;
    LastDt=FMath::Max(0.f,T-Previous);
    const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicGloves"));
    const bool InspectLinks=FParse::Param(FCommandLine::Get(),TEXT("FluxArgent"));
    const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicArgent"));
    const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto End=[&](const TCHAR* Error)
    {
        Done=true;
        if(Error)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("Gauntlets FAIL %s t=%.3f views=%d checks=%d"),Error,T,Views,Audits);
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("Gauntlets complete PASS classic=%d views=%d checks=%d"),int32(Classic),Views,Audits);
        }
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC||!F.Test||!F.TrialMode||!F.P||F.Practice||F.Proof.Active||F.Story||F.TrialFail||T>22||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("requires disposable rendered trial"));return;}
    auto& P=*F.P;
    auto& Rig=F.Hands;
    auto At=[&](float Time){return Previous<Time&&Time<=T;};
    auto Check=[&](bool Ok,const TCHAR* What){++Audits;if(!Ok&&!Done)End(What);return Ok;};
    auto Snap=[&](int32 S,const TCHAR* What)
    {
        if(Done)return;
        ++Views;
        if(!Shots)return;
        if(!Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("capture queue")))return;
        const FString Name=FString::Printf(TEXT("%s%s%d%s.png"),InspectLinks?TEXT("Argent"):TEXT("Gauntlet"),
            Classic?TEXT("Old"):InspectLinks&&Old?TEXT("Lens"):TEXT(""),S,What);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
    };
    auto Choose=[&](int32 Model)
    {
        int32 Id=0;
        while(Id<P.GunCount()&&P.Gun(Id).Model!=Model)++Id;
        if(!Check(Id<P.GunCount(),TEXT("receiver available")))return;
        P.Owned.AddUnique(Id);P.Equipped=Id;
        F.Cast=F.Kick=F.Fire=F.Swap=F.Reload=0;
        F.Equip();F.FillMag();F.Swap=0;F.BlockTrigger=false;
        F.Hands.Reset(F);
    };
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,bool Down){
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?1.f:0.f,T-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Inspect=[&](int32 S)
    {
        auto State=Rig.DebugState(F);
        Check(State.Valid&&State.Style==(Classic?INDEX_NONE:S)&&State.Built==R::Count&&
            State.Extras==(Classic?0:4)&&State.MeterVisible!=Classic,TEXT("full family or classic"));
        if(InspectLinks)
        {
            const bool Wanted=!Classic&&!Old;
            Check(State.PremiumActive==Wanted,TEXT("Argent override"));
            for(int32 I=0;I<Argent::Links;++I)
            {
                const auto* Part=F.ArgentParts[I].Get();
                const auto* Parent=Argent::Parent(F,I);
                Check(Part&&Part->IsRegistered()&&!Part->IsCollisionEnabled()&&Part->GetAttachParent()==Parent,TEXT("Argent parent"));
                if(!Part)continue;
                Check((Part->GetNumSections()>0)==Wanted,TEXT("Argent complete"));
                Check(Part->IsVisible()==(Wanted&&Parent->IsVisible()&&(I!=Argent::Reflected||F.GlassView.Paired())),TEXT("Argent attachment visibility"));
                if(I==Argent::Distal&&Wanted&&FApp::CanEverRender())
                {
                    int32 Layers=0;
                    for(int32 Section=0;Section<Part->GetNumSections();++Section)
                    {
                        auto* Coat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Section));
                        if(!Coat)continue;
                        auto* Tile=Cast<UTexture2D>(Coat->K2_GetTextureParameterValue(TEXT("Swatch")));
                        if(!Tile)continue;
                        if(Layers==0)Check(Tile->GetPathName()==TEXT("/Game/Finish/T_Argent.T_Argent")&&
                            FluxTextureCheck::Record(Tile,TEXT("Glove"),S,2048),TEXT("Argent cloth map"));
                        ++Layers;
                    }
                    Check(Layers>0,TEXT("Argent surface layers"));
                }
                if(I==Argent::Shuttle&&Wanted)
                    Check(FMath::Abs(Part->GetRelativeLocation().X-(-22.24+2.04*(State.MeterAngle+60)/120))<.015,TEXT("rack tracks dial"));
            }
        }
        // Simulate() advances Age after the hands tick. Allow exactly the
        // previous simulation interval of countdown travel while live.
        const float Lag=F.Technique.Live(F)?120.f*PreviousDt/Lens::Duration(S):0.f;
        if(!Classic)Check(FMath::Abs(State.MeterAngle-(-60+120*F.Technique.Dial(F)))<.06+Lag,
                         TEXT("needle matches technique"));
        return State;
    };
    F.Ready=true;F.Spawn=999;F.BossPending=false;F.Left=9;F.HP=P.MaxHP();F.ToastTime=0;
    if(At(.05f))
    {
        // Empty the isolated lane to keep comparisons clear of melee actors.
        for(auto& B:F.Bots)if(B.Actor)B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();
        if(!Check(F.HandParts.Num()==R::Capacity,TEXT("gauntlet components allocated")))return;
        if(!Check(F.ArgentParts.Num()==Argent::Links,TEXT("Argent components allocated")))return;
        for(int32 I=0;I<R::Capacity;++I)
        {
            auto* C=F.HandParts[I].Get();
            const int32 Attach=R::Parent(I);
            if(!Check(C&&C->IsRegistered()&&!C->IsCollisionEnabled()&&
                C->GetAttachParent()==(Attach<0?F.Weapon.Get():F.HandParts[Attach].Get()),TEXT("component parent")))return;
        }
        PC->SetControlRotation(FRotator(-7,0,0));
    }
    for(int32 S=0;S<3&&!Done;++S)
    {
        const float Base=.12f+3.7f*S;
        const float U=T-Base;
        if(U<0||U>=3.7f)continue;
        const R::EPart Gesture=S==0?R::CastOpen:S==1?R::Cup:R::Point;
        Axis(EKeys::Gamepad_RightTriggerAxis,U>=.38f&&U<.47f);
        Axis(EKeys::Gamepad_LeftTriggerAxis,U>=1.69f&&U<1.99f);
        if(At(Base))
        {
            P.Hero=S;P.Level=150;P.Spec=S;P.RepairLens();P.LensSelect(0,1);
            F.Technique.Clear();F.Technique.Change(F);F.Heal=F.Pulse=0;
            Choose(2+S);
            if(Done)return;
            if(!Check(F.Technique.Enabled(F),TEXT("technique bound")))return;
            if(InspectLinks)
            {
                for(int32 M=0;M<Highwater::ModelCount&&!Done;++M)
                {
                    Choose(M);
                    Rig.DebugPose(F,0,0,.75f);
                    Inspect(S);
                    if(!Classic&&!Old)Check(FMath::Abs(F.ArgentParts[Argent::Distal]->GetRelativeRotation().Yaw+3.75)<.01,TEXT("linked distal yaw"));
                }
                Choose(2+S);
            }
            // Every gripper against each real transformed receiver magazine.
            for(int32 M=2;M<=4;++M)
            {
                Choose(M);
                if(Done)return;
                const auto Home=F.ReloadMag->GetRelativeTransform();
                F.ReloadMag->SetRelativeTransform(FTransform(FRotator(-14,3,6),FVector(-6,2,-23)));
                Rig.DebugPose(F,.43f,0,.5f);
                const auto Load=Inspect(S);
                if(F.Service.Active())Check(Load.ContactError<.01&&Load.LeftMesh==R::Asset(M==3?R::Box:R::Load),TEXT("independent service sockets"));
                F.ReloadMag->SetRelativeTransform(Home);
                Rig.Reset(F);
            }
            Choose(2+S);
            for(int32 Step=0;Step<=3;++Step)
            {
                F.Technique.Run.Step=Step;
                Rig.DebugPose(F,0,0,0);
                Inspect(S);
            }
            Check(F.Technique.Ready(F),TEXT("full meter"));
            F.Technique.Flash=.28f;
            F.Weapon->SetVisibility(false,true);
            Rig.RestoreVisibility(F);
            Check(Rig.DebugState(F).VisibleMeshes==0,TEXT("hidden in inspection"));
            F.Weapon->SetVisibility(true,true);
            Rig.RestoreVisibility(F);
            Inspect(S);
            // Reset non-glove attachments after testing inherited visibility.
            Choose(2+S);
        }
        if(At(Base+.29f)){Inspect(S);Snap(S,TEXT("Meter"));}
        if(At(Base+.61f))
        {
            Check(F.Ammo<P.Magazine(),TEXT("gamepad shot"));
            F.Reload=P.ReloadTime()*.68f;
        }
        if(At(Base+.75f))
        {
            const auto Hold=Inspect(S);
            if(F.Service.Active())Check(Hold.ContactError<.01,TEXT("moving magazine"));
            Snap(S,TEXT("Reload"));
        }
        if(At(Base+1.03f))
        {
            F.Reload=F.Swap=0;F.FillMag();
            Lens::FRider Effect;
            Check(F.Technique.Run.Spend(F.Age,S==1,Effect),TEXT("spend technique"));
            F.Technique.Flash=.5f;
            Rig.Cue(Gesture);F.Cast=.4f;
        }
        if(At(Base+1.16f))
        {
            const auto State=Inspect(S);
            Check(F.Technique.Live(F)&&State.LeftMesh==R::Asset(Gesture)&&State.Fingers==(Classic?0:1)&&
                (Classic||(State.FingerAngle>.05&&State.FingerAngle<12.1)),TEXT("articulated gesture"));
            Snap(S,TEXT("Cast"));
        }
        if(At(Base+1.56f))Choose(35);
        if(At(Base+1.92f))
        {
            const auto State=Inspect(S);
            if(!Check(F.GlassView.Paired()&&F.VectorParts.Num()>=4&&State.LeftMesh==R::Asset(R::Pair),TEXT("dual ready")))return;
            auto* L=F.HandParts[R::Pair].Get();
            auto* Q=F.VectorParts[3].Get();
            Check(L->GetRelativeScale3D().Y<0&&Q->GetRelativeScale3D().Y<0&&
                L->GetRelativeTransform().Equals(F.GlassView.Support(),.002)&&
                Q->GetRelativeLocation().Equals(F.GlassView.OffHand.TransformPosition(FVector(1,3.45,-5.8)),.002)&&
                L->GetNumSections()==F.HandParts[R::Right]->GetNumSections()&&
                Q->GetNumSections()==F.HandParts[R::Trigger]->GetNumSections(),TEXT("mirrored hands and trigger sockets"));
            Snap(S,TEXT("Twin"));
        }
        if(At(Base+2.1f)){Rig.Cue(Gesture);F.Cast=.4f;}
        if(At(Base+2.28f))
        {
            const auto State=Inspect(S);
            Check(State.LeftMesh==R::Asset(Gesture)&&!F.VectorParts[0]->IsVisible()&&
                F.HandParts[Gesture]->GetRelativeScale3D().Y>0,TEXT("dual frees positive-scale casting hand"));
            Snap(S,TEXT("TwinCast"));
        }
        if(At(Base+2.71f))
        {
            Check(Inspect(S).LeftMesh==R::Asset(R::Pair)&&F.VectorParts[0]->IsVisible(),TEXT("dual recovers"));
            P.Spec=(S+1)%3;F.Technique.Change(F);
        }
        if(At(Base+2.94f))
        {
            Inspect((S+1)%3);
            P.Spec=S;F.Technique.Change(F);Choose(1);
        }
        if(At(Base+3.22f))
        {
            Check(Inspect(S).LeftMesh==R::Asset(R::Pair)&&F.HandParts[R::Pair]->GetRelativeScale3D().Y>0,TEXT("standard pistol restored"));
            Snap(S,TEXT("Pair"));
        }
    }
    for(int32 S=0;S<3&&!Done;++S)
    {
        const float Base=11.3f+2.78f*S;
        const float U=T-Base;
        if(U<0||U>=2.78f)continue;
        Axis(EKeys::Gamepad_RightTriggerAxis,S==1&&U>1.56f&&U<1.64f);
        if(At(Base))
        {
            P.Spec=P.Hero=S;P.LensSelect(0,1);
            F.Technique.Clear();F.Technique.Change(F);F.Heal=F.Pulse=0;
            Choose(2+S);
            F.SinceHit=4;
        }
        // Simulate an empty frame between the old and new charge. An equip
        // by itself must not replay the glance for an existing charge.
        if(At(Base+.12f))F.Technique.Run.Step=3;
        if(At(Base+.49f))Check(Inspect(S).LeftMesh!=R::Asset(R::Withdraw),TEXT("no premature idle"));
        if(At(Base+1.43f))
        {
            const auto State=Inspect(S);
            Check((State.LeftMesh==R::Asset(R::Withdraw))!=Classic,TEXT("resting gauntlet check"));
            Check(F.Ammo==P.Magazine()&&F.Technique.Ready(F),TEXT("inspection cannot spend a shot or charge"));
            Snap(S,TEXT("Glance"));
        }
        if(At(Base+1.76f)&&S==1)
        {
            Check(F.Ammo<P.Magazine()&&Inspect(S).LeftMesh!=R::Asset(R::Withdraw),TEXT("interrupt on trigger"));
        }
        if(At(Base+2.51f))Check(Inspect(S).LeftMesh!=R::Asset(R::Withdraw),TEXT("grip restored"));
    }
    if(!Done&&T>19.75f&&!FScreenshotRequest::IsScreenshotRequested())End(Views==21?nullptr:TEXT("capture count"));
}
#endif

