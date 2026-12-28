#include "Rootwake.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"

namespace Rootwake
{
namespace Thorns
{
static bool Clear(AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static void Cue(AField& F,const FHostile& B,int Id,float Level=.64f)
{
    FluxWorldSound(F.GetWorld(),Id,B.At(188),Level,6280.f);
}
static void Shed(AField& F,FVector P,int Count,bool Blue)
{
    for(int I=0;I<Count;++I)
    {
        const auto D=FRotator(14.+I%5*15.,I*137.,0).Vector();
        F.Particle(P,D*(148.+(I%4)*71.),FVector(26+I%5*5,6,3),.25f+.06f*(I%4),Blue);
    }
}
static FVector Right(const FHostile& B)
{
    const FVector Flat=(B.Bloom->Goal-B.Pos).GetSafeNormal2D();
    return Flat.IsNearlyZero()?FVector::RightVector:FVector(-Flat.Y,Flat.X,0);
}
static bool Channel(AField& F,const FHostile& B,int I,FVector& From,FVector& To)
{
    const auto& R=*B.Bloom;
    const auto& P=R.Pattern;
    const int Hand=P.Side(I);
    To=R.Goal+Right(B)*P.Lateral(I);
    switch(P.Move)
    {
        case EMove::Seeds:
            From=Bud(B,I==0?(P.Hand>0?0:5):Hand>0?1:4);
            break;
        case EMove::Roots:
            From=Tendril(B,Hand>0?1:0);
            To=F.Nav.OnFloor(To)+FVector(0,0,18);
            if(!F.Nav.Walkable(To))return false;
            break;
        case EMove::Shears:
        {
            From=Tendril(B,Hand>0?1:0);
            const FVector C=R.Goal-From,D=To-From;
            if(!Gap(C.X,C.Y,D.X,D.Y))return false;
            break;
        }
        default:
            From=B.At(126);
            To=B.Pos+FVector(0,0,18);
            return F.Nav.Walkable(To)&&Clear(F,From,To);
    }
    // Cancel if either body-to-muzzle or muzzle-to-lock is covered.
    // A chase under a low arch must never turn a limb into a wall gun.
    return FVector::DistSquared2D(From,To)>151.*151.&&Clear(F,B.At(131),From)&&Clear(F,From,To);
}
static void Select(AField& F,FHostile& B)
{
    auto& R=*B.Bloom;
    bool Seen[Petals]={};
    const auto View=F.GetPawnViewLocation();
    for(int I=0;I<Petals;++I)Seen[I]=Clear(F,View,Bud(B,I));
    for(int I=0;I<8;++I)
    {
        const int A=Pair(B.Pattern+I,0),C=Pair(B.Pattern+I,1);
        if(Seen[A]&&Seen[C]){R.Buds.Begin(A,C);return;}
    }
    int One=-1;
    for(int I=0;I<Petals;++I)if(Seen[I])
    {
        if(One>=0){R.Buds.Begin(One,I);return;}
        One=I;
    }
    // Keep the pair usable if the player peeks from behind cover later.
    const int A=One>=0?One:Pair(B.Pattern,0);
    R.Buds.Begin(A,(A+1)%Petals);
}
}

bool Active(const FHostile& B)
{
    return B.Bloom&&B.Bloom->Alive&&B.HP>0&&B.Exposure<=0&&B.Stun<=0&&
        B.Bloom->Buds.Remaining()&&Window(B.Wind,B.WindMax);
}

void Wind(AField& F,FHostile& B)
{
    auto& R=*B.Bloom;
    ++R.Tells;
    R.Pattern=FPattern::Pick(B.Pattern,R.Phase);
    Thorns::Select(F,B);
    R.Locked=false;
    R.Goal=B.Lock=F.GetActorLocation();
    B.WindMax=B.Wind=R.Pattern.Tell();
    Thorns::Cue(F,B,146);
}
void Track(AField& F,FHostile& B)
{
    auto& R=*B.Bloom;
    if(R.Locked)return;
    R.Goal=B.Lock=F.GetActorLocation();
    if(B.Wind<=Lock)
    {
        R.Locked=true;
        Thorns::Cue(F,B,R.Pattern.Move==EMove::Seeds?149:R.Pattern.Move==EMove::Shears?153:151,.59f);
    }
}

bool Cut(AField& F,FHostile& B,int Slot)
{
    if(!Active(B)||Slot<PodFirst||Slot>=WhipFirst)return false;
    auto& R=*B.Bloom;
    const int I=Slot-PodFirst;
    if(!R.Buds.Break(I,true))return false;
    ++R.Severed;
    R.Flash[I]=.39f;
    const auto At=Bud(B,I);
    Thorns::Shed(F,At,9,true);
    Thorns::Cue(F,B,147);
    F.Flare(At,FLinearColor(.13f,1.91f,2.4f),103,.21f,1,1.3f);
    F.LineOps.Feedback(F,.28f,.079f,false);
    if(!R.Buds.Complete())
    {
        // A late first mark grants a short follow-up. Never start tracking
        // again if the locked ground and attack direction were already shown.
        const float Grace=Extend(B.Wind);
        B.Wind+=Grace;B.WindMax+=Grace;
        return true;
    }
    ++R.Pairs;++B.Pattern;
    B.Wind=B.Readiness=0;
    B.Exposure=Open;
    B.Stun=FMath::Max(B.Stun,1.67f);
    B.Attack=Open+.33f;
    R.Throb=.33f;
    Thorns::Cue(F,B,148,.81f);
    Thorns::Shed(F,Eye(B),17,true);
    F.Flare(Eye(B),FLinearColor(.24f,1.52f,2.5f),186,.32f,1,2.4f);
    return true;
}

void Change(AField& F,FHostile& B)
{
    auto& R=*B.Bloom;
    const int Next=Stage(B.HP/FMath::Max(1.f,B.Max));
    if(Next<=R.Phase||B.HP<=0)return;
    R.Phase=Next;R.Grow=.89f;
    if(B.Wind<=0)B.Attack=FMath::Max(B.Attack,.89f);
    Thorns::Cue(F,B,154);
    for(int I=0;I<Petals;++I)Thorns::Shed(F,Bud(B,I),3,false);
}

void Fire(AField& F,FHostile& B)
{
    auto& R=*B.Bloom;
    if(!R.Alive||B.Stun>0||B.Exposure>0)return;
    B.Wind=0;
    ++R.Fired;++B.Pattern;
    const auto& P=R.Pattern;
    B.Attack=P.Recover();
    B.Strike=.36f;
    const bool Quake=P.Move==EMove::Quake;
    const bool Roots=P.Move==EMove::Roots;
    Thorns::Cue(F,B,Quake?152:(Roots||P.Move==EMove::Shears)?153:150);
    for(int I=0;I<P.Count();++I)
    {
        const bool Severed=R.Buds.Spent!=0;
        if(P.Pruned(I,Severed))continue;
        FVector From,To;
        if(!Thorns::Channel(F,B,I,From,To)){++R.Blocked;continue;}
        if(Quake)
        {
            // Reuse the contour-aware jumpable floor wave. Start at its
            // moving front, with no stationary damage at the boss's feet.
            F.Zone(To,880.f,P.Impact(Severed),2.6f);
            F.Zones.Last().Wave=true;
            R.Front=2.6f;
            R.Thump=To;
            R.Warned=false;
            ++R.Shock;
            Thorns::Shed(F,To,17,false);
        }
        else if(Roots)
        {
            F.Zone(To,P.Radius(I),P.Impact(Severed),P.Delay(I));
            F.TraceLight(From,To,0,2.46f,.14f);
            if(R.Crunch<=0){R.Crunch=P.Delay(I);R.Thump=To;}
            ++R.Roots;
        }
        else
        {
            F.Bolt(From,To,P.Speed(I),P.Impact(Severed));
            ++R.Seeds;
        }
        if(I<=1)F.Flare(From,FLinearColor(2.35f,.56f,.19f),110,.16f,1,1.23f);
    }
}

FString Hint(const FHostile& B)
{
    const auto& R=*B.Bloom;
    if(!R.Alive||B.HP<=0)return FString();
    if(B.Exposure>0&&R.Pairs>0&&R.Pairs==R.Rain.Spent&&R.Rain.Grant>.09f)
        return FString::Printf(TEXT("IRIS +40%%    /    RECOVERED %.1f MANA"),R.Rain.Grant);
    if(B.Exposure>0)return R.Rain.Open(B)?TEXT("IRIS +40%    /    BLUE FLOWER +15 MANA"):TEXT("IRIS OPEN    /    +40% GUN DAMAGE");
    if(R.Age<Intro)return TEXT("SHOOT BOTH DIAMOND PODS TO INTERRUPT");
    if(B.Wind<=0||B.Stun>0)
    {
        if(R.Crunch>0)return TEXT("ROOTS    /    LEAVE THE CIRCLES");
        if(R.JumpCue)return TEXT("JUMP NOW    /    THORN RING");
        if(R.Front>0)
            return TEXT("JUMP AS THE RING REACHES YOU");
        return R.Grow>0?TEXT("NEW GROWTH    /    QUICKER BLOOMS"):TEXT("BREAK BOTH PODS    /    EXPOSE THE IRIS");
    }
    const TCHAR* Action=R.Pattern.Move==EMove::Seeds?TEXT("SEEDS   /   STRAFE"):
        R.Pattern.Move==EMove::Roots?TEXT("ROOTS   /   BACK OUT"):
        R.Pattern.Move==EMove::Shears?TEXT("SHEARS   /   HOLD CENTRE"):TEXT("RING   /   TIME A JUMP");
    return FString::Printf(TEXT("%s    /    %s"),Action,
        R.Buds.Remaining()==1?TEXT("WEAKENED   /   1 LEFT"):TEXT("OR BREAK 2 PODS"));
}

void Telegraph(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line)
{
    const auto& R=*B.Bloom;
    if(!R.Alive||B.HP<=0)return;
    const auto Up=FVector::UpVector;
    const auto View=F.GetPawnViewLocation();
    auto Mark=[&](FVector At,double Radius,int Color,int Sides)
    {
        const auto Toward=(View-At).GetSafeNormal();
        // Draw on the near surface, but never across a cover edge.
        if(!Thorns::Clear(F,View,At))return;
        At=At+Toward*FMath::Min(Radius*.79,FVector::Dist2D(At,View)*.19);
        const auto Side=FVector::CrossProduct(Up,Toward).GetSafeNormal();
        const auto Lift=FVector::CrossProduct(Toward,Side).GetSafeNormal();
        auto Point=[&](double K)
        {
            const double A=K*2.*UE_DOUBLE_PI/Sides;
            return At+(Side*FMath::Cos(A)+Lift*FMath::Sin(A))*Radius;
        };
        for(int K=0;K<Sides;++K)
        {
            const auto P=Point(K);
            Line(P,FMath::Lerp(P,Point(K+1),.79),Color,3.15*B.Scale);
        }
    };
    if(B.Exposure>0)
    {
        Mark(Eye(B),(72.+3.*FMath::Sin(R.Age*9.))*B.Scale,1,12);
        return;
    }
    if(R.Age<Intro||R.Grow>0)
    {
        const float T=R.Grow>0?1.f-R.Grow/.89f:Ease(R.Age/Intro);
        for(int I=0;I<10;++I)
        {
            const auto Out=FRotator(0,36.*I+58.*T,0).Vector();
            const auto At=B.Pos+B.Scale*(Out*(144.+42.*T)+Up*(23.+247.*T));
            Line(At,At+B.Scale*(Out*15.+Up*(21.+I%3*14.)),I%2?3:0,3.);
        }
    }
    if(B.Wind<=0||B.Stun>0)return;
    const bool Live=Active(B);
    const auto& P=R.Pattern;
    for(int I=0;I<Petals;++I)if(R.Buds.Target(I))
        Mark(Bud(B,I),(Live?43.:52.)*B.Scale,Live?0:3,4);
    if(!Live)return;
    const int Tone=R.Locked?2:0;
    if(P.Move==EMove::Quake)
    {
        for(int I=0;I<12;++I)
        {
            const auto Out=FRotator(0,I*30.,0).Vector();
            const auto A=B.Pos+Out*(183.+FMath::Fmod(R.Age*194.,132.))+Up*13.;
            Line(A,A+Out*21.+Up*55.,Tone,3.4);
            Line(A+Out*21.+Up*55.,A+Out*42.,Tone,3.4);
        }
        return;
    }
    if(P.Move==EMove::Shears)
    {
        // Parallel guide rails emphasize the protected channel between the
        // thorn lines. Their width is smaller than the enforced safe gap.
        for(double S:{-1.,1.})
        {
            const auto Side=Thorns::Right(B)*S*128.;
            const auto D=(R.Goal-B.Pos).GetSafeNormal2D();
            const FVector End=F.Nav.OnFloor(R.Goal+Side)+Up*14.;
            Line(End-D*322.,End-D*56.,1,3.2);
        }
    }
    for(int I=0;I<P.Count();++I)
    {
        if(P.Pruned(I,R.Buds.Spent!=0))continue;
        FVector A,Z;
        if(!Thorns::Channel(F,B,I,A,Z))continue;
        if(P.Move==EMove::Roots)
        {
            for(int J=0;J<7;++J)
            {
                const auto D=FRotator(0,J*360./7.,0).Vector();
                Line(Z+D*P.Radius(I),Z+D*(P.Radius(I)-32.)+Up*17.,Tone,3.25);
            }
        }
        else
        {
            const auto Delta=Z-A;
            for(int J=0;J<4;++J)
            {
                const double Start=.07+J*.174+.039*FMath::Sin(R.Age*7.);
                Line(A+Delta*Start,A+Delta*(Start+.115),Tone,R.Locked?2.94:2.24);
            }
        }
    }
}
}
