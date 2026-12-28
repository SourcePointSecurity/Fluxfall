#include "Carillon.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"

namespace Carillon
{
namespace Choreography
{
static bool Clear(AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static void Cue(AField& F,FHostile& B,int Id,float Level=.68f)
{
    FluxWorldSound(F.GetWorld(),Id,B.At(165),Level,6250.f);
}
static FVector Source(const FHostile& B,int I)
{
    const auto& Score=B.Chimes->Score;
    if(Score.Call==ECall::Hammers)return Hammer(B,Score.Side(I));
    return Score.Call==ECall::Toll?Socket(B,B.Chimes->Phrase.Selected):Bob(B);
}
static FVector Destination(AField& F,const FHostile& B,int I)
{
    const auto& R=*B.Chimes;
    const FVector Side=FVector::CrossProduct(FVector::UpVector,
        (R.AimPoint-B.Pos).GetSafeNormal2D());
    FVector To=R.AimPoint+Side*R.Score.Offset(I);
    if(R.Score.Call==ECall::Toll)To=F.Nav.OnFloor(To)+FVector(0,0,16);
    return To;
}
static bool Channel(AField& F,const FHostile& B,int I,FVector& From,FVector& To)
{
    const bool Floor=B.Chimes->Score.Call==ECall::Toll;
    From=Source(B,I);
    To=Destination(F,B,I);
    if(Floor&&!F.Nav.Walkable(To))return false;
    if(B.Chimes->Score.Call==ECall::Pendulum)
    {
        // Enforce the advertised safe centre even when a player rushes
        // under the clock or strafes behind it during the final wind.
        const FVector Delta=To-From;
        const FVector Offset=B.Chimes->AimPoint-From;
        const double Length2=Delta.X*Delta.X+Delta.Y*Delta.Y;
        if(Length2<1.)return false;
        const double Along=FMath::Max(0.,(Offset.X*Delta.X+Offset.Y*Delta.Y)/Length2);
        const FVector Near=Offset-Delta*Along;
        if(Near.X*Near.X+Near.Y*Near.Y<105.*105.)return false;
    }
    // Cancel a blocked lane rather than firing from a clipping limb.
    // A blocked floor marker never gets projected through a wall or roof.
    const FVector Base=B.At(122);
    return Clear(F,Base,From)&&Clear(F,From,To)&&
        (Floor||FVector::DistSquared(From,To)>FMath::Square(135.));
}
static void Sparks(AField& F,FVector Where,int Count,bool Cold)
{
    for(int I=0;I<Count;++I)
    {
        const FVector V=FRotator(14.+I%4*17.,360.*I/Count,0).Vector()*(160.+(I%3)*68.);
        F.Particle(Where,V,FVector(42,4,4),.39f,Cold);
    }
}
}

bool Active(const FHostile& B)
{
    return B.Chimes&&B.Chimes->Alive&&B.Chimes->Phrase.Selected>=0&&B.Exposure<=0&&B.Stun<=0&&Window(B.Wind,B.WindMax);
}

void Wind(AField& F,FHostile& B)
{
    auto& R=*B.Chimes;
    ++R.Tells;
    R.Score={ECall(B.Pattern%3),R.Stage,B.Pattern%2?-1:1};
    R.Phrase.Begin();
    R.Locked=false;
    R.AimPoint=B.Lock=F.GetActorLocation();
    R.Origin=R.Dial;
    // The selected physical bell swings to the near side before the
    // gold timing window. Others keep their identity through a missed cue.
    const double Goal=-120.*R.Phrase.Selected+R.Score.Hand*9.;
    R.Travel=FMath::UnwindDegrees(Goal-R.Origin);
    B.WindMax=B.Wind=Warning(R.Stage);
    Choreography::Cue(F,B,105);
}

void Track(AField& F,FHostile& B)
{
    auto& R=*B.Chimes;
    if(R.Locked)return;
    R.AimPoint=B.Lock=F.GetActorLocation();
    if(B.Wind<=LockTime)
    {
        R.Locked=true;
        Choreography::Cue(F,B,R.Score.Call==ECall::Pendulum?108:105,.48f);
    }
}

bool Ring(AField& F,FHostile& B)
{
    if(!Active(B))return false;
    auto& R=*B.Chimes;
    const int Which=R.Phrase.Selected;
    if(!R.Phrase.Play(Which))return false;
    const FVector At=Socket(B,Which);
    ++R.Rung;
    B.Attack=B.Wind+Rest(R.Stage);
    B.Wind=B.Readiness=0;
    ++B.Pattern;
    R.Recent=.53f;R.Recoil=.36f;
    Choreography::Cue(F,B,106);
    Choreography::Sparks(F,At,11,true);
    F.Flare(At,FLinearColor(.08f,1.5f,2.7f),91,.18f,1,1.92f);
    if(R.Phrase.Count()==3)
    {
        ++R.Breaks;
        R.Phrase.Mask=0;
        B.Exposure=Expose;
        B.Stun=FMath::Max(B.Stun,1.47f);
        B.Attack=Expose+.27f;
        F.Flare(Bob(B),FLinearColor(.15f,1.84f,2.91f),126,.39f,1,2.55f);
        Choreography::Sparks(F,Bob(B),21,true);
        Choreography::Cue(F,B,109,.82f);
    }
    F.LineOps.Feedback(F,B.Exposure>0?.49f:.24f,.11f,false);
    return true;
}

void Change(AField& F,FHostile& B)
{
    auto& R=*B.Chimes;
    const int Next=Stage(B.HP/B.Max);
    if(Next<=R.Stage)return;
    R.Stage=Next;
    R.Wave=.94f;
    // Respect an already telegraphed wind. The new tempo starts next
    // measure. Never wipe a player's progress or shorten an exposure.
    if(B.Wind<=0)B.Attack=FMath::Max(B.Attack,.88f);
    Choreography::Cue(F,B,110);
    for(int I=0;I<3;++I)Choreography::Sparks(F,Socket(B,I),6,false);
}

void Fire(AField& F,FHostile& B)
{
    auto& R=*B.Chimes;
    if(!R.Alive||B.Stun>0||B.Exposure>0)return;
    B.Wind=0;
    ++B.Pattern;++R.Launches;
    B.Attack=Rest(R.Score.Phase);
    B.Strike=.34f;
    Choreography::Cue(F,B,107);
    for(int I=0;I<R.Score.Count();++I)
    {
        FVector From,To;
        if(!Choreography::Channel(F,B,I,From,To))
        {
            ++R.Obstructed;
            continue;
        }
        if(R.Score.Call==ECall::Toll)
        {
            // All damage, slopes, countdown and cover use the existing
            // ground hazard pipeline, with a second warning after release.
            F.TraceLight(From,To,0,2.65f,.16f);
            F.Zone(To,R.Score.RadiusAt(I),I?12.f:15.f,R.Score.Delay(I));
            ++R.Zones;
        }
        else
        {
            F.Bolt(From,To,R.Score.Speed(I),R.Score.Call==ECall::Hammers?11.f:9.f);
            ++R.Bolts;
        }
        if(I<2)F.Flare(From,FLinearColor(2.7f,.51f,.047f),97,.14f,1,1.66f);
    }
}

FString Hint(const FHostile& B)
{
    const auto& R=*B.Chimes;
    if(B.Exposure>0)return TEXT("PENDULUM OPEN    /    +44% GUN DAMAGE");
    const TCHAR* Call=R.Age<Intro?TEXT("SHOOT EACH GOLD BELL"):
        R.Recent>0?TEXT("INTERRUPTED"):B.Wind<=0?TEXT("SHOOT THE GOLD BELL"):
        !Active(B)?TEXT("WATCH THE CROWN"):
        R.Score.Call==ECall::Toll?TEXT("GOLD BELL OR BACK OUT"):
        R.Score.Call==ECall::Pendulum?TEXT("GOLD BELL OR HOLD CENTRE"):TEXT("GOLD BELL OR STRAFE");
    return FString::Printf(TEXT("%s    /    %d OF 3"),Call,R.Phrase.Count());
}

void Telegraph(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line)
{
    const auto& R=*B.Chimes;
    const FVector Up=FVector::UpVector;
    auto Halo=[&](FVector P,double D,int Tone,double Start,int Count)
    {
        const FVector Axis=(F.GetPawnViewLocation()-P).GetSafeNormal();
        const FVector U=FVector::CrossProduct(Up,Axis).GetSafeNormal();
        const FVector V=FVector::CrossProduct(Axis,U).GetSafeNormal();
        auto Ray=[&](double A){return P+(U*FMath::Cos(A)+V*FMath::Sin(A))*D;};
        for(int I=0;I<Count;++I)
        {
            const double A=Start+I*2.*UE_DOUBLE_PI/Count;
            Line(Ray(A),Ray(A+4.6/Count),Tone,3.45*B.Scale);
        }
    };
    if(B.Exposure>0)
    {
        Halo(Bob(B),(59.+4.*FMath::Sin(R.Age*8.))*B.Scale,1,R.Age*2.,14);
        return;
    }
    if(R.Age<Intro||R.Wave>0)
    {
        const double T=R.Wave>0?1.-R.Wave:Ease(R.Age/Intro);
        for(int I=0;I<12;++I)
        {
            const FVector D=FRotator(0,I*30.+120.*T,0).Vector();
            const FVector P=B.Pos+(D*(167.+36.*T)+Up*(67.+225.*T))*B.Scale;
            Line(P,P+Up*B.Scale*(12.+I%4*7.),I%2?3:0,2.8);
        }
    }
    if(B.Wind<=0||B.Stun>0||R.Phrase.Selected<0)return;
    const bool Live=Active(B);
    const FVector Bell=Socket(B,R.Phrase.Selected);
    Halo(Bell,(57.+18.*B.Wind/B.WindMax)*B.Scale,Live?0:3,R.Age*(Live?2.1:-1.),12);
    if(!Live)return;
    for(int I=0;I<R.Score.Count();++I)
    {
        FVector A,Z;
        if(!Choreography::Channel(F,B,I,A,Z))continue;
        if(R.Score.Call==ECall::Toll)
        {
            FVector Previous=Z+FVector(R.Score.RadiusAt(I),0,0);
            for(int J=1;J<=10;++J)
            {
                const FVector Next=Z+FRotator(0,J*36.,0).Vector()*R.Score.RadiusAt(I);
                Line(Previous,Next,R.Locked?2:0,2.6);Previous=Next;
            }
        }
        else
        {
            const FVector D=Z-A;
            // Leave a quiet gap near the camera. A fixed red trace means
            // the lock has frozen, so strafing remains a guaranteed answer.
            for(int J=0;J<5;++J)
            {
                const double U=(J+.22*FMath::Sin(R.Age*8.))* .152+.056;
                Line(A+D*U,A+D*(U+.108),R.Locked?2:0,R.Locked?2.75:1.9);
            }
        }
    }
}
}
