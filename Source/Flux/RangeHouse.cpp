#include "Proofroom.h"
#include "Field.h"
#include "ProofDummy.h"
#include "AudioFX.h"
#include "Engine/World.h"

namespace RangeHouse
{
static BrassSign::FDisplay Countdown(int Target,double U,bool Scored)
{
    BrassSign::FDisplay Out;
    Out.Target=Target;Out.Mint=Scored;
    Out.Signal=Scored?22:int(12.+8.*U*U);
    for(int I=0;I<2;++I){
        auto& A=Out.Piece[I];A.Show=true;A.Z=BrassSign::Height;
        if(Scored){A.Y=I?3.f:-3.f;A.Roll=I?15.f:-15.f;}
    }
    for(int I=0;I<6;++I){
        auto& A=Out.Piece[I+2];
        const float Fill=Scored?1.f:FMath::Clamp(1.f+I-6.f*float(U),0.f,1.f);
        A.Show=Fill>.035f;A.Roll=I*60.f;A.Length=Fill;
        const float Angle=FMath::DegreesToRadians(90.f-A.Roll);
        A.Y=29.5f*FMath::Cos(Angle);A.Z=BrassSign::Height+20.4f*FMath::Sin(Angle);
    }
    return Out;
}
}

void FProofRoom::Mark(AField& F,int32 Index,bool Critical)
{
    using namespace RangeHouse;
    if(!Current.Live()||!F.Practice||!F.Story||F.P==F.Story||!F.Bots.IsValidIndex(Index))return;
    const double T=Current.Elapsed;
    const int N=Marks.Score(Setup.Lane,Index,T,Critical);
    if(N<0){
        const int Beat=Exposed(Setup.Lane,Index,T);
        if(Setup.Lane==Headshot&&Beat>=0&&!Marks.Won(Beat)&&T-MarkTime>.24){
            Note=TEXT("Aim higher");MarkTime=T;
        }
        return;
    }
    MarkTime=T;LastTarget=Index;
    const int Ms=FMath::RoundToInt((T-Window(Setup.Lane,N).Open)*1000.);
    const bool Combo=Marks.Streak%5==0;
    Note=Combo?FString::Printf(TEXT("%d in a row"),Marks.Streak):
        Setup.Lane==Reflex?FString::Printf(TEXT("Reaction   %d ms"),Ms):
        Setup.Lane==Horde?TEXT("Rush stopped"):Setup.Lane==Pursuit?TEXT("On target"):
        Setup.Lane==Close?TEXT("Contact"):TEXT("Headshot");
    const FVector At=F.Bots[Index].At(158);
    F.Flare(At,FLinearColor(.09f,1.76f,.92f),Combo?88.f:53.f,.17f,1);
    if(Combo)F.Burst(At,6,true);
    if(Combo||T>=CueTime){
        FluxSoundAtGain(F.GetWorld(),Combo?1088:1086,.61f);
        CueTime=T+.105;
    }
}

void FProofRoom::PracticeTargets(AField& F,float Dt)
{
    using namespace RangeHouse;
    const int Lane=Setup.Lane;
    const double T=Current.Elapsed;
    if(Current.Live()){
        if(Marks.Settle(Lane,T)>=0){
            Note=Lane==Horde?TEXT("Line crossed"):TEXT("Missed window");MarkTime=T;
            if(T>=CueTime){FluxSoundAtGain(F.GetWorld(),1087,.43f);CueTime=T+.1;}
        }
        if(T>=Duration-3&&!Warned){Warned=true;FluxSoundAtGain(F.GetWorld(),1089,.55f);}
    }
    // Keep a fixed population. A dead target could take a kill/death path.
    // Park inactive plates below every trace, blast and assist radius instead.
    for(int I=0;I<FMath::Min(F.Bots.Num(),MaxBots);++I){
        auto& B=F.Bots[I];
        const int N=Exposed(Lane,I,T);
        const bool Tag=Marks.Won(N);
        const bool Lift=N>=0&&N!=Shown[I];
        const bool Visible=!Current.Done&&(N>=0||Lane==Pursuit);
        Shown[I]=N;
        if(!Visible){
            if(B.Pos.Z>=-1400.){
                B.Pos=B.Prev=FVector(0.,0.,-48000.);
                if(IsValid(B.Actor))B.Actor->SetActorHiddenInGame(true);
                ProofDummy::Pose(B,0);
            }
            Signs[I].Hide();continue;
        }
        const bool WasBelowLane=B.Pos.Z< -1400.;
        if(WasBelowLane&&IsValid(B.Actor))B.Actor->SetActorHiddenInGame(false);
        const auto W=Window(Lane,N);
        const double U=W.Phase(T);
        B.Prev=B.Pos;B.Pos=Setup.Location(I,T);
        if(N>0&&Lane!=Pursuit&&Current.Started){
            const float Up=BrassSign::Smooth(float(T-W.Open)*10.f);
            const float Down=BrassSign::Smooth(float(W.Shut-T)*13.f);
            B.Pos.Z-=73.*(1.-Up*Down);
        }
        if(WasBelowLane){
            B.Prev=B.Pos;B.Flash=B.Stun=B.Disrupt=0;
        }
        B.Flash=FMath::Max(0.f,B.Flash-Dt);
        B.Stun=FMath::Max(0.f,B.Stun-Dt);
        B.Disrupt=FMath::Max(0.f,B.Disrupt-Dt);
        ProofDummy::Pose(B,Dt);
        if(N<0){Signs[I].Hide();continue;}
        if(Lift&&Current.Live()&&T>=CueTime&&(Lane!=Pursuit||N%4==0)){
            FluxWorldSound(F.GetWorld(),1085,B.At(147),.46f,6300.f);
            CueTime=T+.085;
        }
        if(!Signs[I].Pose(Countdown(I,U,Tag))&&FMath::FloorToInt(T*9.)!=FMath::FloorToInt((T-Dt)*9.)){
            const FVector Above=B.At(224);
            F.TraceLight(Above-FVector(0,25,0),Above+FVector(0,25,0),Tag?1:3,5.f,.14f);
        }
    }
}

void FProofRoom::BrowseWeapon(const UFluxSave& P,int32 Models,int32 Variants)
{
    if(P.Owned.IsEmpty())return;
    const int32 Model=P.Gun(Preview).Model;
    if(Models){
        // Jump by up to eight families in one gesture. Empty families are
        // skipped when practising with a copy of an operator's own kit.
        const int32 Dir=Models<0?-1:1;
        int Left=FMath::Abs(Models),First[Highwater::ModelCount];
        for(int& Id:First)Id=INDEX_NONE;
        for(int Id:P.Owned){
            const int Group=P.Gun(Id).Model;
            if(Group>=0&&Group<Highwater::ModelCount&&First[Group]==INDEX_NONE)First[Group]=Id;
        }
        for(int I=1;I<Highwater::ModelCount;++I){
            const int Id=First[(Model+I*Dir+Highwater::ModelCount)%Highwater::ModelCount];
            if(Id==INDEX_NONE)continue;
            Preview=Id;if(--Left==0)break;
        }
    }else if(Variants){
        const int At=P.Owned.IndexOfByKey(Preview),Count=P.Owned.Num();
        for(int I=1;I<=Count;++I){
            const int Id=P.Owned[(At+I*(Variants<0?-1:1)+Count)%Count];
            if(P.Gun(Id).Model==Model){Preview=Id;break;}
        }
    }
}
