#include "SpellRecast.h"
#include "CanticleFlight.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"

static_assert(SpellRecast::Schools==FArcCombat::Schools);

namespace SpellRecast
{
static bool Playing(const AField& F)
{
    return F.Ready&&F.P&&F.Eye&&!F.Menu&&!F.Clear&&!F.Dead&&F.HP>0&&F.Wait<=0&&
        !F.AirGate.Open&&!F.Trek.Choosing(F)&&!F.Swarm.Resting(F)&&
        ((!F.Practice&&!F.Proof.Active)||F.Proof.PowersActive())&&!F.Proof.Leaving;
}
static bool Open(AField& F,FVector From,FVector To)
{
    return Canticles::Clip(F,From,To,1.).Equals(To,.02);
}
static bool Visible(AField& F,FVector From,const FHostile& B,FVector& To)
{
    if(!IsValid(B.Actor)||B.HP<=0||B.Cloaked||!ArcFlight::Exposed(F,From,B,To))return false;
    const auto Line=To-From;
    return Line.IsNearlyZero()||F.Squad.PanelHit(From,Line.GetSafeNormal(),float(Line.Size()))<0;
}
constexpr int Models[]={3,7,7,1,4,5,1,1};
constexpr AetherFX::ECue Motifs[]={AetherFX::ECue::Spark,AetherFX::ECue::Coal,AetherFX::ECue::Ice,
    AetherFX::ECue::Mote,AetherFX::ECue::Brine,AetherFX::ECue::Mote,AetherFX::ECue::Thorn,AetherFX::ECue::Sun};
static_assert(UE_ARRAY_COUNT(Models)==Schools&&UE_ARRAY_COUNT(Motifs)==Schools);
}

void FSpellRecast::Paid(AField& F,int Slot,int School,float Strength)
{
    Clear();
    if(!SpellRecast::Playing(F)||Slot<0||Slot>=2||F.P->SpellSlot(Slot)!=School)return;
    Offer.Arm(School,F.P->SpellMK(School),F.P->Hero,Strength);
}

bool FSpellRecast::Aim(AField& F,int Id)
{
    Eye=F.Eye->GetComponentLocation();
    Heading=F.GetControlRotation().Vector();
    Right=FRotator(0,F.GetControlRotation().Yaw,0).RotateVector(FVector::RightVector);
    if(Id==5)
    {
        Point=F.GetActorLocation();
        return true;
    }
    if(Id==1||Id==4||Id==6)
    {
        FVector Base;
        if(!ArcFlight::Ground(F,Eye,Heading,Base))return false;
        const double Z=Id==6?154.:90.;
        Point=Canticles::Clip(F,Base,Base+FVector::UpVector*Z,22.);
        if(Point.Z<Base.Z+50.||!SpellRecast::Open(F,Eye,Point))return false;
        Height=Canticles::Clip(F,Point,Point+FVector(0,0,320),28.)-Point;
        return true;
    }
    if(Id==3)
    {
        const int Victim=ArcFlight::Acquire(F,Eye,Heading,2600.,Point);
        if(Victim==INDEX_NONE||F.Bots[Victim].Cloaked||!IsValid(F.Bots[Victim].Actor)||
            F.Bots[Victim].HP<=0||!SpellRecast::Open(F,Eye,Point))return false;
        // Probe both sides of the pounce. Low ceilings flatten its arc.
        const auto Middle=(Eye+Point)*.5;
        Height=Canticles::Clip(F,Middle,Middle+FVector(0,0,180.),45.)-Middle;
        if(!SpellRecast::Open(F,Eye,Middle+Height)||!SpellRecast::Open(F,Middle+Height,Point))
            Height=FVector::ZeroVector;
        return true;
    }
    const double Reach=Id==0?3400.:Id==2?2040.:3000.;
    Point=Canticles::Clip(F,Eye,Eye+Heading*Reach,22.);
    return FVector::DistSquared(Eye,Point)>95.*95.;
}

bool FSpellRecast::Attempt(AField& F,int Slot)
{
    if(!Offer.Ready()||!SpellRecast::Playing(F)||Slot<0||Slot>=2||Move.Live())return false;
    const int Id=F.P->SpellSlot(Slot);
    if(!Offer.Matches(Id,F.P->Hero)||!(F.Magic.Cooldown[Id]>0)||F.Magic.Mana<Offer.Move.Mana())return false;
    if(!Aim(F,Id))return false;
    Move=Offer.Spend(Id,F.P->Hero,F.Magic.Mana);
    if(!Move.Live())return false;
    ++Releases;
    F.Cast=.32f;
    F.Magic.ArcShow.Begin(Id,Move.Master);
    F.Hands.Cue(Id==0||Id==5||Id==7?FFluxHandRig::Cup:Id==1||Id==2?FFluxHandRig::Point:FFluxHandRig::CastOpen,Id);
    FluxSound(F.GetWorld(),1173+Id);
    Start(F);
    return true;
}

void FSpellRecast::End()
{
    for(auto& M:Art)ArcFlight::Release(M);
    Move={};
    Seen.Reset();
    Age=0.;
    Step=Count=Harvest=0;
}
void FSpellRecast::Clear()
{
    Offer.Clear();
    End();
}
int32 FSpellRecast::Pieces()const
{
    int32 Total=0;
    for(const auto& Piece:Art)
        if(Piece.IsValid()&&Piece->GetNumSections()>0)++Total;
    return Total;
}
void FSpellRecast::Tick(AField& F,int Slot,float Delta)
{
    if(!(Delta>0)||F.Menu||(!Offer.Open()&&!Move.Live()))return;
    if(!SpellRecast::Playing(F)||Slot<0||Slot>=2){Clear();return;}
    const int Id=F.P->SpellSlot(Slot);
    if(!SpellRecast::Valid(Id)||(Move.Live()&&Id!=Move.School)){Clear();return;}
    if(Offer.Open())Offer.Advance(Delta,Id,F.P->Hero,F.Magic.Cooldown[Id]);
    if(!Move.Live())return;
    Age+=Delta;
    // All beats including skipped frames resolve on fixed deadlines. The
    // visual mesh count, render rate and reduced motion cannot affect hits.
    while(Step<Move.Count()&&Age+SpellRecast::Tolerance>=Move.At(Step))
    {
        Pulse(F);
        ++Beats;++Step;
        if(!Move.Live()||!SpellRecast::Playing(F)){Clear();return;}
    }
    if(Age>=Move.Life()){End();return;}
    Show(F);
}

bool FSpellRecast::Hit(AField& F,int Index,FVector At)
{
    if(!F.Bots.IsValidIndex(Index)||!SpellRecast::Playing(F))return false;
    const auto& B=F.Bots[Index];
    const TWeakObjectPtr<AActor> Owner=B.Actor;
    float Amount=Move.Amount(B.Boss());
    if(B.Caravan.Kind&&!B.Caravan.Earned&&F.P->CaravanPaid<F.P->Wave)
        Amount=FMath::Min(Amount,FMath::Max(0.f,B.HP-1.f));
    const bool Pin=!B.Boss()&&!B.Patrol.Kind;
    if(!(Amount>0)||!F.Magic.RecastHit(F,Move.School,Index,Amount))return false;
    // A killing hit can swap-remove the victim or finish the sector.
    ++Hits;
    if(!Move.Live()||!SpellRecast::Playing(F))return true;
    const int Live=ArcFlight::Find(F,Owner);
    if(Pin&&Live!=INDEX_NONE)
    {
        auto& Stun=F.Bots[Live].Stun;
        Stun=FMath::Max(Stun,SpellRecast::Cards[Move.School].Hold);
    }
    if(Move.School==5&&Harvest<4)
    {
        const float Max=F.P->MaxHP();
        F.Shield=ArcFlight::ShieldGrant(F.Shield,.025f*Max,Max);
        ++Harvest;++Drains;
    }
    F.Flare(At,ArcFlight::Tint(Move.School),76,.14f,1);
    return true;
}

void FSpellRecast::Zone(AField& F,FVector From,FVector To,double Radius,bool Unique)
{
    struct FTarget{TWeakObjectPtr<AActor> Owner;FVector Near;};
    TArray<FTarget,TInlineAllocator<12>> Eligible;
    const bool PointZone=From.Equals(To,.01);
    for(const auto& B:F.Bots)
    {
        if(Unique&&Seen.Contains(B.Actor))continue;
        const auto Body=Wildhunt::Body(B);
        const auto Nearest=PointZone?From:FMath::ClosestPointOnSegment(Body,From,To);
        if(FVector::DistSquared(Nearest,Body)>Radius*Radius)continue;
        FVector At;
        if(!SpellRecast::Visible(F,Nearest,B,At))continue;
        // Moving sweeps cannot reach through a wall or past a new panel.
        if((Move.School==2||Move.School==7)&&!SpellRecast::Open(F,Eye,At))continue;
        Eligible.Add({B.Actor,Nearest});
        if(Eligible.Num()==12)break;
    }
    for(const auto& Entry:Eligible)
    {
        if(!Move.Live()||!SpellRecast::Playing(F))return;
        const int I=ArcFlight::Find(F,Entry.Owner);
        FVector At;
        if(I==INDEX_NONE||!SpellRecast::Visible(F,Entry.Near,F.Bots[I],At))continue;
        if(Hit(F,I,At)&&Unique)Seen.Add(Entry.Owner);
    }
}

void FSpellRecast::Turret(AField& F)
{
    double Best=2100.*2100.;
    int Chosen=INDEX_NONE;
    for(int I=0;I<F.Bots.Num();++I)
    {
        const auto& B=F.Bots[I];
        const double Dist=FVector::DistSquared(Point,Wildhunt::Body(B));
        FVector At;
        if(Dist>=Best||!SpellRecast::Visible(F,Point,B,At))continue;
        Best=Dist;Chosen=I;Target=At;
    }
    if(Chosen<0)return;
    F.TraceLight(Point,Target,3,1.9f,.14f);
    F.Motes.Emit(F,AetherFX::ECue::Thorn,Target,Point-Target);
    Hit(F,Chosen,Target);
}

FVector FSpellRecast::Fan(AField& F,double Fraction,double Side)const
{
    const auto To=Point+Right*(Move.Width()*Side);
    return Canticles::Clip(F,Eye,FMath::Lerp(Eye,To,Fraction),27.);
}
FVector FSpellRecast::Disk(AField& F,double Fraction)const
{
    const double Travel=1.-FMath::Abs(2.*Fraction-1.);
    return Canticles::Clip(F,Eye,FMath::Lerp(Eye,Point,Travel),20.);
}

void FSpellRecast::Pulse(AField& F)
{
    const int Id=Move.School;
    const auto Hue=ArcFlight::Tint(Id);
    const auto Cue=SpellRecast::Motifs[Id];
    switch(Id)
    {
    case 0:
    {
        const auto Tip=Canticles::Clip(F,Eye,Point,21.);
        const auto Palm=Eye+Heading*92.-Right*30.-FVector::UpVector*25.;
        if(SpellRecast::Open(F,Eye,Palm)&&SpellRecast::Open(F,Palm,Tip))F.Pyro.Arc(F,Palm,Tip,.86f,true);
        F.Motes.Emit(F,Cue,Tip);
        Zone(F,Eye,Tip,166.,false);
        break;
    }
    case 1:
    {
        const auto L=Canticles::Clip(F,Point,Point-Right*475.,32.);
        const auto R=Canticles::Clip(F,Point,Point+Right*475.,32.);
        const auto Flame=FMath::Lerp(L,R,.22+.56*(Step%2));
        F.Pyro.Fire(F,Flame,65.f,FVector::UpVector,false);
        F.Motes.Emit(F,Cue,Flame);
        Zone(F,L,R,194.,false);
        break;
    }
    case 2:
    {
        const double Fraction=double(Step+1)/Move.Count();
        if(Step%4==2)F.Motes.Emit(F,Cue,Fan(F,Fraction,0.));
        Zone(F,Fan(F,Fraction,-1.),Fan(F,Fraction,1.),179.,true);
        break;
    }
    case 3:
        if(!SpellRecast::Open(F,Eye,Point))break;
        F.Motes.Emit(F,Cue,Point);
        F.Flare(Point,Hue,203,.22f,2);
        Zone(F,Point,Point,335.,false);
        break;
    case 4:
        F.Motes.Emit(F,Cue,Point);
        F.Flare(Point,Hue,241,.28f,1);
        Zone(F,Point,Point,349.,false);
        break;
    case 5:
    {
        const auto Center=F.GetActorLocation();
        if(!Step)F.Motes.Emit(F,Cue,Center+Heading*248.);
        Zone(F,Center,Center,Move.Orbit(),true);
        break;
    }
    case 6:Turret(F);break;
    case 7:
    {
        const double N=Move.Count();
        if(Step==Move.Count()/2)
        {
            Seen.Reset();
            F.Motes.Emit(F,Cue,Disk(F,.5));
        }
        if(Step<Move.Count()/2||Move.Master)
            Zone(F,Disk(F,Step/N),Disk(F,(Step+1)/N),138.,true);
        break;
    }
    }
}

void FSpellRecast::Start(AField& F)
{
    const int Id=Move.School;
    Target=Point+Heading*200.;
    static_assert([](int Capacity){
        for(int N:SpellRecast::Models)if(N<1||N>Capacity)return false;
        for(const auto& Card:SpellRecast::Cards)
            if(Card.Period<=0||Card.Fade<=0||Card.First<=0||Card.Count<1||Card.Extra<0)return false;
        return true;
    }(UE_ARRAY_COUNT(Art)));
    Count=SpellRecast::Models[Id];
    for(int I=0;I<Count;++I)
    {
        Art[I]=ArcFlight::Part(F,ANSI_TO_TCHAR(SpellRecast::Cards[Id].Model),Point);
        if(Art[I].IsValid())Art[I]->ComponentTags.Add(TEXT("SchoolRecast"));
    }
    Show(F);
}

void FSpellRecast::Show(AField& F)
{
    const auto& Card=SpellRecast::Cards[Move.School];
    const double Fade=FMath::Clamp((Move.Life()-Age)/Card.Fade,0.,1.);
    const double Scale=Fade*FMath::Clamp(Age/.10,.025,1.);
    const double Motion=F.Tune[6]<.5f?.18:1.;
    const auto Up=FVector::UpVector;
    const auto Facing=Heading.Rotation();
    const auto Camera=F.Eye->GetComponentLocation();
    const double Beat=FMath::Clamp((Age-Card.First)/Card.Period+1.,0.,double(Move.Count()))/Move.Count();
    for(int I=0;I<Count;++I)
    {
        auto* Mesh=Art[I].Get();
        if(!Mesh)continue;
        auto P=Point;
        auto R=FRotator(0,Facing.Yaw,0);
        const double Side=Count<=1?0.:2.*I/(Count-1.)-1.;
        const double Wave=FMath::Sin(Age*12.+I*1.75)*Motion;
        double Size=Scale;
        bool Visible=true;
        switch(Move.School)
        {
        case 0:
        {
            const double Reach=FMath::Min(1.,Age/.16);
            P=FMath::Lerp(Eye,Point,Reach*(.2+.39*I));
            Visible=SpellRecast::Open(F,Eye,P);
            R=Facing;R.Roll=Age*400.*Motion+I*32.;
            Size*=.85+.12*Wave;
            break;
        }
        case 1:
        {
            P=Point+Right*(Side*475.);
            Visible=SpellRecast::Open(F,Point,P);
            P-=Up*(30.-10.*Wave);
            R.Yaw+=12.*Wave;
            Size*=.91+.17*Wave;
            break;
        }
        case 2:
            P=Fan(F,Beat,Side);
            R=(P-Eye).Rotation();
            R.Roll=Side*29.;
            Size*=.96+.09*Wave;
            break;
        case 3:
        {
            const double T=FMath::Min(1.,Age/Card.First);
            P=FMath::Lerp(Eye,Point,T)+Height*(4.*T*(1.-T));
            if(T>=1.)P+=Right*(Wave*40.);
            R=(Point-Eye+Height*(4.-8.*T)).Rotation();R.Roll=Wave*15.;
            Visible=SpellRecast::Open(F,Eye,P);
            break;
        }
        case 4:
        {
            const double Phase=FMath::Frac((Age+.04*I)/Card.Period);
            const auto Axis=FVector::ForwardVector.RotateAngleAxis(90.*I+Age*63.*Motion,Up);
            P=Point+Axis*(47.+94.*Phase)+Height*(.84*FMath::Sin(Phase*UE_DOUBLE_PI));
            Visible=SpellRecast::Open(F,Point,P);
            R.Yaw+=I*90.+Age*99.*Motion;
            Size*=.50+.56*FMath::Sin(Phase*UE_DOUBLE_PI);
            break;
        }
        case 5:
        {
            const auto Axis=FVector::ForwardVector.RotateAngleAxis(I*72.+Age*178.*Motion,Up);
            const auto Center=F.GetActorLocation();
            P=Center+Axis*(Move.Orbit()*.91)+Up*(Wave*35.-29.);
            R=Axis.Rotation();R.Roll=I%2?180.:0.;
            Visible=SpellRecast::Open(F,Center,P);
            break;
        }
        case 6:
            P=Point+Up*(Wave*9.);
            R=(Target-Point).Rotation();
            Size*=.94+.08*Wave;
            break;
        case 7:
            P=Disk(F,Beat);R=Facing;R.Roll=Age*640.*Motion;
            Size*=Move.Master||Beat<.5?1.:.65;
            break;
        }
        // A very close recast still resolves, but its mesh stays out of the lens.
        // The last fraction of a fade can approach zero at high frame
        // rates. Cull it before the renderer builds a singular transform.
        Visible=Visible&&Size>=.002&&FMath::IsFinite(Size)&&!P.ContainsNaN()&&
            !R.ContainsNaN()&&FVector::DistSquared(Camera,P)>125.*125.;
        if(Mesh->IsVisible()!=Visible)Mesh->SetVisibility(Visible);
        if(Visible)ArcFlight::Place(Art[I],P,R,Size);
    }
}
