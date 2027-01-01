#include "BreakshoreFauna.h"
#include "Field.h"
#include "FieldContacts.h"
#include "AudioFX.h"
#include "SilverLayer.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace FluxContact
{
bool Path(AField*,FVector,FVector);
bool GroundPath(AField*,FVector,FVector);
}

namespace BreakshoreFauna
{
#include "BreakshoreFaunaArt.inl"

static void Voice(AField& F,const FHostile& B,int Cue)
{
    if(FVector::DistSquared2D(B.Pos,F.GetActorLocation())>4700.*4700.)return;
    const int Id=B.Maneuver.Coastal->Species;
    FluxWorldSound(F.GetWorld(),Sound(Id,Cue),Cue==2?Port(B,0):Body(B),
                   Cue==0?(B.Maneuver.Rear?.39f:.26f):Cue==1?.53f:.45f,4850.f);
}
static float Ceiling(AField& F,const FVector& Base)
{
    FHitResult Hit;
    if(!F.GetWorld()->LineTraceSingleByChannel(Hit,Base+FVector(0,0,16),Base+FVector(0,0,555),
        ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return 555.f;
    return Hit.bStartPenetrating?0.f:float(Hit.ImpactPoint.Z-Base.Z);
}
static void Abort(FHostile& B)
{
    auto& R=*B.Maneuver.Coastal;
    R.Armed=false;R.Mask=0;
    B.Wind=B.Readiness=0;B.RearTell=false;
    B.Attack=FMath::Max(.61f,B.Attack);
}
void Think(AField& F,FHostile& B,float Dt)
{
    auto& U=B.Maneuver;
    const int Id=U.Coastal->Species;
    U.Shot=FMath::Max(0.f,U.Shot-Dt/.36f);
    U.Engage=FMath::Max(0.f,U.Engage-Dt);
    U.Scan-=Dt;
    if(!U.Shown&&U.Elapsed>.1f&&F.Ready&&!F.Dead){
        Voice(F,B,0);U.Shown=true;
    }
    const bool Disabled=B.Stun>0||B.Disrupt>0;
    if(U.Coastal->Armed&&(Disabled||B.Wind<=0||F.Dead||F.Clear))Abort(B);
    if(!Flying(Id)||F.Dead||F.Clear)return;
    if(U.Scan<=0){
        U.Scan=.11f;
        const auto Next=B.Pos+(F.GetActorLocation()-B.Pos).GetSafeNormal2D()*103.;
        const float Roof=FMath::Min(Ceiling(F,B.Pos),Ceiling(F,Next));
        U.Limit=FMath::Max(0.f,Roof-B.Scale*Height(Id)-18.f);
    }
    const float Dip=B.Wind>0?FMath::Clamp(1.f-B.Wind/FMath::Max(.01f,B.WindMax),0.f,1.f):0;
    const float Beat=FMath::Sin(U.Elapsed*(Id==Slipfin?2.26f:1.73f)+U.Style*.74f);
    const float Z=Disabled?0:Altitude(Id)+Beat*(Id==Slipfin?37.f:31.f)+U.Shot*44.f-Dip*48.f;
    U.Altitude=FMath::FInterpTo(U.Altitude,FMath::Clamp(Z,0.f,U.Limit),Dt,6.3f);
    B.Lift=FMath::Min(U.Limit,U.Altitude);
}
void Follow(const AField& F,const FHostile& B,bool Pursuing,FVector& Heading,float& Rate)
{
    const auto& U=B.Maneuver;
    if(U.Recovery>0){Rate*=.14f;return;}
    if(B.Blocked>.29f||B.Door.Narrowing||Heading.IsNearlyZero())return;
    const int Id=U.Coastal->Species;
    const auto Gap=F.GetActorLocation()-B.Pos;
    const auto Ahead=Gap.GetSafeNormal2D();
    const auto Side=(FVector::UpVector^Ahead)*U.Direction;
    const double Range=Gap.Size2D();
    if(Id==Rimehorn){
        if(!Pursuing&&Range<230.)Rate*=.19f;
        return;
    }
    const double Drift=FMath::Sin(U.Elapsed*2.44+U.Style);
    const double Width=Id==Slipfin?.89:Id==Embermoth?.59:.32;
    const double Ideal=Id==Slipfin?900.:Id==Embermoth?1510.:1230.;
    const auto Aim=Pursuing?Heading+Side*Width*.57:
        Ahead*FMath::Clamp((Range-Ideal)/473.,-.78,.97)+Side*Width*(1.+Drift*.31);
    if(F.Nav.Walkable(B.Pos+Aim.GetSafeNormal2D()*126.)){
        Heading=Aim;
        if(!Pursuing)Rate=Id==Slipfin?.97f:Id==Embermoth?.71f:U.Engage>0?.37f:.64f;
    }
}

// Only lanes already visible at the start of the warning can strike.
// A blocker can take a lane out of play. Removing it never restores a
// previously hidden strike, even if the body flies over it before release.
static bool Visible(AField& F,const FHostile& B,const FStrike& S,const FVector& P)
{
    const auto A=Port(B,S.Port);
    if(!FluxContact::Path(&F,Body(B),A))return false;
    if(S.Type==EStrike::Shot)return (P-A).SizeSquared()>16.&&FluxContact::Path(&F,A,P);
    if(!F.Nav.Walkable(P)||!FluxContact::Path(&F,A,P+FVector(0,0,44)))return false;
    return S.Type!=EStrike::Ram||(FMath::Abs(B.Pos.Z-P.Z)<39.&&FluxContact::GroundPath(&F,B.Pos,P));
}
void Tell(AField& F,FHostile& B)
{
    auto& U=B.Maneuver;
    auto& R=*U.Coastal;
    U.Contact=false;B.Discharges=0;
    R.Mask=0;R.Armed=true;R.Beat=B.Pattern;
    R.Axis=(B.Lock-B.Pos).GetSafeNormal2D();
    if(R.Axis.IsNearlyZero())R.Axis=FRotator(0,B.Turn,0).Vector();
    const auto Side=FVector::UpVector^R.Axis;
    const auto V=Pattern(R.Species,R.Beat);
    for(int I=0;I<V.Num;++I){
        const auto& S=V.Paths[I];
        FVector P=B.Lock+R.Axis*S.Forward+Side*S.Side;
        if(S.Type==EStrike::Ram){
            const auto Reach=FMath::Clamp(FVector::Dist2D(B.Pos,B.Lock)+71.,98.,835.);
            P=B.Pos+R.Axis*Reach;
        }
        if(S.Type!=EStrike::Shot)P=F.Nav.OnFloor(P);
        R.Pin[I]=P;
        if(Visible(F,B,S,P))R.Mask|=1<<I;
    }
    B.WindMax=B.Wind=TellTime(R.Species,R.Beat);
    if(R.Mask)Voice(F,B,1);
    AimLine(F,B,B.WindMax+.16f);
}
void AimLine(AField& F,FHostile& B,float Before)
{
    auto& R=*B.Maneuver.Coastal;
    if(B.Wind<=0||!R.Armed||!R.Mask||B.Stun>0||B.Disrupt>0)return;
    if(Before<=B.WindMax&&int(Before*7.f)==int(B.Wind*7.f))return;
    const int Hue=R.Species==Embermoth?0:1;
    const auto Side=FVector::UpVector^R.Axis;
    const float T=FMath::Clamp(1.f-B.Wind/B.WindMax,0.f,1.f);
    const auto V=Pattern(R.Species,R.Beat);
    for(int I=0;I<V.Num;++I){
        if(!(R.Mask&(1<<I)))continue;
        const auto& S=V.Paths[I];
        const auto P=R.Pin[I];
        if(!Visible(F,B,S,P)){R.Mask&=~(1<<I);continue;}
        const auto A=Port(B,S.Port);
        if(S.Type==EStrike::Shot){
            const auto Ray=P-A;
            F.TraceLight(A,A+Ray.GetSafeNormal()*FMath::Min(740.,Ray.Size()*.76),Hue,1.29f+T,.18f);
        }else if(S.Type==EStrike::Pool){
            const auto Base=P+FVector(0,0,13);
            for(int J=0;J<5;++J){
                const auto Offset=R.Axis.RotateAngleAxis(J*72.+T*23.,FVector::UpVector)*S.Radius;
                F.TraceLight(Base+Offset,Base+Offset.RotateAngleAxis(57.,FVector::UpVector),Hue,2.f+T,.18f);
            }
            if(I==0)F.TraceLight(Base,Base+FVector(0,0,51),Hue,2.1f,.18f);
        }else{
            const auto Base=P+FVector(0,0,14);
            for(int D:{-1,1}){
                const auto Edge=Side*(D*S.Radius);
                F.TraceLight(B.Pos+Edge+FVector(0,0,14),Base+Edge,Hue,2.f+T,.18f);
                F.TraceLight(Base,Base-R.Axis*93.+Edge*.66,Hue,3.f,.18f);
            }
        }
    }
    if(R.Mask&&F.Tune[6]>.5f&&!F.OutputCab.Applied.Compact)
        F.Flare(Lens(B),Bodywork::Ink(R.Species),17+21*T,.17f,1,1.23f);
}
void Attack(AField& F,FHostile& B)
{
    auto& U=B.Maneuver;
    auto& R=*U.Coastal;
    if(!R.Armed||R.Beat!=B.Pattern||B.Disrupt>0||B.Stun>0||F.Dead||F.Clear){Abort(B);return;}
    R.Armed=false;
    const bool Fire=R.Species==Embermoth;
    const auto V=Pattern(R.Species,R.Beat);
    int Fired=0;
    for(int I=0;I<V.Num;++I){
        if(!(R.Mask&(1<<I)))continue;
        const auto& S=V.Paths[I];
        const auto P=R.Pin[I];
        if(!Visible(F,B,S,P))continue;
        const auto A=Port(B,S.Port);
        if(S.Type==EStrike::Shot){
            F.Bolt(A,P,S.Speed,S.Power);
            if(auto* Orb=F.Bolts.Last().Orb){
                if(F.Paints.IsValidIndex(1))Orb->SetMaterial(0,F.Paints[1]);
                Orb->SetWorldScale3D(FVector(.63,.12,.12));
            }
            ++F.EnemyMotion.Darts;
            F.TraceLight(A,A+(P-A).GetSafeNormal()*104.,1,3,.12f);
        }else if(S.Type==EStrike::Pool){
            F.Zone(P+FVector(0,0,39),S.Radius,S.Power,S.Delay);
            auto& Zone=F.Zones.Last();
            Zone.Element=Fire?Sunforge::EMark::Fire:Sunforge::EMark::Storm;
            Zone.Thunder=true;
            ++F.EnemyMotion.Bombs;
            if(I==0&&F.Tune[6]>.5f&&!F.OutputCab.Applied.Compact){
                if(Fire)F.Pyro.Fire(F,Zone.Pos,S.Radius*.24f);
                else F.Pyro.Arc(F,A,Zone.Pos+FVector(0,0,27),.63f,true);
            }
        }else{
            U.Move=FluxLife::EMove::Bound;U.Goal=P;U.From=B.Pos;
            U.Apex=U.Delay=U.Run=0;U.Contact=false;
            U.Timer=FMath::Max(.19f,float(FVector::Dist2D(B.Pos,P))/S.Speed);
            B.Dash=U.Timer;
            ++F.EnemyMotion.Bounds;
        }
        ++Fired;
    }
    R.Mask=0;
    if(!Fired){Abort(B);return;}
    ++R.Releases;++B.Pattern;
    B.Wind=B.Readiness=0;B.Strike=.36f;
    U.Shot=1;U.Engage=1.26f;
    U.Direction=-U.Direction;
    B.Attack=RestTime(R.Species,R.Beat)+(U.Busy()?U.Timer:0);
    Voice(F,B,2);
}
bool Charge(AField& F,FHostile& B,float Dt)
{
    auto& U=B.Maneuver;
    auto& R=*U.Coastal;
    const auto S=Pattern(Rimehorn,0).Paths[0];
    U.Run+=Dt;
    const double T=FMath::Clamp(double(U.Run)/FMath::Max(.001f,U.Timer),0.,1.);
    const auto End=FMath::Lerp(U.From,U.Goal,T);
    const auto Start=B.Pos;
    const double Travel=FVector::Dist2D(Start,End);
    const auto Edge=(FVector::UpVector^R.Axis)*(44.*B.Scale);
    bool Stopped=B.Stun>0||B.Disrupt>0||F.Dead||F.Clear||Travel>Dt*S.Speed+13.;
    const int Steps=FMath::Clamp(FMath::CeilToInt(Travel/31.),1,32);
    for(int J=1;!Stopped&&J<=Steps;++J){
        const auto P=F.Nav.OnFloor(FMath::Lerp(Start,End,double(J)/Steps));
        if(!F.Nav.Walkable(P)||!F.Nav.Walkable(P+Edge)||!F.Nav.Walkable(P-Edge)||
           FMath::Abs(P.Z-B.Pos.Z)>23.||!FluxContact::GroundPath(&F,B.Pos,P)||
           !FluxContact::Path(&F,B.Pos+FVector(0,0,82),P+FVector(0,0,82))){
            Stopped=true;break;
        }
        B.Pos=P;
        const auto Here=F.GetActorLocation();
        if(!U.Contact&&FVector::Dist2D(P,Here)<S.Radius&&FMath::Abs(Here.Z-P.Z)<152.&&
           FluxContact::GroundPath(&F,P,Here)&&FluxContact::Path(&F,P+FVector(0,0,51),Here)){
            U.Contact=true;++R.Hits;
            F.TakeHit(S.Power,false,{ImpactCue::EKind::Charge,P-Here});
        }
    }
    B.Dash=FMath::Max(0.f,U.Timer-U.Run);
    if(Stopped||T>=1.){
        U.Move=FluxLife::EMove::None;U.Recovery=.43f;U.Alert=.34f;B.Dash=0;
        B.Strike=.35f;U.Shot=1.f;
        if(!F.Dead)F.Burst(B.Pos+FVector(0,0,21),6,true);
    }
    return true;
}
float Hit(AField& F,FHostile& B,float Amount,bool Crit)
{
    auto& U=B.Maneuver;
    auto& R=*U.Coastal;
    if(Amount>0&&Crit&&B.Wind>0&&R.Armed&&B.Stun<=0&&B.Disrupt<=0){
        Abort(B);++R.Breaks;
        B.Stun=.64f;B.Attack=FMath::Max(B.Attack,1.42f);
        U.Engage=1.64f;
        F.Pyro.Hit(F,Lens(B),41.f,Sunforge::EMark::Storm);
        FluxWorldSound(F.GetWorld(),63,Lens(B),.44f,3600.f);
        return Amount*1.13f;
    }
    return R.Species==Forkfin&&!Crit&&U.Engage<=0&&B.Wind<=0?Amount*.83f:Amount;
}
void Scatter(AField& F,const FHostile& B)
{
    Voice(F,B,3);
    const auto& R=*B.Maneuver.Coastal;
    for(int I:{LeftWing,RightWing,Face}){
        const auto At=Bodywork::WorldPoint(B,I);
        F.Burst(At,4,R.Species!=Embermoth);
        F.Flare(At,Bodywork::Ink(R.Species),48.f,.16f,1,1.34f,true);
    }
}
}
