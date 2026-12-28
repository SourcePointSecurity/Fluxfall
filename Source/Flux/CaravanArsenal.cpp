#include "CaravanArsenal.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace CaravanTargets
{
    static int32 Resolve(const AField& F,const TWeakObjectPtr<AActor>& Ref)
    {
        AActor* Who=Ref.Get();
        return Who?F.Bots.IndexOfByPredicate([Who](const FHostile& B){return Who==B.Actor&&B.HP>0;}):INDEX_NONE;
    }
    static bool Clear(AField& F,FVector A,FVector B)
    {
        const double D=FVector::Dist(A,B);
        return D<1||(F.Squad.PanelHit(A,(B-A)/D,float(D))<0&&
            !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)));
    }
    static bool Lit(const AField& F){return F.OutputCab.Applied.Flash>0;}
    static void Spark(AField& F,FVector At,int32 Die,float Size)
    {
        if(!Lit(F))return;
        const float Scale=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
        F.Flare(At,FWeaponPatterns::Ink(Die)*Scale,Size,.18f,1,.53f);
    }
    static bool Strike(AField& F,const TWeakObjectPtr<AActor>& Victim,float Power)
    {
        // Resolve anew after every hit. A kill can swap-remove another bot.
        const int32 I=Resolve(F,Victim);
        if(I==INDEX_NONE||Power<=0||!F.Patterns.Live(F))return false;
        F.Damage(I,Power,false,F.Patterns.Press.Gun);
        return true;
    }
}

void FCaravanArsenal::Reset(const AField& F,int32 Die)
{
    Rig.Clear();
    *this=FCaravanArsenal{};
    if(F.P&&CaravanLaw::Signature(Die))Drive.Bind(Die,CaravanLaw::Level(CaravanLaw::Book(*F.P),Die));
}

void FCaravanArsenal::Contact(AField& F,FHostile& Enemy,bool& Used,float Aim)
{
    using namespace CaravanLaw;
    const auto Hit=Drive.Contact(Aim,Used);
    if(Hit==EHit::None)return;
    const CaravanGear::FPoint Point{Enemy.Actor,Wildhunt::Body(Enemy)};
    Power=CaravanLaw::Power(F.P->DPSFor(F.Patterns.Press.Gun),Drive.Die);
    if(Hit==EHit::Tag)
    {
        Darts[Drive.Load-1].Target=Point;
        FluxSoundAtGain(F.GetWorld(),771,.31f);
        CaravanTargets::Spark(F,Point.Site,Drive.Die,35);
        return;
    }
    Pin=Point;
    if(Hit==EHit::Spike)Eye=F.Eye->GetComponentLocation();
    else
    {
        Foot=Enemy.Pos+FVector(0,0,9);
        if(Hit==EHit::Prime)FluxSoundAtGain(F.GetWorld(),774,.40f);
    }
}

void FCaravanArsenal::Lane(AField& F)
{
    using namespace CaravanTargets;
    // The damaging line follows the confirmed direct hit, not a later crosshair.
    const FVector Dir=(Pin.Site-Eye).GetSafeNormal();
    if(Dir.IsNearlyZero()||!Clear(F,Eye,Pin.Site))return;
    double Length=CaravanLaw::Reach(Drive.Rank);
    if(const float Panel=F.Squad.PanelHit(Pin.Site,Dir,float(Length));Panel>=0)Length=Panel;
    FHitResult Wall;
    if(F.GetWorld()->LineTraceSingleByChannel(Wall,Pin.Site,Pin.Site+Dir*Length,ECC_Visibility,
       FCollisionQueryParams(NAME_None,false,&F)))Length=FMath::Min(Length,double(Wall.Distance));
    End=Pin.Site+Dir*Length;
    Source=Rig.Muzzle(F);
    if(!Clear(F,Eye,Source))Source=Eye+Dir*10;
    Flight=.175f;
    FluxSoundAtGain(F.GetWorld(),769,.64f);
    if(Lit(F))F.TraceLight(Source,End,1,2.8f,.13f);
    CaravanGear::FPoint Targets[3];
    int32 Count=0;
    if(Resolve(F,Pin.Actor)!=INDEX_NONE)Targets[Count++]=Pin;
    for(int Pass=0;Pass<CaravanLaw::Followers(Drive.Rank);++Pass)
    {
        double Best=Length+1;
        CaravanGear::FPoint Pick;
        for(const auto& B:F.Bots)
        {
            if(B.HP<=0||!IsValid(B.Actor)||B.Actor==Pin.Actor.Get())continue;
            bool Repeated=false;
            for(int J=0;J<Count;++J)if(Targets[J].Actor.Get()==B.Actor)Repeated=true;
            if(Repeated)continue;
            const FVector At=Wildhunt::Body(B),Gap=At-Pin.Site;
            const double D=Gap|Dir;
            if(D>=Best||!CaravanLaw::InLane(D,(Gap-Dir*D).SizeSquared(),Length)||!Clear(F,Pin.Site,At))continue;
            Best=D;
            Pick={B.Actor,At};
        }
        if(!Pick.Actor.IsValid())break;
        Targets[Count++]=Pick;
    }
    StrikeCount=0;
    for(int I=0;I<Count;++I)
    {
        if(!Strike(F,Targets[I].Actor,Power))continue;
        ++Hits;
        Strikes[StrikeCount++]=Targets[I].Site;
        Spark(F,Targets[I].Site,Drive.Die,83);
    }
    if(StrikeCount)FluxSoundAtGain(F.GetWorld(),770,.48f);
}

void FCaravanArsenal::Launch(AField& F)
{
    using namespace CaravanTargets;
    Eye=F.Eye->GetComponentLocation();
    Source=Rig.Muzzle(F);
    if(!Clear(F,Eye,Source))Source=Eye+F.Eye->GetForwardVector()*12;
    Sent=Drive.Load;
    Drive.Load=0;
    FluxSoundAtGain(F.GetWorld(),772,.56f);
    for(int I=0;I<Sent;++I)
    {
        auto& Dart=Darts[I];
        Dart.Time=-I*CaravanLaw::Stagger;
        Dart.Prior=Source;
        auto& Mark=Dart.Target;
        // A defeated mark can pass its dart to a visible neighbour within 7 m.
        // A living target behind cover cannot pass it through the wall.
        if(Resolve(F,Mark.Actor)==INDEX_NONE)
        {
            Mark.Actor.Reset();
            double Near=700.*700.;
            for(const auto& B:F.Bots)
            {
                if(!IsValid(B.Actor)||B.HP<=0)continue;
                const FVector At=Wildhunt::Body(B);
                const double D=(At-Mark.Site).SizeSquared();
                if(D>=Near||!Clear(F,Mark.Site,At)||!Clear(F,Eye,At))continue;
                Mark.Actor=B.Actor;Near=D;
            }
        }
        const int32 Index=Resolve(F,Mark.Actor);
        if(Index!=INDEX_NONE)Mark.Site=Wildhunt::Body(F.Bots[Index]);
        Dart.Flying=Index!=INDEX_NONE&&Clear(F,Eye,Mark.Site)&&Clear(F,Source,Mark.Site);
        Rig.Hide(I);
    }
}
void FCaravanArsenal::FlightStep(AField& F,float Dt)
{
    using namespace CaravanTargets;
    bool Audible=false;
    for(int32 I=0;I<Sent;++I)
    {
        auto& Dart=Darts[I];
        if(!Dart.Flying)continue;
        Dart.Time+=Dt;
        if(Dart.Time<0)continue;
        const int32 Index=Resolve(F,Dart.Target.Actor);
        if(Index==INDEX_NONE){Dart.Flying=false;Rig.Hide(I);continue;}
        const FVector Target=Wildhunt::Body(F.Bots[Index]);
        const double Alpha=FMath::Clamp(double(Dart.Time/CaravanLaw::FlightTime),0.,1.);
        const FVector Line=Target-Source;
        const FVector Side=FVector::CrossProduct(FVector::UpVector,Line).GetSafeNormal();
        const double Span=FMath::Min(1.,Line.Size()/650.);
        const FVector Curve=(Side*((I&1)?1.:-1.)*(68.+12.*I)+FVector(0,0,82.+14.*I))*Span;
        const FVector Next=FMath::Lerp(Source,Target,Alpha)+Curve*(4.*Alpha*(1.-Alpha));
        if(!Clear(F,Dart.Prior,Next)||!Clear(F,Eye,Target))
        {
            Dart.Flying=false;Rig.Hide(I);continue;
        }
        const FRotator Bearing=(Next-Dart.Prior).Rotation();
        if(Alpha>=1)
        {
            Dart.Flying=false;Rig.Hide(I);
            if(Strike(F,Dart.Target.Actor,Power))
            {
                ++Hits;
                Spark(F,Target,Drive.Die,63);
                Audible=true;
            }
            continue;
        }
        if(Lit(F)&&F.Tune[6]>.5f)F.TraceLight(Dart.Prior,Next,3,1.45f,.071f);
        const double Size=FMath::Clamp(FVector::Dist(Next,Eye)/190.,.16,1.);
        Rig.World(I,Next,Bearing,FVector(Size));
        Dart.Prior=Next;
    }
    if(Audible)FluxSoundAtGain(F.GetWorld(),773,.35f);
}

void FCaravanArsenal::Pulse(AField& F)
{
    using namespace CaravanTargets;
    ++Beats;
    Impulse=.52f;
    FluxSoundAtGain(F.GetWorld(),Drive.Pulsed==1?775:776,Drive.Pulsed==1?.57f:.39f);
    constexpr int32 Limit=CaravanLaw::TargetsPerPulse;
    const double Radius=CaravanLaw::Radius(Drive.Rank);
    CaravanGear::FPoint Victims[Limit];
    int Count=0;
    for(int Pass=0;Pass<Limit;++Pass)
    {
        double Near=Radius*Radius;
        CaravanGear::FPoint Pick;
        for(const auto& B:F.Bots)
        {
            if(!IsValid(B.Actor)||B.HP<=0)continue;
            const FVector Site=Wildhunt::Body(B);
            const double D=(Pin.Site-Site).SizeSquared();
            if(D>Near)continue;
            bool Again=false;
            for(int K=0;K<Count;++K)if(Victims[K].Actor.Get()==B.Actor)Again=true;
            if(Again||!Clear(F,Pin.Site,Site))continue;
            Near=D;Pick={B.Actor,Site};
        }
        if(!Pick.Actor.IsValid())break;
        Victims[Count++]=Pick;
    }
    for(int I=0;I<Count;++I)
    {
        if(!Strike(F,Victims[I].Actor,Power))continue;
        ++Hits;
        Spark(F,Victims[I].Site,Drive.Die,53);
    }
}

void FCaravanArsenal::Step(AField& F,float Dt)
{
    using namespace CaravanLaw;
    if(!Drive.Die)return;
    if(!Rig.Type)Rig.Bind(F,Drive.Die);
    auto& Press=F.Patterns.Press;
    Impulse=Down(Impulse,Dt);
    Flight=Down(Flight,Dt);
    // A rank earned mid-shot applies after that release and its shared lock.
    if(!Drive.Window&&!Drive.Pending&&Press.Lock<=0)
    {
        const int32 Current=Level(Book(*F.P),Drive.Die);
        if(Current!=Drive.Rank)
        {
            Press.Advance();
            Drive.Bind(Drive.Die,Current);
            if(!Drive.Die){Rig.Clear();return;}
        }
    }
    const auto Event=Drive.Step(Dt,F.Aim,F.Reload>0,Press.Lock>0);
    if(Event==EAction::Arm||Event==EAction::Unarm||Event==EAction::Expire)
    {
        Press.Advance();
        if(Event==EAction::Arm)FluxSoundAtGain(F.GetWorld(),768,.42f);
    }
    if(Event==EAction::Shoot||Event==EAction::Seek||Event==EAction::Ignite)
    {
        ++Releases;Press.Advance();Press.Lock=Recovery;Impulse=.52f;
        if(Event==EAction::Shoot)Lane(F);
        else if(Event==EAction::Seek)Launch(F);
        else Pulse(F);
    }
    if(Event==EAction::Pulse)Pulse(F);
    if(Drive.Die==Murmur&&Sent>0)FlightStep(F,Dt);
    Visual(F);
}

FString FCaravanArsenal::Status(float Lock)const
{
    using namespace CaravanLaw;
    if(Drive.Die==Cinderwell&&Drive.Pulsed&&(Impulse>0||Drive.Pulsed<Pulses(Drive.Rank)))
        return FString::Printf(TEXT("Pulse %d / %d"),Drive.Pulsed,Pulses(Drive.Rank));
    if(Lock>0)
    {
        if(Impulse>0)
        {
            if(Drive.Die==Giltspike)return FString::Printf(TEXT("Pierced %d"),StrikeCount);
            if(Drive.Die==Murmur)return FString::Printf(TEXT("Released %d"),Sent);
        }
        return FString::Printf(TEXT("%s %ds"),FWeaponPatterns::Name(Drive.Die),FMath::CeilToInt(Lock));
    }
    if(Drive.Die==Giltspike)return Drive.Armed?FString(TEXT("Fire to pierce")):Drive.Wind>0?
        FString::Printf(TEXT("Aim %d%%"),FMath::Clamp(int(Drive.Wind*100/Brace(Drive.Rank)),0,99)):FString(TEXT("Giltspike / Aim"));
    if(Drive.Die==Murmur)return Drive.Load?FString::Printf(TEXT("Aim %d/%d  %ds"),Drive.Load,CaravanLaw::Darts(Drive.Rank),
        FMath::CeilToInt(Drive.Window)):FString(TEXT("Murmur / Hip fire"));
    return Drive.Window>0?FString::Printf(TEXT("Reload %ds"),FMath::CeilToInt(Drive.Window)):FString(TEXT("Cinderwell / Hit"));
}
