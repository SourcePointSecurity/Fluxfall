#include "Spillway.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Cistern.h"
#include "Skyvault.h"
#include "Railhead.h"

namespace Sliprace
{
static bool Regular(const AField& F)
{
    return F.P&&F.P->JourneyId==1&&F.P->Wave>=5&&!F.HasBoss&&F.BossPending&&F.Ready&&
        !F.Dead&&F.HP>0&&!F.Clear&&!F.Practice&&!F.Proof.Active&&!F.Story&&!F.Vigil.Active&&
        !F.Dungeon.Active()&&!F.Summit.Active()&&!F.Estuary.Active()&&!F.Passage.Active()&&
        !F.Opera.Active()&&!F.Redoubt.Active()&&!F.Lantern.Active()&&!F.Aviary.Active()&&
        !F.Trek.Pending&&F.Trek.Mode(F)&&F.Trek.Room==F.P->Wave;
}
static bool Open(const AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
}

void FSpillway::Reset()
{
    Erase();
    *this=FSpillway{};
}
FVector FSpillway::Wheel(const AField& F)const
{
    return Track.Feet(F.Nav,Track.Length)+FVector(0,0,93);
}

bool FSpillway::Seek(AField& F)
{
    using namespace Sliprace;
    // Amortize a bounded scan. Reject low beams with a sweep following the
    // actual incline before allocating art. In particular this rejects a
    // visually open but unjumpable underpass.
    const auto* Rail=FluxRailhead(F.GetWorld());
    const auto Key=unsigned(F.P->CampaignSeed)^unsigned(Room)*0x7af26b69u;
    int Sweeps=0;
    for(int Checks=0;Cursor<FTrack::End&&Checks<14&&Sweeps<1;++Checks)
    {
        const int Index=Cursor++;
        if(!Track.Candidate(F.Nav,Key,Index))continue;
        auto Reserved=[this](FVector P)
        {
            for(auto X:Reserve)if((P-X).SizeSquared()<338.*338.)return true;
            return false;
        };
        auto Roomy=[&](const FTrack& A,FVector B)
        {
            if(Rail&&Rail->Plan.Present())
                for(int X=-240;X<A.Length+71;X+=127)
                    if(FMath::Abs(Rail->Plan.Track.Local(A.Point(X)).Y)<640)return false;
            for(auto X:Reserve)if(A.Near(X,94.))return false;
            ++Sweeps;
            if(!Open(F,A.Grate+FVector(0,0,162),B+FVector(0,0,93)))return false;
            const auto Shape=FCollisionShape::MakeBox(FVector(6,282,128));
            const auto Rot=A.Along.Rotation().Quaternion();
            const FCollisionQueryParams Test(NAME_None,false,&F);
            return A.Free(F.Nav,[&](FVector From,FVector To)
            {
                return !F.GetWorld()->SweepTestByChannel(From,To,Rot,ECC_Visibility,Shape,Test);
            });
        };
        if(!Track.Test(F.Nav,Reserved,Roomy))continue;
        Track.Site=Index;
        Run.Place(Track.Length,Side(F.P->CampaignSeed,Room));
        Reserve.Reset();
        if(Bind(F))return true;
        Erase();Room=-1;return false;
    }
    if(Cursor>=FTrack::End){Reserve.Reset();Room=-1;}
    return false;
}

void FSpillway::Tick(AField& F,float Dt)
{
    using namespace Sliprace;
    if(Room<0||!F.P||F.P->JourneyId!=1)return;
    if(F.Menu||F.Chart||F.Wait>0||!F.Ready||Dt<=0||!F.Eye)return;
    if(!Regular(F)||F.P->ReadOnly()||(Room>0&&Room!=F.P->Wave))
    {
        if(Room>0){Erase();Room=-1;}
        return;
    }
    if(!Room)
    {
        Room=F.P->Wave;
        if(!Offered(F.P->CampaignSeed,Room)||Room<=F.P->SpillwayWave||
           FParse::Param(FCommandLine::Get(),TEXT("ClassicSpillway"))){Room=-1;return;}
        Reserve=FluxObjectiveSites(F.GetWorld());
        Reserve.Append(FluxSurveySites(F.GetWorld()));
        if(const auto* Bath=FluxCistern(F.GetWorld()))Reserve.Append(Bath->Sites);
        if(const auto* Sky=FluxSkyvault(F.GetWorld());Sky&&Sky->Plan.Present())
            for(int K=0;K<4;++K)Reserve.Add(Sky->Plan.Pad(K));
        if(const auto* Air=FluxZephyr(F.GetWorld())){Reserve.Add(Air->Launch);Reserve.Add(Air->Land);}
        if(F.Cabinet.Stand.IsValid())Reserve.Add(F.Cabinet.Place);
        if(F.Foundry.Ready)Reserve.Add(F.Foundry.Center);
    }
    if(Run.Stage==EStage::Absent&&!Seek(F))return;
    if(!Owner.IsValid()){Room=-1;return;}
    if(Run.Stage==EStage::Done)
    {
        Show-=Dt;
        if(Show<=0||F.Pursuers.Warning()||F.Pursuers.Active()){Erase();Room=-1;return;}
        Pose(F,Dt);return;
    }
    if(Room<=F.P->SpillwayWave){Erase();Room=-1;return;}
    const bool Hold=F.Pursuers.Active()||F.Pursuers.Warning()||F.Foundry.Heat.Work()||
        F.Skiff.IsRunning()||F.Rescue.Run.Escort();
    if(Paused!=Hold){Paused=Hold;Owner->SetActorHiddenInGame(Paused);}
    if(Paused)
    {
        Run.Suspend();OnGrate=Visible=Looking=false;Whirr=0;Show=0;
        return;
    }
    auto Feet=F.GetActorLocation();
    Feet.Z-=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const auto D=Feet-Track.Grate;
    FSiteSample S;
    S.X=D|Track.Along;S.Y=D|Track.Across;
    const auto Expected=Track.Feet(F.Nav,S.X,S.Y);
    S.Z=Feet.Z-Expected.Z;
    S.Surface=S.Z>=-18.&&S.Z<430.;
    const auto Eye=F.Eye->GetComponentLocation(),Port=Wheel(F);
    const auto Look=F.Eye->GetForwardVector();
    const double Distance=D.Size2D();
    OnGrate=Distance<=Pad&&FMath::Abs(S.Z)<26.&&!F.GetCharacterMovement()->IsFalling();
    Looking=(Look|(Port-Eye).GetSafeNormal())>.978;
    NearTime-=Dt;
    if(NearTime<=0||OnGrate)
    {
        NearTime=.16;
        Visible=Distance<2300.&&Open(F,Eye,Track.Grate+FVector(0,0,67));
    }
    S.Focus=OnGrate&&Looking&&F.Aim>.54f&&!F.Firing&&Open(F,Eye,Port);
    if(Run.Running()&&S.Surface&&FMath::Abs(S.Y)<Half+20.&&S.X>Rear&&S.X<Track.Length)
        S.Surface=Open(F,F.GetActorLocation(),Expected+FVector(0,0,37));

    Whirr-=Dt;
    Show-=Dt;
    if(Visible&&Distance<620&&Whirr<=0&&Run.Stage==EStage::Rest)
    {
        Whirr=13.;
        FluxWorldSound(F.GetWorld(),916,Port,.32f,2450);
    }
    const auto Event=Run.Advance(Dt,S);
    switch(Event)
    {
    case EEvent::Engage:
        ++Starts;FluxWorldSound(F.GetWorld(),917,Port,.57f,4050);break;
    case EEvent::Release:
        ++Locks;FluxWorldSound(F.GetWorld(),918,Port,.56f,4300);break;
    case EEvent::Clear:
        ++Cleared;FluxSoundAtGain(F.GetWorld(),919,.49f);break;
    case EEvent::Crack:
        ++Cracks;FluxSoundAtGain(F.GetWorld(),920,.43f);break;
    case EEvent::Abort: Show=1.35;break;
    case EEvent::Bank:
    case EEvent::Fail:
        if(Run.Bits&4)++Cleared;else ++Cracks;
        Show=2.;
        if(Event==EEvent::Bank)
        {
            FluxSoundAtGain(F.GetWorld(),Run.Count()==3?921:919,.68f);
            ++Claims;
            SpillwayLoot::Claim(F,Run.Count(),Feet+FVector(0,0,67));
        }
        else FluxSoundAtGain(F.GetWorld(),920,.42f);
        break;
    default:break;
    }
    Pose(F,Dt);
}
