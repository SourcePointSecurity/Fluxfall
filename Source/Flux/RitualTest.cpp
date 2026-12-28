#include "Field.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace FluxRitualTrial
{
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<UBoxComponent> Wall;
    int Screens=0, Count=0, Pulses=0;
    float Interval=0, IceDuration=0, Frozen=0, StuckAt=-1, Damage=0;
    FVector StormStart{},BeforeSwap{};
    bool Burst=false,Bell=false,Fork=false,Star=false,Ended=false;
};
}
#endif

// Isolated controller integration exercise. Fixture changes set initial waves,
// encounters and positions only. Never inject a focus selection, cast, hit
// counter, spell slot or artificial spell damage.
void AField::RitualTest(float Previous)
{
#if !UE_BUILD_SHIPPING
    static FluxRitualTrial::FRun Run;
    if(Run.Owner.Get()!=this || Previous<=0)
    {
        Run=FluxRitualTrial::FRun{};
        Run.Owner=this;
    }
    if(Run.Ended)return;
    auto Finish=[&](const TCHAR* Reason)
    {
        if(Run.Wall.IsValid())Run.Wall->DestroyComponent();
        Run.Ended=true;
        if(Reason || TrialFail)
        {
            TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("RitualTest complete FAIL %s t=%.3f row=%d school=%d node=%d focus=%d slots=%d/%d"),
                Reason?Reason:TEXT("prior failure"),Clock,Rituals.Row,School,Node,BoundFocus,
                P?P->SpellSlot(0):-1,P?P->SpellSlot(1):-1);
        }
        else UE_LOG(LogTemp,Display,TEXT("RitualTest complete PASS views=%d pulses=%d bell=%d"),Run.Screens,Run.Pulses,Magic.BellBreaks);
        FPlatformMisc::RequestExit(false);
    };
    if(!Test || !TrialMode || Practice || !P || !Controller || P->CampaignSeed!=757 ||
        !FParse::Param(FCommandLine::Get(),TEXT("FluxRitual")))
    { Finish(TEXT("disposable trial required"));return; }
    if(Clock>30){ Finish(TEXT("gallery timeout"));return; }
    Ready=true;Spawn=999;BossPending=false;SavePending=false;
    auto* PC=CastChecked<APlayerController>(Controller);
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    auto Tap=[&](float Time){return Previous<Time && Clock>=Time;};
    auto During=[&](float From,float To){return Clock>=From && Clock<To;};
    auto Button=[&](float Time,FKey Key)
    {
        if(Tap(Time) || Tap(Time+.067f))
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Tap(Time)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](FKey Key,float Value)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,Value,Clock-Previous,1,FPlatformTime::Cycles64()));
    };
    auto Check=[&](bool Good,const TCHAR* What)
    {
        if(!Good){ Finish(What);return false; }
        UE_LOG(LogTemp,Display,TEXT("RitualTest OK %s t=%.3f"),What,Clock);
        return true;
    };
    const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    auto Shot=[&](const TCHAR* Name)
    {
        if(Capture)
        {
            if(FScreenshotRequest::IsScreenshotRequested()){Finish(TEXT("pending previous screenshot"));return;}
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        }
        UE_LOG(LogTemp,Display,TEXT("RitualTest shot %s t=%.3f"),Name,Clock);
        ++Run.Screens;
    };
    auto ArenaReset=[&]()
    {
        for(auto& B:Bots)if(B.Actor)B.Actor->Destroy();
        Bots.Reset();Magic.Reset(*this);Squad.Reset();
        Left=24;Anomaly=0;SinceHit=3;Aim=0;
        PC->SetControlRotation(FRotator(-4,0,0));
    };
    auto Target=[&](int Type,double X,double Y,bool Live=false)
    {
        AddBot(Type);
        auto& Bot=Bots.Last();
        Bot.Pos=Bot.Prev=Nav.OnFloor(FVector(X,Y,0));
        Bot.HP=Bot.Max=30000;
        Bot.Attack=Live?.06f:99.f;
        Bot.Stun=Live?0.f:60.f;
        Bot.Turn=float((GetActorLocation()-Bot.Pos).Rotation().Yaw);
        Bot.Actor->SetActorLocationAndRotation(Bot.At(85),FRotator(0,Bot.Turn,0));
    };
    auto LookAt=[&](FVector At){ PC->SetControlRotation((At-Eye->GetComponentLocation()).Rotation()); };
    auto Equipped=[&](int Id)
    {
        if(!FocusMesh || BoundFocus!=Id || P->RitualSlot!=Id ||
           !HandParts.IsValidIndex(FFluxHandRig::LeftSleeve) ||
           FocusMesh->GetAttachParent()!=HandParts[FFluxHandRig::LeftSleeve].Get() ||
           FocusMesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
        for(int I=0;I<UFluxSave::SchoolCount;++I)if(P->Spell(I).Focused!=(Id==I))return false;
        if(Id<0)return !FocusMesh->IsVisible() && FocusMesh->GetNumSections()==0;
        return FocusMesh->IsRegistered() && FocusMesh->IsVisible() && FocusMesh->GetNumSections()>0;
    };
    auto VisibleTrap=[&](FVector Point)
    {
        TInlineComponentArray<UProceduralMeshComponent*> Parts(this);
        int Count=0;
        for(auto* Part:Parts)
            if(Part->IsRegistered() && Part->IsVisible() && Part->GetNumSections()>0 &&
               FVector::DistSquared(Part->GetComponentLocation(),Point)<4.)++Count;
        return Count>=2;
    };
    const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
    const FKey X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
    const FKey Up=EKeys::Gamepad_DPad_Up,Down=EKeys::Gamepad_DPad_Down,View=EKeys::Gamepad_Special_Left;
    const FKey LB=EKeys::Gamepad_LeftShoulder,RB=EKeys::Gamepad_RightShoulder;
    auto Close=[&](float T){ Button(T,B);Button(T+.18f,B);Button(T+.36f,B); };
    // Hold the actual trigger across each D-pad or bumper edge. Later LT and
    // RT rising edges in the open spellbook bind different schools.
    const bool LT=During(.17f,.44f)||During(2.85f,3.15f)||During(5.56f,5.94f)||
        During(6.19f,6.53f)||During(6.86f,7.21f)||During(7.26f,7.54f)||
        During(8.84f,9.18f)||During(11.5f,11.84f)||During(14.23f,14.53f)||
        During(14.93f,15.09f)||During(16.38f,16.69f)||During(17.34f,17.64f)||
        During(23.24f,23.55f)||During(24.33f,24.60f);
    Axis(EKeys::Gamepad_LeftTriggerAxis,LT?1.f:0.f);
    Axis(EKeys::Gamepad_RightTriggerAxis,During(18.82f,18.98f)?1.f:0.f);
    Axis(EKeys::Gamepad_LeftY,During(16.79f,17.16f)?.89f:During(19.66f,20.05f)?-.72f:0.f);

    if(Tap(.1f))
    {
        ArenaReset();
        if(!Check(P->Wave==1 && P->SpellSlot(0)==0 && P->SpellSlot(1)==1 &&
            P->RitualProgress(0)==0 && P->RitualTarget<0 && Equipped(-1),TEXT("empty focus and default spell slots")))return;
    }
    Button(.30f,Up);Button(.54f,View);Button(.74f,A);
    if(Tap(.89f))
    {
        if(!Check(Menu && Tree && Node>=60 && Rituals.Open && Rituals.Row==0 &&
            P->RitualTarget==0 && !P->RitualOwned(0),TEXT("LT Up, View, A tracks Prism")))return;
        Shot(TEXT("RitualTrack"));
    }
    Button(.98f,X);
    if(Tap(1.12f) && !Check(P->RitualTarget<0 && Rituals.Open,TEXT("X clears tracked hunt")))return;
    Button(1.18f,A); Close(1.39f);
    if(Tap(1.98f))
    {
        if(!Check(!Menu && !Tree && !Rituals.Open && P->RitualTarget==0,TEXT("returned to combat with hunt selected")))return;
        Target(Wildhunt::Prism,684,0);
        Damage(0,50000);
        if(!Check(P->RitualProgress(0)==2 && P->RitualClaimed(0) && P->RitualBonusWave==1 &&
           P->RitualCredit(Wildhunt::Prism,false,false)==INDEX_NONE,TEXT("natural plus marked credit, no duplicate stamp")))return;
    }
    if(Tap(2.19f))
    {
        // Compress only the prerequisite encounters. Use the same stamped
        // progression transition as a kill, without editing a record, slot or rank.
        P->RitualCredit(Wildhunt::Weevil,false,false);
        P->RitualCredit(Wildhunt::Sentry,false,false);
        for(int Wave=2;Wave<=4;++Wave)
        {
            P->Wave=Wave;
            if(Wave==2)P->RitualCredit(Wildhunt::Prism,false,false);
            P->RitualCredit(Wildhunt::Weevil,false,false);
            if(Wave<4)P->RitualCredit(Wildhunt::Sentry,false,false);
        }
        if(!Check(P->RitualOwned(0)&&P->RitualOwned(1)&&P->RitualProgress(2)==3 &&
           P->RitualTarget<0 && !P->RitualOwned(3),TEXT("tracked completion clears pin, Pack Bell remains locked")))return;
        Target(Wildhunt::Sentry,512,0);
        Damage(0,50000);
    }
    if(Tap(2.49f))
    {
        if(!Check(P->RitualOwned(2)&&P->RitualOwned(3)&&Rituals.Until>Age &&
            Rituals.Detail.Contains(TEXT("Pack Bell")) && Magic.ActiveTomes()>0,TEXT("third completion awarded Pack Bell and dropped a tome")))return;
        Shot(TEXT("RitualEarned"));
    }
    Button(3.00f,Up);Button(3.24f,View);Button(3.43f,A);
    if(Tap(3.59f))
    {
        if(!Check(Rituals.Open && Equipped(0),TEXT("Prism charm mounted on left sleeve")))return;
        Shot(TEXT("RitualLoadout"));
    }
    Close(3.73f);

    if(Tap(4.34f))
    {
        if(!Check(!Menu && Equipped(0),TEXT("focus survived menu exit without rebinding weapon")))return;
        ArenaReset();
        Target(Wildhunt::Prism,1485,-190,true);
        Target(1,379,66);
        LookAt(Bots[1].At(105));
    }
    if(Tap(5.42f))
    {
        const auto& Plate=Squad.Panel;
        const FVector Start=Eye->GetComponentLocation(),Delta=Bots[1].At(105)-Start;
        if(!Check(Plate.Active() && Plate.Owner.Get()==Bots[0].Actor && Plate.Ward.Get()==Bots[1].Actor &&
            Squad.PanelHit(Start,Delta.GetSafeNormal(),float(Delta.Size()))>=0 &&
            FVector::Dist2D(Bots[0].Pos,Bots[1].Pos)>P->Spell(0).Radius,
            TEXT("charged panel covers reticle target outside projector jump radius")))return;
        Shot(TEXT("RitualPanel"));
    }
    Button(5.72f,LB);
    if(During(5.73f,6.f) && Magic.Casts[0] && !Run.Fork)
    {
        if(!Check(Magic.Casts[0]==1 && Magic.Hits[0]==1 && Magic.FocusForks==0 && Heal<=0 &&
            Bots[0].HP<Bots[0].Max && Bots[1].HP==Bots[1].Max && Magic.DamageDone[0]>0,
            TEXT("Prism Fork redirects a shielded shot to its active projector")))return;
        Run.Fork=true;Shot(TEXT("RitualFork"));
    }
    if(Tap(6.04f))
    {
        if(!Run.Fork){Finish(TEXT("missing LT LB projector cast"));return;}
        ArenaReset();
        // The rear target is beyond reach of both near targets. A purely
        // sequential chain would stop at the front pair.
        Target(1,1190,0);Target(0,601,-182);Target(7,554,189);Target(2,1940,160);
        LookAt(Bots[0].At(105));
    }
    Button(6.34f,LB);
    if(During(6.35f,6.58f) && Magic.Casts[0] && !Run.Star)
    {
        const float R=P->Spell(0).Radius;
        if(!Check(FVector::Dist2D(Bots[3].Pos,Bots[1].Pos)>R &&
            FVector::Dist2D(Bots[3].Pos,Bots[2].Pos)>R &&
            Magic.FocusForks==3 && Magic.Hits[0]==4 &&
            !Bots.ContainsByPredicate([](const FHostile& Bot){return Bot.HP>=Bot.Max;}),
            TEXT("all three branches reached separate targets from first conductor")))return;
        Run.Star=true;Shot(TEXT("RitualStar"));
    }
    if(Tap(6.63f))
    {
        if(!Run.Star){Finish(TEXT("missing branching cast"));return;}
        ArenaReset();
        // Three closer choices compete with the fourth, distant linked Prism.
        // Four total hits including the initial target leave one unhurt.
        Target(1,762,0);Target(2,572,-185);Target(0,917,-171);Target(1,865,199);
        Target(Wildhunt::Prism,1490,-114,true);
        LookAt(Bots[0].At(105));
    }
    if(Tap(6.94f) && !Check(Bots[4].Wind>0 && Bots[4].Hunt.Linked,TEXT("natural Prism link awaiting interruption")))return;
    Button(7.01f,LB);
    if(Tap(7.18f))
    {
        int Skipped=0;
        for(int I=1;I<4;++I)Skipped+=int(Bots[I].HP==Bots[I].Max);
        if(!Check(Magic.Hits[0]==4 && Skipped==1 && Bots[4].HP<Bots[4].Max &&
            Bots[4].Wind<=0 && !Squad.Panel.Active(),TEXT("live projector prioritized over nearer branch")))return;
    }
    Button(7.4f,Up);Button(7.61f,View);Button(7.77f,Down);Button(7.94f,A);Close(8.12f);
    if(Tap(8.68f))
    {
        if(!Check(!Menu && Equipped(1) && P->SpellSlot(1)==1,TEXT("Ember Snare in right slot with distinct charm")))return;
        ArenaReset();Target(0,863,17);
        PC->SetControlRotation(FRotator(-17,0,0));
    }
    Button(8.98f,RB);
    if(Tap(9.44f))
    {
        FVector At;
        if(!Check(Magic.Casts[1]==1 && Pulse<=0 && Magic.HasSnare(&At) && VisibleTrap(At) &&
            At.Z>12 && At.Z<18 && At.X>378 && At.X<578 && !Magic.Hits[1] &&
            !Magic.SnareTrips && !Magic.SnareBursts,TEXT("LT RB embeds visible floor trap before damage")))return;
        Shot(TEXT("RitualTrap"));
        // The real pursuer now crosses the contact radius on foot.
        Bots[0].Stun=0;Bots[0].Attack=9;
    }
    if(During(9.50f,11.32f) && !Run.Burst && Magic.SnareTrips>0)
    {
        if(!Check(Magic.SnareTrips==1 && Magic.SnareBursts==1 && !Magic.HasSnare() &&
            Magic.ActiveFireballs()==0 && Magic.Hits[1]>0 && Bots[0].HP<Bots[0].Max,
            TEXT("enemy approach detonated trap exactly once")))return;
        Run.Burst=true;Shot(TEXT("RitualBurst"));
    }
    if(Tap(11.38f))
    {
        if(!Check(Run.Burst && Magic.SnareBursts==1,TEXT("no extra floor trap explosion")))return;
        ArenaReset();Target(0,648,0);
        // A visibility-channel fixture separates a target inside the trigger
        // radius. It also provides an unambiguous vertical contact surface.
        auto* Wall=NewObject<UBoxComponent>(GetWorld()->GetWorldSettings());
        Wall->SetBoxExtent(FVector(20,500,260));
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
        Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Wall->SetWorldLocation(FVector(570,0,190));
        Wall->RegisterComponent();Run.Wall=Wall;
    }
    Button(11.64f,RB);
    if(During(11.71f,14.08f) && Run.StuckAt<0 && Magic.HasSnare())Run.StuckAt=Clock;
    if(Tap(12.24f))
    {
        FVector At;
        if(!Check(Magic.HasSnare(&At) && VisibleTrap(At) && FMath::Abs(At.X-536.)<3. && At.Z>100. &&
            FVector::Dist(At,Wildhunt::Body(Bots[0]))<.56*P->Spell(1).Radius &&
            !Magic.SnareTrips && !Magic.SnareBursts,TEXT("wall trap visible, nearby enemy occluded")))return;
    }
    if(Tap(13.46f) && !Check(Magic.HasSnare() && !Magic.SnareTrips,TEXT("wall occlusion preserved arming duration")))return;
    if(Tap(14.06f))
    {
        if(!Check(Run.StuckAt>0 && !Magic.HasSnare() && Magic.SnareBursts==1 && Magic.SnareTrips==0 &&
            Magic.Hits[1]==0 && Bots[0].HP==Bots[0].Max,TEXT("timeout burst cannot damage through wall")))return;
        if(Run.Wall.IsValid())Run.Wall->DestroyComponent();
        ArenaReset();
    }

    // Cycle twice with Y, bind left with LT, select Squall with View + A.
    Button(14.37f,Up);Button(14.56f,Y);Button(14.75f,Y);
    Button(15.21f,View);Button(15.43f,A);Close(15.64f);
    if(Tap(16.22f))
    {
        if(!Check(!Menu && P->SpellSlot(0)==2 && Equipped(2),TEXT("controller bound and equipped Squall")))return;
        Target(1,382,78);
        LookAt(Bots[0].At(105));
        const auto Stats=P->Spell(2);
        Run.Count=Stats.Count;Run.Interval=Stats.Interval;
        Run.IceDuration=Stats.Duration;Run.Damage=Stats.Damage;
        Run.StormStart=GetActorLocation();
    }
    Button(16.51f,LB);
    if(Tap(16.66f))
    {
        if(!Check(Magic.Casts[2]==1 && Magic.Hits[2]==1 && Magic.ActiveShards()>0 &&
           FVector::Dist2D(Magic.StormAt,Run.StormStart)<3. && FMath::Abs(Magic.StormAt.Z-8.)<1.,
           TEXT("Squall started around caster with first pulse and falling shards")))return;
        Shot(TEXT("RitualSquall"));
    }
    if(Tap(17.33f))
    {
        Run.BeforeSwap=GetActorLocation();
        if(!Check(FVector::Dist2D(Run.BeforeSwap,Run.StormStart)>91. &&
           FVector::Dist2D(Run.BeforeSwap,Magic.StormAt)<45. && Magic.Hits[2]>=2,
           TEXT("storm followed left-stick movement")))return;
    }
    Button(17.49f,Up);Button(17.69f,View);Button(17.91f,Down);
    if(Tap(18.04f))Run.Frozen=Magic.StormTime;
    Button(18.11f,A);
    if(Tap(18.26f))
    {
        if(!Check(Rituals.Open && Rituals.Row==3 && Equipped(3) && !P->Spell(2).Focused &&
            P->Spell(2).Interval>Run.Interval && Run.Frozen>1.f && Magic.StormTime==Run.Frozen,
            TEXT("Pack Bell replaced Squall in menu while world time stayed paused")))return;
        Shot(TEXT("RitualSwap"));
    }
    Button(18.43f,B);Button(18.64f,Y);
    // RT binds wolf on the right. Two B presses now close book and inventory.
    Button(19.11f,B);Button(19.31f,B);
    if(Tap(19.55f) && !Check(!Menu && P->SpellSlot(1)==3 && Equipped(3) &&
        Magic.StormTime>0 && Magic.StormTime<Run.Frozen,TEXT("right spell bound, original storm resumed")))return;
    if(Tap(20.30f))
    {
        if(!Check(FVector::Dist2D(Run.BeforeSwap,GetActorLocation())>84. &&
           FVector::Dist2D(Magic.StormAt,GetActorLocation())<42. && Magic.StormTime>0,
           TEXT("Squall still follows after replacing focus")))return;
    }
    if(During(16.43f,22.91f) && Magic.Hits[2]>Run.Pulses)
    {
        const float Elapsed=Run.IceDuration-Magic.StormTime;
        if(Magic.Hits[2]!=Run.Pulses+1 || FMath::Abs(Elapsed-Run.Pulses*Run.Interval)>.066f)
        { Finish(TEXT("pulse skipped, doubled or changed cadence"));return; }
        ++Run.Pulses;
    }
    if(Tap(22.94f))
    {
        if(!Check(Magic.Hits[2]==Run.Count && Run.Pulses==Run.Count && Magic.StormTime<=0 &&
            Magic.ActiveShards()==0 && FMath::Abs(Magic.DamageDone[2]-Run.Count*Run.Damage)<.2f,
            TEXT("original cadence, pulse count, damage snapshot and shard expiry")))return;
    }

    if(Tap(23.08f))
    {
        ArenaReset();
        const FVector Here=GetActorLocation();
        Target(Wildhunt::Sentry,Here.X+632,Here.Y+76,true);
        Target(1,Here.X+286,Here.Y-168);
        LookAt(Here+FVector(600,0,4));
    }
    if(Tap(23.28f) && !Check(Bots[0].Wind>.7f && Bots[0].Stun<=0 &&
       FVector::Dist2D(Bots[0].Pos,GetActorLocation())>FVector::Dist2D(Bots[1].Pos,GetActorLocation()),
       TEXT("Sentry naturally charging behind nearer decoy")))return;
    Button(23.39f,RB);
    if(Tap(23.55f))
    {
        if(!Check(Magic.Casts[3]==1 && Magic.ActiveWolves()==1 && Magic.WolfTime>0 &&
           Bots[0].Wind>0 && Magic.BellBreaks==0,TEXT("Pack Bell summoned during warning")))return;
        Shot(TEXT("RitualWolf"));
    }
    if(During(23.57f,24.36f) && Magic.BellBreaks && !Run.Bell)
    {
        if(!Check(Magic.BellBreaks==1 && Magic.Hits[3]==1 &&
            Bots[0].Wind<=0 && Bots[0].Pattern==0 && Bots[0].Stun>P->Spell(3).Stun &&
            Bots[0].HP<Bots[0].Max && Bots[1].HP==Bots[1].Max,
            TEXT("first bite chose winding enemy, doubled stagger and interrupted release")))return;
        Run.Bell=true;
        LookAt(Bots[0].At(55));
        Shot(TEXT("RitualBell"));
    }
    if(Tap(24.38f) && !Check(Run.Bell && Bots[0].Pattern==0 && Magic.BellBreaks==1,
        TEXT("interrupted Sentry never fired")))return;
    Button(24.46f,Up);Button(24.67f,View);Button(24.84f,Down);Button(25.02f,X);
    if(Tap(25.18f) && !Check(Rituals.Open && Rituals.Row==3 && Equipped(-1) && P->RitualOwned(3),
        TEXT("X unequips charm while preserving unlocks")))return;
    Close(25.30f);
    if(Clock>25.92f)
    {
        if(Capture && FScreenshotRequest::IsScreenshotRequested())return;
        if(!Check(Run.Screens==12 && !Rituals.Open && !Menu && Equipped(-1) &&
            P->SpellSlot(0)==2 && P->SpellSlot(1)==3 && P->RitualTarget==INDEX_NONE,
            TEXT("clean return with both spell bindings intact")))return;
        Finish(nullptr);
    }
#endif
}
