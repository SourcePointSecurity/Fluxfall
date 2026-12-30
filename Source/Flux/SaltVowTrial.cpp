#include "SaltVow.h"
#if !UE_BUILD_SHIPPING
#include "SaltVowPose.h"
#include "ShellBeasts.h"
#include "Field.h"
#include "Standard.h"
#include "StormWarden.h"
#include "BlastCue.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace SaltVow::RehearsalTrial
{
struct FRecord
{
    TWeakObjectPtr<AField> Field;
    int Step=0,Case=0,Family=0,Mode=0,Angles=0,Tests=0,Seated=0,Officers=0;
    int Locks=0,Counters=0,Contacts=0,Dry=0,Dodges=0,Compact=0,Denied=0,Reports=0;
    float Since=0,Health=0;
    bool Done=false;
    FVector Ground{},Home{},Stand{},Watch{},Target{},Original{};
};
static void Empty(AField& F)
{
    for(auto& B:F.Bots)
    {
        StormWarden::Silence(B);
        if(IsValid(B.Actor))B.Actor->Destroy();
    }
    F.Bots.Reset();
    F.Squad.Reset();
    F.Packs.Reset();
    F.Orders.Reset(F);
    F.ClearHazards();
}
static bool Studio(AField& F,FRecord& R)
{
    // Use the shipped district. Seek an open testing site without deleting
    // walls or changing any collision filters on it.
    const FCollisionQueryParams Query(NAME_None,false,&F);
    auto Open=[&](FVector Floor)
    {
        if(!F.Nav.Walkable(Floor)||FMath::Abs(F.Nav.OnFloor(Floor).Z)>1.)return false;
        FHitResult Hit;
        return F.GetWorld()->LineTraceSingleByChannel(Hit,Floor+FVector(0,0,43),Floor-FVector(0,0,18),
            ECC_Visibility,Query)&&FMath::Abs(Hit.ImpactPoint.Z)<7.&&Hit.ImpactNormal.Z>.83;
    };
    for(int Try=0;Try<128;++Try)
    {
        const auto Site=Try?FVector(516.*(1+(Try-1)/16),0.,0.).RotateAngleAxis(22.5*(Try%16),FVector::UpVector):FVector::ZeroVector;
        if(!Open(Site))continue;
        for(int Rot=0;Rot<4;++Rot)
        {
            const auto Axis=FVector::ForwardVector.RotateAngleAxis(Rot*90.,FVector::UpVector);
            const auto Side=FVector::CrossProduct(FVector::UpVector,Axis);
            const auto Watch=Site-Axis*662.,Stand=Site+Axis*798.;
            if(!Open(Stand)||!Open(Watch)||
                F.GetWorld()->LineTraceTestByChannel(Stand+FVector(0,0,161),Watch+FVector(0,0,109),ECC_Visibility,Query))continue;
            bool Clear=true;
            for(int X=-5;Clear&&X<=5;++X)for(int Y=-6;Y<=6;++Y)
            {
                const auto Position=Site+Axis*(84.*X)+Side*(92.*Y);
                if(!Open(Position)){Clear=false;break;}
            }
            if(!Clear)continue;
            R.Ground=Site;
            R.Home=Site+FVector(0.,0.,98.);
            R.Watch=Watch+FVector(0.,0.,98.);
            R.Stand=Stand;
            return true;
        }
    }
    return false;
}
static AActor* Wall(AField& F,FVector Center,FVector Extent)
{
    auto* Body=F.GetWorld()->SpawnActor<AActor>();
    if(!Body)return nullptr;
    auto* Box=NewObject<UBoxComponent>(Body);
    Body->SetRootComponent(Box);
    Box->InitBoxExtent(Extent);
    Box->SetCanEverAffectNavigation(false);
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Box->SetCollisionResponseToAllChannels(ECR_Ignore);
    Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Box->SetGenerateOverlapEvents(false);
    Box->RegisterComponent();
    Body->SetActorLocation(Center);
    return Body;
}
static void Reset(AField& F,FHostile& B,const FRecord& R)
{
    F.SetActorLocation(R.Home,false,nullptr,ETeleportType::TeleportPhysics);
    StormWarden::Silence(B);
    B.Shell->State.Advance(ShellBeasts::Exposure+.25f);
    B.HP=B.Max;
    B.Stun=B.Strike=B.Dash=B.Disrupt=B.Flash=B.Readiness=B.Wind=B.WindMax=0.f;
    B.Burn=B.Marked=B.ArcUntil=B.ChilledUntil=B.FresnelUntil=0.f;
    B.Pos=B.Prev=R.Stand;B.Door={};B.Lock=R.Home;B.Attack=.19f;
    F.Anim(B,0.f,0.f);
}
static void Complete(AField& F,FHostile& B)
{
    for(int I=0;I<12;++I)ShellBeasts::Prepare(F,B,B.WindMax/12.f);
    B.Wind=0.f;
    F.EnemyAttack(B);
}
}

// -FluxTrial -FluxSaltVow -FluxSiege -NoGamepad -RenderOffscreen
// -UseFixedTimeStep -FPS=60 [-FluxShots]. No disk profile or slot is used.
void FluxSaltVowTrial(AField& F,APlayerController& PC,float Before)
{
    namespace Test=SaltVow::RehearsalTrial;
    static Test::FRecord R;
    if(Before<=0||R.Field.Get()!=&F){R={};R.Field=&F;}
    if(R.Done)return;
    const auto* Args=FCommandLine::Get();
    const float E=F.Clock-R.Since;
    auto Next=[&](int Phase){R.Step=Phase;R.Since=F.Clock;};
    auto Finish=[&](bool Good)
    {
        if(R.Done)return;
        R.Done=true;
        F.TrialFail|=!Good;
        UE_LOG(LogTemp,Display,TEXT("SaltVow complete %s seats=%d captains=%d locks=%d counters=%d contacts=%d dodges=%d small=%d blocked=%d dry=%d reports=%d views=%d checks=%d"),
            Good?TEXT("PASS"):TEXT("FAIL"),R.Seated,R.Officers,R.Locks,R.Counters,R.Contacts,R.Dodges,R.Compact,R.Denied,R.Dry,R.Reports,R.Angles,R.Tests);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool OK,const TCHAR* What)
    {
        ++R.Tests;
        if(!OK)
        {
            UE_LOG(LogTemp,Error,TEXT("SaltVow FAILED %s t=%.3f step=%d case=%d family=%d actors=%d left=%d hp=%.1f"),
                What,F.Clock,R.Step,R.Case,R.Family,F.Bots.Num(),F.Left,F.HP);
            if(F.Bots.Num()==1&&F.Bots[0].Shell&&F.Bots[0].Shell->Vow)
            {
                const auto& B=F.Bots[0];const auto& S=B.Shell->State;const auto& V=*B.Shell->Vow;
                UE_LOG(LogTemp,Error,TEXT("SaltVow evidence wind=%.3f max=%.3f attack=%.2f active=%d small=%d unsafe=%d visible=%d exposed=%.3f cracks=%d shots=%d live=%d elapsed=%.2f touches=%d"),
                    B.Wind,B.WindMax,B.Attack,int(S.Telling),int(S.Tight),V.Unsafe,int(SaltVow::Workshop::Visible(V)),
                    S.Open,S.Cracks,S.Releases,int(V.Cast.Live),V.Cast.Elapsed,V.Touches);
            }
            Finish(false);
        }
        return OK;
    };
    if(!Check(F.TrialMode&&F.Test&&!F.Automation&&!F.Story&&F.P&&!F.P->SaveRevision()&&
        F.P->GetOuter()==GetTransientPackage()&&!F.P->ReadOnly()&&!F.P->Bench.Loan&&
        !F.Practice&&!F.Proof.Active&&!F.Dead&&!F.TrialFail&&!F.SaveFail&&F.Eye&&F.GetWorld()&&
        FParse::Param(Args,TEXT("FluxSaltVow"))&&FParse::Param(Args,TEXT("FluxSiege"))&&
        FParse::Param(Args,TEXT("NoGamepad"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&E<10.f&&
        F.Clock<20.f+SaltVow::Count*2*13.f,TEXT("isolated profile, timing and render guards")))return;
    auto& P=*F.P;
    auto View=[&](const TCHAR* Label)
    {
        if(R.Mode)return;
        if(FParse::Param(Args,TEXT("FluxShots")))
        {
            const auto File=FString::Printf(TEXT("SaltVow%d_%s.png"),SaltVow::Index(R.Family),Label);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/File,false,false);
        }
        ++R.Angles;
    };
    auto Face=[&](FVector At){PC.SetControlRotation((At-F.Eye->GetComponentLocation()).Rotation());};
    if(R.Step==0)
    {
        if(F.Clock<.31f)return;
        P.JourneyId=0;F.Seed=P.CampaignSeed=757;P.Wave=1;P.PetSlot=0;P.CacheWave=0;
        F.Ready=true;F.Menu=F.Chart=F.GateEnabled=false;
        F.Sector();
        F.Wait=0;F.Opening.Active=false;F.Anomaly=0;
        F.Left=20;F.Spawn=999;F.Nav.Update(FVector::ZeroVector);
        Test::Empty(F);
        F.GetCharacterMovement()->StopMovementImmediately();
        F.GetCharacterMovement()->DisableMovement();
        if(!Check(F.Opening.Siege.Enabled&&F.BossPending&&F.EnemyMotion.Active&&
            Test::Studio(F,R),TEXT("existing arena with supported floor")))return;
        Next(1);return;
    }
    if(R.Step==1)
    {
        if(E<.07f)return;
        Test::Empty(F);
        F.HP=P.MaxHP();F.Shield=F.Evade=F.Turbo=0;F.Age=7;F.SinceHit=10;
        F.Spawn=999;F.Aim=F.Fire=F.Reload=F.Swap=F.Kick=0;
        F.SetActorLocation(R.Home,false,nullptr,ETeleportType::TeleportPhysics);
        F.Nav.Update(R.Home);
        F.Clear=F.Dead=F.Menu=F.Chart=F.HasBoss=false;
        F.Wait=0;F.BossPending=true;
        R.Family=SaltVow::Lancer+R.Case%SaltVow::Count;
        R.Mode=R.Case/SaltVow::Count;
        P.JourneyId=R.Mode;P.Wave=R.Mode?5:3;
        P.TrekLane=P.TrekHall=P.TrekSeals=P.TrekPaid=0;P.TrekGun=-1;
        P.TrekFreshOpening=P.TrekForecast=false;
        int Seed=1200;
        for(;Seed<1400&&SaltVow::Guest(Seed,R.Mode,P.Wave)!=R.Family;++Seed){}
        F.Seed=P.CampaignSeed=Seed;
        F.Dice.Initialize(135792+R.Case*341);
        if(R.Mode)
        {
            const int Lane=R.Case%2?Driftbound::Temper:Driftbound::Collection;
            const int Scout=Lane==Driftbound::Collection?Driftbound::Scout(P):-1;
            if(!Check(Driftbound::Book(P,Lane,Scout>=0?Scout:P.Equipped),TEXT("sign active expedition")))return;
        }
        F.Trek.Bind(F);
        F.Opening.Vow={};
        F.Opening.LastShell=0;
        auto& Siege=F.Opening.Siege;
        Siege.Begin(P.Wave);
        Siege.Round=SaltVow::Round;
        Siege.Count=F.Left=FluxSiege::Squad(P.Wave,Siege.Round);
        FluxLife::Begin(F);
        if(!Check(Seed<1400&&FluxStandards::Enabled(F)&&SaltVow::Workshop::Eligible(F),TEXT("legitimate wave three")))return;
        if(R.Mode)
        {
            TGuardValue<bool> Historical(P.TrekForecast,false);
            if(!Check(!SaltVow::Workshop::Eligible(F),TEXT("preserve older signed contracts")))return;
        }
        const int Total=Siege.Count,Prior=R.Officers;
        int Candidate=INDEX_NONE;
        for(int I=0;I<Total;++I)
        {
            F.AddBot();
            if(!Check(F.Bots.Num()==I+1&&F.Left==Total-I-1,TEXT("one ordinary body per seat")))return;
            const auto& Seat=F.Bots.Last();
            if(Seat.Maneuver.Standard)++R.Officers;
            if(!Seat.Shell||!Seat.Shell->Vow)continue;
            if(!Check(Candidate==INDEX_NONE&&Seat.Shell->State.Family==R.Family&&SaltVow::Seat(3,I,Total)&&
                R.Officers==Prior+1&&!Seat.Shell->Wings&&!Seat.Boss()&&!Seat.Variant&&!Seat.Maneuver.Enabled&&
                !Seat.Maneuver.Standard&&!Seat.Patrol.Kind&&!Seat.Court.Kind&&!Seat.Caravan.Kind&&!Seat.Giant&&
                !Seat.Chorus&&!Seat.Pursuit.Kind,TEXT("one natural specialist after captain")))return;
            Candidate=I;
        }
        if(!Check(F.Bots.IsValidIndex(Candidate)&&R.Officers==Prior+1&&F.Opening.Vow.Id==R.Family&&
            F.Opening.LastShell==SaltVow::Round,TEXT("scheduled captain and guest both present")))return;
        ++R.Seated;
        FHostile Keep=F.Bots[Candidate];
        F.Bots.RemoveAtSwap(Candidate);
        Test::Empty(F);F.Bots.Add(Keep);
        F.Left=20;F.BossPending=false;F.SavePending=false;
        auto& B=F.Bots[0];
        for(int I=0;I<SaltVow::PartCount;++I)
        {
            const auto* Mesh=B.Shell->Part[I].Get();
            if(!Check(Mesh&&Mesh->IsRegistered()&&Mesh->GetNumSections()>0&&
                Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("all 22 joint meshes")))return;
        }
        if(!Check(B.Shell->Lamp[0].IsValid()&&B.Shell->Lamp[1].IsValid()&&B.Shell->Lamp[5].IsValid()&&
            B.Shell->Lamp[6].IsValid()&&Wildhunt::SampleCount(B)==SaltVow::Samples,TEXT("timed lights and physical contacts")))return;
        Test::Reset(F,B,R);
        R.Original=SaltVow::Workshop::Pivot(B,5);
        Face(B.At(128));
        View(TEXT("Watch"));Next(2);return;
    }
    if(!Check(F.Bots.Num()==1&&F.Bots[0].Shell&&F.Bots[0].Shell->Vow&&F.Left==20&&
        !F.Clear&&!F.Dead,TEXT("single active trial encounter")))return;
    auto& B=F.Bots[0];
    auto& S=B.Shell->State;
    auto& V=*B.Shell->Vow;
    if(R.Step==2)
    {
        if(!S.Telling||B.Wind>.49f*B.WindMax)return;
        const auto& Cast=V.Cast;
        const auto Lock=F.GetActorLocation();
        if(!Check(!S.Tight&&Cast.Live&&SaltVow::Workshop::Visible(V)&&Cast.Id==R.Family&&
            B.WindMax>=SaltVow::Style(R.Family).Wind&&B.Lock.Equals(Lock,2.)&&
            Cast.Pattern.Used==SaltVow::Paint(R.Family,0,false).Used&&
            FVector::Dist(R.Original,SaltVow::Workshop::Pivot(B,5))>7.,TEXT("natural tell animates and paints exact form")))return;
        int Critical=0;
        for(int I=0;I<SaltVow::Samples;++I)
        {
            const auto Sample=Wildhunt::Sample(B,I);
            if(!Check(!Sample.Center.ContainsNaN()&&Sample.Radius>=10&&FVector::Dist(Sample.Center,B.At(85))<172.,
                TEXT("posed body contacts")))return;
            Critical+=int(Sample.Critical);
        }
        if(!Check(Critical==1&&Wildhunt::Sample(B,3).Critical&&
            Wildhunt::Aim(B).Equals(SaltVow::Workshop::Pivot(B,1,FVector(4.,0.,1.)),.5),TEXT("only the visor is critical")))return;
        ++R.Locks;R.Target=V.Floor;R.Health=F.HP;
        Face(B.At(143));View(TEXT("Ready"));
        Next(3);return;
    }
    if(R.Step==3)
    {
        if(E<.11f)return;
        const float Prior=B.HP;
        if(R.Case==0)
        {
            const int Ammo=F.Ammo;
            Face(Wildhunt::Aim(B));F.Aim=1;F.ConfirmCrit=F.Swap=F.Kick=0;F.Shoot();F.Aim=0;
            if(!Check(F.ConfirmCrit>0&&F.Ammo==Ammo-1,TEXT("live shot on moving visor")))return;
        }
        else F.Damage(0,.023f*B.Max,true);
        if(!Check(B.HP<Prior&&S.Cracks==1&&!S.Telling&&S.Open>0&&B.Stun>0&&!V.Cast.Live&&
            !SaltVow::Workshop::Visible(V)&&!B.WarningVoice.IsValid()&&!S.Releases,TEXT("confirmed critical break")))return;
        const float Exposed=ShellBeasts::Hit(F,B,10.f,false);
        if(!Check(FMath::IsNearlyEqual(Exposed,10.f*ShellBeasts::Bonus,.005f),TEXT("35 percent opening")))return;
        ++R.Counters;
        Next(4);return;
    }
    if(R.Step==4)
    {
        if(E<.33f)return;
        if(!Check(!S.Releases&&!S.Telling&&S.Open>0&&F.HP==R.Health,TEXT("no ghost follow through")))return;
        Face(B.At(118));View(TEXT("Broken"));
        Next(5);return;
    }
    if(R.Step==5)
    {
        if(E<.13f)return;
        Test::Reset(F,B,R);
        {
            TGuardValue<int32> LowFlash(F.OutputCab.Applied.Flash,25);
            ShellBeasts::Tell(F,B);
            if(!Check(V.Color==0.f&&SaltVow::Workshop::Visible(V),TEXT("steady signal on reduced flash")))return;
        }
        if(!Check(S.Telling&&!S.Tight,TEXT("full tell at restart")))return;
        const auto& Mark=V.Cast.Pattern.Mark[V.Cast.Pattern.Used-1];
        const auto At=V.World(Mark.Outline(.0))+FVector(0.,0.,20.);
        B.Disrupt=.3f;ShellBeasts::Prepare(F,B,.016f);
        if(!Check(!S.Telling&&S.Cracks==1&&!V.Cast.Live,TEXT("stun cancels without counterfeit break")))return;
        Test::Reset(F,B,R);
        auto* Obst=Test::Wall(F,At,FVector(11,11,9));
        if(!Check(IsValid(Obst),TEXT("support check obstacle")))return;
        ShellBeasts::Tell(F,B);
        Obst->Destroy();
        if(!Check(S.Telling&&S.Tight&&V.Cast.Small&&V.Cast.Pattern.Used==1&&
            V.Cast.Pattern.Mark[0].Radius==92.&&SaltVow::Workshop::Visible(V),TEXT("cramped footprint fallback")))return;
        ++R.Compact;
        V.Warning->SetVisibility(false);
        ShellBeasts::Prepare(F,B,.016f);
        if(!Check(!S.Telling&&!V.Cast.Live&&!S.Releases,TEXT("cancel when ink is lost")))return;
        Test::Reset(F,B,R);ShellBeasts::Tell(F,B);
        auto* Cover=Test::Wall(F,FMath::Lerp(R.Ground,R.Stand,.5)+FVector(0.,0.,145.),FVector(47.,47.,187.));
        if(!Check(IsValid(Cover)&&S.Telling&&!S.Tight,TEXT("cover after lock")))return;
        Test::Complete(F,B);
        Cover->Destroy();
        if(!Check(!S.Telling&&!V.Cast.Live&&!S.Releases&&!V.Touches&&F.HP==R.Health,TEXT("unseen strike refused")))return;
        ++R.Denied;
        for(int I=0;I<3;++I)
        {
            Test::Reset(F,B,R);ShellBeasts::Tell(F,B);
            if(!Check(S.Telling,TEXT("pressure test entry")))return;
            TGuardValue<bool> Blade(F.Blades.Applying,I==2);
            if(I==0){F.Pets.MarkTime=1.f;F.Pets.Marked=B.Actor;}
            if(I==1)B.ChilledUntil=F.Age+1.f;
            ShellBeasts::Hit(F,B,B.Max*(I==2?.101f:.127f),false);
            F.Pets.MarkTime=0;F.Pets.Marked.Reset();
            if(!Check(S.Cracks==2+I&&!S.Telling&&S.Open>0&&B.Wind==0.f,TEXT("pet, frost and blade pressure")))return;
            ++R.Counters;
        }
        Test::Reset(F,B,R);
        B.HP=B.Max*.42f;
        ShellBeasts::Tell(F,B);
        if(!Check(S.Telling&&!S.Tight&&V.Cast.Late&&SaltVow::Workshop::Visible(V),TEXT("wounded second pattern")))return;
        R.Target=V.Floor;
        F.SetActorLocation(R.Watch,false,nullptr,ETeleportType::TeleportPhysics);
        Face(R.Ground+FVector(0,0,26));
        Next(6);return;
    }
    if(R.Step==6)
    {
        if(!Check(R.Target.Equals(V.Floor,.01)&&B.Lock.Equals(R.Home,.01),TEXT("never follow a sidestep")))return;
        if(B.Wind<=B.WindMax*.54f&&S.Telling)
        {
            Face(R.Ground+FVector(0,0,24));View(TEXT("Pattern"));Next(7);
        }
        return;
    }
    if(R.Step==7)
    {
        if(!S.Releases)return;
        if(!Check(S.Releases==1&&!V.Touches&&!S.Telling&&!V.Cast.Live&&!SaltVow::Workshop::Visible(V)&&
            F.HP==R.Health&&F.Bolts.IsEmpty()&&F.Zones.IsEmpty(),TEXT("clean dodge without a lingering hitbox")))return;
        ++R.Dodges;
        Next(8);return;
    }
    if(R.Step==8)
    {
        if(E<.15f)return;
        Face(B.At(117));View(TEXT("Strike"));
        Next(9);return;
    }
    if(R.Step==9)
    {
        if(E<.13f)return;
        Test::Reset(F,B,R);
        F.HP=P.MaxHP();F.Shield=F.Evade=0;F.SinceHit=10;
        R.Health=F.HP;
        Face(B.At(134));ShellBeasts::Tell(F,B);
        if(!Check(S.Telling&&!S.Tight&&V.Cast.Live,TEXT("natural contact request")))return;
        Next(10);return;
    }
    if(R.Step==10)
    {
        if(S.Releases<2)return;
        if(!Check(S.Releases==2&&V.Touches==1&&!V.Cast.Live&&!SaltVow::Workshop::Visible(V)&&
            F.HP<R.Health&&R.Health-F.HP<42.f&&F.SinceHit<.22f&&F.Bolts.IsEmpty()&&F.Zones.IsEmpty(),
            TEXT("one regular hit in overlapping footprints")))return;
        const float HP=F.HP;
        ShellBeasts::Attack(F,B);
        if(!Check(S.Releases==2&&V.Touches==1&&F.HP==HP,TEXT("release is idempotent")))return;
        ++R.Contacts;
        Test::Reset(F,B,R);
        ShellBeasts::Tell(F,B);
        if(!Check(S.Telling&&V.Warning.IsValid(),TEXT("defeat during tell")))return;
        const auto Warning=V.Warning;
        const int Kills=P.Kills;
        F.Damage(0,B.HP*5.f+1000.f);
        auto& Ticket=F.Opening.Vow;
        if(!Check(F.Bots.IsEmpty()&&P.Kills==Kills+1&&Ticket.Down&&Ticket.Breaks==4&&
            !Ticket.Settled&&(!Warning.IsValid()||!Warning->IsVisible()),TEXT("one defeat and immediate cleanup")))return;
        // Exercise the real settlement entry point with production tests
        // barred from payment. Test receipt formatting on an isolated copy.
        const int Alloy=P.Alloy;
        const auto Marks=P.Edges.XP;
        auto Review=Ticket;
        SaltVow::Payout(F);
        if(!Check(!Ticket.Settled,TEXT("no partial sector payout")))return;
        {
            TGuardValue<bool> Clear(F.Clear,true);
            TGuardValue<int32> Last(F.Left,0);
            TGuardValue<int> End(F.Opening.Siege.Round,F.Opening.Siege.Total);
            SaltVow::Payout(F);
            SaltVow::Payout(F);
        }
        if(!Check(Ticket.Settled&&P.Alloy==Alloy&&P.Edges.XP==Marks&&SaltVow::Receipt(Ticket).IsEmpty(),
            TEXT("dry clear cannot write study or Alloy")))return;
        ++R.Dry;
        auto* Profile=DuplicateObject<UFluxSave>(&P,GetTransientPackage());
        if(!Check(Profile&&Profile->SaveRevision()==0,TEXT("isolated report profile")))return;
        SaltVow::Settle(*Profile,Review,true,true);
        SaltVow::Settle(*Profile,Review,true,true);
        {
            TGuardValue<SaltVow::FVisit> Inspection(F.Opening.Vow,Review);
            FSectorReport Panel;
            Panel.Collect(F);
            const auto* Result=Panel.Lists[FSectorReport::Summary].FindByPredicate(
                [](const FSectorReport::FLine& L){return L.Kind==TEXT("SALT VOW");});
            if(!Check(Result&&Result->Name==SaltVow::Receipt(Review)&&Review.Alloy==12&&Review.Study==8&&
                Profile->Alloy==Alloy+12&&P.Alloy==Alloy&&P.Edges.XP==Marks,TEXT("report reflects exact settled bonus")))return;
        }
        ++R.Reports;
        F.SavePending=false;
        ++R.Case;
        if(R.Case==SaltVow::Count*2)
        {
            if(!Check(R.Seated==8&&R.Officers==8&&R.Locks==8&&R.Counters==32&&R.Contacts==8&&
                R.Dodges==8&&R.Compact==8&&R.Denied==8&&R.Dry==8&&R.Reports==8&&R.Angles==20&&
                !F.SaveFail&&!P.SaveRevision(),TEXT("all eight campaign and signed cases")))return;
            Finish(true);return;
        }
        Next(1);
    }
}
#endif
