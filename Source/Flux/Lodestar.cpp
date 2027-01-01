#include "Lodestar.h"
#include "SurfContact.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "ShotCredit.h"
#include "AudioFX.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

struct FLodestarLedger
{
    FFluxOffense Offense;
    FFluxShotCredit Credit;
    int Id=INDEX_NONE,Model=0,Ammo=0;
    float Power=0,Aim=0,Factor=1;
    bool Perfect=false,Arc=false,Recorded=false,Positive=false;
};

namespace Lodestar
{
using Nightglass::Projectile::Reach;
using Nightglass::Projectile::Find;
using Nightglass::Projectile::Query;
using Nightglass::Projectile::FContact;
using Nightglass::Projectile::EKind;

static FVector Source(AField& F,int Side)
{
    const FVector Origin=F.Eye->GetComponentLocation(),P=Tip(F,Side);
    return !P.ContainsNaN()&&FVector::DistSquared(Origin,P)<285.*285.&&Reach(F,Origin,P)?P:Origin;
}
static void Branch(AField& F,FVector A,FVector B,bool Electric)
{
    FVector D=B-A;
    const double Len=D.Size();
    if(Len<2.)return;
    const FVector Axis=D.GetSafeNormal();
    FVector U,V;
    Axis.FindBestAxisVectors(U,V);
    FVector Prev=A;
    for(int J=1;J<=7;++J)
    {
        FVector P=A+D*(J/7.);
        if(J<7)
        {
            const double T=J*(Electric?2.28:.73)+F.Age*15.;
            const FVector Sway=U*FMath::Cos(T)+V*FMath::Sin(T);
            P+=Sway*FMath::Min(Len*.066,Electric?22.:13.);
        }
        F.TraceLight(Prev,P,Electric?1:5,Electric?1.8f:1.4f,.125f);
        Prev=P;
    }
    F.Flare(B,Electric?FLinearColor(.14f,1.52f,3.f):FLinearColor(3,.14f,.82f),54,.17f,1,1.84f);
}
static void Shower(AField& F,FVector At,int Model)
{
    const bool Heal=Model==Bellvine;
    const FVector Up=FVector::UpVector;
    F.Flare(At,Heal?FLinearColor(.05f,2.1f,1.1f):FLinearColor(.31f,1.3f,2.2f),90,.21f,1,2.16f);
    const int N=Heal?10:7;
    for(int I=0;I<N&&F.Sparks.Num()<248;++I)
    {
        const FVector Radial=FVector::ForwardVector.RotateAngleAxis(360.*I/N,Up);
        const FVector Stem=Radial*(I%2?66.:41.)+Up*(Heal?34.:11.);
        F.TraceLight(At+Stem*.08,At+Stem,1,Heal?2.1f:1.4f,.152f);
        F.Particle(At,Stem*4.+Up*76.,FVector(12,2,2),.23f,true);
    }
}
}

bool FLodestar::InFlight()const
{
    return Charging||Live.ContainsByPredicate([](const FRound& R){return R.Body.Model==Lodestar::Bellvine;});
}
void FLodestar::Silence()
{
    if(auto* S=WindAudio.Get())S->Stop();
    WindAudio.Reset();
}
void FLodestar::Cancel()
{
    Silence();Stop();Mark.Reset();
}
void FLodestar::Reset(AField& F)
{
    Cancel();
    for(auto& R:Live)if(auto* Mesh=R.Body.Mesh.Get())Mesh->DestroyComponent();
    for(auto& B:Pool)if(auto* Mesh=B.Mesh.Get())Mesh->DestroyComponent();
    *this=FLodestar{};
}
void FLodestar::Equip(AField& F)
{
    // Never discard a committed seed or move health cooldown to the next slot.
    Cancel();Pulse=Cooled=0;Side=0;ArmedId=F.P->Equipped;
}
void FLodestar::Sample(AField& F,float Pressure)
{
    if(!Lodestar::Handles(F.P->Gun().Model))return;
    const bool Inhibited=!F.Ready||F.Menu||F.Dead||F.Clear||F.Wait>0||F.HP<=0||F.Swap>0||
        F.Proof.Console||F.BlockTrigger||F.PadFeel.BlockRight;
    FAction::Sample(Pressure,Inhibited);
    if(Inhibited)Cancel();
}
bool FLodestar::Request(AField& F,float Dt)
{
    using namespace Lodestar;
    const int M=F.P->Gun().Model;
    if(!Handles(M)||ArmedId!=F.P->Equipped||F.Swap>0||F.Menu||F.Wait>0||F.HP<=0||F.Dead||F.Clear||!F.Ready)
    {
        Cancel();return false;
    }
    if(F.Reload>0||F.Ammo<=0)
    {
        if(Auto(M))Stop(false);
        else Cancel();
        Advance(Dt);
        return false;
    }
    const float Prior=Hold;
    const bool Winding=Charging;
    const bool Go=RequestShot(M,F.Ammo,F.Fire,Dt);
    if(!Winding&&Charging&&!Committed)
    {
        if(F.Proof.Active)F.Proof.Start(F);
        if(F.Ammo>1)WindAudio=FluxSound(F.GetWorld(),202);
    }
    if(Charging&&F.Ammo>1)
    {
        if(Prior<Pair&&Hold>=Pair)F.LineOps.Feedback(F,.16f,.053f);
        if(Prior<Open&&Hold>=Open)F.LineOps.Feedback(F,.37f,.081f);
    }
    return Go;
}

void FLodestar::Arc(AField& F,FLodestarLedger& File,FVector At,AActor* Exclude)
{
    using namespace Lodestar;
    const bool Electric=File.Model==Krait;
    const bool Ice=File.Model==Chasm;
    const int Limit=Ice?8:Electric?3:2;
    const double Radius=Ice?295.:Electric?610.:825.;
    const FVector Right=F.Eye->GetRightVector();
    double First=0;
    TArray<AActor*,TInlineAllocator<9>> Used;
    Used.Add(Exclude);
    for(int Hop=0;Hop<Limit;++Hop)
    {
        int Best=INDEX_NONE;
        double Score=1.e16;
        FVector End=At;
        for(int J=0;J<F.Bots.Num();++J)
        {
            const auto& B=F.Bots[J];
            if(B.HP<=0||!B.Actor||Used.Contains(B.Actor))continue;
            const FVector P=Wildhunt::Body(B),D=P-At;
            const double Dist=D.SizeSquared();
            if(Dist>Radius*Radius)continue;
            // Sundog prefers opposite sides. Krait always advances from
            // the last target. Ice stays radial with one victim per body.
            const double Weight=!Electric&&!Ice&&Hop&&First*(Right|D)>0?3.2:1.;
            if(Dist*Weight>=Score||!Reach(F,At,P))continue;
            Score=Dist*Weight;Best=J;End=P;
        }
        if(Best==INDEX_NONE)break;
        Used.Add(F.Bots[Best].Actor);
        if(!Hop)First=Right|(End-At);
        if(Ice)F.TraceLight(At,End,1,1.1f,.114f);
        else
        {
            if(Electric)++Arcs;else ++Prisms;
            Branch(F,At,End,Electric);
        }
        F.Damage(Best,File.Power*(Electric?.35f:Ice?8*.18f:.40f),false,File.Id);
        if(Electric)At=End;
    }
}
void FLodestar::Strike(AField& F,FLodestarLedger& File,const Nightglass::Projectile::FContact& C,FVector At,FVector Dir,double Travel)
{
    using namespace Lodestar;
    const int M=File.Model;
    auto& Bot=F.Bots[C.Index];
    AActor* Victim=Bot.Actor;
    const FVector From=Wildhunt::Sample(Bot,C.Slot).Center;
    const bool First=!File.Recorded;
    const bool Sequence=First&&(M==Sundog||M==Krait)&&Contact(M,true,Victim==Mark.Get());
    const bool Special=M==Bellvine||Sequence||File.Perfect||File.Arc;
    if(First)
    {
        File.Recorded=true;
        ++Landed[M-Sundog];
        if(M==Krait)Mark=Victim;
        if(F.Proof.Active)F.Proof.Current.Contact(C.Critical);
        if(M==Sundog&&Chain==3)FluxSound(F.GetWorld(),200);
        if(Sequence)FluxSound(F.GetWorld(),M==Sundog?201:210);
        if(File.Arc){FluxSound(F.GetWorld(),211);++Resets;}
        if(File.Perfect)
        {
            ++Frosts;Shower(F,At,M);
            FluxWorldSound(F.GetWorld(),205,At,.62f,4200.f);
        }
        if(Special)
        {
            ++Techniques[M-Sundog];
            if(F.P->Equipped==File.Id){Cooled=1;F.LineOps.Feedback(F,.28f,.068f);}
        }
    }
    File.Credit.BodySlot=C.Slot;File.Credit.Incoming=Dir;
    const auto& O=File.Offense;
    const float Mult=File.Credit.Multiplier(F,Bot,File.Id,C.Critical,File.Aim,float(Travel),File.Ammo,O.S,&O,Special);
    File.Positive|=Mult>0;
    const bool Storm=First&&O.Chain&&++F.Arc%4==0;
    if(File.Perfect&&Stasis(Bot.Boss(),F.Proof.Active,Bot.Stun<=0)&&Mult>0)
        Bot.Stun=.64f;
    const float Scale=File.Factor*(Sequence&&M==Krait?1.20f:1.f);
    const FVector ChainFrom=Storm?FluxWeakspot::ChainOrigin(Bot,From):From;
    F.Damage(C.Index,File.Power*Scale*Mult,C.Critical,File.Id);
    // The primary may have died or split. Do not read Bot again.
    if(First&&Mult>0&&((M==Sundog&&Sequence)||File.Arc||File.Perfect))Arc(F,File,From,Victim);
    if(Storm)FFluxShotCredit::Chain(F,ChainFrom,File.Id,File.Power,O.RelicGrade);
}
void FLodestar::Shoot(AField& F)
{
    using namespace Lodestar;
    const int M=F.P->Gun().Model;
    if(!Handles(M)||F.Ammo<=0||F.Reload>0||F.Swap>0||F.Menu||F.HP<=0||F.Dead||F.Clear||F.Wait>0||
       (M==Chasm&&!Committed)||(M==Bellvine&&Live.Num()>=MaxVisuals))return;
    auto File=MakeShared<FLodestarLedger>();
    File->Id=F.P->Equipped;File->Model=M;
    if(F.Proof.Active){F.Proof.Start(F);F.Proof.Current.Round();}
    F.Prism.Launch(F);
    File->Offense=FFluxShotCredit::Capture(F);
    File->Power=F.P->Damage()*(F.Relay>0?1.35f:1.f);
    File->Aim=F.Aim;
    const int Count=M==Chasm?Shells(Hold,F.Ammo):1;
    File->Perfect=M==Chasm&&Count==2&&Perfect();
    File->Factor=M==Chasm?Cryo(Count,File->Perfect):M==Bellvine?.75f:1.f;
    File->Arc=Consume(M,Count);
    Silence();
    const float Delay=F.P->IntervalFor(File->Id)*(F.P->Hero==0&&F.PowerTime>0?F.ActiveCrew.ShotInterval:1.f);
    F.Fire=Delay+(Auto(M)?FMath::Clamp(F.Fire,-.04f,0.f):0.f);
    F.Ammo-=Count;File->Ammo=F.Ammo;
    F.Mags.Add(File->Id,F.Ammo);
    F.RivetFX.Press(M,Delay,0,Count);
    ++Fired[M-Sundog];if(Count==2)++Pairs;
    const float Force=M==Chasm?(Count==2?1.09f:.72f):M==Bellvine?.51f:M==Krait?.34f:.29f;
    F.Kick=FMath::Min(1.f,Force);
    F.Rebound=Force;F.BankSpeed+=Force*(Side<0?-19.f:19.f);
    F.LineOps.Recoil(F,Force*.61f,Count==2?.117f:.053f,Count==2);
    F.BenchFX.Report(F,M==Chasm?203:M==Bellvine?206:M==Krait?209:199);
    if(File->Arc)FluxSound(F.GetWorld(),212);
    Flash(F,Side);
    const FVector Eye=F.Eye->GetComponentLocation(),Start=Source(F,Side);
    const auto Q=F.GetControlRotation().Quaternion();
    const float Spread=F.P->SpreadFor(File->Id)*F.Prism.Spread()*(1.f-F.Aim*(M==Chasm?.57f:.72f));
    const int Pellets=M==Chasm?8:1;
    for(int J=0;J<Pellets;++J)
    {
        FVector Ray=Q.GetAxisX();
        float Cone=FMath::DegreesToRadians(Spread);
        if(M==Chasm)
        {
            // Two four-point chokes converge under ADS. Small jitter keeps
            // no dead zone while straddling a doorway or aiming at a bud.
            const double Angle=J*90.+(J<4?12.:57.);
            const double Bend=Spread*(J%2?.67:.29);
            const double Cross=Count==2?Spread*(J<4?-.39:.39)*(1.-F.Aim):0.;
            Ray=Ray.RotateAngleAxis(Cross,Q.GetAxisZ());
            Ray=Ray.RotateAngleAxis(Bend,Q.GetAxisY().RotateAngleAxis(Angle,Q.GetAxisX()));
            Cone*=.22f;
        }
        const FVector D=F.Proof.Active?F.Proof.Spread.VRandCone(Ray,Cone):FMath::VRandCone(Ray,Cone);
        if(M==Bellvine)
        {
            FRound R;
            R.File=File;R.Body.Model=M;R.At=Eye;R.Start=Start;R.Direction=D;
            Launch(F,MoveTemp(R));
            return;
        }
        const auto C=Query(F,Eye,Eye+D*Range,0.);
        const FVector End=Eye+D*C.Travel;
        const FVector TipAt=Count==2?Source(F,J<4?-1:1):Start;
        const FVector Visual=Reach(F,TipAt,End)?TipAt:Eye;
        if(M!=Chasm||J%2==0)F.TraceLight(Visual,End,M==Sundog?5:1,Count==2?1.3f:1.f,.059f);
        if(Count==2&&!J&&Live.Num()<MaxVisuals&&C.Travel>155.)
        {
            FRound R;
            R.File=File;R.Body.Model=M;R.Start=Visual;R.At=Visual;R.End=End;
            R.Direction=(End-Visual).GetSafeNormal();
            R.Remaining=FMath::Clamp(C.Travel/14000.,.073,.18);
            Launch(F,MoveTemp(R));
        }
        if(C.Kind==EKind::Enemy)Strike(F,*File,C,End,D,C.Travel);
        else if(C.Kind==EKind::Panel){++Blocked;F.PanelImpact(End,File->Power*File->Factor);}
        else if(C.Kind==EKind::Supply)F.Trigger(C.Index,File->Id);
        else if(C.Kind==EKind::Surface&&!C.Inside&&
                !Breakshore::Spray(F,End,C.Normal)&&J<2)F.Burst(End,2,M!=Sundog);
    }
    if(!File->Recorded){Contact(M,false,false);Mark.Reset();}
}

void FLodestar::Bloom(AField& F,FRound& R)
{
    using namespace Lodestar;
    ++Blooms;Shower(F,R.At,Bellvine);
    FluxWorldSound(F.GetWorld(),208,R.At,.69f,4750.f);
    // Never give a second temper mark, signature activation, precision
    // credit or cut from this radius. Resolve moving recipients by handle.
    TArray<TWeakObjectPtr<AActor>,TInlineAllocator<12>> Targets;
    for(const FHostile& B:F.Bots)
    {
        if(B.HP<=0||!B.Actor)continue;
        const FVector Center=B.Actor==R.Attach.Get()&&R.Socket>=0&&R.Socket<Wildhunt::SampleCount(B)?
            Wildhunt::Sample(B,R.Socket).Center:Wildhunt::Body(B);
        if(FVector::DistSquared(R.At,Center)<=BloomRadius*BloomRadius&&Reach(F,R.At,Center))
            Targets.Add(B.Actor);
    }
    for(auto T:Targets)
    {
        const int I=Find(F,T.Get());
        if(I>=0)F.Damage(I,R.File->Power*.55f,false,R.File->Id);
    }
    if(F.HP<=0||F.Dead||F.Clear||F.Proof.Active||RegenLock>0||F.HP>=F.P->MaxHP()||!R.Direct)return;
    const FVector Here=F.Eye->GetComponentLocation();
    const float Part=Healing(R.Direct,Reach(F,R.At,Here),FVector::Dist(R.At,Here));
    if(Part<=0)return;
    RegenLock=.86f;Flower=.46f;
    ++Restores;
    F.HP=FMath::Min(float(F.P->MaxHP()),F.HP+Part*F.P->MaxHP());
    Branch(F,R.At,Here+F.Eye->GetForwardVector()*72.-F.Eye->GetUpVector()*22.,true);
}

bool FLodestar::Move(AField& F,FRound& R,double Dt)
{
    using namespace Lodestar;
    R.Age+=Dt;
    if(R.Body.Model==Chasm)
    {
        if(R.Age>=R.Remaining)return false;
        const FVector P=FMath::Lerp(R.Start,R.End,R.Age/R.Remaining);
        if(!Reach(F,R.At,P))return false;
        R.Travel=FVector::Dist(P,R.Start);R.At=P;
        return true;
    }
    if(!R.Stuck)
    {
        const double Step=FMath::Min(Speed*Dt,Range-R.Travel);
        const FVector Previous=R.At;
        const auto C=Query(F,R.At,R.At+R.Direction*Step,7.5);
        R.Travel+=C.Travel;
        R.At+=R.Direction*C.Travel;
        if(R.Travel>95.)F.TraceLight(Previous,R.At,1,1.65f,.055f);
        if(C.Kind==EKind::Air)return R.Travel<Range-.001;
        if(C.Kind==EKind::Panel){++Blocked;F.PanelImpact(R.At,R.File->Power);return false;}
        if(C.Kind==EKind::Supply){F.Trigger(C.Index,R.File->Id);return false;}
        if(C.Kind==EKind::Surface&&C.Inside)return false;
        if(C.Kind==EKind::Surface)Breakshore::Spray(F,R.At-C.Normal*7.5,C.Normal,1.56f);
        R.Stuck=true;R.Remaining=Fuse;
        FluxWorldSound(F.GetWorld(),207,R.At,.59f,3950.f);
        Dt=FMath::Max(0.,Dt-C.Travel/Speed);
        if(C.Kind==EKind::Enemy)
        {
            const auto& B=F.Bots[C.Index];
            R.Attach=B.Actor;R.Socket=C.Slot;
            R.Offset=R.At-Wildhunt::Sample(B,C.Slot).Center;
            Strike(F,*R.File,C,R.At,R.Direction,R.Travel);
            R.Direct=R.File->Positive;
        }
    }
    else if(R.Attach.IsValid())
    {
        const int I=Find(F,R.Attach.Get());
        if(I>=0&&R.Socket>=0&&R.Socket<Wildhunt::SampleCount(F.Bots[I]))
        {
            const FVector Next=Wildhunt::Sample(F.Bots[I],R.Socket).Center+R.Offset;
            if(FVector::DistSquared(Next,R.At)<320.*320.&&Reach(F,R.At,Next))R.At=Next;
            else R.Attach.Reset();
        }
        else R.Attach.Reset();
    }
    // On death, teleport or a blocked follow, bloom at the last safe point.
    R.Remaining-=Dt;
    if(R.Remaining>0)return true;
    Bloom(F,R);
    return false;
}

void FLodestar::Launch(AField& F,FRound&& R)
{
    const int M=R.Body.Model;
    const int Index=Pool.IndexOfByPredicate([&](const FBody& B){return B.Model==M&&B.Mesh.IsValid();});
    if(Index!=INDEX_NONE)
    {
        R.Body=Pool[Index];
        Pool.RemoveAtSwap(Index);
    }
    else
    {
        auto* Part=NewObject<UProceduralMeshComponent>(&F);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetVisibility(false);
        R.Body.Mesh=Part;
        R.Body.Signal=Lodestar::Projectile(Part,M);
        Part->RegisterComponent();
    }
    Live.Add(MoveTemp(R));
}
void FLodestar::Display(AField& F,FRound& R)
{
    using namespace Lodestar;
    auto* Part=R.Body.Mesh.Get();
    if(!Part)return;
    const double S=FMath::Min(1.,R.Travel/100.);
    FVector P=R.At;
    if(R.Body.Model==Bellvine&&!R.Stuck&&S<1.)
    {
        const FVector Visual=R.At+(R.Start-(R.At-R.Direction*R.Travel))*(1.-S);
        if(Reach(F,R.At,Visual))P=Visual;
    }
    const double T=R.Stuck?FMath::Clamp(1.-R.Remaining/Fuse,0.,1.):0.;
    const double Size=R.Stuck?1.+.48*T+.14*FMath::Sin(T*17.):.43+.57*S;
    Part->SetWorldScale3D(FVector(Size));
    auto Basis=R.Direction.Rotation();
    Basis.Roll=R.Age*(R.Stuck?240.:1340.);
    Part->SetWorldLocationAndRotation(P,Basis);
    Part->SetVisibility(FVector::DistSquared(P,F.Eye->GetComponentLocation())>28.*28.);
    if(R.Stuck&&F.Sparks.Num()<244)
    {
        const FVector Leaf=Basis.Quaternion().GetAxisY()*(13.+22.*T);
        F.TraceLight(P-R.Direction*6.,P+Leaf,1,1.27f,.133f);
    }
    if(R.Body.Model==Chasm&&F.Sparks.Num()<240)
        F.Particle(P,-R.Direction*135.+FVector(0,0,95),FVector(8,2,2),.125f,true);
}
void FLodestar::Tick(AField& F,float Dt)
{
    RegenLock=Lodestar::Fade(RegenLock,Dt);
    Flower=Lodestar::Fade(Flower,Dt);
    for(int J=Live.Num()-1;J>=0;--J)
    {
        auto& R=Live[J];
        if(Move(F,R,Dt)){Display(F,R);continue;}
        if(auto* Mesh=R.Body.Mesh.Get())
        {
            if(Pool.Num()<7){Mesh->SetVisibility(false);Pool.Add(R.Body);}
            else Mesh->DestroyComponent();
        }
        Live.RemoveAtSwap(J);
    }
}
void FLodestar::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    using namespace Lodestar;
    const int M=F.P->Gun().Model;
    if(!Handles(M)||F.Menu||F.Swap>0||F.Reload>0||F.Wait>0||F.Dead||F.Clear)return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
    const FLinearColor Back(.004f,.015f,.031f,.93f),Muted(.31f,.43f,.52f),Good(.41f,1.f,.72f),White(.96f,.98f,1.f);
    const FLinearColor Ink=M==Sundog?FLinearColor(1,.31f,.5f):M==Bellvine?Good:FLinearColor(.36f,.82f,1);
    auto Box=[&](float A,float B,float W,float H,FLinearColor Tone){HUD->DrawRect(Tone,X+A*U,Y+B*U,W*U,H*U);};
    auto Text=[&](const TCHAR* Word,FLinearColor Tone){FluxText(Canvas,Word,X,Y+60*U,13*U,Tone,true);};
    if(M==Chasm||(M==Krait&&Armed))
    {
        const bool Ice=M==Chasm;
        if(Ice&&F.Ammo<2){Text(TEXT("SINGLE SHELL"),White);return;}
        const float Value=Ice?Wind:1-Beat;
        const float Start=Ice?Open/Close:Lead/Window;
        const bool Ready=Ice?Perfect():WindowOpen();
        Box(-52,45,104,10,Back);Box(-50,48,100,4,Muted);
        Box(-50+100*Start,47,100*(1-Start),6,Good);
        Box(-51+100*Value,44,3,12,White);
        if(Ice)
        {
            Box(-50+100*Pair/Close,46,2,8,White);
            Text(!Charging?TEXT("HOLD FOR TWIN"):Ready?TEXT("RELEASE  /  FREEZE"):Hold>Close?
                 TEXT("TWIN  /  LATE"):Hold>=Pair?TEXT("TWIN"):TEXT("DRAW"),Ready?Good:White);
        }
        else Text(!Lifted?TEXT("LIFT TRIGGER"):Ready?TEXT("FIRE  /  ARC"):TEXT("WAIT"),Ready?Good:White);
        return;
    }
    if(M==Bellvine)
    {
        if(Flower>0){Text(TEXT("BLOOM  +  HP"),Good);return;}
        int Row=0;
        for(const FRound& R:Live)if(R.Body.Model==M&&R.Stuck&&Row<3)
        {
            Box(-29,44+Row*6,58,5,Back);
            Box(-28,45+Row*6,56*float(R.Remaining/Fuse),3,R.Direct?Good:Muted);
            ++Row;
        }
        return;
    }
    const int Count=M==Sundog?4:6;
    for(int I=0;I<Count;++I)
    {
        const float A=-7.f*Count+I*14.f;
        Box(A,45,12,7,Back);Box(A+1,46,10,5,Chain>I?Ink:Muted);
    }
    if(M==Sundog&&Chain==3)Text(TEXT("SPLIT READY"),Ink);
    else if(M==Krait&&Chain>=4)Text(Chain==5?TEXT("ONE TO CHARGE"):TEXT("TWO TO CHARGE"),Ink);
    else if(Cooled>.35f)Text(M==Sundog?TEXT("PRISM"):TEXT("ARC"),Ink);
}
