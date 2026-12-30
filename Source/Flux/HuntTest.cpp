#include "Field.h"
#include "PolarGallery.h"
#include "Wildhunt.h"
#include "WildhuntVisual.h"
#include "SilverLayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace FluxHuntTrial
{
enum class ECase { Panel, Orb, Line, Strafe, Breaker, Turns, Blind, Done };
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    ECase Case=ECase::Panel;
    bool Placed=false, Ended=false, Tell=false, Release=false, Landed=false, Stowed=false;
    float Started=0, ReleasedAt=0, Intervened=-1, InitialHP=0, LastHP=0;
    int Hits=0, Pulses=0, Bullets=0, First=-1;
    FVector Frozen{}, InitialPos{};
    int Shots=0;
    WildhuntVisual::FInspection Rest,Braked;
};
}
#endif

void AField::HuntTest(float Previous)
{
#if !UE_BUILD_SHIPPING
    using ECase=FluxHuntTrial::ECase;
    static FluxHuntTrial::FRun Run;
    if(Run.Owner.Get()!=this || Previous<=0)
    {
        Run=FluxHuntTrial::FRun{};
        Run.Owner=this;
    }
    if(Run.Ended)return;
    auto Stop=[&](const TCHAR* Reason)
    {
        Run.Ended=true;
        if(Reason || TrialFail)
        {
            TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("HuntTest complete FAIL case=%d reason=%s clock=%.2f wind=%.2f pattern=%d HP=%.1f"),
                int(Run.Case),Reason?Reason:TEXT("external failure"),Clock,Bots.IsEmpty()?0.f:Bots[0].Wind,
                Bots.IsEmpty()?-1:Bots[0].Pattern,HP);
        }
        else UE_LOG(LogTemp,Display,TEXT("HuntTest complete PASS cases=7 views=%d"),Run.Shots);
        FPlatformMisc::RequestExit(false);
    };
    if(!Test || !TrialMode || Practice || !P || !Controller || Seed!=757 || P->CampaignSeed!=757 ||
       !FParse::Param(FCommandLine::Get(),TEXT("FluxHunt")))
    {
        Stop(TEXT("requires disposable trial"));return;
    }
    if(Clock<.14f)return;
    const bool Frames=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    const bool Render=FluxSilver::Enabled();
    if(Frames && !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {
        Stop(TEXT("gallery requires offscreen rendering"));return;
    }
    if(Clock>36.f || (Run.Placed && Clock-Run.Started>7.f))
    {
        Stop(TEXT("attack, screenshot or recovery timed out"));return;
    }
    if(Run.Case==ECase::Done)
    {
        if(Frames && FScreenshotRequest::IsScreenshotRequested())return;
        Stop(Run.Shots==6?nullptr:TEXT("missing telegraph or release view"));return;
    }
    Ready=true;SavePending=false;
    auto* PC=CastChecked<APlayerController>(Controller);
    auto AimAt=[&](FVector Point)
    {
        PC->SetControlRotation((Point-Eye->GetComponentLocation()).Rotation());
    };
    auto Shot=[&](const TCHAR* Name)
    {
        if(Frames)
        {
            if(FScreenshotRequest::IsScreenshotRequested())return false;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        }
        ++Run.Shots;
        UE_LOG(LogTemp,Display,TEXT("HuntTest shot %s t=%.2f"),Name,Clock);
        return true;
    };
    auto Next=[&](const TCHAR* MessageText)
    {
        UE_LOG(LogTemp,Display,TEXT("HuntTest OK %s t=%.2f"),MessageText,Clock);
        const auto Later=ECase(int(Run.Case)+1);
        const int Images=Run.Shots;
        Run=FluxHuntTrial::FRun{};
        Run.Owner=this;Run.Shots=Images;Run.Case=Later;
    };
    // Only stage the combatants and their initial cooldown. The live
    // UpdateEnemies ledger, sight checks, animation and attack branches own
    // every wind, lock, damage event and recovery from this point.
    if(!Run.Placed)
    {
        if(Frames && FScreenshotRequest::IsScreenshotRequested())return;
        if(Run.Case==ECase::Panel&&!WildhuntVisual::Study())
        {
            Stop(TEXT("invalid Wildhunt casting, shutter or projector clearance"));return;
        }
        if(Run.Case==ECase::Panel || Run.Case==ECase::Blind)
        {
            P->Wave=Run.Case==ECase::Blind?38:1;
            PolarGallery::Restore44(*P);
            Sector();
        }
        for(auto& Unit:Bots)if(Unit.Actor)Unit.Actor->Destroy();
        Bots.Reset();Squad.Reset();
        Spawn=999;Left=8;BossPending=HasBoss=false;Anomaly=0;
        HP=P->MaxHP();Shield=0;Evade=Bind=0;SinceHit=3;
        GetCharacterMovement()->StopMovementImmediately();
        const double Z=GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.;
        FVector Start(0,0,Z),At(715,0,0);
        if(Run.Case==ECase::Blind)
        {
            // A real sliding blind. Stand inside the room, with the Sentry
            // outside so the eye line clears the low stone sill.
            bool Found=false;
            for(const auto& R:FluxMap(GetWorld()))
            {
                if(R.Kind!=2 || R.Half.X<1730 || R.Half.Y<1730)continue;
                for(int I=0;I<4;++I)
                {
                    FVector D=FRotator(0,I*90.,0).Vector();
                    auto Bar=[&](double Height)
                    {
                        const FVector From=R.Center+D*1500+FVector(0,0,Height);
                        return GetWorld()->LineTraceTestByChannel(From,From+D*360,ECC_Visibility,
                            FCollisionQueryParams(NAME_None,false,this));
                    };
                    if(!Bar(83) || Bar(183))continue;
                    const FVector Outside=R.Center+D*1930, Inside=R.Center+D*958;
                    if(!Nav.Walkable(Outside) || !Nav.Walkable(Inside))continue;
                    Start=Inside+FVector(0,0,Z);At=Outside;
                    Found=true;break;
                }
                if(Found)break;
            }
            if(!Found){ Stop(TEXT("no open firing window"));return; }
        }
        SetActorLocation(Start,false,nullptr,ETeleportType::TeleportPhysics);
        const int Gun=Run.Case==ECase::Breaker?81:0;
        P->Owned.AddUnique(Gun);P->Equip(Gun);Equip();
        Ammo=P->Magazine();Swap=Reload=Fire=Kick=0;
        auto Place=[&](int Type,FVector Point)
        {
            AddBot(Type);
            auto& B=Bots.Last();
            B.Pos=B.Prev=Nav.OnFloor(Point);
            B.Turn=float((Start-B.Pos).Rotation().Yaw);
            B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
            B.Attack=.085f;
        };
        if(Run.Case==ECase::Panel)
        {
            Place(Wildhunt::Prism,FVector(645,-139,0));
            Place(1,FVector(689,115,0));
            // The passive ward cannot shoot at, or run away from, the test.
            Bots.Last().Stun=9;Bots.Last().HP=Bots.Last().Max=10000;
            AimAt(FVector(664,0,110));
        }
        else if(Run.Case==ECase::Turns)
        {
            Place(Wildhunt::Sentry,FVector(932,-142,0));
            Place(Wildhunt::Weevil,FVector(756,142,0));
            AimAt(FVector(805,0,110));
        }
        else
        {
            if(Run.Case==ECase::Breaker)At.X=524;
            if(Run.Case==ECase::Orb)At.X=660;
            Place(Run.Case==ECase::Orb?Wildhunt::Weevil:Wildhunt::Sentry,At);
            if(Run.Case==ECase::Breaker)Bots[0].HP=Bots[0].Max=10000;
            AimAt(At+FVector(0,0,Run.Case==ECase::Orb?76.:153.));
        }
        if(Squad.Orb.Active() || Squad.Panel.Active() || !Zones.IsEmpty() || !Bolts.IsEmpty())
        {
            Stop(TEXT("previous attack leaked into next encounter"));return;
        }
        if(!WildhuntVisual::Inspect(Bots[0],Run.Rest)||Run.Rest.Scars||Run.Rest.Draw>.01f)
        {
            Stop(TEXT("fresh Wildhunt armor must be stowed and unscarred"));return;
        }
        Run.InitialPos=Start;
        Run.InitialHP=Run.LastHP=HP;
        Run.Placed=true;Run.Started=Clock;
        return;
    }

    if(Bots.Num()!=(Run.Case==ECase::Panel || Run.Case==ECase::Turns?2:1) || Dead || Clear)
    {
        Stop(TEXT("combatants or trial sector unexpectedly removed"));return;
    }
    auto& Enemy=Bots[0];
    WildhuntVisual::FInspection Live;
    if(Render&&!WildhuntVisual::Inspect(Enemy,Live))
    {
        Stop(TEXT("missing active armor, plate finish, attachment or linked warning light"));return;
    }
    auto Deployed=[&]()
    {
        if(!Render)return true;
        const bool Shutter=Enemy.Type==Wildhunt::Sentry;
        if(Live.Draw<.48f||Live.Main.Equals(Run.Rest.Main,.001)||
           Live.Accessory.Equals(Run.Rest.Accessory,.001)||Live.Amber!=Shutter)return false;
        UE_LOG(LogTemp,Display,TEXT("Wildhunt mechanism type=%d triangles=%d draw=%.2f amber=%d"),Enemy.Type,Live.Triangles,Live.Draw,int(Live.Amber));
        return true;
    };
    if(HP<Run.LastHP-.1f)++Run.Hits;
    Run.LastHP=HP;
    if(Enemy.Wind>0 && !FMath::IsNearlyEqual(Enemy.WindMax,Wildhunt::Tell(Enemy.Type),.001f))
    {
        Stop(TEXT("incorrect warning profile"));return;
    }
    if(Enemy.Pattern>0 && !Run.ReleasedAt)Run.ReleasedAt=Clock;
    switch(Run.Case)
    {
    case ECase::Panel:
    {
        auto& Guarded=Bots[1];
        const auto& Plate=Squad.Panel;
        if(Enemy.Wind>0 && Enemy.Wind<.27f && !Run.Tell)
        {
            if(!Enemy.Hunt.Linked || Enemy.Hunt.Ally.Get()!=Guarded.Actor){Stop(TEXT("invalid support link"));return;}
            if(!Deployed()){Stop(TEXT("shield did not open with support link"));return;}
            Run.Tell=Shot(TEXT("HuntPrismTell"));
        }
        if(Enemy.Pattern==0)return;
        if(!Run.Release)
        {
            if(!Run.Tell || !Plate.Active() || Plate.Owner.Get()!=Enemy.Actor || Plate.Ward.Get()!=Guarded.Actor)
            {
                Stop(TEXT("Prism failed to deploy"));return;
            }
            const FVector Front=Plate.Center+Plate.Normal*220;
            if(!FMath::IsNearlyEqual(Squad.PanelHit(Front,-Plate.Normal,300),220.f,.1f) ||
               Squad.PanelHit(Front,-Plate.Normal,210)>=0 ||
               Squad.PanelHit(Front+Plate.Right*(Plate.HalfWidth+10),-Plate.Normal,300)>=0 ||
               Squad.PanelHit(Plate.Center-Plate.Normal*220,Plate.Normal,300)>=0)
            {
                Stop(TEXT("panel failed facing, depth or flank"));return;
            }
            Run.Release=Shot(TEXT("HuntPrismRelease"));
            return;
        }
        if(Clock-Run.ReleasedAt<.20f || Fire>0)return;
        if(Ammo<=0 || Run.Bullets>10 || Clock-Run.ReleasedAt>2.65f)
        {
            Stop(TEXT("shield did not break under rifle fire"));return;
        }
        // Fire the normal hitscan weapon through the full environment query.
        // Use a fresh reticle every round, staying within the normal cadence.
        const bool Protected=Plate.Active();
        const float Before=Plate.HP,Health=Guarded.HP;
        AimAt(Guarded.At(78));
        Shoot();++Run.Bullets;
        if(Protected)
        {
            if(Guarded.HP!=Health || Plate.HP>=Before){Stop(TEXT("panel failed to intercept a shot"));return;}
        }
        else
        {
            if(Plate.HP>0 || Run.Bullets<2 || Guarded.HP>=Health){Stop(TEXT("exposed ward was not hittable"));return;}
            Next(TEXT("Prism linked, absorbed rifle fire, shattered and exposed ward"));
        }
        return;
    }
    case ECase::Orb:
    {
        if(Enemy.Wind>0 && Enemy.Wind<.24f && !Run.Tell)
        {
            if(!Deployed()){Stop(TEXT("mortar guards and jaws did not unfold"));return;}
            Run.Tell=Shot(TEXT("HuntWeevilTell"));
        }
        if(Enemy.Pattern==0)return;
        const auto& Ball=Squad.Orb;
        if(!Run.Release)
        {
            if(!Run.Tell || !Ball.Flying()){ Stop(TEXT("missing Weevil projectile"));return; }
            if(Ball.Age<.09f)return;
            if(Ball.At.Z<=Ball.From.Z+18 || FVector::Dist2D(Ball.At,Ball.From)<35)
            {
                Stop(TEXT("orb did not rise and advance"));return;
            }
            Run.Release=Shot(TEXT("HuntWeevilRelease"));
            return;
        }
        if(Ball.Flying())return;
        if(!Zones.IsEmpty())
        {
            const auto& Ring=Zones.Last();
            if(FVector::Dist2D(Ring.Pos,Run.InitialPos)>12 || FMath::Abs(Ring.Pos.Z-6.)>2. ||
               !FMath::IsNearlyEqual(Ring.Radius,Wildhunt::PulseRadius))
            {
                Stop(TEXT("Weevil pulse departed locked ground point"));return;
            }
            if(!Run.Landed)
            {
                if(Run.Hits!=Run.Pulses){ Stop(TEXT("pulse skipped warning or damage"));return; }
                ++Run.Pulses;Run.Landed=true;
            }
        }
        else
        {
            Run.Landed=false;
            if(!Ball.Active())
            {
                if(Run.Pulses!=3 || Run.Hits!=3){Stop(TEXT("expected three warned damage pulses"));return;}
                Next(TEXT("Weevil swept arc and three separate pulse warnings and hits"));
            }
        }
        return;
    }
    case ECase::Line:
        if(Enemy.Wind>0 && Enemy.Hunt.Locked && !Run.Tell)
        {
            if(Enemy.Wind>Wildhunt::AimFreeze+.001f || Enemy.Wind<Wildhunt::AimFreeze-.055f)
            {
                Stop(TEXT("wrong Sentry freeze time"));return;
            }
            if(!Deployed()){Stop(TEXT("wing brakes, iris or lock color failed"));return;}
            Run.Tell=Shot(TEXT("HuntSentryTell"));
        }
        if(!Enemy.Pattern)return;
        if(!Run.Tell || Run.Hits!=1 || HP>=Run.InitialHP || Enemy.Strike<=0)
        {
            Stop(TEXT("exposed player missed by Sentry"));return;
        }
        if(!Run.Release)Run.Release=Shot(TEXT("HuntSentryRelease"));
        if(Run.Release && Clock-Run.ReleasedAt>.19f)Next(TEXT("Sentry tracked, locked and hit stationary player once"));
        return;
    case ECase::Strafe:
        if(Enemy.Wind>0 && Enemy.Hunt.Locked)
        {
            if(!Run.Tell){Run.Frozen=Enemy.Hunt.LineEnd;Run.Tell=true;Run.Braked=Live;}
            if(Render&&(!Live.Amber||!Live.Main.Equals(Run.Braked.Main,.001)||
               !Live.Accessory.Equals(Run.Braked.Accessory,.001)))
            {
                Stop(TEXT("locked optical brake continued animating"));return;
            }
            if(FVector::Dist(Enemy.Hunt.LineEnd,Run.Frozen)>1.)
            {
                Stop(TEXT("Sentry homed after locking"));return;
            }
            AddMovementInput(FVector::RightVector,1.f);
        }
        if(Enemy.Pattern>0)
        {
            if(!Run.Tell || FVector::Dist2D(GetActorLocation(),Run.Frozen)<65 || Run.Hits!=0)
            {
                Stop(TEXT("crossing shot was not dodged"));return;
            }
            Next(TEXT("real capsule movement broke locked shot"));
        }
        return;
    case ECase::Breaker:
        if(Run.Intervened<0 && Enemy.Wind>0 && Enemy.Wind<.23f)
        {
            if(P->Gun().Model!=19 || !Enemy.Hunt.Locked){ Stop(TEXT("Breaker fixture not ready"));return; }
            const float Before=Enemy.HP;
            AimAt(Wildhunt::Body(Enemy));
            Aim=1;
            Shoot();
            if(Enemy.HP>=Before || Enemy.Stun<=0 || Enemy.Wind>0 || Enemy.PushCD<=0)
            {
                Stop(TEXT("Breaker failed to strike and stagger Sentry"));return;
            }
            Run.Intervened=Clock;
        }
        if(Run.Hits || Enemy.Pattern){Stop(TEXT("staggered Sentry discharged"));return;}
        // Inspect the first actual recovery, before the next tracking
        // wind. A Sentry can already be drawing again at the damage check.
        if(Render&&Run.Intervened>=0&&Clock>Run.Intervened&&Enemy.Wind<=0&&
           Live.Scars>=2&&!Live.Amber&&Live.Draw<.1f&&
           Live.Accessory.GetRotation().Equals(Run.Rest.Accessory.GetRotation(),.02)&&
           Live.Accessory.GetTranslation().Equals(Run.Rest.Accessory.GetTranslation(),.75))
            Run.Stowed=true;
        if(Run.Intervened>=0 && Clock-Run.Intervened>.46f)
        {
            if(Render&&(!Run.Stowed||Live.Scars<2||Live.Amber))
            {
                UE_LOG(LogTemp,Error,TEXT("Wildhunt stagger stowed=%d scars=%d draw=%.3f amber=%d health=%.1f/%.1f"),
                       int(Run.Stowed),Live.Scars,Live.Draw,int(Live.Amber),Enemy.HP,Enemy.Max);
                Stop(TEXT("stagger must reopen iris and retain exposed steel"));return;
            }
            if(Render)UE_LOG(LogTemp,Display,TEXT("Wildhunt armor PASS contacts=0 scarred=%d stowed=1"),Live.Scars);
            Next(TEXT("Breaker pellets and stagger canceled charged Sentry"));
        }
        return;
    case ECase::Turns:
    {
        int Charging=0,Current=-1;
        for(int I=0;I<Bots.Num();++I)if(Bots[I].Wind>0){++Charging;Current=I;}
        if(Charging>1 || (Charging && (Squad.Orb.Active() || !Zones.IsEmpty())))
        {
            Stop(TEXT("overlapping charged threats"));return;
        }
        if(Current>=0)
        {
            if(Run.First<0)Run.First=Current;
            else if(Run.First!=Current)
            {
                if(Bots[Run.First].Pattern!=1){Stop(TEXT("lost or monopolized first turn"));return;}
                Next(TEXT("contested special slot passed to second attacker"));
            }
        }
        return;
    }
    case ECase::Blind:
        if(Enemy.Pattern || Run.Hits){Stop(TEXT("Sentry fired through a closed blind"));return;}
        if(Run.Intervened<0 && Enemy.Wind>0 && Enemy.Hunt.Locked)
        {
            const FVector From=Enemy.Hunt.Origin;
            auto Obscured=[&](){
                return GetWorld()->LineTraceTestByChannel(From,GetActorLocation(),ECC_Visibility,
                    FCollisionQueryParams(NAME_None,false,this));
            };
            if(Obscured()){Stop(TEXT("warning not visible before closing blind"));return;}
            TickArena(GetWorld(),5.f);
            if(!Obscured()){Stop(TEXT("interior shutter failed to block shot"));return;}
            Run.Intervened=Clock;
        }
        if(Run.Intervened>=0 && Clock-Run.Intervened>.49f)
        {
            if(Enemy.Wind>0 || Enemy.Attack<=0){Stop(TEXT("blind did not cancel lock into recovery"));return;}
            Next(TEXT("sliding cover canceled a real Sentry lock"));
        }
        return;
    default:Stop(TEXT("unexpected combat phase"));return;
    }
#endif
}
