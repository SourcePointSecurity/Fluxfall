#include "Outlands.h"
#include "OutlandsPrivate.h"
#include "Arena.h"
#include "ShoulderKit.h"
#include "Field.h"
#include "AudioFX.h"
#include "FarSound.h"
#include "Wildhunt.h"
#include "Camera/CameraTypes.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace Outland
{
bool ShoulderGame(const AField& F)
{
    return F.P&&!F.Practice&&!F.Proof.Active&&
        (F.P->JourneyId==FluxJourney::Outlands||F.P->JourneyId==FluxJourney::Lifeline);
}
bool PadInterrupted(const AField& F)
{
    // The trigger watcher can see the old device disappear one tick
    // before the stick monitor. That release cannot be a shoulder tap.
    return F.PadLink.Protection.Visible()||F.PadLink.PreviewGuard||F.PadLink.Status.Suspect||
        F.Rejoin.LensBlocked||F.Rejoin.BlockPad||(!F.Rejoin.Foreground&&!F.Test);
}
bool InField(const AField& F)
{
    return ShoulderGame(F)&&F.Ready&&!F.Menu&&!F.Dead&&!F.Clear&&F.Wait<=0.f&&
        !F.Classes.Active&&!F.Reel.Active&&!F.GearStudio.Active&&!F.Deck.Visible;
}

FFace CheckFaceAt(AField& F,const FVector& Direction,FVector Offset)
{
    const auto* Capsule=F.GetCapsuleComponent();
    const auto Probe=FCollisionQueryParams(NAME_None,false,&F);
    const FVector Feet=F.GetActorLocation()-FVector(0,0,Capsule->GetScaledCapsuleHalfHeight());
    const FVector D=Direction.GetSafeNormal2D();
    auto* World=F.GetWorld();
    const double Reach=Capsule->GetScaledCapsuleRadius()+98.;
    FHitResult Hit;
    const FVector From=Feet+Offset+FVector(0,0,73.);
    if(!World->LineTraceSingleByChannel(Hit,From,From+D*Reach,ECC_Pawn,Probe)||
        FMath::Abs(Hit.ImpactNormal.Z)>.17)return {};
    const FVector N=Hit.ImpactNormal.GetSafeNormal2D();
    if((D|N)>-.48)return {};
    const FVector Into=Hit.ImpactPoint-N*10.;
    FHitResult Top;
    double High=220.;
    if(World->LineTraceSingleByChannel(Top,Into+FVector(0,0,151.),Into,ECC_Pawn,Probe)&&!Top.bStartPenetrating)
        High=Top.ImpactPoint.Z-Feet.Z;
    if(High<72.)return {};
    // A pole, a narrow baluster or the very end of a wall is not a stance.
    const FVector Side=FVector::CrossProduct(FVector::UpVector,N);
    for(int32 Sign:{-1,1})
    {
        const FVector Point=Hit.ImpactPoint+Side*(Sign*19.);
        if(!World->LineTraceTestByChannel(Point+N*14.,Point-N*15.,ECC_Pawn,Probe))return {};
    }
    return {Hit.ImpactPoint,N,High};
}

FFace CheckFace(AField& F,const FVector& Direction)
{
    return CheckFaceAt(F,Direction,FVector::ZeroVector);
}

// A narrow joint in an otherwise continuous rail may fail the stance-width
// test. Both sections must support a full stance on the same plane. Sample
// the strip between them too, so a doorway can never bridge the two faces.
static bool Adjoining(AField& F,const FFace& Wall)
{
    const FVector N=Wall.Normal,Side=FVector::CrossProduct(FVector::UpVector,N);
    for(int32 Sign:{-1,1})
    {
        const auto Edge=CheckFaceAt(F,-N,Side*(Sign*66.));
        if(!Edge.Good()||(N|Edge.Normal)<.989||Edge.Low()!=Wall.Low()||
           FMath::Abs((Edge.Point-Wall.Point)|N)>8.||FMath::Abs(Edge.Height-Wall.Height)>19.)return false;
    }
    const auto Probe=FCollisionQueryParams(NAME_None,false,&F);
    const FVector Here=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-73.);
    const FVector Plane=Here-N*((Here-Wall.Point)|N);
    bool Empty=false;
    for(int32 Step=-2;Step<=2;++Step)
    {
        const FVector P=Plane+Side*(Step*18.);
        const bool Solid=F.GetWorld()->LineTraceTestByChannel(P+N*14.,P-N*15.,ECC_Pawn,Probe);
        if(!Solid&&Empty)return false;
        Empty=!Solid;
    }
    return true;
}

bool CanCross(AField& F,const FFace& Face,FCrossing& Path)
{
    if(!Face.Low())return false;
    const UCapsuleComponent* Capsule=F.GetCapsuleComponent();
    const double Radius=Capsule->GetScaledCapsuleRadius();
    const double Half=Capsule->GetScaledCapsuleHalfHeight();
    const auto Probe=FCollisionQueryParams(NAME_None,false,&F);
    const auto Shape=FCollisionShape::MakeCapsule(float(Radius),float(Half-1.));
    auto* World=F.GetWorld();
    Path.Path[0]=F.GetActorLocation();
    Path.Path[1]=Path.Path[0]+FVector(0,0,Face.Height+19.);
    const auto Clear=[&](FVector A,FVector B)
    {
        return !World->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Shape,Probe);
    };
    if(!Clear(Path.Path[0],Path.Path[1]))return false;
    for(double Depth=Radius+65.;Depth<=336.;Depth+=32.)
    {
        const FVector Edge=Face.Point-Face.Normal*Depth;
        FHitResult Floor;
        if(!World->LineTraceSingleByChannel(Floor,Edge+FVector(0,0,115.),Edge-FVector(0,0,144.),ECC_Pawn,Probe)||
            Floor.ImpactNormal.Z<.75)continue;
        const FVector Land=Floor.ImpactPoint+FVector(0,0,Half+2.);
        if(FMath::Abs(Land.Z-Path.Path[0].Z)>48.)continue;
        Path.Path[2]=FVector(Land.X,Land.Y,Path.Path[1].Z);
        Path.Path[3]=Land;
        if(Clear(Path.Path[1],Path.Path[2])&&Clear(Path.Path[2],Land))
        {
            Path.Age=0.f;
            return true;
        }
    }
    return false;
}

void ReleaseCover(AField& F,FState& S)
{
    if(S.Vault.Active()||S.Roll.Active())
    {
        if(auto* Movement=F.GetCharacterMovement())
            if(Movement->MovementMode==MOVE_Flying)Movement->SetMovementMode(MOVE_Falling);
        S.Vault.Age=-1.f;
        S.Roll.Age=-1.f;
    }
    S.Roll.Settle=0.f;
    S.InCover=false;
    S.Wall=S.Candidate={};
    S.Release.Reset();
    S.BlockedVault=0.f;
    S.Recheck=S.Seam=0;
}
#include "OutlandsRoll.inl"
void TickCrossing(AField& F,FState& S,float Dt)
{
    auto& V=S.Vault;
    if(!V.Active())return;
    auto* Movement=F.GetCharacterMovement();
    V.Age=FMath::Min(.62f,V.Age+Dt);
    const int Segment=V.Age<.17f?0:V.Age<.45f?1:2;
    const float Times[]={0,.17f,.45f,.62f};
    const double Blend=FMath::SmoothStep(Times[Segment],Times[Segment+1],V.Age);
    FHitResult Hit;
    Movement->StopMovementImmediately();
    F.SetActorLocation(FMath::Lerp(V.Path[Segment],V.Path[Segment+1],Blend),true,&Hit);
    if(Hit.bBlockingHit||V.Age>=.62f)
    {
        FluxSoundAtGain(F.GetWorld(),Hit.bBlockingHit?FarSound::Collision:FarSound::Land,.55f);
        ReleaseCover(F,S);
        S.Free=.24f;
    }
}

static FVector FirePoint(AField& F,const FVector& Eye,const FVector& D,bool& Blocked)
{
    double Depth=12000.;
    FHitResult Hit;
    Blocked=false;
    if(F.GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+D*Depth,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
    {
        Depth=Hit.Distance;
        Blocked=Depth<155.;
    }
    // Nearly centered targets determine convergence before the backdrop.
    // The gun still traces from the operator's eye in the shared gun code.
    for(const FHostile& B:F.Bots)
    {
        if(B.HP<=0.f||B.Cloaked||!IsValid(B.Actor)||B.Actor->IsHidden())continue;
        const FVector Body=B.At(96)-Eye;
        if((Body|D)<-120.||(Body|D)>Depth+360.)continue;
        for(int32 J=0;J<Wildhunt::SampleCount(B);++J)
        {
            const auto Piece=Wildhunt::Sample(B,J);
            const FVector V=Piece.Center-Eye;
            const double Along=V|D;
            if(Along<=0.||Along>=Depth)continue;
            if((V-D*Along).SizeSquared()<=FMath::Square(double(Piece.Radius)))
            {
                Depth=Along;
                Blocked=false;
            }
        }
    }
    return Eye+D*FMath::Max(Depth,8.);
}

void StepRig(AField& F,FState& S,bool Third,float Dt)
{
    S.Third=Third&&InField(F)&&!F.Blades.Active();
    if(S.HiddenWeapon!=S.Third)
    {
        if(F.Weapon&&!F.Deck.Visible)F.Weapon->SetHiddenInGame(S.Third,true);
        S.HiddenWeapon=S.Third;
    }
    if(!S.Third){S.Rig.Hide();S.FocusInverse=S.Clearance=0.;S.Relief=FVector2D::ZeroVector;S.RigHidden=false;return;}
    const FVector Feet=F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const float Reload=F.Reload>0.f?1.f-F.Reload/FMath::Max(.01f,F.P->ReloadTime()):0.f;
    const float Crouch=FMath::Max(S.Duck,S.Roll.Active()?1.f:S.Vault.Active()?.76f:F.Slide>0.f?.69f:0.f);
    S.Rig.Pose(F,F.P->Hero,F.P->Gun().Model,Feet,F.GetControlRotation(),F.GetVelocity(),
        Dt,Crouch,F.Aim,Reload,F.Kick,F.Cast*2.5f,false,
        (S.InCover&&S.Peek<=0.f)||S.Vault.Active()||S.Roll.Active()||(S.ShotBlocked&&!F.Firing&&F.Aim<.1f),
        S.Roll.Active()||S.Roll.Settle>0.f?&S.Roll:nullptr);
}

namespace Foreground
{
// The arena's collision ends at the top of the post. A single draw call
// batches all the bowls above it. Keep the lens on the player's side of the
// brass cage (50 cm radius, 141 cm tall) and the bright core of its flame.
// Only test the tiny set of nearby placements, even if a wall makes the
// camera try several shoulder and relief positions this frame.
struct FBowls
{
    TArray<FVector,TInlineAllocator<4>> Local;
    explicit FBowls(UWorld* World,const FVector& Pivot,bool Enabled)
    {
        if(!Enabled)return;
        for(const auto& Transform:FluxBraziers(World))
        {
            const FVector P=Pivot-Transform.GetLocation();
            if(P.SizeSquared2D()<=560.*560.&&P.Z>=-510.&&P.Z<=720.)Local.Add(P);
        }
    }
    double Limit(const FVector& Step,double Stop)const
    {
        if(Local.IsEmpty()||Stop<=0.)return Stop;
        constexpr double Radius=69.,Bottom=-15.,Top=203.;
        const double A=Step.SizeSquared2D();
        for(const FVector& P:Local)
        {
            const double C=P.SizeSquared2D()-Radius*Radius;
            // A player who jumped onto the pedestal must be able to look
            // back out. Never trap the camera at an overlapping pivot.
            if(C<=0.&&P.Z>=Bottom&&P.Z<=Top)continue;
            double Enter=0.,Leave=Stop;
            if(A>1.e-8)
            {
                const double B=P.X*Step.X+P.Y*Step.Y;
                const double Disc=B*B-A*C;
                if(Disc<0.)continue;
                const double Span=FMath::Sqrt(Disc);
                Enter=FMath::Max(Enter,(-B-Span)/A);
                Leave=FMath::Min(Leave,(-B+Span)/A);
            }
            else if(C>0.)continue;
            if(Enter>Leave)continue;
            if(FMath::Abs(Step.Z)>1.e-6)
            {
                const double Low=(Bottom-P.Z)/Step.Z,High=(Top-P.Z)/Step.Z;
                Enter=FMath::Max(Enter,FMath::Min(Low,High));
                Leave=FMath::Min(Leave,FMath::Max(Low,High));
            }
            else if(P.Z<Bottom||P.Z>Top)continue;
            if(Enter<=Leave)Stop=FMath::Max(0.,Enter-.016);
        }
        return Stop;
    }
};

// The dock deck stays visible and usable. Only the overhead post, flag,
// lamp and trim are a cutaway. Use their current bounds so an aerial
// retracting for a freight delivery cannot leave an invisible obstruction.
static void ScreenMast(const AField& F,FState& S,const FMinimalViewInfo& View)
{
    if(!S.Active)return;
    auto* Post=S.Mast.Get();
    if(!Post)return;
    auto& Dock=S.Marker[Depot];
    const FVector Body=F.GetActorLocation()+FVector(0,0,29);
    const FVector Lens=View.Location;
    const bool Near=FVector::DistSquared2D(Body,Dock.Pos)<840.*840.;
    if(!Near&&!Dock.CutAway)return;
    bool Screen=false;
    if(Near)
    {
        const bool Sight=S.Swarm.Active()||S.BossUp||S.Rival.Running||F.Firing||F.Aim>.06f||F.Cast>.1f;
        const FVector ToBody=Body-Lens;
        const FVector ToSight=(S.AimAt-Lens).GetClampedToMaxSize(ToBody.Size()+365.);
        const double Margin=Dock.CutAway?35.:17.;
        auto Intercepts=[&](const USceneComponent* Part)
        {
            if(!Part)return false;
            const FBox Box=Part->Bounds.GetBox().ExpandBy(Margin);
            return Box.IsInsideOrOn(Lens)||FMath::LineBoxIntersection(Box,Lens,Body,ToBody)||
                (Sight&&FMath::LineBoxIntersection(Box,Lens,Lens+ToSight,ToSight));
        };
        Screen=Intercepts(Post);
        if(!Screen)for(const USceneComponent* Part:Post->GetAttachChildren())
            if(Intercepts(Part)){Screen=true;break;}
    }
    if(Screen==Dock.CutAway)return;
    Dock.CutAway=Screen;
    Post->SetHiddenInGame(Screen,true);
}
}

void UpdateShoulder(AField& F,FState& S,FMinimalViewInfo& View)
{
    const FVector Eye=View.Location;
    const FVector D=F.GetControlRotation().Vector();
    S.AimAt=FirePoint(F,Eye,D,S.ShotBlocked);
    if(!S.Third)return;
    const double ADS=FMath::SmoothStep(0.,1.,double(F.Aim));
    const FVector Right=FRotator(0,F.GetControlRotation().Yaw,0).RotateVector(FVector::RightVector);
    const FVector Pivot=Eye+FVector(0,0,4.-23.*S.Duck);
    const double Dt=S.CameraDt;
    S.CameraDt=0.f; // Preview and game cameras may ask for the same tick.
    const double Depth=FVector::Dist(Eye,S.AimAt);
    S.FocusInverse=Feel::Guide(S.Active?S.FocusInverse:0.,Depth,Dt);
    const FVector Converge=Eye+D/S.FocusInverse;
    static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("ClassicSightline"));
    const double Hand=S.Shoulder;
    const double FacingSide=Hand<0.?-1.:1.;
    const double Radius=Original?76.-20.*ADS:79.-17.*ADS;
    const FVector Stem=-D*(299.-129.*ADS)+FVector(0,0,28.-(Original?14.:7.)*ADS);
    if(!Original)
    {
        const double Space=S.Rig.Clearance(Pivot+Stem+Right*(FacingSide*Radius),Converge,Right*FacingSide);
        S.Clearance=Feel::Smooth(S.Clearance,Space,12.,Dt);
    }
    // A short arch over the crown keeps the target visible as the view
    // swaps sides. Resolve the same sphere sweep for every point on the arc.
    const double Lift=Original?0.:(1.-Hand*Hand)*(33.+15.*ADS);
    const FVector Offset=Right*((Radius+S.Clearance)*Hand)+Stem+FVector(0,0,Lift);
    const FCollisionQueryParams Probe(NAME_None,false,&F);
    const auto Shell=FCollisionShape::MakeSphere(13.f);
    const Foreground::FBowls Bowls(F.GetWorld(),Pivot,S.Active);
    auto Reach=[&](FVector End)
    {
        FHitResult Hit;
        double Stop=1.;
        if(F.GetWorld()->SweepSingleByChannel(Hit,Pivot,End,FQuat::Identity,ECC_Visibility,Shell,Probe))
            Stop=Hit.bStartPenetrating?0.:FMath::Max(0.,double(Hit.Time)-.016);
        return Bowls.Limit(End-Pivot,Stop);
    };
    // Collapse on the blocking frame, including hard turns. Smooth only
    // outward travel. No interpolated world-space pose can trail through walls.
    S.Arm=Feel::Reach(S.Arm,Reach(Pivot+Offset),Dt);
    const FVector Base=Pivot+Offset*S.Arm;
    FVector2D Desired=FVector2D::ZeroVector;
    const double SideRoom=FVector::Dist2D(Base,Pivot);
    if(SideRoom<122.&&FMath::Abs(Base.Z-Pivot.Z)<152.)
    {
        const double Sign=S.Shoulder<0.?-1.:1.;
        const double Short=1.-SideRoom/122.;
        double Best=FVector::Dist(Base,Pivot);
        for(double Side:{Sign,-Sign,0.})
        {
            // All candidates share one origin. A cramped shoulder must not
            // push the opposite shoulder out again on the following frame.
            const FVector2D Shift(Side*Short*117.,Short*(Side==0.?166.:91.));
            const FVector Goal=Base+Right*Shift.X+FVector(0,0,Shift.Y);
            const double Fraction=Reach(Goal);
            const FVector Candidate=FMath::Lerp(Pivot,Goal,Fraction);
            const double Score=FVector::Dist(Candidate,Pivot)-(Side==Sign?0.:Side==0.?58.:13.);
            if(Score>Best){Best=Score;Desired=Shift*Fraction;}
            if(Side==Sign&&FVector::Dist2D(Candidate,Pivot)>88.)break;
        }
    }
    const FVector2D Wanted=FMath::Lerp(S.Relief,Desired,Feel::Smooth(0.,1.,17.,Dt));
    const FVector2D Change=Wanted-S.Relief;
    const double Speed=Change.Size();
    S.Relief+=Change*(Speed>Dt*720.&&Speed>.0001?Dt*720./Speed:1.);
    FVector Camera=Base;
    if(!S.Relief.IsNearlyZero(.28))
    {
        const FVector Slide=Base+Right*S.Relief.X+FVector(0,0,S.Relief.Y);
        Camera=FMath::Lerp(Pivot,Slide,Reach(Slide));
    }
    // Outlands draws the exact projected impact, independently of this
    // orientation. Lifeline has a fixed center sight, so converge immediately.
    View.Location=Camera;
    View.Rotation=(Converge-Camera).Rotation();
    View.FOV=float(84.-ADS*FMath::Clamp(36.-.28*double(F.Optic.View),17.,33.));
    if(auto* Model=S.Rig.Actor())
    {
        const double Near=FVector::Dist2D(Camera,F.GetActorLocation());
        S.RigHidden=Feel::HideRig(S.RigHidden,Near,FMath::Abs(Camera.Z-F.GetActorLocation().Z));
        Model->SetActorHiddenInGame(S.RigHidden);
    }
}
}


// Only the visible effects use the shoulder kit. Hit tests, spread and shot
// authority stay on the player's established control ray. If the camera has
// folded against a wall or the previous pose belongs to a different gun,
// the regular receiver is a safer point of reference.
const UProceduralMeshComponent* FOutlands::WorldWeapon(const AField& F)const
{
    if(!State||!State->Third||State->RigHidden||!F.P||!Outland::InField(F)||!Outland::FShoulderKit::Enabled())return nullptr;
    auto* Actor=State->Rig.Actor();
    if(!Actor||Actor->IsHidden()||Actor->IsActorBeingDestroyed())return nullptr;
    return State->Rig.Weapon(F.P->Equipped);
}
FTransform FOutlands::CaseSocket(const AField& F,const FTransform& First)const
{
    const auto* Weapon=WorldWeapon(F);
    return Weapon?Weapon->GetComponentTransform():First;
}
FVector FOutlands::FlashSocket(const AField& F,FVector First,double Pair)const
{
    const auto* Weapon=WorldWeapon(F);
    if(!Weapon||!F.Eye)return First;
    const FVector Eye=F.Eye->GetComponentLocation();
    const FVector Tip=State->Rig.Muzzle()+Weapon->GetRightVector()*Pair;
    const FVector To=Tip-Eye;
    if(Tip.ContainsNaN()||To.SizeSquared()>285.*285.||To.IsNearlyZero())return First;
    FHitResult Wall;
    if(F.GetWorld()->LineTraceSingleByChannel(Wall,Eye,Tip,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))
        return Eye+To.GetSafeNormal()*FMath::Max(0.,double(Wall.Distance)-7.);
    return Tip;
}

void FOutlands::Frame(AField& F,APlayerController& PC,float Dt)
{
    if(!Outland::ShoulderGame(F))return;
    if(!State)State=MakeShared<Outland::FState>();
    auto& S=*State;
    Dt=FMath::Clamp(Dt,0.f,.05f);
    const bool Interrupted=Outland::PadInterrupted(F);
    const bool Neutral=F.PadFeel.MoveRaw.Radius()<.16&&F.PadFeel.LookRaw.Radius()<.16&&
        !PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)&&!PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
    S.Release.Observe(Interrupted,Neutral);
    if(Interrupted||!Outland::InField(F))S.Tempt=0.f;
    S.CameraDt=F.PadLink.Protection.Visible()?0.f:Dt;
    if(Outland::InField(F)&&!F.PadLink.Protection.Visible())
    {
        S.BlockedVault=FMath::Max(0.f,S.BlockedVault-Dt);
        S.Shoulder=Outland::Feel::Shoulder(S.Shoulder,LeftShoulder,Dt);
        S.Free=FMath::Max(0.f,S.Free-Dt);
        S.Roll.Settle=FMath::Max(0.f,S.Roll.Settle-Dt);
        S.Guard=FMath::Max(0.f,S.Guard-Dt);
        S.Peek=FMath::Max(0.f,S.Peek-Dt);
        if(F.Firing||F.Cast>.1f||F.Aim>.06f)S.Peek=.24f;
        S.Duck=Outland::Feel::Duck(S.Duck,S.Roll.Active()||(S.InCover&&S.Peek<=0.f),Dt);
    }
    Outland::StepRig(F,S,!FirstPerson,Dt);
}

int32 FOutlands::PetLane()const
{
    return State&&State->Third?(State->Shoulder<0.?-1:1):0;
}

void FOutlands::Camera(AField& F,FMinimalViewInfo& View)
{
    if(State&&Outland::InField(F))
    {
        Outland::UpdateShoulder(F,*State,View);
        Outland::ScreenLights(F,*State,View);
        Outland::Foreground::ScreenMast(F,*State,View);
    }
}

FVector FOutlands::Dodge(const AField& F,FVector Heading)const
{
    // Explicit player steering has already won. Only the neutral dodge
    // changes in cover, where a forward launch would waste it on a wall.
    FVector Normal=Heading.ContainsNaN()?FVector::ZeroVector:Heading.GetSafeNormal2D();
    if(Normal.IsNearlyZero())Normal=FVector::ForwardVector;
    if(!State||!State->Active||!State->InCover||!Outland::Journey(F)||State->Release.Fenced||
        !State->Wall.Good()||State->Wall.Normal.ContainsNaN())return Normal;
    const auto Out=State->Wall.Normal.GetSafeNormal2D();
    if(Out.IsNearlyZero()||!F.GetWorld()||!F.GetCapsuleComponent())return Normal;
    const auto* Capsule=F.GetCapsuleComponent();
    const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight()-2.f);
    const FCollisionQueryParams Query(NAME_None,false,&F);
    const auto Start=F.GetActorLocation();
    const double Turn=State->Shoulder<0.?-1.:1.;
    FVector Best=Out;
    double Clearance=-1.;
    // Prefer backing out. If boxed against another wall, slide through
    // the clearer side. The actual capsule still handles all movement.
    for(double Angle:{0.,37.,-37.,66.,-66.,90.,-90.})
    {
        const auto Direction=Out.RotateAngleAxis(Angle*Turn,FVector::UpVector);
        FHitResult Hit;
        const bool Blocked=F.GetWorld()->SweepSingleByChannel(Hit,Start,Start+Direction*485.,FQuat::Identity,
            ECC_Pawn,Shape,Query);
        double Span=Blocked?double(Hit.Distance):485.;
        // Avoid steering off a ledge even where the horizontal sweep is clear.
        const auto Feet=F.Nav.OnFloor(Start);
        for(double D:{115.,250.,400.})
        {
            if(D>=Span)break;
            const auto End=F.Nav.OnFloor(Feet+Direction*D);
            if(!F.Nav.Connected(End)||FMath::Abs(End.Z-Feet.Z)>80.){Span=D*.5;break;}
        }
        if(Span>Clearance){Best=Direction;Clearance=Span;}
        if(Clearance>=480.)break;
    }
    return Best.GetSafeNormal2D();
}

bool FOutlands::Rolling()const
{
    return State&&State->Active&&State->Roll.Active();
}

bool FOutlands::TryRoll(AField& F,FVector Intent)
{
    if(!State||!State->Active||!State->InCover||!State->Wall.Good()||!Outland::InField(F)||
       State->Seam>0.f||State->Peek>0.f||State->Vault.Active()||State->Roll.Active()||
       F.Slide>0.f||F.Blades.Active()||F.Slip.IsTethered()||F.Slip.Riding()||
       F.Firing||F.Aim>.08f||!F.GetCharacterMovement()->IsMovingOnGround()||
       Intent.ContainsNaN()||Intent.SizeSquared2D()<.43*.43)return false;
    auto& S=*State;
    if(S.Release.Fenced||Outland::PadInterrupted(F))
    {
        const auto* PC=Cast<APlayerController>(F.GetController());
        if(!PC||(!PC->IsInputKeyDown(EKeys::LeftControl)&&!PC->IsInputKeyDown(EKeys::RightControl)))return false;
    }
    const auto Face=Outland::CheckFace(F,-S.Wall.Normal);
    if(!Face.Good()||(Face.Normal|S.Wall.Normal)<.94||
       !Outland::RollPath::Find(F,Face,Intent.GetSafeNormal2D(),S.Roll))return false;
    S.Wall=S.Candidate={};
    S.InCover=false;
    S.Release.Reset();
    S.BlockedVault=0.f;
    F.ConsumeMovementInputVector();
    F.GetCharacterMovement()->StopMovementImmediately();
    F.GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    return true;
}

bool FOutlands::Traverse(AField& F,APlayerController& PC,bool Jump)
{
    if(!State||!Outland::InField(F)||!State->Active)return false;
    auto& S=*State;
    const bool Toggle=PC.WasInputKeyJustPressed(EKeys::C);
    const bool Keyboard=Toggle||PC.WasInputKeyJustPressed(EKeys::Enter)||PC.WasInputKeyJustPressed(EKeys::SpaceBar);
    const bool Fenced=Outland::PadInterrupted(F)||S.Release.Fenced;
    if(Jump&&Fenced&&!Keyboard)return true;
    if(S.Vault.Active()||S.Roll.Active())return true;
    if(!(Jump||Toggle)||S.Free>0.f||F.Slide>0.f||F.Blades.Active()||
        F.Slip.IsTethered()||F.Slip.Riding()||!F.GetCharacterMovement()->IsMovingOnGround())return false;
    if(S.InCover)
    {
        const bool Forward=PC.IsInputKeyDown(EKeys::W)||(!Fenced&&!F.PadFeel.BlockMove&&F.PadFeel.Move.Y>.33);
        if(Jump&&Forward)
        {
            if(S.Seam>0.f||!Outland::CanCross(F,S.Wall,S.Vault))
            {
                S.BlockedVault=1.05f;
                FluxSoundAtGain(F.GetWorld(),FarSound::Collision,.31f);
                return true;
            }
            S.Release.Reset();
            S.InCover=false;
            F.GetCharacterMovement()->StopMovementImmediately();
            F.GetCharacterMovement()->SetMovementMode(MOVE_Flying);
            FluxSoundAtGain(F.GetWorld(),FarSound::Vault,.42f);
            return true;
        }
        Outland::ReleaseCover(F,S);
        FluxSoundAtGain(F.GetWorld(),FarSound::LeaveCover,.36f);
        S.Free=.18f;
        return true;
    }
    S.Candidate=Outland::CheckFace(F,F.GetControlRotation().Vector());
    if(!S.Candidate.Good())return false;
    S.Wall=S.Candidate;
    S.InCover=true;
    S.Release.Reset();
    S.BlockedVault=0.f;
    S.Recheck=S.Seam=0.f;
    auto* Movement=F.GetCharacterMovement();
    // Discard momentum into the wall. A running sidestep can flow directly
    // into a slide in either direction without a full-body stop.
    const FVector Along=FVector::VectorPlaneProject(Movement->Velocity,S.Wall.Normal);
    Movement->Velocity=Along.GetClampedToMaxSize(280.);
    FluxSoundAtGain(F.GetWorld(),FarSound::AttachCover,.42f);
    return true;
}

bool FOutlands::Move(AField& F,APlayerController& PC,const FVector& Wish,float Dt)
{
    if(!State||!State->Active||!Outland::InField(F))return false;
    auto& S=*State;
    if(S.Roll.Active())
    {
        Outland::RollPath::Tick(F,S,Dt);
        return true;
    }
    if(S.Vault.Active())
    {
        Outland::TickCrossing(F,S,Dt);
        return true;
    }
    const bool Keyboard=PC.IsInputKeyDown(EKeys::W)||PC.IsInputKeyDown(EKeys::S)||
        PC.IsInputKeyDown(EKeys::A)||PC.IsInputKeyDown(EKeys::D);
    if(Outland::PadInterrupted(F))S.Release.Observe(true,false);
    if(S.InCover&&S.Release.Fenced&&!Keyboard)return true;
    if(F.Slide>0.f||F.Slip.IsTethered()||F.Slip.Riding()||F.Blades.Active()||
        !F.GetCharacterMovement()->IsMovingOnGround())
    {
        Outland::ReleaseCover(F,S);
        return false;
    }
    if(S.Seam>0.f)
    {
        S.Seam+=Dt;
        if(S.Seam>.32f){Outland::ReleaseCover(F,S);return false;}
    }
    S.Recheck-=Dt;
    if(S.Recheck<=0.f)
    {
        S.Recheck=S.InCover?.045f:.085f;
        S.Candidate=Outland::CheckFace(F,S.InCover?-S.Wall.Normal:F.GetControlRotation().Vector());
        if(S.InCover)
        {
            if(!S.Candidate.Good()&&
               FMath::Abs(Wish|FVector::CrossProduct(FVector::UpVector,S.Wall.Normal))>.16&&
               Outland::Adjoining(F,S.Wall))
            {
                if(S.Seam<=0.f)S.Seam=.0001f;
            }
            else if(!S.Candidate.Good()||(S.Candidate.Normal|S.Wall.Normal)<.82)
            {
                Outland::ReleaseCover(F,S);
                return false;
            }
            else
            {
                S.Wall=S.Candidate;
                S.Seam=0.f;
            }
        }
    }
    if(!S.InCover)return false;
    const FVector Normal=S.Wall.Normal;
    const FVector Tangent=FVector::CrossProduct(FVector::UpVector,Normal);
    if(S.Roll.Settle<=0.f&&S.Release.Leave(Wish|Normal,F.GetControlRotation().Vector()|Normal,Dt,Keyboard))
    {
        Outland::ReleaseCover(F,S);
        return false;
    }
    if(F.Aim>.08f||PC.IsInputKeyDown(EKeys::LeftMouseButton)||
        (!F.PadFeel.BlockRight&&!S.Release.Fenced&&PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.18f))
        S.Peek=.26f;
    const double Gap=(F.GetActorLocation()-S.Wall.Point)|Normal;
    const double Delta=F.GetCapsuleComponent()->GetScaledCapsuleRadius()+9.-Gap;
    F.GetCharacterMovement()->MaxWalkSpeed=FMath::Min(F.GetCharacterMovement()->MaxWalkSpeed,325.f);
    F.AddMovementInput(Tangent,float(Wish|Tangent));
    if(FMath::Abs(Delta)>3.)F.AddMovementInput(Normal,float(FMath::Clamp(Delta*.06,-1.,1.)));
    return true;
}

FVector FOutlands::RangedTarget(const AField& F,const FHostile& Shooter,FVector Center)const
{
    // Ordinary shooters acquire only a physically exposed chest. A low
    // rail blocks a sightline to the waist even while the operator peeks.
    // In that case, move both the visibility and shot ray to the same
    // clear upper point. Normal collision and projectile sweeps still apply.
    if(!State||!State->Active||!Outland::Journey(F)||(Shooter.Type!=1&&Shooter.Type!=3)||
        F.Slide>0.f||State->Vault.Active()||State->Roll.Active()||State->Seam>0.f)return Center;
    const auto& S=*State;
    if(S.InCover)
    {
        if(!S.Wall.Low()||S.Peek<=0.f)return Center;
    }
    else if(!S.Candidate.Low()&&(!S.RailPatrol.IsValid()||S.RailPatrol.Get()!=Shooter.Actor||
        FVector::DistSquared2D(Center,S.RailSeat)>470.*470.))return Center;
    const FVector Front=S.InCover?-S.Wall.Normal:S.Candidate.Low()?-S.Candidate.Normal:S.RailFacing;
    if(((Shooter.Pos-Center).GetSafeNormal2D()|Front)<.45)return Center;
    const double Chest=136.-41.*FMath::Clamp(double(S.Duck),0.,1.);
    const double Height=F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    return Center+FVector(0,0,FMath::Max(0.,Chest-Height));
}

bool FOutlands::Protected(AField& F,const ImpactCue::FAttack& From)
{
    if(!State||!State->Active||!State->InCover||State->Seam>0.f||!Outland::InField(F))return false;
    auto& S=*State;
    const bool Shot=From.Kind==ImpactCue::EKind::Bolt||From.Kind==ImpactCue::EKind::Beam;
    const FVector Toward=From.Toward.GetSafeNormal2D();
    if(!Outland::FrontCover(-(Toward|S.Wall.Normal),S.Peek<=0.f&&S.Duck>.7f&&
            F.Aim<.1f&&!F.Firing&&F.Cast<=0.f,Shot))return false;
    const FVector Low=F.GetActorLocation()+FVector(0,0,65.-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    if(!F.GetWorld()->LineTraceTestByChannel(Low,Low+Toward*173.,ECC_Pawn,FCollisionQueryParams(NAME_None,false,&F)))return false;
    if(S.Guard<=0.f)FluxSoundAtGain(F.GetWorld(),FarSound::Deflect,.34f);
    // Damage resolution can own a reference into F.Bots. Queue the answer
    // here, and let the director apply it after all shots have resolved.
    S.Rival.Block();
    S.Call.Block();
    auto& Cargo=S.Dispatch;
    if(Cargo.Phase==Outland::EDispatch::Relay&&Cargo.Started&&Cargo.SinceBlock<=0.f&&Cargo.Blocks<2&&
        FVector::DistSquared2D(F.GetActorLocation(),S.Marker[Outland::Depot].Pos)<800.*800.)
    {
        ++Cargo.Blocks;
        Cargo.SinceBlock=1.f;
        Cargo.Hold+=1.5f;
    }
    S.Guard=.5f;
    return true;
}
