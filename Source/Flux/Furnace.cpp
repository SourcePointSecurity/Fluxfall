#include "Furnace.h"
#include "Field.h"
#include "AudioFX.h"
#include "ShotSweep.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace KilnCrew
{
using Nightglass::Projectile::Reach;
using Nightglass::Projectile::Query;
using Nightglass::Projectile::EKind;

static bool BaseSite(AField& F,FVector From,FVector Point)
{
    const FVector Lift(0,0,66);
    if(!F.Nav.Walkable(Point)||!Reach(F,From,Point+Lift))return false;
    for(const FVector Offset:{FVector(54,0,0),FVector(-54,0,0),FVector(0,54,0),FVector(0,-54,0)})
    {
        const FVector Edge=Point+Offset;
        if(!F.Nav.Walkable(Edge)||FMath::Abs(F.Nav.OnFloor(Edge).Z-Point.Z)>19.)return false;
    }
    return !F.GetWorld()->OverlapBlockingTestByChannel(Point+Lift,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeBox(FVector(74,74,48)),FCollisionQueryParams(NAME_None,false,&F));
}

// Sample travel as well as line of sight. High ceilings allow a full lob.
// A short lob also works underneath a balcony. Closed lanes never fire.
static bool Lob(AField& F,FFurnacePowers::FSalvo& Shot,FVector Start,FVector End,int Source,bool Manual)
{
    if(!Reach(F,Start,End))return false;
    Shot={};Shot.Source=Source;Shot.Manual=Manual;Shot.From=Start;Shot.To=End;
    const double High=FMath::Clamp(FVector::Dist2D(Start,End)*.23,90.,505.);
    for(double Height:{High,High*.45,38.})
    {
        Shot.Rise=Height;
        bool Clear=true;
        for(int N=0;N<14&&Clear;++N)
            Clear=Query(F,Shot.At(N/14.),Shot.At((N+1)/14.),9.,false).Kind==EKind::Air;
        if(Clear)return true;
    }
    return false;
}
struct FCandidate {TWeakObjectPtr<AActor> Key;double Score=0;};
static TArray<FCandidate> Visible(AField& F,FVector Origin,FVector Look,double Range,bool Manual)
{
    TArray<FCandidate> List;
    for(const auto& B:F.Bots)
    {
        if(B.HP<=0||!IsValid(B.Actor))continue;
        const FVector Spot=Wildhunt::Body(B),D=Spot-Origin;
        const double Facing=D.GetSafeNormal()|Look;
        if((Manual&&Facing<.86)||D.Size()>Range||!Reach(F,Origin,Spot))continue;
        List.Add(FCandidate{B.Actor,(1.-Facing)*(Manual?8000.:460.)+D.Size()});
    }
    List.StableSort([](const FCandidate& A,const FCandidate& B){return A.Score<B.Score;});
    return List;
}
}

bool FFurnacePowers::CanPlace(AField& F)
{
    if(Deployed||Salvos.Num())return false;
    const FVector Eye=F.Eye->GetComponentLocation();
    if(F.P->Hero==Crew::Juno)
    {
        const auto Touch=Nightglass::Projectile::Query(F,Eye,Eye+F.GetControlRotation().Vector()*110.,14.,false);
        if(Touch.Kind==Nightglass::Projectile::EKind::Air)return true;
        F.Toast=TEXT("SLIPCUT   /   Aim clear of the wall");
    }
    else if(F.P->Hero==Crew::Cairn)
    {
        const FVector Front=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
        // Start opposite the gun so the muzzle does not cover the player's sights.
        for(double Angle:{-24.,24.,0.,70.,-70.})
        {
            const FVector Ray=Front.RotateAngleAxis(Angle,FVector::UpVector);
            for(double Distance:{206.,144.})
            {
                const FVector Spot=F.Nav.OnFloor(F.GetActorLocation()+Ray*Distance);
                if(FMath::Abs(Spot.Z-F.GetActorLocation().Z)>230.)continue;
                if(KilnCrew::BaseSite(F,Eye,Spot)){Site=Spot;return true;}
            }
        }
        F.Toast=TEXT("TREMOR   /   Move to open ground");
    }
    else return false;
    F.ToastTime=1.25f;
    return false;
}

void FFurnacePowers::Reset(AField& F)
{
    const uint32 Next=FurnaceLogic::Next(Serial);
    if(Active()&&Kit.Hero==F.ActiveCrew.Hero)F.PowerTime=0;
    ClearRig();
    *this=FFurnacePowers{};
    Serial=Next;
}

void FFurnacePowers::Begin(AField& F)
{
    const FVector Placement=Site;
    Reset(F);
    Kit=F.ActiveCrew;Source=F.P->Equipped;Level=F.P->Level;
    Deployed=true;
    const bool Blade=Kit.Hero==Crew::Juno;
    Direction=F.GetControlRotation().Vector();
    if(Blade)
    {
        At=F.Eye->GetComponentLocation();Spin.Start();
        F.PowerTime=FurnaceLogic::MaxFlight;
    }
    else
    {
        At=Placement;
        Body=FRotator(0,F.GetControlRotation().Yaw,0);
        Sight=Aim=FRotator(28,Body.Yaw,0);
        F.PowerTime=Kit.Duration;
    }
    Build(F);Pose(F,0);
    FluxSound(F.GetWorld(),Blade?406:409);
}

float FFurnacePowers::Contact(AField& F,FHostile& Target,int Hero,uint32 ShotSerial,bool& Used)
{
    if(!F.P||F.Clear||F.Dead||Target.HP<=0||!IsValid(Target.Actor)||
       !FurnaceLogic::Eligible(Kit.Hero,Hero,F.P->Hero,Serial,ShotSerial,Used))return 1.f;
    if(Hero==Crew::Juno&&Spin.Power(Kit,Used))
    {
        Light=.18f;
        F.Paths.Signal(F,SlipPaths::EGoal::Spin);
    }
    if(Hero==Crew::Cairn)
        for(auto& Mark:Marks)if(Mark.Key.Get()==Target.Actor)return Mark.Armor.Hit(Time,Used);
    return 1.f;
}

void FFurnacePowers::Update(AField& F,float Dt)
{
    if(!Active())return;
    if(!F.P||F.P->Hero!=Kit.Hero||F.Clear||F.Dead){Reset(F);return;}
    if(Dt<=0||F.Menu)return;
    Time+=Dt;
    SoundWait-=Dt;
    Light=FMath::Max(0.f,Light-Dt);
    Marks.RemoveAll([this](const FMark& Item){return !Item.Key.IsValid()||!Item.Armor.Live(Time);});
    if(Salvos.Num())Fly(F,Dt);
    if(Deployed)
    {
        if(Kit.Hero==Crew::Juno)Disc(F,Dt);else Cart(F,Dt);
        if(!Deployed)ClearRig();
    }
    if(Active())
    {
        Pose(F,Dt);
        F.PowerTime=FMath::Max(F.PowerTime,Dt+.04f);
    }
    else F.PowerTime=0;
}

FString FFurnacePowers::Status() const
{
    if(Kit.Hero==Crew::Juno)
    {
        if(Spin.Pass==FurnaceLogic::EPass::Back)return FString::Printf(TEXT("RETURN   +%.0f%%   /   Strafe"),100*Spin.Charge*Kit.Mark);
        return FString::Printf(TEXT("GUN HITS   %d / %d   %.1fs"),Spin.Charge,Kit.Capacity,
            Spin.Pass==FurnaceLogic::EPass::Wait?Spin.Hold:Kit.Duration+(Kit.Range-Travel)/FurnaceLogic::OutSpeed);
    }
    if(Marks.Num())return FString::Printf(TEXT("BREAK   +%.0f%%   /   Fire now"),100*Kit.Control);
    if(Salvos.Num())return FString::Printf(TEXT("IMPACT   %.2fs"),FMath::Max(.0f,FurnaceLogic::Fuse-Salvos[0].Age));
    return FString::Printf(TEXT("MORTAR   %d left   %.1fs"),Kit.Shots-Rack.Fired,FMath::Max(0.f,Kit.Duration-Time));
}

void FFurnacePowers::Disc(AField& F,float Dt)
{
    using FurnaceLogic::EPass;
    if(Time>=FurnaceLogic::MaxFlight){Spin.Pass=EPass::Idle;Deployed=false;return;}
    float Remaining=Dt;
    for(int N=0;N<3&&Remaining>0&&Deployed;++N)
    {
        Spin.Wait(Remaining);
        if(Remaining<=0)break;
        const bool Back=Spin.Pass==EPass::Back;
        if(Back&&Travel>=0){Cut.Reset();Travel=-1.f;}
        const FVector Destination=Back?F.Eye->GetComponentLocation():At+Direction*FMath::Max(0.f,Kit.Range-Travel);
        const FVector Delta=Destination-At;
        const double Distance=Delta.Size();
        const double Speed=Back?FurnaceLogic::ReturnSpeed:FurnaceLogic::OutSpeed;
        const double Move=FMath::Min(Distance,Speed*Remaining);
        const FVector Next=At+Delta.GetSafeNormal()*Move;
        const auto Stop=Nightglass::Projectile::Query(F,At,Next,14.,false);
        const bool Blocked=Stop.Kind!=Nightglass::Projectile::EKind::Air;
        const double Step=Blocked?FMath::Max(0.,Stop.Travel-2.):Move;
        const FVector End=At+Delta.GetSafeNormal()*Step;
        if(Step>.001)Slice(F,End);
        At=End;
        if(!Back)Travel+=float(Step);
        Remaining=FMath::Max(0.f,Remaining-float(Step/Speed));
        if(!Blocked&&Distance>Move+.001)break;
        if(Spin.Reached(Kit)){Deployed=false;break;}
    }
}

// Sort by the first swept contact rather than the enemy array index. Each
// leg admits each living actor once, even with a piercing or wide blade.
void FFurnacePowers::Slice(AField& F,FVector End)
{
    if(Cut.Num()>=Kit.Targets)return;
    const FVector Axis=(End-At).GetSafeNormal();
    const double Length=FVector::Dist(At,End);
    TArray<KilnCrew::FCandidate> List;
    for(const auto& B:F.Bots)
    {
        if(B.HP<=0||!IsValid(B.Actor)||Cut.Contains(B.Actor))continue;
        const FVector Target=Wildhunt::Body(B),D=Target-At;
        const double Along=Axis|D;
        const double SideSq=(D-Axis*Along).SizeSquared();
        const double ReachSq=FMath::Square(double(Kit.Radius));
        if(SideSq>ReachSq)continue;
        const double Band=FMath::Sqrt(ReachSq-SideSq);
        if(Along+Band<0||Along-Band>Length)continue;
        const double Entry=FMath::Max(0.,Along-Band);
        if(!Nightglass::Projectile::Reach(F,At+Axis*Entry,Target))continue;
        List.Add(KilnCrew::FCandidate{B.Actor,Entry});
    }
    List.StableSort([](const auto& A,const auto& B){return A.Score<B.Score;});
    const bool Back=Spin.Pass==FurnaceLogic::EPass::Back;
    for(const auto& Candidate:List)
    {
        if(Cut.Num()>=Kit.Targets)break;
        const int Index=Nightglass::Projectile::Find(F,Candidate.Key.Get());
        if(Index==INDEX_NONE)continue;
        const FVector Spot=Wildhunt::Body(F.Bots[Index]);
        if(!Nightglass::Projectile::Reach(F,At+Axis*Candidate.Score,Spot))continue;
        Cut.Add(Candidate.Key);++Hits;if(Back)++Returns;
        if(SoundWait<=0){FluxWorldSound(F.GetWorld(),408,Spot,.57f,3600.f);SoundWait=.085f;}
        F.TraceLight(At+Axis*Candidate.Score,Spot,0,3,.10f);
        F.Damage(Index,Kit.DiscDamage(Level,Back?Spin.Charge:0),false,Source);
    }
}

void FFurnacePowers::Cart(AField& F,float Dt)
{
    if(Time>=Kit.Duration){Deployed=false;return;}
    const FVector Here=F.GetActorLocation();
    const FVector To=Here-At;
    if(To.Size2D()>300.)
    {
        const FVector Route=F.Nav.Direction(At).GetSafeNormal2D();
        const FVector Head=Route.IsNearlyZero()?To.GetSafeNormal2D():Route;
        const FVector Step=F.Nav.OnFloor(At+Head*FMath::Min(24.,220.*Dt));
        if(FMath::Abs(Step.Z-At.Z)<=12.&&KilnCrew::BaseSite(F,At+FVector(0,0,66),Step))
        {
            Body=FMath::RInterpTo(Body,Head.Rotation(),Dt,6.f);
            At=Step;
        }
    }
    // Take independent motion samples at 10 Hz. Pos/Prev is also used by
    // enemy presentation and can span a teleport or a partial frame.
    const FVector Pivot=At+FVector(0,0,78);
    if(Time>=Sample)
    {
        const float Span=Time-Sample+FurnaceLogic::SampleTime;
        Sample=Time+FurnaceLogic::SampleTime;
        TArray<FTrack> Next;
        Next.Reserve(F.Bots.Num());
        for(const auto& B:F.Bots)
        {
            if(!IsValid(B.Actor)||B.HP<=0)continue;
            FTrack Item;
            Item.Last=B.Pos;Item.Key=B.Actor;
            if(const auto* Old=Tracks.FindByPredicate([&](const FTrack& T){return T.Key==Item.Key;}))
            {
                const FVector Delta=Item.Last-Old->Last;
                if(Delta.Size()<=Span*1450.)Item.Speed=Delta/Span;
            }
            Next.Add(Item);
        }
        Tracks=MoveTemp(Next);
        if(Rack.Fired<Kit.Shots&&Light<=0)
        {
            const auto Targets=KilnCrew::Visible(F,Pivot,F.GetControlRotation().Vector(),Kit.Range,false);
            const int Index=Targets.Num()?Nightglass::Projectile::Find(F,Targets[Search%Targets.Num()].Key.Get()):INDEX_NONE;
            if(Index!=INDEX_NONE)
            {
                const FVector D=Wildhunt::Body(F.Bots[Index])-Pivot;
                const double Rise=FMath::Clamp(D.Size2D()*.23,90.,505.);
                Sight=FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(D.Z+4.*Rise,D.Size2D())),0.,68.),D.Rotation().Yaw,0.);
            }
            else Sight=FRotator(28,Body.Yaw,0);
        }
    }
    Aim=FMath::RInterpTo(Aim,Sight,Dt,8.f);
    if(!Rack.CanFire(Kit,Time))return;
    const auto Options=KilnCrew::Visible(F,Pivot,F.GetControlRotation().Vector(),Kit.Range,false);
    // Bound arc searches in a crowd. If every candidate has a blocked
    // muzzle this tick, continue where the scan left off next time.
    for(int I=0;I<FMath::Min(4,Options.Num());++I)
    {
        const auto& Option=Options[(Search+I)%Options.Num()];
        const int Index=Nightglass::Projectile::Find(F,Option.Key.Get());
        if(Index==INDEX_NONE)continue;
        const auto& B=F.Bots[Index];
        const FVector Center=Wildhunt::Body(B);
        FVector Lead=FVector::ZeroVector;
        if(const auto* Track=Tracks.FindByPredicate([&](const FTrack& T){return T.Key==Option.Key;}))
            Lead=(Track->Speed*FurnaceLogic::Fuse).GetClampedToMaxSize(245.);
        for(int Attempt=0;Attempt<(Lead.IsNearlyZero()?1:2);++Attempt)
        {
            // Lead the present lane. A turn or dodge can evade the blast.
            const FVector Target=Center+(Attempt?FVector::ZeroVector:Lead);
            const FVector D=Target-Pivot;
            if(D.Size()>Kit.Range)continue;
            const double Arc=FMath::Clamp(D.Size2D()*.23,90.,505.);
            const FRotator Fire(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(D.Z+4.*Arc,D.Size2D())),0.,68.),D.Rotation().Yaw,0.);
            const FVector Muzzle=Pivot+FRotator(0,Fire.Yaw,0).Vector()*2.+Fire.Vector()*71.;
            if(!Nightglass::Projectile::Reach(F,Pivot,Muzzle))continue;
            FSalvo Shell;
            if(!KilnCrew::Lob(F,Shell,Muzzle,Target,Source,false))continue;
            Search=0;Sight=Aim=Fire;
            Light=.22f;
            Salvos.Add(Shell);
            Rack.Commit(Kit,Time,true);
            return;
        }
    }
    if(Options.Num())Search=(Search+4)%Options.Num();
    Rack.Commit(Kit,Time,false);
}

void FFurnacePowers::Fly(AField& F,float Dt)
{
    // A temporary wall can rise during flight. Walk the actual remaining
    // portion of the arc, with at least two segments even at low FPS.
    for(int I=Salvos.Num()-1;I>=0;--I)
    {
        auto& Shell=Salvos[I];
        const double Prior=Shell.Age/FurnaceLogic::Fuse;
        Shell.Age=FMath::Min(FurnaceLogic::Fuse,Shell.Age+Dt);
        const double Fraction=Shell.Age/FurnaceLogic::Fuse;
        const double Middle=.5*(Prior+Fraction);
        const FVector Tail=Shell.At(Prior),Mid=Shell.At(Middle),Nose=Shell.At(Fraction);
        if(Nightglass::Projectile::Query(F,Tail,Mid,5.,false).Kind!=Nightglass::Projectile::EKind::Air||
           Nightglass::Projectile::Query(F,Mid,Nose,5.,false).Kind!=Nightglass::Projectile::EKind::Air)
        {
            Salvos.RemoveAt(I);continue;
        }
        Shell.Draw-=Dt;
        ShowShell(F,Shell,Tail,Nose,float(Fraction));
        if(Shell.Age>=FurnaceLogic::Fuse)
        {
            const FSalvo Resolved=Shell;
            Salvos.RemoveAt(I);
            Detonate(F,Resolved);
        }
    }
}

void FFurnacePowers::Detonate(AField& F,const FSalvo& Shell)
{
    ShowImpact(F,Shell.To);
    if(!Shell.Manual&&F.Paths.Window.Hero==Crew::Cairn){
        F.Paths.Site=Shell.To;
        F.Paths.HadShell=true;
    }
    FluxWorldSound(F.GetWorld(),411,Shell.To,.68f,4500.f);
    const float Power=Shell.Manual?FurnaceLogic::FollowDamage(Level):Kit.MortarDamage(Level);
    const auto Victims=KilnCrew::Visible(F,Shell.To,FVector::ZeroVector,Kit.Radius,false);
    int Count=0;
    for(const auto& Candidate:Victims)
    {
        if(Count>=Kit.Targets)break;
        const int Index=Nightglass::Projectile::Find(F,Candidate.Key.Get());
        if(Index==INDEX_NONE)continue;
        auto& B=F.Bots[Index];
        const FVector Target=Wildhunt::Body(B);
        if(FVector::DistSquared(Shell.To,Target)>FMath::Square(double(Kit.Radius))||
           !Nightglass::Projectile::Reach(F,Shell.To,Target))continue;
        if(Kit.Stun>0&&!B.Boss())
        {
            B.Wind=B.Dash=0;
            B.Stun=FMath::Max(B.Stun,Kit.Stun);
        }
        if(Kit.Capacity>0)
        {
            FMark* Item=Marks.FindByPredicate([&](const FMark& M){return M.Key==Candidate.Key;});
            if(!Item){Item=&Marks.AddDefaulted_GetRef();Item->Key=Candidate.Key;}
            Item->Armor.Set(Kit,Time);
        }
        ++Count;++Hits;if(Shell.Manual)++FollowHits;
        F.Damage(Index,Power,false,Shell.Source);
    }
    if(Count&&!Shell.Manual){++Landings;F.Paths.Signal(F,SlipPaths::EGoal::Shell);}
}

bool FFurnacePowers::CanFollow(AField& F,int Hero)
{
    Sweep.Reset();
    if(!F.P||F.P->Hero!=Hero||Hero!=Kit.Hero||F.Clear||F.Dead)return false;
    const bool Blade=Hero==Crew::Juno;
    const FVector Eye=F.Eye->GetComponentLocation(),Look=F.GetControlRotation().Vector();
    const auto Targets=KilnCrew::Visible(F,Eye,Look,Blade?FurnaceLogic::CrossReach:FurnaceLogic::SkyReach,true);
    for(const auto& Target:Targets)
    {
        const int Index=Nightglass::Projectile::Find(F,Target.Key.Get());
        if(Index==INDEX_NONE)continue;
        PlanCenter=Wildhunt::Body(F.Bots[Index]);
        if(Blade)
        {
            PlanSide=FRotator(0,F.GetControlRotation().Yaw,0).Vector().RotateAngleAxis(90.,FVector::UpVector);
            const FVector Normal=FVector::CrossProduct(PlanSide,FVector::UpVector);
            const auto Others=KilnCrew::Visible(F,PlanCenter,FVector::ZeroVector,560.,false);
            for(const auto& Other:Others)
            {
                const int I=Nightglass::Projectile::Find(F,Other.Key.Get());
                if(I==INDEX_NONE)continue;
                const FVector Here=Wildhunt::Body(F.Bots[I]),Relative=Here-PlanCenter;
                if(!FurnaceLogic::InBand(Relative|PlanSide,Relative|Normal,Relative.Z)||
                   !Nightglass::Projectile::Reach(F,Eye,Here))continue;
                Sweep.Add(Other.Key);
                if(Sweep.Num()==4)break;
            }
            return Sweep.Num()>0;
        }
        if(KilnCrew::Lob(F,ManualShell,Eye,PlanCenter,F.P->Equipped,true))return true;
    }
    return false;
}

void FFurnacePowers::Follow(AField& F,int Hero)
{
    if(Hero==Crew::Cairn)
    {
        Salvos.Add(ManualShell);
        FluxSound(F.GetWorld(),410);
        return;
    }
    const int OriginGun=F.P->Equipped;
    FluxSound(F.GetWorld(),407);
    for(int Sign:{-1,1})
    {
        const FVector End=PlanCenter+PlanSide*(Sign*FurnaceLogic::CrossWidth);
        const auto Wall=Nightglass::Projectile::Query(F,PlanCenter,End,0.,false);
        F.TraceLight(PlanCenter,PlanCenter+PlanSide*(Sign*Wall.Travel),0,7,.18f);
    }
    for(const auto& Target:Sweep)
    {
        const int Index=Nightglass::Projectile::Find(F,Target.Get());
        if(Index==INDEX_NONE)continue;
        const FVector Spot=Wildhunt::Body(F.Bots[Index]);
        if(!Nightglass::Projectile::Reach(F,PlanCenter,Spot)||!Nightglass::Projectile::Reach(F,F.Eye->GetComponentLocation(),Spot))continue;
        ++FollowHits;
        F.Damage(Index,FurnaceLogic::FollowDamage(Level),false,OriginGun);
    }
    Sweep.Reset();
}
