#include "Brassline.h"
#include "SurfContact.h"
#include "Field.h"
#include "FluxWeakspot.h"
#include "ShotCredit.h"
#include "AudioFX.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

struct FBrassLedger
{
    FFluxOffense Offense;
    FFluxShotCredit Credit;
    int Id=INDEX_NONE,Model=0,Ammo=0;
    float Power=0,Aim=0;
    bool Recorded=false;
};

namespace Brassline
{
using namespace Nightglass::Projectile;
static FVector SafeTip(AField& F,FVector Eye)
{
    const FVector T=Tip(F);
    return !T.ContainsNaN()&&FVector::DistSquared(Eye,T)<285.*285.&&Reach(F,Eye,T)?T:Eye;
}
static void StitchFX(AField& F,FVector From,FVector End)
{
    const FVector D=End-From;
    FVector Side,N;
    D.GetSafeNormal().FindBestAxisVectors(Side,N);
    FVector Last=From;
    const double Width=FMath::Min(11.,D.Size()*.026);
    for(int I=1;I<=8;++I)
    {
        const double U=I/8.;
        const double W=Width*FMath::Sin(U*PI);
        const FVector P=From+D*U+(N*FMath::Cos(U*4*PI)+Side*FMath::Sin(U*4*PI))*W;
        F.TraceLight(Last,P,5,1.5f,.138f);
        Last=P;
    }
}
static bool Catch(AField& F,FVector Eye,FVector End)
{
    // Spend on a genuine incoming threat, not every tracer nearby.
    const FVector Here=F.GetActorLocation();
    int Winner=INDEX_NONE;
    double Best=1300.*1300.;
    for(int I=0;I<F.Bolts.Num();++I)
    {
        const auto& B=F.Bolts[I];
        const FVector D=Here-B.Pos;
        const double V2=B.Velocity.SizeSquared();
        if(V2<=1.||D.SizeSquared()>=Best)continue;
        const double Seconds=(D|B.Velocity)/V2;
        if(Seconds<0.||Seconds>FMath::Min(1.5,double(B.Life))||
           (D-B.Velocity*Seconds).SizeSquared()>165.*165.)continue;
        const FVector Segment=FMath::ClosestPointOnSegment(B.Pos,Eye,End);
        if(FVector::DistSquared(B.Pos,Segment)>95.*95.||!Reach(F,Eye,B.Pos)||!Reach(F,Segment,B.Pos))continue;
        Winner=I;Best=D.SizeSquared();
    }
    if(Winner<0)return false;
    const auto Hit=F.Bolts[Winner];
    F.Bolts.RemoveAtSwap(Winner);
    if(Hit.Orb)F.Recycle(Hit.Orb);
    F.TraceLight(Eye,Hit.Pos,1,2.4f,.084f);
    F.Flare(Hit.Pos,FLinearColor(.12f,2.f,1.14f),96,.145f,1,2.4f);
    F.Burst(Hit.Pos,8,true);
    FluxWorldSound(F.GetWorld(),326,Hit.Pos,.56f,3800);
    return true;
}
}

void FBrassline::Cancel()
{
    Action.Stop();
    Prime=Impact=Ready=HintDelay=0;
    Linked=Head=Near=Approach=Buffered=false;
    LiveToken=Pop=0;
    Spool.Reset();Shell.Reset();Prior.Reset();
}
void FBrassline::Reset()
{
    for(auto& R:Rockets)if(auto* P=R.Body.Get())P->DestroyComponent();
    for(auto& R:Pool)if(auto* P=R.Get())P->DestroyComponent();
    *this=FBrassline{};
}
void FBrassline::Equip(AField& F)
{
    Cancel();
    Action.Spin=0;
    Gun=F.P->Equipped;
}
void FBrassline::Reload(bool Empty)
{
    // A final committed rocket still answers a held fuse. Reload does
    // not manufacture a shell or force a held automatic to restart.
    Buffered=false;
    if(!Empty){Cancel();return;}
    if(LiveToken)return;
    Action.Pending=false;
    Action.Miss();Action.Salvo=0;
    Linked=false;
    Spool.Reset();Prior.Reset();
}
void FBrassline::Sample(AField& F,float Depth)
{
    if(!Brassline::Handles(F.P->Gun().Model))return;
    if(!F.Ready||F.Menu||F.Dead||F.Clear||F.Wait>0||F.HP<=0||F.Swap>0||
       F.Proof.Console||F.BlockTrigger||F.PadFeel.BlockRight||Gun!=F.P->Equipped)
    {
        Cancel();return;
    }
    Action.Sample(Depth,false);
}
bool FBrassline::Request(AField& F)
{
    using namespace Brassline;
    if(Gun!=F.P->Equipped||F.Menu||!F.Ready||F.Clear||F.Dead||F.HP<=0||F.Wait>0||F.Swap>0||F.Proof.Console)
    {Cancel();return false;}
    const int M=F.P->Gun().Model;
    if(M==Shrike&&Action.Up&&LiveToken)
    {
        if(AirReady())Pop=LiveToken;
        LiveToken=0;Ready=0;Near=Approach=false;
    }
    if(F.Reload>0||F.Ammo<1||(M==Shrike&&Rockets.Num()>=Limit))
    {Buffered=false;return false;}
    if(M==Shrike)
    {
        // A nearly on-beat press may roll forward at most 85 ms. A tap
        // released early is discarded, never fired after the player lets go.
        if(!Action.Held)Buffered=false;
        if(Action.Edge)Buffered=F.Fire>0&&F.Fire<=.085f;
        if(Buffered&&F.Fire<=0){Buffered=false;return true;}
    }
    return Action.Request(M,F.Ammo,F.Fire);
}
bool FBrassline::Hit(AField& F,FBrassLedger& L,const Nightglass::Projectile::FContact& C,
                     FVector Ray,double Travel,float Scale,bool Technique,bool Critical)
{
    if(!F.Bots.IsValidIndex(C.Index)||F.HP<=0||F.Dead||F.Clear)return false;
    auto& B=F.Bots[C.Index];
    if(B.HP<=0||!IsValid(B.Actor)||C.Slot<0||C.Slot>=Wildhunt::SampleCount(B))return false;
    const FVector At=Wildhunt::Sample(B,C.Slot).Center;
    const bool First=!L.Recorded;
    const auto& O=L.Offense;
    L.Credit.Incoming=Ray;L.Credit.BodySlot=C.Slot;
    const float Mult=L.Credit.Multiplier(F,B,L.Id,Critical,L.Aim,float(Travel),L.Ammo,O.S,&O,Technique);
    if(Mult<=0)return false;
    if(First)
    {
        L.Recorded=true;
        ++Landed[L.Model-Brassline::Bobbin];
        if(F.Proof.Active)F.Proof.Current.Contact(Critical);
        if(Technique)
        {
            ++Tech[L.Model-Brassline::Bobbin];
            if(F.P->Equipped==L.Id)
            {
                Impact=.36f;
                F.LineOps.Feedback(F,.32f,.067f);
            }
        }
    }
    const bool Chain=First&&O.Chain&&++F.Arc%4==0;
    const FVector ChainFrom=Chain?FluxWeakspot::ChainOrigin(B,At):At;
    F.Damage(C.Index,L.Power*Scale*Mult,Critical,L.Id);
    if(Chain)FFluxShotCredit::Chain(F,ChainFrom,L.Id,L.Power,O.RelicGrade);
    return true;
}
void FBrassline::Shoot(AField& F)
{
    using namespace Brassline;
    const int Model=F.P->Gun().Model;
    if(!Handles(Model)||F.Ammo<=0||F.Reload>0||F.Swap>0||F.Menu||F.HP<=0||F.Dead||F.Clear||F.Wait>0||
        (Model==Shrike&&Rockets.Num()>=Limit))return;
    const bool Second=Model==Bobbin&&Action.Pending;
    const bool Pair=Model==Bobbin&&!Second&&F.Ammo>=2;
    const bool Solid=Model==Ratchet&&Action.Shift(F.P->Equipped);
    const int Mode=Model==Bobbin?(Second?1:0):Model==Ratchet?(Solid?3:2):Model==Accord?4:5;
    Action.Pending=Pair;
    if(F.Proof.Active){F.Proof.Start(F);F.Proof.Current.Round();}
    F.Prism.Launch(F);
    FBrassLedger Ledger;
    Ledger.Id=F.P->Equipped;Ledger.Model=Model;
    Ledger.Offense=FFluxShotCredit::Capture(F);
    Ledger.Power=F.P->Damage()*(F.Relay>0?1.35f:1.f);Ledger.Aim=F.Aim;
    const float Rate=F.P->IntervalFor(Ledger.Id)*(F.P->Hero==0&&F.PowerTime>0?F.ActiveCrew.ShotInterval:1.f);
    F.Fire=Delay(Model,Rate,Second,Pair)+(Auto(Model)?FMath::Clamp(F.Fire,-.05f,0.f):0.f);
    Ledger.Ammo=--F.Ammo;
    F.Mags.Add(Ledger.Id,F.Ammo);
    F.RivetFX.Press(Model,Rate);
    ++Fired[Model-Bobbin];
    static constexpr float Kick[]={.18f,.49f,.77f,1.f,.29f,.74f};
    const float Force=Kick[Mode];
    F.Kick=Force;F.Rebound=Force;F.BankSpeed+=Force*((Fired[Model-Bobbin]&1)?-16.f:16.f);
    F.LineOps.Recoil(F,Force*.65f,Model==Ratchet?.092f:.048f,Solid);
    static constexpr int Report[]={318,319,321,322,324,327};
    F.BenchFX.Report(F,Report[Mode]);
    Flash(F,Mode);
    const auto Eye=F.Eye->GetComponentLocation();
    Shot(F,Ledger,Eye,SafeTip(F,Eye),Mode);
}
void FBrassline::Shot(AField& F,FBrassLedger& L,FVector Eye,FVector Muzzle,int Mode)
{
    using namespace Brassline;
    const int M=L.Model;
    const auto Q=F.GetControlRotation().Quaternion();
    const bool Pellet=Mode==2;
    const float Cone=F.P->SpreadFor(L.Id)*F.Prism.Spread()*(1.f-F.Aim*(Pellet?.48f:.74f));
    const int Count=Pellet?8:1;
    TWeakObjectPtr<AActor> Struck[8];
    if(Pellet){Prime=0;Shell.Reset();}
    if(Mode==0){Linked=Head=false;FirstAim=F.Aim;Spool.Reset();}
    for(int J=0;J<Count;++J)
    {
        FVector Ray=Q.GetAxisX();
        float Spread=Cone;
        if(Pellet)
        {
            // One central pellet and seven around a mechanically indexed ring.
            if(J)Ray=Ray.RotateAngleAxis(Cone*.66,Q.GetAxisY().RotateAngleAxis((J-1)*360./7.,Q.GetAxisX()));
            Spread*=.12f;
        }
        if(Mode==3)Spread*=.155f;
        const float Size=FMath::DegreesToRadians(Spread);
        Ray=F.Proof.Active?F.Proof.Spread.VRandCone(Ray,Size):FMath::VRandCone(Ray,Size);
        if(M==Shrike)
        {
            Launch(F,MakeShared<FBrassLedger>(MoveTemp(L)),Eye,Muzzle,Ray);
            return;
        }
        const auto C=Query(F,Eye,Eye+Ray*MaxRange,0.);
        const auto End=Eye+Ray*C.Travel;
        const auto Start=Reach(F,Muzzle,End)?Muzzle:Eye;
        const int Paint=M==Bobbin?5:M==Ratchet?0:1;
        if(!Pellet||J%2==0)F.TraceLight(Start,End,Paint,Mode==3?2.5f:1.1f,.074f);
        if(C.Kind!=EKind::Enemy)
        {
            if(C.Kind==EKind::Panel){++Blocked;F.PanelImpact(End,L.Power*(Mode==3?7.5f:1.f));}
            else if(C.Kind==EKind::Supply)F.Trigger(C.Index,L.Id);
            else if(C.Kind==EKind::Surface&&!C.Inside&&
                    !Breakshore::Spray(F,End,C.Normal)&&J<2)F.Burst(End,2,M==Accord);
            continue;
        }
        const auto& B=F.Bots[C.Index];
        const TWeakObjectPtr<AActor> Target=B.Actor;
        const FVector Point=Wildhunt::Sample(B,C.Slot).Center;
        const bool Same=Target==Prior;
        const bool Boss=B.Boss();
        const bool Stitched=M==Bobbin&&Stitch(Mode==1,Linked,Head,FirstAim,L.Aim);
        const bool Open=Mode==3&&Prime>0&&Shell==Target;
        const bool Transition=M==Accord&&Action.Chord(Same,Boss);
        const float Scale=Mode==3?7.5f*(Open?1.30f:1.f):Stitched?1.32f:
            M==Accord&&(Transition||Action.Salvo)?1.18f:1.f;
        TWeakObjectPtr<AActor> Behind;
        FVector Exit=End;
        if(Open)
        {
            const auto Next=QueryIgnoring(F,End,End+Ray*1450.,0.,Target.Get());
            Exit=End+Ray*Next.Travel;
            if(Next.Kind==EKind::Enemy)Behind=F.Bots[Next.Index].Actor;
        }
        if(!Hit(F,L,C,Ray,C.Travel,Scale,Stitched||Open||Transition,C.Critical))continue;
        // Array order can change on every direct or secondary contact.
        if(Mode==0)
        {
            Linked=true;Head=C.Critical;Spool=Target;
        }
        else if(Stitched)
        {
            FluxSound(F.GetWorld(),320);
            StitchFX(F,Start,End);
            const int I=Find(F,Spool.Get());
            if(I>=0&&Spool!=Target)
            {
                const auto P=Wildhunt::Body(F.Bots[I]);
                if(FVector::DistSquared(Point,P)<850.*850.&&Reach(F,Point,P))
                {
                    StitchFX(F,Point,P);++Stitches;
                    F.Damage(I,L.Power*.24f,false,L.Id);
                }
            }
        }
        else if(Pellet)
        {
            Struck[J]=Target;
            int N=0;
            for(int K=0;K<=J;++K)if(Struck[K]==Target)++N;
            if(N>=4&&Prime<=0&&Find(F,Target.Get())>=0)
            {
                Shell=Target;Prime=2.f;
                F.Flare(Point,FLinearColor(2.f,.62f,.16f),69,.14f,1,1.8f);
            }
        }
        else if(Open)
        {
            ++Slugs;FluxSound(F.GetWorld(),323);
            F.TraceLight(End,Exit,0,2.65f,.14f);
            const int I=Find(F,Behind.Get());
            if(I>=0)
            {
                ++Cuts;F.Damage(I,L.Power*7.5f*.45f,false,L.Id);
            }
        }
        else if(M==Accord)
        {
            const bool Killed=Find(F,Target.Get())<0;
            if(Transition)
            {
                ++Chords;
                FluxSound(F.GetWorld(),325);
                F.Flare(End,FLinearColor(.23f,2.f,1.4f),83,.14f,1,1.7f);
                if(Action.Block<=0&&Catch(F,Eye,End))
                {
                    ++Catches;Action.Block=1.f;
                }
            }
            Action.Hit(Same,Boss,Killed);
            Prior=Target;
        }
    }
    if(M==Accord&&!L.Recorded){Action.Miss();Prior.Reset();}
    if(Mode==1){Spool.Reset();Linked=Head=false;}
    if(Mode==3){Prime=0;Shell.Reset();}
}
void FBrassline::Launch(AField& F,const TSharedPtr<FBrassLedger>& L,FVector Eye,FVector Start,FVector Ray)
{
    FMissile& R=Rockets.AddDefaulted_GetRef();
    R.Ledger=L;R.At=R.Origin=Eye;R.Direction=Ray;R.Offset=Start-Eye;
    Serial=Serial>=MAX_int32?1:Serial+1;
    R.Serial=Serial;LiveToken=Action.Held?Serial:0;
    Pop=0;Ready=0;Near=Approach=false;HintDelay=0;
    while(!R.Body.IsValid()&&!Pool.IsEmpty())R.Body=Pool.Pop();
    if(!R.Body.IsValid())
    {
        auto* P=NewObject<UProceduralMeshComponent>(&F);
        P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        P->SetCanEverAffectNavigation(false);
        P->SetCastShadow(false);
        P->SetGenerateOverlapEvents(false);
        P->SetVisibility(false);
        Brassline::Projectile(P);
        P->RegisterComponent();
        R.Body=P;
    }
}

void FBrassline::Burst(AField& F,FMissile& R,const Nightglass::Projectile::FContact& C,bool Manual)
{
    using namespace Brassline;
    auto& L=*R.Ledger;
    const FVector At=R.At;
    const double Radius=Manual?BurstRadius:ImpactRadius;
    const bool Direct=C.Kind==EKind::Enemy;
    if(Manual)++Bursts;
    FluxWorldSound(F.GetWorld(),Manual?329:328,At,.75f,4800.f);
    F.Flare(At,FLinearColor(3.f,.46f,.12f),Manual?230:152,.19f,1,2.34f);
    F.Burst(At,Manual?19:11);
    if(Manual)
    {
        FVector U,V;
        R.Direction.FindBestAxisVectors(U,V);
        for(int J=0;J<10;++J)
        {
            const double A=J*PI*.2;
            const auto D=U*FMath::Cos(A)+V*FMath::Sin(A);
            F.TraceLight(At+D*12.,At+D*(J%2?73.:97.),0,2.1f,.112f);
        }
    }
    if(C.Kind==EKind::Panel){++Blocked;F.PanelImpact(At,L.Power);return;}
    if(C.Kind==EKind::Supply){F.Trigger(C.Index,L.Id);return;}
    if(C.Inside||F.Dead||F.Clear||F.HP<=0)return;
    struct FSplash
    {
        TWeakObjectPtr<AActor> Victim;
        float Weight;
    };
    TArray<FSplash,TInlineAllocator<20>> Touches;
    int Primary=Direct?C.Index:INDEX_NONE;
    double Nearest=Radius;
    for(int I=0;I<F.Bots.Num();++I)
    {
        auto& B=F.Bots[I];
        if(B.HP<=0||!IsValid(B.Actor))continue;
        const auto Point=Direct&&I==Primary?Wildhunt::Sample(B,C.Slot).Center:Wildhunt::Sample(B,1).Center;
        const double D=FVector::Dist(At,Point);
        if(D>=Radius||!Reach(F,At,Point))continue;
        Touches.Add(FSplash{B.Actor,Falloff(D,Radius)});
        if(Manual&&D<Nearest){Primary=I;Nearest=D;}
    }
    TWeakObjectPtr<AActor> Recipient;
    bool Confirmed=false;
    if(F.Bots.IsValidIndex(Primary))
    {
        Recipient=F.Bots[Primary].Actor;
        FContact Main=C;
        Main.Index=Primary;
        if(Manual){Main.Kind=EKind::Enemy;Main.Slot=1;Main.Critical=false;}
        const double Travel=FVector::Dist(R.Origin,At);
        Confirmed=Hit(F,L,Main,R.Direction,Travel,Manual?1.25f*Falloff(Nearest,Radius):.85f,Manual,Main.Critical);
        if(Direct&&Confirmed)++Directs;
    }
    // Snapshot the original recipients before damage can swap-remove a bot.
    // Splash never repeats the signature, Temper, magazine or precision hook.
    for(const auto& T:Touches)
    {
        if(T.Victim==Recipient&&(Manual||!Confirmed))continue;
        const int I=Find(F,T.Victim.Get());
        if(I<0||F.HP<=0)continue;
        F.Damage(I,L.Power*(Manual?.56f:.35f)*T.Weight,false,L.Id);
    }
}

bool FBrassline::Advance(AField& F,FMissile& R,float Dt)
{
    using namespace Brassline;
    // Consume a release at the last observed camera-space position.
    if(Pop==R.Serial)
    {
        Pop=0;
        Burst(F,R,FContact{},true);
        return false;
    }
    const double Next=FMath::Min(Expiry,R.Age+double(Dt));
    const double Distance=Flight(Next);
    const auto End=R.Origin+R.Direction*Distance;
    const auto C=Query(F,R.At,End,2.5);
    const auto Previous=R.At;
    R.At=Previous+R.Direction*C.Travel;
    R.Age=Next;
    if(C.Kind!=EKind::Air||Next>=Expiry)
    {
        if(C.Kind==EKind::Surface&&!C.Inside){
            Breakshore::Spray(F,R.At-C.Normal*2.5,C.Normal,1.37f);
            R.At+=C.Normal*1.5;
        }
        Burst(F,R,C,false);
        return false;
    }
    if(LiveToken==R.Serial)
    {
        const float Was=Ready;
        Ready=FMath::Min(1.f,float(R.Age/Arm));
        if(Was<1&&Ready>=1)F.LineOps.Feedback(F,.12f,.045f);
        HintDelay-=Dt;
        if(Ready>=1&&HintDelay<=0)
        {
            HintDelay=.036f;
            Near=Approach=false;
            // Preview one fifth of a second ahead. Only "release now" is
            // an actual damage opportunity. Hints cannot sense behind cover.
            const FVector Ahead=R.Origin+R.Direction*Flight(FMath::Min(Expiry,R.Age+.21));
            for(const auto& B:F.Bots)
            {
                if(B.HP<=0||!IsValid(B.Actor))continue;
                const auto P=Wildhunt::Sample(B,1).Center;
                const bool Inside=FVector::DistSquared(R.At,P)<BurstRadius*BurstRadius;
                if(!Inside&&(Approach||FVector::DistSquared(P,FMath::ClosestPointOnSegment(P,R.At,Ahead))>=BurstRadius*BurstRadius))continue;
                if(!Reach(F,R.At,P)||!Reach(F,F.Eye->GetComponentLocation(),P))continue;
                if(Inside){Near=true;Approach=false;break;}
                Approach=true;
            }
        }
    }
    if(auto* Mesh=R.Body.Get())
    {
        const FVector View=R.At+R.Offset*FMath::Max(0.,1.-Distance/175.);
        const FVector P=Reach(F,R.At,View)?View:R.At;
        auto Rot=R.Direction.Rotation();Rot.Roll=R.Age*1270.;
        Mesh->SetWorldTransform(FTransform(Rot,P,FVector(1.)));
        Mesh->SetVisibility(true);
        if(Distance>100.)F.TraceLight(P-R.Direction*11.,P-R.Direction*FMath::Min(60.,13.+C.Travel),0,1.65f,.05f);
    }
    return true;
}
void FBrassline::Tick(AField& F,float Dt)
{
    if(F.Dead||F.Clear||F.HP<=0||F.Wait>0){if(InFlight()||!Pool.IsEmpty())Reset();return;}
    if(F.Menu||Dt<=0)return;
    Action.Tick(Dt,F.P->Gun().Model==Brassline::Accord&&F.Firing);
    Prime=FMath::Max(0.f,Prime-Dt);Impact=FMath::Max(0.f,Impact-Dt);
    if(Prime<=0||!Shell.IsValid()){Prime=0;Shell.Reset();}
    for(int I=Rockets.Num()-1;I>=0;--I)
    {
        auto& R=Rockets[I];
        if(Advance(F,R,Dt))continue;
        if(R.Serial==LiveToken){LiveToken=0;Ready=0;Near=Approach=false;}
        if(auto* P=R.Body.Get()){P->SetVisibility(false);Pool.Add(P);}
        Rockets.RemoveAtSwap(I);
        if(F.HP<=0||F.Dead||F.Clear){Reset();return;}
    }
}
void FBrassline::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    using namespace Brassline;
    if(!HUD||!Canvas||F.Menu||F.Swap>0||F.Wait>0||F.Dead||F.Clear||F.HP<=0||
        (F.Reload>0&&!LiveToken)||Gun!=F.P->Equipped)return;
    const int M=F.P->Gun().Model;
    if(!Handles(M))return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f;
    const FLinearColor Ink(.003f,.011f,.026f,.94f),Quiet(.19f,.27f,.38f),Ivory(.92f,.97f,1.f);
    const FLinearColor Light=M==Bobbin?FLinearColor(.73f,.49f,1.f):M==Ratchet?
        FLinearColor(1.f,.61f,.21f):M==Accord?FLinearColor(.28f,.94f,.58f):FLinearColor(1.f,.35f,.24f);
    auto Box=[&](float A,float B,float W,float H,FLinearColor Tone)
    {
        HUD->DrawRect(Tone,X+A*U,Y+B*U,W*U,H*U);
    };
    auto Bar=[&](float Start,float Span,float Value)
    {
        Box(Start,49,Span,3,Quiet);
        if(Value>.001f)Box(Start,49,Span*FMath::Clamp(Value,0.f,1.f),3,Light);
    };
    Box(-72,46,144,26,Ink);
    Box(-72,49,2,19,Impact>0?Ivory:Light);
    Box(70,49,2,19,Impact>0?Ivory:Light);
    const TCHAR* Label=TEXT("");
    if(M==Bobbin)
    {
        Bar(-62,60,Linked||F.Aim>=.72f||Impact>0?1.f:F.Aim/.72f);
        Bar(2,60,Impact>0?1.f:Action.Pending?.55f:0.f);
        Label=Impact>0?TEXT("LINKED"):Action.Pending?TEXT("FOLLOW"):F.Ammo==1?TEXT("SINGLE"):
              F.Aim>=.72f?TEXT("PAIR READY"):TEXT("AIM OR CRIT");
    }
    else if(M==Ratchet)
    {
        Bar(-62,124,Prime>0?Prime*.5f:Slug(Gun)?1.f:.5f);
        Label=Impact>0?TEXT("PIERCED"):Prime>0?TEXT("MARKED   /   SLUG"):Slug(Gun)?TEXT("SLUG"):TEXT("8 PELLETS");
    }
    else if(M==Accord)
    {
        for(int I=0;I<3;++I)Bar(-62+42.f*I,40,Action.Ended||Action.Notes>I?Action.Window:0.f);
        Label=Impact>0?TEXT("HARMONY"):Action.Ended||Action.Notes>=3?TEXT("SWITCH TARGET"):TEXT("GROUP 3");
    }
    else
    {
        Bar(-62,124,Ready);
        Label=LiveToken?(AirReady()?(Near?TEXT("RELEASE NOW"):Approach?TEXT("GET READY"):TEXT("FUSE LIVE")):TEXT("HOLD")):
            Impact>0?TEXT("AIRBURST"):TEXT("HOLD TO ARM");
    }
    FluxText(Canvas,Label,X,Y+55*U,12.5f*U,Impact>0||Near?Light:Ivory,true);
}
