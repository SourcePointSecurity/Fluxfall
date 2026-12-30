#include "Field.h"
#include "OpticRules.h"

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxOpticRulesTest,"Flux.Journey.Optics",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxOpticRulesTest::RunTest(const FString&)
{
    using namespace FluxOptics;
    int32 Checks=0;
    TestTrue(TEXT("Click while raising the sight"),CanAdjust(true,.01f,true));
    TestFalse(TEXT("Wheel waits for the sight"),CanAdjust(true,.54f,false));
    TestTrue(TEXT("Wheel ready"),CanAdjust(true,.55f,false));
    TestFalse(TEXT("Aim released during zoom"),CanAdjust(false,.99f,true));
    for(int32 Hz:{20,30,45,60,90,120,144,240})
    for(int32 Family=0;Family<Highwater::ModelCount;++Family)
    {
        const int32 Group=FOpticMount::Group(Family);
        FPower Switch;
        Switch.Equip(Family);
        if(Switch.Step(.03,true,false,true,false,false)||Switch.High)
            return TestTrue(TEXT("Sprint must not toggle magnification"),false);
        for(int32 I=0;I<=Hz;++I)
        {
            Switch.Step(1./Hz,true,true,I==0,false,false);
            const double T=double(I)/Hz,Ratio=Switch.Ratio(Group,T);
            const double Base=94.-T*(Group==2?52.:Group==1?26.:18.);
            const double View=Fov(Base,Ratio);
            const double UserScale=Power(View)*AimGain(Base,View);
            if(!FMath::IsFinite(UserScale)||View>Base+.0001||View<25.5||
               FMath::Abs(UserScale-Power(Base))>.000001||
               (I==0&&View!=94.)||(I==Hz&&FMath::Abs(Ratio-Booster(Group))>.00001))
                return TestTrue(TEXT("Matched turning distance through the zoom"),false);
            ++Checks;
        }
        if(!Switch.Step(.02,true,true,false,false,true)||Switch.High||
            !Switch.Step(.02,true,true,false,true,false)||!Switch.High)
            return TestTrue(TEXT("Scroll detents"),false);
        Switch.Equip(Family+1);
        if(Switch.High||Switch.Mix>0)return TestTrue(TEXT("No magnification carryover"),false);
    }
    TestTrue(TEXT("Centered sight"),Read(.99,0,0,22,1).Inside);
    TestFalse(TEXT("Falling off the glass"),Read(1,0,35,22,1).Inside);
    TestFalse(TEXT("Hipfire"),Read(.02,0,0,22,1).Inside);
    AddInfo(FString::Printf(TEXT("Optic sweep %d frames"),Checks));
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"
#include "SilverLayer.h"
namespace OpticAudit
{
    struct FSeries
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<AActor> Target;
        FVector Spot=FVector::ZeroVector;
        int32 Model=0,Frames=0,Views=0,Fired=0,Measured=0,StartAmmo=0;
        float Start=0,First=0;
        bool Ready=false,Shot=false;
        double Worst=0,Least=1;
    };

    static bool ObjectiveClear(AField& Field,const FTransform& Camera,int32 Model,double Aperture,bool Old)
    {
        int32 Count=0,Matched=0;
        TInlineComponentArray<UProceduralMeshComponent*> Pieces;
        Field.GetComponents(Pieces);
        const bool Expect=!Old&&FluxSilver::Enabled()&&Field.Hardware.Modules[0].Part<=1;
        for(auto* Piece:Pieces){
            if(!Piece->ComponentHasTag(TEXT("OutriderPane"))||!Piece->IsVisible()||!Piece->GetNumSections())continue;
            ++Count;
            auto* Surface=Piece->GetMaterial(0);
            const auto* Section=Piece->GetProcMeshSection(0);
            if(!Surface||Surface->GetName()!=TEXT("M_Diopter")||Piece->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
                !Section||!Section->bSectionVisible||Section->bEnableCollision||Piece->CastShadow||
                Section->ProcIndexBuffer.Num()!=288||Section->ProcVertexBuffer.Num()!=96)return false;
            const auto Pose=Piece->GetComponentTransform();
            if(!Pose.GetTranslation().Equals(Field.Sights.Center(),.0001))continue;
            ++Matched;
            TArray<FVector2D,TInlineAllocator<96>> Points;
            for(const auto& Vertex:Section->ProcVertexBuffer){
                const auto W=Camera.InverseTransformPosition(Pose.TransformPosition(Vertex.Position));
                if(W.ContainsNaN()||W.X<8.)return false;
                Points.Emplace(W.Y/W.X,W.Z/W.X);
            }
            const auto& Indices=Section->ProcIndexBuffer;
            for(int32 J=0;J<Indices.Num();J+=3){
                int Side=0;
                for(int32 K=0;K<3;++K){
                    const auto& A=Points[Indices[J+K]];
                    const auto& B=Points[Indices[J+(K+1)%3]];
                    const auto D=B-A;
                    if(D.SizeSquared()<1.e-15)return false;
                    const auto Q=A+D*FMath::Clamp(-(A|D)/D.SizeSquared(),0.,1.);
                    if(Q.Size()<.36*Aperture)return false;
                    Side+=(A^B)>0.?1:-1;
                }
                if(FMath::Abs(Side)==3)return false;
            }
        }
        if(!Expect)return !Count;
        const int32 MaxPanes=Model==35&&Field.GlassView.Paired()?2:1;
        return Matched==1&&Count<=MaxPanes;
    }
    static constexpr bool Record(int32 Model)
    {
        return Model==0||Model==1||Model==2||Model==5||Model==20||Model==26||
            Model==33||Model==37||Model==43||Model==46;
    }
    static constexpr bool Pull(int32 Model){return Model==0||Model==1||Model==5;}
    static constexpr int32 CountCues(bool Shots){
        int32 N=0;
        for(int32 I=0;I<Highwater::ModelCount;++I)if(Shots?Pull(I):Record(I))++N;
        return N;
    }
    constexpr int32 Portraits=CountCues(false),Reports=CountCues(true);
    constexpr int32 PlannedViews=1+2*Portraits+Reports;
    constexpr float HipReturn=1.90f;
    static_assert(Portraits==10&&Reports==3&&PlannedViews==24);
}

void FluxOpticsTrial(AField& F,float Previous)
{
    using namespace OpticAudit;
    static FSeries S;
    if(S.Owner.Get()!=&F){S=FSeries{};S.Owner=&F;}
    const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const int32 Goal=Pictures?Portraits:Highwater::ModelCount;
    // Each family owns its cue clock. Allow one tick to reach hip return
    // and one tick to bind the next family at the game's 50 ms tick cap.
    const float Deadline=1.f+Goal*(HipReturn+2*.05f);
    const bool Old=FOpticMount::Classic();
    const float T=F.Clock,Dt=F.Clock-Previous;
    auto* PC=Cast<APlayerController>(F.GetController());
    const int32 M=S.Model;
    const bool Portrait=Record(M);
    const bool TestShot=Pull(M);
    auto Fail=[&](const TCHAR* Why)
    {
        F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("Optics FAIL %s family=%d legacy=%d t=%.3f aim=%.4f fov=%.3f drift=%.4f"),
            Why,M,int32(Old),T,F.Aim,F.Optic.View,S.Worst);
        FPlatformMisc::RequestExit(false);
    };
    if(T>Deadline){Fail(TEXT("optic cue timeout"));return;}
    if(!F.Test||!F.TrialMode||F.Practice||!PC||!F.P||!F.Eye||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
       !FParse::Param(FCommandLine::Get(),TEXT("NoGamepad")))
    {Fail(TEXT("disposable offscreen run required"));return;}
    if(M>=Highwater::ModelCount)
    {
        if(S.Measured!=2*Goal||S.Fired!=Reports||S.Views!=PlannedViews){Fail(TEXT("missing powers or shots"));return;}
        UE_LOG(LogTemp,Display,TEXT("Optics complete PASS legacy=%d families=%d powers=%d fired=%d views=%d drift=%.5f radius=%.5f"),
            int32(Old),Goal,S.Measured,S.Fired,S.Views,S.Worst,S.Least);
        FPlatformMisc::RequestExit(false);
        return;
    }
    F.Ready=true;F.Spawn=999;F.Left=99;F.BossPending=F.HasBoss=false;
    if(Previous<=0.f||!S.Target.IsValid())
    {
        for(auto& Bot:F.Bots)if(IsValid(Bot.Actor))Bot.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Anomaly=0;
        F.AddBot(0);
        if(F.Bots.Num()!=1){Fail(TEXT("spawn"));return;}
        S.Target=F.Bots[0].Actor;
        S.Spot=F.Nav.OnFloor(FVector(1580,0,0));
        auto& B=F.Bots[0];
        B.HP=B.Max=1.e7f;
        B.Stun=B.Attack=200;B.Pos=B.Prev=S.Spot;B.Turn=180;
        F.Anim(B,0.f,0.f);
        F.Tune[5]=0;
    }
    if(F.Bots.Num()!=1||F.Bots[0].Actor!=S.Target.Get()){Fail(TEXT("lost target"));return;}
    auto& Dummy=F.Bots[0];
    Dummy.Pos=Dummy.Prev=S.Spot;
    Dummy.Stun=200;Dummy.Wind=Dummy.Strike=0;
    if(!S.Ready)
    {
        int32 Gun=INDEX_NONE;
        for(int32 I=0;I<F.P->GunCount();++I)if(F.P->Gun(I).Model==M){Gun=I;break;}
        if(Gun==INDEX_NONE){Fail(TEXT("catalog family"));return;}
        F.P->Owned.AddUnique(Gun);F.P->Equipped=Gun;
        F.Equip();F.FillMag();
        F.Aim=F.Fire=F.Reload=F.Kick=F.Swap=F.Rebound=F.Cast=F.Bank=F.Landing=0;
        F.Drift=F.Stick=FVector2D::ZeroVector;
        PC->SetControlRotation((Dummy.At(122)-F.Eye->GetComponentLocation()).Rotation());
        S.Start=T;S.StartAmmo=F.Ammo;S.Ready=true;S.Shot=false;
        if(F.Optic.Ring.High||F.P->Gun().Model!=M||F.Weapon->GetNumSections()==0)
        {Fail(TEXT("dirty switch"));return;}
    }
    const float U=T-S.Start;
    auto Due=[&](float At){return Previous<S.Start+At&&T>=S.Start+At;};
    auto Snap=[&](const TCHAR* Label)
    {
        ++S.Views;
        if(!Pictures)return;
        const FString Name=FString::Printf(TEXT("%s%02d%s"),Old?TEXT("OldOptics"):TEXT("Optics"),M,Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
    };
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Axis=[&](FKey Key,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,V,Dt,1,FPlatformTime::Cycles64()));};
    auto Press=[&](FKey Key,float At)
    {
        if(Due(At)||Due(At+.09f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Due(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    Axis(EKeys::Gamepad_LeftTriggerAxis,U>=.13f&&U<1.43f?1.f:0.f);
    Axis(EKeys::Gamepad_RightTriggerAxis,TestShot&&U>=1.20f&&U<1.275f?1.f:0.f);
    if(M==0||M==1)
    {
        const FKey Key=M==0?EKeys::Gamepad_LeftThumbstick:EKeys::T;
        Press(Key,.13f);
        if(Due(.28f))
        {
            if(F.Optic.Ring.High!=(!Old)||F.PadFeel.Sprinting||F.Ammo!=S.StartAmmo)
            {Fail(TEXT("first-frame aim click"));return;}
            UE_LOG(LogTemp,Display,TEXT("Optics first aim click model=%d legacy=%d high=%d"),M,int32(Old),int32(F.Optic.Ring.High));
        }
        Press(Key,.36f);
    }
    Press(M%2==0?EKeys::Gamepad_LeftThumbstick:EKeys::T,.79f);
    if(M==0&&Due(.105f))Snap(TEXT("Hip"));
    const bool Near=Due(.715f),Far=Due(1.135f);
    if(Near||Far)
    {
        if(F.Aim<.993f||F.Optic.Ring.High!=(Far&&!Old)||F.PadFeel.Sprinting||F.Menu||F.Ammo!=S.StartAmmo)
        {Fail(TEXT("aim, switch or ammo"));return;}
        if(Near)S.First=F.Eye->FieldOfView;
        const double Ratio=FluxOptics::Power(F.Eye->FieldOfView)/FluxOptics::Power(S.First);
        const double Wanted=Old||Near?1.:FluxOptics::Booster(FOpticMount::Group(M));
        if(FMath::Abs(Ratio-Wanted)>.016){Fail(TEXT("wrong camera magnification"));return;}
        double Aperture=0;
        if(!Old)
        {
            if(!F.Sights.Ready()){Fail(TEXT("missing glass"));return;}
            const FTransform ToEye=F.Eye->GetComponentTransform();
            const FVector Dot=ToEye.InverseTransformPosition(F.Sights.Center());
            const FVector Rim=ToEye.InverseTransformPosition(F.Sights.Rim());
            const double Radius=FMath::Sqrt(FMath::Square(Rim.Y-Dot.Y)+FMath::Square(Rim.Z-Dot.Z));
            const double Offset=FMath::Sqrt(FMath::Square(Dot.Y)+FMath::Square(Dot.Z));
            if(Dot.ContainsNaN()||Rim.ContainsNaN()||Dot.X<2.||Radius<.1){Fail(TEXT("non-finite aperture"));return;}
            Aperture=Radius/Dot.X;
            S.Worst=FMath::Max(S.Worst,Offset/Radius);
            S.Least=FMath::Min(S.Least,Radius/Dot.X);
            UE_LOG(LogTemp,Display,TEXT("Optics sample family=%d far=%d fov=%.3f z=%.3f axis=%.4f radius=%.4f"),
                M,int32(Far),F.Optic.View,Dot.X,Offset/Radius,Radius/Dot.X);
            if(Offset>Radius*.20||Radius/Dot.X<.020){Fail(TEXT("blocked eye box"));return;}
        }
        if(!ObjectiveClear(F,F.Eye->GetComponentTransform(),M,Aperture,Old))
        {Fail(TEXT("coating, visibility, collision or aperture"));return;}
        if(Portrait)Snap(Far?TEXT("Boost"):TEXT("Aim"));
        ++S.Measured;
    }
    if(TestShot&&F.Ammo<S.StartAmmo&&!S.Shot)
    {
        if(U<1.19f||F.P->Gun().Model!=M){Fail(TEXT("early report"));return;}
        ++S.Fired;S.Shot=true;Snap(TEXT("Fire"));
    }
    ++S.Frames;
    if(U<HipReturn)return;
    if(F.Aim>.02f||F.Reload>0.f||FMath::Abs(F.Eye->FieldOfView-94.f)>.8f||
       (TestShot&&!S.Shot)){Fail(TEXT("return to hip"));return;}
    S.Ready=false;
    do{++S.Model;}while(Pictures&&S.Model<Highwater::ModelCount&&!Record(S.Model));
}
#endif
