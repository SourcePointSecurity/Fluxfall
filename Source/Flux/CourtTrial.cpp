#include "FoldedCourt.h"
#include "CourtCaption.h"
#include "CourtMotion.h"
#include "Field.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFoldedCourtTest,"Flux.Court.Pressure",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFoldedCourtTest::RunTest(const FString&)
{
    using namespace FoldedCourt;
    bool OK=!Seats(0,5)&&!Seats(1,5)&&!Seats(2,42)&&Seats(1,6)==3&&Seats(1,13)==4;
    int Bound[5]={};
    for(int W=6;W<=88;++W)for(int Seed=0;Seed<17;++Seed)
    {
        FRoster R;
        const int N=FOpeningRanks::Regulars(W);
        for(int I=0;I<N;++I)
        {
            const int Kind=R.Pick(Seed,1,W,N,N-I,Fixture(1+(I+Seed)%4),0);
            if(!Valid(Kind))continue;
            OK&=I>=4&&N-I>=2;
            ++Bound[Kind];R.Commit(Kind,I);
            OK&=!R.Pick(Seed,1,W,N,N-I,Fixture(1+(I+Seed)%4),0);
        }
        OK&=R.Bound>0&&R.Bound<=Seats(1,W);
    }
    for(int K=1;K<=4;++K)
    {
        OK&=Bound[K]>0&&Wind(K)>1&&Force(K)>0;
        CourtMotion::Input I;
        I.Kind=K;
        for(int J=0;J<=60;++J)
        {
            I.Tell=J/60.f;I.Time=I.Tell*Wind(K);
            CourtMotion::Rig Rig;
            CourtMotion::Solve(Rig,I);
            OK&=Rig.Part[1].At.Z>=150&&Rig.Part[1].At.Z<=176;
            for(int P=0;P<CourtMotion::Count(K);++P)
                OK&=FMath::IsFinite(Rig.Part[P].Stretch)&&Rig.Part[P].Stretch>.01f;
        }
    }
    OK&=Wedge(202,30,0)&&!Wedge(-15,0,0)&&!Wedge(255,0,0);
    OK&=InLanes(130,-Gap)&&InLanes(0,Gap)&&!InLanes(0,0)&&!InLanes(0,206);
    OK&=Screen(100,300,false)==65&&Screen(500,300,false)==455&&Screen(100,300,true)==100;
    OK&=ClearWind(10,0,-1,2,0)&&!ClearWind(10,0,.01f,2,0)&&!ClearWind(10,0,-1,2,.01f);
    OK&=CanMask(3,true,true,false)&&!CanMask(2,true,true,false)&&!CanMask(3,true,true,true);
    const auto Stack=CampaignHud::Stack(false,51,true,false);
    const auto At=Caption(Stack,1280,720,640,290,true,true);
    OK&=At.Y>0&&FMath::Abs(At.X-640)>HalfLabel+105;
    TestTrue(TEXT("Court slots, wind poses, gap, silhouette and single ward"),OK);
    return OK;
}
#endif

#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Continuity.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace CourtProbe
{
struct FBlank final : FFluxStorage
{
    int Writes=0;
    int32 Journey()const override{return 1;}
    EFluxRead Read(int32,TArray<uint8>& Bytes)override{Bytes.Reset();return EFluxRead::Missing;}
    bool Write(int32,const TArray<uint8>&)override{++Writes;return false;}
};
struct FRecord
{
    TWeakObjectPtr<AField> Owner;
    FBlank Memory;
    int Next=5,Rest=0,Round=0,Checks=0,Views=0,Seen=0,Forms=0,Shots=0;
    float Began=-1,Marked=-1,Fired=-1,Finished=-1,Initial=0,Life=0;
    bool Ended=false,Lead=false,Lit=false,Pressed=false,Shoulder=false,Observed=false;
    FVector Here=FVector::ZeroVector;
    int Kind()const{return Round<8?Round%4+1:Round==8?4:2;}
};

bool Book(AField& F,FBlank& Memory,int W,bool Faro)
{
    F.P=FFluxContinuity::Load(Memory);
    if(!F.P||F.P->ReadOnly()||F.P->JourneyId!=1||F.P->SaveRevision())return false;
    F.P->CampaignSeed=F.Seed=757;F.P->Wave=W;F.P->Level=2;F.P->Equipped=0;
    F.P->TrekPaid=Driftbound::Hall(W)-1;
    if(Faro)
    {
        F.P->PetSlot=FieldPet::Faro;
        F.P->PetTrees.Init(0,5);F.P->PetXP.Init(0,5);
    }
    if(!Driftbound::Book(*F.P,Driftbound::Temper,0))return false;
    F.Ready=true;F.Menu=false;F.Sector();
    F.Nav.Update(F.GetActorLocation());
    return F.Bots.Num()==1&&!F.Bots[0].Court.Kind&&!F.Trek.Pending;
}

// Select a real roll and a compatible open appointment. The short combat
// scenes use a single support actor and omit unrelated mid-wave scheduling.
bool Seat(AField& F,int Kind,bool Pair)
{
    const int Host=FoldedCourt::Fixture(Kind);
    int Draw=5;
    const int Quota=FOpeningRanks::Regulars(6);
    for(;Draw<Quota-1;++Draw)
        if((Quota-Draw-2)%9&&F.CourtSeats.Pick(757,1,6,Quota,Quota-Draw,Host,0)==Kind)break;
    if(Draw>=Quota-1)return false;
    const int Want=Kind==1?0:Kind==2?16:Kind==3?34:93;
    int Seed=1;
    for(;Seed<8192;++Seed)if(FRandomStream(Seed).RandRange(0,99)==Want)break;
    if(Seed==8192)return false;
    F.Dice.Initialize(Seed);
    F.Convoy.Offered=3;F.VanguardSpent=true;
    F.Spawn=99;F.Anomaly=0;F.Left=Quota-Draw;
    F.SinceHit=6;F.Wait=0;F.ToastTime=0;
    F.AddBot();
    F.Left=Quota-2;
    if(F.Bots.Num()!=2)return false;
    auto& Other=F.Bots[0];
    Other.Pack.Natural=Pair;
    Other.Stun=90;
    Other.Pos=Other.Prev=F.Nav.OnFloor(Pair?FVector(1110,410,0):FVector(2150,-690,0));
    F.Anim(Other,.016f,0);
    auto& B=F.Bots[1];
    if(B.Court.Kind!=Kind||!B.Court.Rig||B.Type!=Host||!B.Core||B.Boss())return false;
    B.Pos=B.Prev=F.Nav.OnFloor(FVector(Kind==1?460.:983.,0,0));
    B.Turn=180;B.Attack=.48f;
    F.Anim(B,.016f,0);
    return FVector::DistSquared(FoldedCourt::Face(B),Wildhunt::Sample(B,3).Center)<1;
}
}

void FluxCourtTrial(AField& F,float Previous)
{
    using namespace CourtProbe;
    static FRecord S;
    if(S.Owner.Get()!=&F){S=FRecord{};S.Owner=&F;}
    if(S.Ended)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    const auto* Flags=FCommandLine::Get();
    const float T=F.Clock;
    auto End=[&](const TCHAR* Why)
    {
        S.Ended=true;
        if(!Why)
        {
            UE_LOG(LogTemp,Display,TEXT("Court PASS rooms=%d checks=%d appearances=%d kinds=%x masks=%d views=%d writes=%d t=%.2f"),
                S.Round,S.Checks,S.Seen,S.Forms,S.Shots,S.Views,S.Memory.Writes,T);
        }
        else
        {
            F.TrialFail=true;
            const auto* Enemy=F.Bots.FindByPredicate([](const FHostile& B){return B.Court.Kind>0;});
            UE_LOG(LogTemp,Error,TEXT("Court FAIL %s round=%d order=%d t=%.2f n=%d hp=%.2f enemy=%d life=%.2f wind=%.2f attack=%.2f stun=%.2f breaks=%d ward=%.2f age=%.2f bind=%.2f"),
                Why,S.Round,S.Next,T,F.Bots.Num(),F.HP,Enemy?Enemy->Court.Kind:0,Enemy?Enemy->HP:0,Enemy?Enemy->Wind:0,
                Enemy?Enemy->Attack:0,Enemy?Enemy->Stun:0,Enemy?Enemy->Court.Breaks:-1,Enemy?Enemy->Court.Ward:0,F.Age,F.Bind);
        }
        FPlatformMisc::RequestExit(false);
    };
    if(!PC||!F.P||!F.Test||!F.TrialMode||F.Automation||F.Practice||F.Proof.Active||F.Story||!F.Eye||
       !FParse::Param(Flags,TEXT("FluxCourt"))||!FParse::Param(Flags,TEXT("NoGamepad"))||
       !FParse::Param(Flags,TEXT("RenderOffscreen"))||!FParse::Param(Flags,TEXT("FluxTrial")))
    {End(TEXT("isolated synthetic offscreen controller run required"));return;}
    const bool Shots=FParse::Param(Flags,TEXT("FluxShots")),Classic=FParse::Param(Flags,TEXT("ClassicCourt"));
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    float X=0,Y=0;
    bool Aim=false,Fire=false,CastKey=false;
    ON_SCOPE_EXIT
    {
        auto Axis=[&](FKey Key,float V)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,S.Ended?0.f:V,T-Previous,1,FPlatformTime::Cycles64()));
        };
        Axis(EKeys::Gamepad_LeftX,X);Axis(EKeys::Gamepad_LeftY,Y);
        Axis(EKeys::Gamepad_LeftTriggerAxis,Aim?1.f:0.f);
        Axis(EKeys::Gamepad_RightTriggerAxis,Fire?1.f:0.f);
        if(S.Shoulder!=(CastKey&&!S.Ended))
        {
            S.Shoulder=CastKey&&!S.Ended;
            PC->InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_LeftShoulder,
                S.Shoulder?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        }
    };
    if(T<.15f)return;
    if(F.TrialFail||F.Dead||F.Clear||T>78||(S.Began>=0&&T-S.Began>6.5f)){End(TEXT("state or timeout"));return;}
    auto Check=[&](bool OK,const TCHAR* Detail){++S.Checks;if(!OK)End(Detail);return OK;};
    auto Snap=[&](const TCHAR* Label)
    {
        if(!Shots)return;
        const auto Name=FString::Printf(TEXT("FoldedCourt%02d%s.png"),S.Round+1,Label);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
        ++S.Views;
    };
    if(S.Rest>0){--S.Rest;F.Wait=.45f;return;}
    if(S.Next<=12)
    {
        const int W=S.Next++;
        if(!Check(Book(F,S.Memory,W,false),TEXT("signed profile")))return;
        const bool Warden=W%4==0;
        if(!Check(F.HasBoss==Warden&&F.BossPending!=Warden,TEXT("director and lead")))return;
        const int Initial=F.Left;
        int Count=0,Mask=0;
        for(int J=0;J<Initial;++J)
        {
            F.Age+=FMath::Max(.05f,F.Spawn);
            if(F.Opening.Active)F.Opening.Add(F);else F.AddBot();
            if(!Check(F.Bots.Num()==2&&F.Left==Initial-J-1,TEXT("quota")))return;
            auto& B=F.Bots.Last();
            if(const int K=B.Court.Kind)
            {
                if(!Check(!Classic&&!Warden&&W>5&&J>=4&&FoldedCourt::Valid(K)&&!B.Boss()&&
                    !B.Patrol.Kind&&!B.Caravan.Kind&&!B.Variant&&B.Court.Rig.IsValid(),TEXT("safe ordinary seat")))return;
                ++Count;Mask|=1<<K;++S.Seen;S.Forms|=1<<K;
            }
            B.Actor->Destroy();
            F.Bots.Pop(EAllowShrinking::No);
        }
        if(!Check(Count<=FoldedCourt::Seats(1,W)&&Count==F.CourtSeats.Bound,TEXT("seat cap")))return;
        UE_LOG(LogTemp,Display,TEXT("Court roll W=%d ward=%d quota=%d Court=%d mask=%x"),W,int(Warden),Initial,Count,Mask);
        S.Rest=2;F.Wait=.45f;return;
    }
    if(Classic){End(S.Seen==0&&!S.Memory.Writes?nullptr:TEXT("classic recruitment leaked"));return;}
    if(S.Round==11)
    {
        End(S.Shots==4&&S.Seen>0&&S.Memory.Writes==0&&(!Shots||S.Views==17)?nullptr:TEXT("evidence counts"));
        return;
    }
    const int K=S.Kind();
    const bool Dodge=S.Round<4,Break=S.Round>=4&&S.Round<8,Pair=S.Round==8,Spell=S.Round==9,Pet=S.Round==10;
    if(S.Began<0)
    {
        if(!Check(Book(F,S.Memory,6,Pet)&&F.BossPending&&!F.HasBoss,TEXT("sector six")))return;
        if(!Check(Seat(F,K,Pair),TEXT("bound compatible host and lens")))return;
        if(!Check(F.P->SpellSlot(0)==0&&(!Pet||F.Pets.Id==FieldPet::Faro),TEXT("starter kit")))return;
        if(Pet)F.Pets.Cooldown=99;
        S.Began=T;S.Marked=S.Fired=S.Finished=-1;
        S.Lit=S.Pressed=S.Observed=false;
        S.Here=F.GetActorLocation();S.Initial=F.HP;S.Life=F.Bots[0].HP;
        return;
    }
    if(S.Finished>=0)
    {
        if(T-S.Finished>.3f){++S.Round;S.Began=-1;}
        return;
    }
    if(!Check(F.Bots.Num()==2,TEXT("actors present")))return;
    auto& B=F.Bots[1];auto& U=B.Court;
    const auto Target=Pair&&S.Fired>=0?F.Bots[0].At(100):Break?FoldedCourt::Face(B):B.At(113);
    PC->SetControlRotation((Target-F.Eye->GetComponentLocation()).Rotation());
    if(S.Marked<0)
    {
        if(!U.Casting)return;
        if(!Check(B.Wind>0&&U.Linked==Pair,TEXT("first tell")))return;
        S.Marked=T;
        if(Pet)F.Pets.Cooldown=.12f;
    }
    const float Age=T-S.Marked;
    if(Dodge)
    {
        // Let the controller complete its sidestep before looking down.
        if(Shots&&K>=3&&Age>.98f&&Age<1.26f)
        {
            const FVector Focus=U.Origin-U.Axis*(K==3?226.:36.)+FVector(0,0,18);
            PC->SetControlRotation((Focus-F.Eye->GetComponentLocation()).Rotation());
            if(!S.Observed&&Age>1.11f)
            {
                S.Observed=true;
                Snap(K==3?TEXT("Lanes"):TEXT("Halo"));
            }
        }
        if(Age>.17f&&Age<.93f)
        {
            if(K==1)Y=-1;
            if(K==2||K==4)X=1;
        }
        if(!S.Lit&&U.Tell>.24f)
        {
            if(!Check(K==2||(U.Tape.IsValid()&&U.Tape->IsVisible()),TEXT("floor outline")))return;
            S.Lit=true;Snap(TEXT("Tell"));
        }
        if(S.Fired<0&&B.Pattern>0)
        {
            if(!Check(U.Strike>0&&S.Lit&&!U.Casting&&(!U.Tape.IsValid()||!U.Tape->IsVisible())&&
                (K!=2||F.Bolts.Num()==1),TEXT("release and cleanup")))return;
            S.Fired=T;Snap(TEXT("Release"));
        }
        if(S.Fired>=0&&T-S.Fired>.93f)
        {
            const double Travel=FVector::Dist2D(F.GetActorLocation(),S.Here);
            if(!Check((K==3?Travel<72:Travel>215)&&F.HP>=S.Initial-.01f&&!U.Breaks,TEXT("evade or hold center")))return;
            UE_LOG(LogTemp,Display,TEXT("Court evade kind=%d travel=%.0f wind=%.2f loss=%.2f"),K,Travel,S.Fired-S.Marked,S.Initial-F.HP);
            S.Finished=T;
        }
    }
    else if(Break)
    {
        Aim=true;
        if(U.Breaks>0)
        {
            if(!Check(U.Breaks==1&&U.Broken>0&&B.Wind<=0&&B.Stun>0&&B.Pattern==0&&
                (!U.Tape.IsValid()||!U.Tape->IsVisible()),TEXT("mask stopped release")))return;
            ++S.Shots;Snap(TEXT("Break"));S.Finished=T;
        }
        else Fire=Age>.38f;
    }
    else if(Pair)
    {
        if(U.Ward>0&&S.Fired<0)
        {
            if(!Check(F.Bots[0].Court.GuardedBy.Get()==B.Actor,TEXT("ward owner")))return;
            S.Fired=T;Snap(TEXT("Tether"));
        }
        if(S.Fired>=0)
        {
            Aim=true;Fire=T-S.Fired>.3f;
            if(F.Bots[0].HP<S.Life)
            {
                if(!Check(U.Ward<=0&&!U.Linked&&!F.Bots[0].Court.GuardedBy.IsValid(),TEXT("single contact")))return;
                S.Finished=T;Fire=false;
            }
        }
    }
    else
    {
        if(Spell)
        {
            Aim=true;
            if(Age>.31f&&!S.Pressed){S.Pressed=true;CastKey=true;}
        }
        const bool Landed=Pet?F.Pets.Contacts>0:(F.Magic.Casts[0]>0&&F.Magic.Hits[0]>0);
        if(Landed&&B.Stun>0&&!U.Casting)
        {
            if(!Check(B.Pattern==0&&B.Wind<=0&&U.Breaks==0,TEXT("stun interrupts without mask credit")))return;
            Snap(Pet?TEXT("Faro"):TEXT("Spell"));S.Finished=T;
        }
    }
}
#endif
