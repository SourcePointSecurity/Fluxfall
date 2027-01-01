#include "OperatorPowers.h"
#include "OperatorWakeRules.h"
#if !UE_BUILD_SHIPPING
#include "Field.h"
#include "Hero.h"
#include "FluxWeakspot.h"
#include "OperatorModels.h"
#include "OperatorFollow.h"
#include "PathTree.h"
#include "TextureWitness.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// -FluxTrial -FluxOperators48 -RenderOffscreen -NoGamepad -UseFixedTimeStep -FPS=60
// Optional -FluxShots records selected numbered deck and actual combat views.
namespace OperatorQA
{
namespace R=OperatorRules;
namespace W=FluxWardrobe;
using E=R::ESkill;
using P=R::EProc;
static FVector Aim(const FHostile& B){return FluxWeakspot::Center(B,108);}
static void ClearShots(AField& F)
{
    for(const auto& V:F.Bolts)F.Recycle(V.Orb);
    F.Bolts.Reset();
}
static void Release(TWeakObjectPtr<UBoxComponent>& Object)
{
    if(auto* Box=Object.Get())Box->DestroyComponent();
    Object.Reset();
}
struct FSession
{
    bool Done=false;
    int Hero=R::First,Mode=0,Marks=0,Checks=0,Controllers=0,Casts=0,Hits=0,Guards=0;
    int Ready=0,Follow=0,Walls=0,Views=0,Surfaces=0,Textures=0,Stage=0,Pauses=0;
    int Lamps=0,LitPulses=0;
    float Clock=0;
    TWeakObjectPtr<UBoxComponent> Cover;
    FVector Place=FVector::ZeroVector,Front=FVector::ForwardVector,Side=FVector::RightVector;
    void End(AField& F,bool Good)
    {
        if(Done)return;
        Release(Cover);
        F.Wait=1;
        Done=true;F.TrialFail|=!Good;
        UE_LOG(LogTemp,Display,TEXT("Operators48 device lamps checked=%d visible first pulses=%d"),Lamps,LitPulses);
        UE_LOG(LogTemp,Display,TEXT("Operators48 complete %s operators=%d textures=%d surfaces=%d controls=%d casts=%d hits=%d guards=%d walls=%d armed=%d actions=%d pauses=%d views=%d checks=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),Marks,Textures,Surfaces,Controllers,Casts,Hits,Guards,Walls,Ready,Follow,Pauses,Views,Checks);
        FPlatformMisc::RequestExit(false);
    }
    bool Check(AField& F,bool Good,const TCHAR* Reason)
    {
        ++Checks;
        if(!Good&&!Done)
        {
            const auto& A=F.OperatorArt;
            UE_LOG(LogTemp,Error,TEXT("Operators48 FAIL %s t=%.3f stage=%d hero=%d mode=%d deck=%d live=%d pulses=%d/%d hits=%d beats=%d blocks=%d phase=%d shots=%d bots=%d"),
                Reason,F.Clock,Stage,Hero,Mode,F.Deck.Shown,F.P?F.P->Hero:-1,A.Pulses,A.Kit.Shots,A.Hits,A.Beats,A.Blocks,
                int(F.Paths.Window.Phase),F.Bolts.Num(),F.Bots.Num());
            End(F,false);
        }
        return Good;
    }
    void Photo(AField& F,const TCHAR* Label)
    {
        ++Views;
        if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
        const auto Filename=FString::Printf(TEXT("Operators48_%02d_%s_%s.png"),Hero,Crew::Name(Hero),Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Filename,false,false);
    }
    bool Maps(AField& F)
    {
        for(int I=0;I<W::Count;++I)
        {
            auto* Tile=OperatorModels::Cloth(I,true);
            const int Size=I?2048:4096;
            if(!Check(F,Tile&&Tile->GetName().StartsWith(TEXT("T_Op"))&&
                FluxTextureCheck::Record(Tile,TEXT("Operators48"),I,Size),TEXT("full-size packed operator map")))return false;
            ++Textures;
        }
        return true;
    }
    bool Inspect(AField& F)
    {
        const auto& D=F.Deck;
        const auto& Rig=D.CastRig;
        if(!Check(F,!F.Ready&&F.P->Hero==0&&D.Visible&&D.Shown==Hero&&D.Selected==Hero&&
            D.Study.Hero==Hero&&D.Study.Node==OperatorCards::Note(Hero).Talent&&Rig.Whole&&Rig.Last==Hero&&
            Rig.StandOffset<0&&F.DisplayGun&&F.DisplayGun->IsVisible()&&D.Drive.IsValid(),TEXT("full title figure and preview isolation")))return false;
        const int Style=W::Read(F.P->OutfitIds,Hero);
        if(!Check(F,D.Wardrobe.Shown==Style&&Style>0,TEXT("outfit selected by pilot")))return false;
        bool Upper=false,Lower=false;
        for(int J=0;J<=Afterimage::JointCount;++J)
        {
            auto* C=J==0?F.DisplayGun.Get():J==1?D.Drive.Get():Rig.Part[J].Get();
            if(!Check(F,C&&C->IsVisible()&&C->IsRegistered()&&C->GetNumSections()>0&&!C->IsCollisionEnabled()&&
                !C->GetRelativeTransform().ContainsNaN()&&C->GetRelativeRotation().ContainsNaN()==false&&
                (!J||C->GetAttachParent()==F.DisplayGun.Get()),TEXT("live title joint")))return false;
            for(int N=0;N<C->GetNumSections();++N)
            {
                const auto* Section=C->GetProcMeshSection(N);
                if(!Check(F,Section&&!Section->ProcVertexBuffer.IsEmpty(),TEXT("current title geometry")))return false;
                auto* Dye=Cast<UMaterialInstanceDynamic>(C->GetMaterial(N));
                if(!Dye)continue;
                auto* Cloth=Dye->K2_GetTextureParameterValue(TEXT("OutfitTile"));
                if(!Cloth)continue;
                if(!Check(F,Cloth==OperatorModels::Cloth(Style)&&
                    Dye->K2_GetTextureParameterValue(TEXT("LacquerTile"))==OperatorModels::Cloth(),TEXT("mesh references authored dye and weave")))return false;
                Upper|=J==Afterimage::Body;
                Lower|=J>=Afterimage::ThighL&&J<Afterimage::JointCount;
                ++Surfaces;
            }
        }
        if(!Check(F,Upper&&Lower,TEXT("coat applied across torso and legs")))return false;
        if((Hero-R::First)%5==0||Hero==Crew::Myra||Hero==Crew::Yara)Photo(F,TEXT("Deck"));
        ++Marks;
        return true;
    }
    void AimAt(AField& F,APlayerController& PC)
    {
        PC.SetControlRotation((Aim(F.Bots[0])-F.Eye->GetComponentLocation()).Rotation());
    }
    void Arrange(AField& F,APlayerController& PC,bool Blocked=false)
    {
        auto& Save=*F.P;
        Save.Hero=Hero;
        const auto Form=R::At(Hero).Form;
        const bool Close=Form==E::Mines||Form==E::Spring||Form==E::Orbit||Form==E::Catch||Form==E::Aquifer;
        const double Range=Blocked?629.:Close?284.:587.;
        for(int J=0;J<F.Bots.Num();++J)
        {
            auto& B=F.Bots[J];
            constexpr double Far[]={0.,69.,-53.,201.},Across[]={0.,173.,-141.,53.};
            const auto Mark=Place+Front*(Range+Far[J])+Side*Across[J];
            B.Pos=B.Prev=F.Nav.OnFloor(Mark);
            B.HP=B.Max=120000.f;
            B.Scale=1;B.Lift=B.Blocked=0;B.Attack=99.f;
            B.Cloaked=B.StitchProtected=false;B.Variant=0;
            B.Stun=B.Burn=B.Marked=B.PushCD=B.Wind=B.Dash=B.Strike=B.ChilledUntil=B.HeatTick=0;
            B.Actor->SetActorLocation(B.At(85));B.Actor->SetActorHiddenInGame(false);
        }
        AimAt(F,PC);
    }
    bool Range(AField& F,APlayerController& PC)
    {
        F.Deck.Hide(F,true);
        auto* Save=NewObject<UFluxSave>(GetTransientPackage());
        Save->Hero=Hero;
        Save->Level=36;Save->Wave=3;Save->Shards=Save->BossKills=9;Save->CampaignSeed=F.Seed=757;
        Save->PetSlot=0;Save->Equipped=0;FOperatorPaths::Repair(*Save);
        F.P=Save;F.Ready=true;
        F.Sector();
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();F.Squad.Reset();F.Opening.Active=false;
        F.Left=100;F.Spawn=999;F.HasBoss=F.BossPending=false;
        ClearShots(F);
        Place=F.GetActorLocation();
        auto Clear=[&]()
        {
            for(int K=1;K<=10;++K)for(double Y:{0.,-178.,188.})
            {
                const auto Spot=Place+Front*(K*93.)+Side*Y;
                if(!F.Nav.Walkable(Spot)||FMath::Abs(F.Nav.OnFloor(Spot).Z-F.Nav.OnFloor(Place).Z)>53.||
                   !Nightglass::Projectile::Reach(F,F.Eye->GetComponentLocation(),Spot))return false;
            }
            return true;
        };
        for(int K=0;K<32;++K)
        {
            Front=FRotator(0,K*11.25,0).Vector();
            Side=FVector::UpVector^Front;
            if(Clear())break;
            if(K==31)return Check(F,false,TEXT("clear test corridor"));
        }
        for(int J=0;J<4;++J)F.AddBot(1);
        if(!Check(F,F.Bots.Num()==4,TEXT("four test opponents")))return false;
        Arrange(F,PC);
        F.Tune[5]=0;
        F.GetCharacterMovement()->StopMovementImmediately();
        return true;
    }


    void Reset(AField& F,APlayerController& PC,bool Blocked=false)
    {
        F.Paths.Cancel();F.Mobility.Reset(F);
        F.ActiveCrew={};F.HeroCD=F.PowerTime=F.LastCast=F.Cast=0;
        F.Menu=F.Clear=F.Dead=false;
        F.HP=.32f*F.P->MaxHP();F.Shield=F.Turbo=F.Bind=F.Reload=F.Fire=0;
        F.Magic.MaxMana=120;F.Magic.Mana=11;
        F.Ammo=0;F.Mags.Add(F.P->Equipped,0);
        F.Age+=.017f;
        F.P->HeroPaths[Hero]=Mode==1?SlipPaths::Alternate+1:1;
        F.P->HeroChoices.Init(0,Crew::ChoiceSlots);
        F.P->HeroChoices[Hero*Crew::Rows+2]=Mode;
        F.P->HeroRanks.Init(0,Crew::RankSlots);
        if(Mode)
        {
            const int Rows[]={1,1,2,1,2,2};
            for(int N=0;N<Crew::Nodes;++N)F.P->HeroRanks[Hero*Crew::Nodes+N]=Rows[N];
        }
        ClearShots(F);
        F.ResetFX();
        Arrange(F,PC,Blocked);
    }
    void Shots(AField& F,int Capacity,bool Behind=false)
    {
        for(int J=0;J<Capacity+4;++J)
        {
            auto& Bolt=F.Bolts.AddDefaulted_GetRef();
            Bolt.Pos=Place+Front*(Behind?350.:94.)+Side*(J-4)*7.;
            Bolt.Velocity=-Front*990.;Bolt.Life=4;
            Bolt.BossStrike=J==0;Bolt.Thunder=J==1;Bolt.StitchProtected=J==2;
        }
    }
    bool Shield(AField& F)
    {
        auto* Box=NewObject<UBoxComponent>(F.GetWorld()->GetWorldSettings(),NAME_None,RF_Transient);
        Box->SetBoxExtent(FVector(13,2600,1400));
        Box->SetCanEverAffectNavigation(false);
        Box->SetGenerateOverlapEvents(false);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Box->SetWorldLocationAndRotation(Place+Front*191.,Front.Rotation());
        Box->RegisterComponent();
        Cover=Box;
        return Check(F,!Nightglass::Projectile::Reach(F,F.Eye->GetComponentLocation(),Aim(F.Bots[0])),
            TEXT("live blocking test volume"));
    }
    bool BlockedCast(AField& F,APlayerController& PC)
    {
        Reset(F,PC,true);
        if(!Shield(F))return false;
        const auto Profile=Crew::Build(F.P.Get());
        if(Profile.Capacity>0)Shots(F,Profile.Capacity,true);
        F.HeroCast();
        auto& A=F.OperatorArt;
        if(R::Primary(Hero))
        {
            if(!Check(F,!A.Active()&&!F.HeroCD&&F.ActiveCrew.Hero<0,TEXT("blocked hook spends no cooldown")))return false;
        }
        else
        {
            if(!Check(F,A.Active()&&A.Kit.Hero==Hero,TEXT("empty cast starts")))return false;
            A.Update(F,9.f);
            if(!Check(F,!A.Active()&&A.Pulses==A.Kit.Shots&&!A.Hits&&!A.Blocks&&!A.Beats&&
                !F.Bots.ContainsByPredicate([](const FHostile& B){return B.HP<B.Max;}),TEXT("cover blocks damage, control and catches")))return false;
        }
        ++Walls;
        Release(Cover);ClearShots(F);
        return true;
    }
    bool Watch(AField& F,APlayerController& PC)
    {
        // Playback on the real title. Use a direct card on alternating
        // operators and a controller edge on the intervening ones.
        if(Stage==0)
        {
            if(F.Clock<.12f)return false;
            if(!Maps(F))return false;
            F.P->Hero=0;
            F.P->OutfitIds.Init(0,Crew::Count);
            F.Tune[6]=1.f;
            for(int J=R::First;J<=R::Last;++J)
                W::Equip(F.P->OutfitIds,J,1+(J-R::First)%(W::Count-1));
            Stage=1;
        }
        const auto Press=[&](bool Down)
        {
            PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                EKeys::Gamepad_RightShoulder,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        if(Stage==1)
        {
            if((Hero-R::First)%2)
            {
                Press(true);++Controllers;
            }
            else
            {
                const auto Tile=OperatorCards::Index(Hero);
                F.Pointer.Synthetic=true;
                F.Pointer.Px=Tile.Center();F.Pointer.Py=Tile.Middle();F.Pointer.Inject=true;
            }
            Stage=2;Clock=F.Clock;
            return false;
        }
        if(Stage==2)
        {
            if(F.Clock<Clock+.064f)return false;
            if((Hero-R::First)%2)Press(false);
            Stage=3;
            return false;
        }
        if(Stage==3)
        {
            if(F.Clock<Clock+.29f)return false;
            if(!Inspect(F))return false;
            F.Deck.CastRig.Opened=F.Clock-3.47f;
            Stage=4;
            return false;
        }
        if(Stage==4)
        {
            if(F.Clock<Clock+.35f)return false;
            if(!Check(F,F.Deck.CastRig.Performance>.95&&
                !F.Deck.CastRig.StageRoot.Equals(FTransform::Identity,.001),TEXT("live cast animation")))return false;
            if(Hero==Crew::Seya||Hero==Crew::Ziva)Photo(F,TEXT("Posture"));
            F.Deck.CastRig.Opened=F.Clock-8.45f;
            Stage=5;
            return false;
        }
        if(Stage==5)
        {
            if(F.Clock<Clock+.41f)return false;
            const auto& Rig=F.Deck.CastRig;
            if(!Check(F,Rig.Performance>.95&&!Rig.StageRoot.ContainsNaN()&&
                !Rig.Part[Afterimage::BootL]->GetRelativeTransform().ContainsNaN(),TEXT("live stride and boots")))return false;
            if(++Hero<=R::Last){Stage=1;return false;}
            F.Pointer.Synthetic=false;F.Pointer.Inject=false;
            Hero=R::First;
            Stage=6;
            return Range(F,PC);
        }
        return true;
    }
    bool SignalBound(const FOperatorDrive& A)const
    {
        auto* Part=A.Device.Get();
        auto* Light=A.Lamp.Get();
        if(!Part||!Light||Light->GetOuter()!=Part)return false;
        int Found=0;
        for(int J=0;J<Part->GetNumSections();++J)
        {
            auto* Dye=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(J));
            if(!Dye||GetPathNameSafe(Dye->GetMaterial())!=TEXT("/Game/Finish/M_Signal.M_Signal"))continue;
            if(Dye!=Light)return false;
            ++Found;
        }
        // At elapsed zero the mechanism is hidden. Check its original
        // swatch before the first visible frame replaces it with crew dye.
        const auto Ink=Light->K2_GetVectorParameterValue(TEXT("Color"))*.25f;
        return Found==1&&OperatorModels::Signal(Hero,Ink.ToFColorSRGB());
    }
    bool SignalColor(const FOperatorDrive& A,float Gain)const
    {
        auto Expected=Crew::Color(Hero)*Gain;
        Expected.A=1.f;
        return A.Lamp.IsValid()&&A.Lamp->K2_GetVectorParameterValue(TEXT("Color")).Equals(Expected,.0005f);
    }
    bool ChargeLamp(AField& F)
    {
        // Sample two frames while the device is still beside the hand.
        // A guard intercepts the waiting rounds on the first frame.
        auto& A=F.OperatorArt;
        const auto Light=A.Lamp;
        TGuardValue<int32> Restore(F.OutputCab.Applied.Flash,0);
        A.Update(F,.018f);
        if(!Check(F,A.Device.IsValid()&&A.Device->IsVisible()&&A.Lamp==Light&&
            !A.Pulses&&SignalColor(A,.91f),TEXT("visible device with flash suppressed")))return false;
        F.OutputCab.Applied.Flash=100;
        A.Update(F,.018f);
        const float Progress=.036f/R::At(Hero).Charge;
        const float Rise=Progress*Progress*(3.f-2.f*Progress);
        const float Catch=A.Blocks?(.27f-.018f)/.27f:0.f;
        const float Gain=.91f+(.036f/.12f)*(.44f+.81f*Rise+1.82f*Catch);
        if(!Check(F,A.Device.IsValid()&&A.Device->IsVisible()&&A.Lamp==Light&&
            !A.Pulses&&SignalColor(A,Gain),TEXT("device follows charge and fade timing")))return false;
        ++Lamps;
        return true;
    }
    bool Execute(AField& F,APlayerController& PC)
    {
        Reset(F,PC);
        TGuardValue<float> Motion(F.Tune[6],1.f);
        const int Code=F.P->HeroPaths[Hero];
        const auto Snap=Crew::Build(F.P.Get());
        const auto& Spec=R::At(Hero);
        const auto Style=R::Style(Hero,Mode);
        auto& A=F.OperatorArt;
        F.HeroCast();
        const auto Component=A.Device;
        if(!Check(F,A.Wake.Ready()==(Hero>=Crew::Aris),TEXT("only Signal Crew owns a contour layer")))return false;
        if(!Check(F,A.Active()&&A.Kit.Hero==Hero&&A.Kit.Mode==Mode&&A.Kit.Stamp==F.Age&&F.PowerTime==A.Kit.Duration&&
            F.HeroCD>0&&A.Device.IsValid()&&A.Device->GetNumSections()>1&&!A.Device->IsCollisionEnabled()&&
            !A.Status().IsEmpty()&&F.Paths.Window.Code==Code,TEXT("live activation, branch and accessory")))return false;
        const float Cooldown=F.HeroCD;
        F.HeroCast();
        if(!Check(F,A.Device==Component&&!A.Pulses&&F.HeroCD==Cooldown,TEXT("reject immediate recast")))return false;
        if(!Check(F,SignalBound(A),TEXT("one authored signal on the active device")))return false;
        if(Snap.Capacity>0)Shots(F,Snap.Capacity);
        F.P->HeroChoices[Hero*Crew::Rows+2]=(Mode+1)%3;
        F.P->HeroPaths[Hero]=Mode==1?1:SlipPaths::Alternate+1;
        {
            TGuardValue<bool> Pause(F.Menu,true);
            A.Update(F,4.f);
        }
        if(!Check(F,A.Active()&&A.Kit.Mode==Mode&&!A.Pulses&&!A.Blocks&&A.Elapsed==0&&SignalBound(A),
            TEXT("paused activation, lamp and immutable mode")))return false;
        ++Pauses;
        if(!ChargeLamp(F))return false;
        A.Update(F,Spec.Charge-.002f-A.Elapsed);
        if(!Check(F,A.Pulses==0&&A.Blocks==Snap.Capacity&&
            (Snap.Capacity==0||F.Bolts.Num()==4),TEXT("windup and catch capacity")))return false;
        if(Snap.Capacity>0)
        {
            int Kept=0;
            for(const auto& Bolt:F.Bolts)Kept+=int(Bolt.BossStrike||Bolt.Thunder||Bolt.StitchProtected);
            if(!Check(F,Kept==3,TEXT("boss, lightning and protected shots preserved")))return false;
            Guards+=A.Blocks;
        }
        {
            // The pulse can move a remote device behind cover. Only a
            // visible section receives a material update on that frame.
            TGuardValue<int32> Flash(F.OutputCab.Applied.Flash,100-50*Mode);
            A.Update(F,.005f);
            if(!Check(F,A.Pulses==1&&A.Active()&&A.Hits<=Snap.Targets&&A.Device.IsValid()&&
                A.Lamp.IsValid(),TEXT("first pulse")))return false;
            if(Hero>=Crew::Aris&&!Check(F,A.Wake.Ready()&&A.Wake.Signatures>0&&
                A.Wake.Peak<=SignalCrew::Wake::Capacity&&A.Wake.PeakArea<=.0361f,
                TEXT("first pulse authored stroke and screen bounds")))return false;
            if(A.Device->IsVisible())
            {
                if(!Check(F,SignalColor(A,.91f+3.07f*(1.f-.5f*Mode)),TEXT("device pulse follows flash level")))return false;
                ++LitPulses;
            }
        }
        // Normal, irregular frame time, and a single large hitch.
        int Last=A.Pulses;
        for(int T=0;T<64&&A.Active();++T)
        {
            const float Delta=Mode==0?.117f:Mode==1?((T%2)?.651f:.017f):9.f;
            const int Expected=R::Due(Snap,A.Elapsed+Delta);
            A.Update(F,Delta);
            if(!Check(F,A.Kit.Mode==Mode&&A.Pulses==Expected&&A.Pulses>=Last&&A.Hits<=A.Pulses*Snap.Targets,
                TEXT("frame-independent pulse count")))return false;
            Last=A.Pulses;
        }
        const float Cool=F.HeroCD;
        if(Hero>=Crew::Aris&&!Check(F,!A.Wake.Ready()&&A.Wake.Signatures>=Snap.Shots&&
            A.Wake.Contacts>0&&A.Wake.PeakArea<=.0361f&&A.Wake.Peak<=SignalCrew::Wake::Capacity&&
            (Mode!=0||A.Wake.VisibleFrames>0),TEXT("impact brackets, bounded ink and cleanup")))return false;
        if(!Check(F,!A.Active()&&!A.Device.IsValid()&&!A.Lamp.IsValid()&&!F.PowerTime&&A.Kit.Hero==Hero&&A.Hits>0&&A.Beats>0&&
            A.Pulses==Snap.Shots&&A.Blocks==Snap.Capacity&&A.Hits<=Snap.Targets*Snap.Shots&&
            F.Bots.ContainsByPredicate([](const FHostile& B){return B.HP<B.Max;}),TEXT("visible damage, release, and cleanup")))return false;
        if((Spec.Effect==P::Guard||Spec.Effect==P::Veil||Style==R::EStyle::Aegis)&&
            !Check(F,A.Granted>0&&A.Granted<=F.P->MaxHP()*.351f,TEXT("bounded barrier")))return false;
        if((Spec.Effect==P::Mend||Spec.Effect==P::Repair||Style==R::EStyle::Restore)&&
            !Check(F,A.Restored>0,TEXT("healing pulse")))return false;
        if((Spec.Effect==P::Siphon||Style==R::EStyle::Capacitor)&&!Check(F,F.Magic.Mana>11,TEXT("mana reward")))return false;
        if(Spec.Effect==P::Rack&&!Check(F,F.Ammo>0&&F.Ammo<=F.P->Magazine(),TEXT("magazine reward")))return false;
        if(Spec.Effect==P::Haste&&!Check(F,F.Turbo>=Snap.Lift,TEXT("haste on contact")))return false;
        if(Spec.Effect==P::Chill&&!Check(F,F.Bots.ContainsByPredicate([&](const FHostile& B){return B.ChilledUntil>F.Age;}),
            TEXT("chilled contact")))return false;
        if(Spec.Effect==P::Fire&&!Check(F,F.Bots.ContainsByPredicate([](const FHostile& B){return B.Burn>0;}),
            TEXT("burning contact")))return false;
        if(Spec.Effect==P::Expose&&!Check(F,F.Bots.ContainsByPredicate([](const FHostile& B){return B.Marked>0;}),
            TEXT("mark contact")))return false;
        if(Spec.Effect==P::Stagger&&!Check(F,F.Bots.ContainsByPredicate([](const FHostile& B){return B.Stun>0;}),
            TEXT("stagger contact")))return false;
        Hits+=A.Hits;++Casts;
        if(!Check(F,F.Paths.Window.Code==Code&&F.Paths.Window.Phase==SlipPaths::EPhase::Armed,TEXT("landed pulses arm opening")))return false;
        ++Ready;
        Arrange(F,PC);
        PC.SetControlRotation((-Front).Rotation());
        if(!Check(F,F.Paths.Release(F)&&F.Paths.Window.Phase==SlipPaths::EPhase::Armed&&F.Paths.Action.Hero==INDEX_NONE,
            TEXT("miss retains action")))return false;
        AimAt(F,PC);
        const auto& Action=F.Paths.Action;
        const bool Alternate=SlipPaths::Other(Code);
        const int Max=OperatorFollow::Cap(OperatorFollow::Spec(Hero,Alternate).Shape);
        if(!Check(F,F.Paths.Release(F)&&Action.Hero==Hero&&Action.OperatorAlternate==Alternate&&Action.Pulses==1&&
            Action.Hits>0&&Action.Hits<=Max&&!F.Paths.Release(F)&&F.HeroCD==Cool&&
            F.Paths.Result==SlipPaths::ActionName(Hero,Code),TEXT("latched style, release and action cap")))return false;
        ++Follow;
        UE_LOG(LogTemp,Display,TEXT("Operators48 %02d %s style=%d pulses=%d hits=%d caught=%d follow=%s contacts=%d"),
            Hero,Crew::Name(Hero),Mode,A.Pulses,A.Hits,A.Blocks,*F.Paths.Result,Action.Hits);
        return true;
    }


    bool Cancel(AField& F,APlayerController& PC)
    {
        Reset(F,PC);
        F.HeroCast();
        auto& A=F.OperatorArt;
        if(!Check(F,A.Active()&&A.Device.IsValid(),TEXT("stale owner preparation")))return false;
        if(Hero>=Crew::Aris)
        {
            TGuardValue<float> FreeAim(F.Aim,0.f),NoSlide(F.Slide,0.f),NoRoll(F.Evade,0.f),SwapTest(F.Swap,0.f);
            TGuardValue<bool> NoFire(F.Firing,false),NoSpell(F.SpellAim,false);
            if(!Check(F,A.Wake.Ready()&&A.GestureTime(F,0.f,true)>.16f,TEXT("hold an open hand during release")))return false;
            F.Swap=.17f;
            if(!Check(F,A.GestureTime(F,0.f,true)==0.f,TEXT("quick swap cancels hand hold")))return false;
            F.Swap=0.f;
            if(!Check(F,A.GestureTime(F,0.f,true)==0.f,TEXT("swapping back cannot replay a hand hold")))return false;
        }
        if(Hero%3==0)
        {
            ++F.ActiveCrew.Stamp;
            A.Update(F,1.f);
        }
        else if(Hero%3==1)
        {
            F.P->Hero=Crew::Kest;
            A.Update(F,1.f);
        }
        else F.Mobility.Reset(F);
        return Check(F,!A.Active()&&!A.Device.IsValid()&&!A.Lamp.IsValid()&&!A.Wake.Ready()&&!A.Hits&&!A.Blocks,TEXT("interrupt cleanup and owner changes"));
    }
    bool PushWall(AField& F,APlayerController& PC)
    {
        Reset(F,PC);
        // Capture one ordinary target with a wall immediately behind it.
        // The incoming shock is legal. Moving through that wall is not.
        auto& Victim=F.Bots[0];
        const auto Start=Victim.Pos;
        if(!Shield(F))return false;
        auto* Wall=Cover.Get();
        Wall->SetWorldLocation(Start+FVector(0,0,111)+Front*112.);
        if(!Check(F,Nightglass::Projectile::Reach(F,F.Eye->GetComponentLocation(),Aim(Victim)),
            TEXT("clear line to target in front of wall")))return false;
        F.HeroCast();
        F.OperatorArt.Update(F,9.f);
        const double Raised=(Victim.Pos-Start)|Front;
        Release(Cover);
        return Check(F,F.OperatorArt.Hits>0&&Victim.HP<Victim.Max&&Raised>=0&&Raised<=96.,
            TEXT("ground displacement respects swept capsule"));
    }
    void Step(AField& F,APlayerController& PC)
    {
        if(!Watch(F,PC)||Done)return;
        // Suspend normal arena scheduling while feeding the power runtime.
        F.Wait=1;
        TGuardValue<float> Advance(F.Wait,0.f);
        if(Stage==6)
        {
            if(!BlockedCast(F,PC))return;
            Stage=7;
            return;
        }
        if(Stage==7)
        {
            if(!Execute(F,PC))return;
            if(++Mode<3)return;
            Mode=0;Stage=8;
            return;
        }
        if(Stage==8)
        {
            if(!Cancel(F,PC))return;
            if(Hero==Crew::Brax&&!PushWall(F,PC))return;
            if(++Hero<=R::Last){Stage=6;return;}
            Hero=Crew::Yara;
            F.Mobility.Reset(F);F.Paths.Cancel();ClearShots(F);
            if(!Check(F,Marks==R::Total&&Controllers==R::Total/2&&Textures==7&&Surfaces>=Marks*2&&
                Casts==R::Total*3&&Lamps==Casts&&LitPulses>0&&Hits>=Casts&&Guards>0&&Ready==Casts&&Follow==Casts&&Pauses==Casts&&Walls==R::Total&&
                !F.P->SaveRevision()&&!F.SaveFail&&!F.Practice&&!F.Story&&!F.Proof.Active,TEXT("coverage and transient profile")))return;
            End(F,true);
        }
    }
};
}
void FluxOperators48Trial(AField& F,APlayerController& PC,float Previous)
{
    static OperatorQA::FSession State;
    if(Previous<=0)State={};
    if(State.Done)return;
    if(!State.Check(F,F.Test&&F.TrialMode&&!F.Automation&&!F.TrialFail&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.SaveFail&&
       F.P&&F.P->GetOuter()==GetTransientPackage()&&!F.P->SaveRevision()&&F.Eye&&F.Clock<45.f&&
       FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&FParse::Param(FCommandLine::Get(),TEXT("NoGamepad")),
       TEXT("isolated offscreen test required")))return;
    State.Step(F,PC);
}
#endif
