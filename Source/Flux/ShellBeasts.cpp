#include "ShellBeasts.h"
#include "Field.h"
#include "AudioFX.h"
#include "RailArt.h"
#include "StormWarden.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace ShellBeasts
{
namespace Detail
{
bool Lane(const AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
FVector Center(const FHostile& B,int Slot)
{
    auto* P=B.Shell->Part[Slot].Get();
    return P?P->GetComponentLocation():B.At(100);
}
int Cue(const FHostile& B){return B.Shell->State.Family==KilnCrab?1181:1184;}
FLinearColor Signal(bool Crab,float Value,bool Hurt)
{
    if(Hurt)return FLinearColor(.23f,2.8f,.94f);
    if(Value<.02f)return Crab?FLinearColor(2.36f,.52f,.03f):FLinearColor(.18f,1.79f,2.63f);
    return FLinearColor(1.25f,.06f,.014f)+FLinearColor(2.64f,1.37f,.09f)*Value;
}
void Break(AField& F,FHostile& B)
{
    StormWarden::Silence(B);
    B.Wind=B.Readiness=0;B.Stun=FMath::Max(B.Stun,Stagger);
    B.Door.Aiming=false;B.Attack=FMath::Max(B.Attack,Exposure+.28f);
    const auto Here=Center(B,1);
    F.Flare(Here,FLinearColor(.14f,2.42f,1.2f),81,.21f,1,1.36f);
    F.Burst(Here,7,true);
    FluxWorldSound(F.GetWorld(),Cue(B)+1,Here,.67f);
}
bool Volley(AField& F,const FHostile& B,bool Launch)
{
    const bool Crab=B.Shell->State.Family==KilnCrab;
    bool Fired=false;
    const FVector Core=Sample(B,3).Center,Here=F.GetActorLocation();
    // Lock is set at the first wind-up frame. No homing, no shot through a
    // corner, and no point-blank stack after the player dashes past the muzzle.
    if(FVector::Dist2D(B.Pos,B.Lock)>285&&FVector::Dist2D(B.Pos,Here)>210&&Detail::Lane(F,Core,B.Lock)&&Detail::Lane(F,Core,Here)){
        const FVector Forward=(B.Lock-Core).GetSafeNormal2D();
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Forward);
        for(int I=-1;I<=1;++I){
            if(!I&&!Crab)continue;
            const auto* M=B.Shell->Part[I==0?1:I<0?4:5].Get();
            const FVector Origin=M?M->GetComponentTransform().TransformPosition(FVector(I==0?21:Crab?43:27,0,I&&Crab?8:0)):Core;
            const FVector To=B.Lock+Across*double(I*(Crab?135:48));
            if(!Detail::Lane(F,B.At(92),Origin)||!Detail::Lane(F,Origin,To))continue;
            if(!Launch){
                // Don't paint an opaque bar over the player's own sights.
                // The second pulse lengthens in the exact firing direction.
                const FVector Ray=To-Origin;
                const double Span=B.Shell->Preview==1?.28:.52;
                F.TraceLight(Origin,Origin+Ray*Span,Crab?0:1,1.82f,.116f);
                continue;
            }
            F.Bolt(Origin,To,Crab?1090.f:1380.f,Crab?11.f:9.f);
            F.Flare(Origin,Detail::Signal(Crab,0,false),34,.13f,1);
            Fired=true;
        }
    }
    return Fired;
}
bool Bind(FHostile& B,int Family)
{
    static constexpr const TCHAR* Crab[]={TEXT("hull"),TEXT("heart"),TEXT("arm"),TEXT("claw"),TEXT("jaw"),TEXT("stack")};
    static constexpr const TCHAR* Needle[]={TEXT("hull"),TEXT("heart"),TEXT("spine"),TEXT("gun"),TEXT("wing"),TEXT("tine")};
    const bool Red=Family==KilnCrab;
    TSharedPtr<FRig> R=MakeShared<FRig>();
    R->State.Family=Family;
    R->Cycle=B.Phase;
    for(int I=0;I<Parts(Family);++I){
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        M->SetupAttachment(B.Actor->GetRootComponent());
        const int Sample=I<2?I:1+I/2;
        const TCHAR* Part=I>=10?(I%2?TEXT("shin"):TEXT("thigh")):Red?Crab[Sample]:Needle[Sample];
        FString Path=FString(Red?TEXT("shell_kilncrab_"):TEXT("shell_needletail_"))+Part;
        auto* Light=RailArt::Load(M,Path,Signal(Red,0,false),0,true);
        R->Part[I]=M;
        if(!M->GetNumSections()||(I==1&&!Light)){
            // If an optional art file is missing leave the standard seat and
            // hit volumes entirely intact.
            for(auto& Mesh:R->Part)if(Mesh.IsValid())Mesh->DestroyComponent();
            return false;
        }
        if(I<10)R->Lamp[I]=Light;
        M->RegisterComponent();
    }
    B.Shell=MoveTemp(R);B.Core=B.Shell->Part[1].Get();
    for(int I=0;I<4;++I)B.Limb[I]=B.Shell->Part[10+I].Get();
    return true;
}
}

bool Recruit(AField& F,FHostile& B,int Override,float StockHP)
{
    const auto& Siege=F.Opening.Siege;
    if(!Siege.Enabled||!F.BossPending||!F.Ready||F.Swarm.Issuing||!B.Pack.Natural||
       B.Captain>=0||B.VaultGuard>=0||B.Chorus||B.Patrol.Kind||B.Court.Kind||B.Caravan.Kind||
       !Seat(B.Type,B.Variant,Override,Siege.Round,F.Opening.LastShell,F.Left,Siege.Count)||
       StockHP<=0||!FBossPact::Eligible(F)||!B.Actor)return false;
    const int Kind=Feature(uint32(F.LayoutSeed),F.P->Wave,F.P->JourneyId,Siege.Round);
    if(!Kind&&Siege.Round==SaltVow::Round&&SaltVow::Recruit(F,B,StockHP))return true;
    if(!Kind)return Glasswing::Recruit(F,B,StockHP);
    if(!Detail::Bind(B,Kind))return false;
    F.Opening.LastShell=Siege.Round;
    B.Pack.Natural=false;
    // The stock index remains a grounded ranged unit for AI, quest and
    // reward accounting. The shell drives animation, damage and targeting.
    B.Type=1;B.Scale=Kind==KilnCrab?1.04f:1.08f;
    B.HP=B.Max=B.Max*Armor(Kind)/StockHP;
    B.Actor->SetActorScale3D(FVector(B.Scale));
    B.Attack=FMath::Max(.73f,B.Attack);
    Animate(F,B,0.f,0.f);
    return true;
}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    if(B.Shell->Vow)return SaltVow::Sample(B,Slot);
    if(B.Shell->Wings)return Glasswing::Sample(B,Slot);
    const bool Crab=B.Shell->State.Family==KilnCrab;
    const float S=B.Scale;
    if(Slot==3){
        const auto* Part=B.Shell->Part[1].Get();
        const FVector Point=Part?Part->GetComponentTransform().TransformPosition(FVector(Crab?10:7,0,0)):B.At(104);
        return {Point,S*(Crab?22.f:21.f),true};
    }
    if(Slot==0)return {B.At(36),S*(Crab?38.f:32.f),false};
    if(Slot==1)return {Detail::Center(B,0),S*(Crab?46.f:35.f),false};
    if(Slot==2)return {Crab?B.At(94):Detail::Center(B,3),S*(Crab?34.f:23.f),false};
    const int Part=4+(Slot==5);
    const auto* Piece=B.Shell->Part[Crab?Part:Part+4].Get();
    const FVector Point=Piece?Piece->GetComponentTransform().TransformPosition(FVector(16,0,0)):B.At(91);
    return {Point,S*(Crab?23.f:16.f),false};
}
void Prepare(AField& F,FHostile& B,float Dt)
{
    if(B.Shell->Vow)return SaltVow::Prepare(F,B,Dt);
    if(B.Shell->Wings)return Glasswing::Prepare(F,B,Dt);
    auto& R=*B.Shell;auto& State=R.State;
    State.Advance(Dt);
    if(State.Telling&&(B.Stun>0||B.Disrupt>0)){
        if(State.Hit(1.f,false,false,true))Detail::Break(F,B);
        return;
    }
    if(State.Telling&&B.Wind<=0)State.End(false);
    if(State.Telling&&R.Preview<2&&B.Wind<=(R.Preview==0?.73f:.31f)){
        ++R.Preview;
        Detail::Volley(F,B,false);
    }
    if(State.Family!=Needletail||B.Wind>0||B.Stun>0||B.Strike>0)return;
    R.Decide-=Dt;if(R.Decide>0)return;
    R.Decide=.48f;
    // Probe both candidate lanes before queuing a sidestep. Regular navigation
    // still owns actual floor transitions, door checks and separation.
    const FVector Here=F.GetActorLocation();
    const FVector Ahead=(Here-B.Pos).GetSafeNormal2D();
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Ahead);
    auto Clear=[&](int Lane){
        FVector Goal=B.Pos+Side*(178.*Lane);
        if(!F.Nav.Walkable(Goal)||!F.Nav.Walkable(B.Pos+Side*(89.*Lane)))return false;
        Goal=F.Nav.OnFloor(Goal);
        return FMath::Abs(Goal.Z-B.Pos.Z)<34&&Detail::Lane(F,Goal+FVector(0,0,132),Here);
    };
    int Next=B.Lane?B.Lane:1;
    if(!Clear(Next)&&Clear(-Next))Next=-Next;
    B.Lane=Next;
}
void Tell(AField& F,FHostile& B)
{
    if(B.Shell->Vow)return SaltVow::Tell(F,B);
    if(B.Shell->Wings)return Glasswing::Tell(F,B);
    auto& R=*B.Shell;R.State.Begin();R.Preview=0;
    B.WindMax=B.Wind=FMath::Max(B.WindMax,Tell(R.State.Family));
    const auto Origin=Sample(B,3).Center;
    B.WarningVoice=FluxWorldSound(F.GetWorld(),Detail::Cue(B),Origin,.69f);
    F.Flare(Origin,FLinearColor(2.8f,.78f,.15f),44,.17f,0);
}
void Attack(AField& F,FHostile& B)
{
    if(B.Shell->Vow)return SaltVow::Release(F,B);
    if(B.Shell->Wings)return Glasswing::Release(F,B);
    auto& R=*B.Shell;
    if(!R.State.Telling)return;
    const bool Crab=R.State.Family==KilnCrab;
    const auto Core=Sample(B,3).Center;
    const bool Fired=Detail::Volley(F,B,true);
    R.State.End(Fired);
    if(Fired){B.Strike=.38f;++B.Pattern;FluxWorldSound(F.GetWorld(),Detail::Cue(B)+2,Core,.63f);}
    else StormWarden::Silence(B);
    B.Attack=Fired?(Crab?2.4f:1.88f):1.18f;
    B.Wind=0;B.Lane=-B.Lane;B.Readiness=0;R.Decide=0;
}
float Hit(AField& F,FHostile& B,float Damage,bool Critical)
{
    if(B.Shell->Vow)return SaltVow::Hit(F,B,Damage,Critical);
    if(B.Shell->Wings)return Glasswing::Hit(F,B,Damage,Critical);
    if(!(Damage>0)||!(B.Max>0))return Damage;
    auto& R=B.Shell->State;
    if(R.Open>0)return Damage*Bonus;
    const bool PetMark=F.Pets.MarkTime>0&&F.Pets.Marked.Get()==B.Actor;
    const bool Combo=PetMark||B.Marked>0||B.Burn>0||B.ArcUntil>F.Age||B.ChilledUntil>F.Age||B.FresnelUntil>F.Age;
    if(Damage<B.HP&&R.Hit(Damage/B.Max,Critical,Combo,B.Stun>0||B.Disrupt>0))Detail::Break(F,B);
    return Damage;
}
void Death(AField& F,FHostile& B)
{
    if(B.Shell->Vow)return SaltVow::Death(F,B);
    if(B.Shell->Wings)return Glasswing::Death(F,B);
    const bool Red=B.Shell->State.Family==KilnCrab;
    const FVector Point=Sample(B,3).Center;
    FluxWorldSound(F.GetWorld(),Red?1187:1188,Point,.6f);
    F.Flare(Point,Red?FLinearColor(3.1f,.67f,.18f):FLinearColor(.15f,1.7f,2.4f),98,.24f,2);
    for(auto& Lamp:B.Shell->Lamp)if(Lamp.IsValid())Lamp->SetVectorParameterValue(TEXT("Color"),FLinearColor(.06f,.01f,.025f));
}


void Animate(AField& F,FHostile& B,float Dt,float Speed)
{
    if(B.Shell->Vow)return SaltVow::Animate(F,B,Dt,Speed);
    if(B.Shell->Wings)return Glasswing::Animate(F,B,Dt,Speed);
    auto& R=*B.Shell;
    const bool Crab=R.State.Family==KilnCrab;
    const bool Cracked=R.State.Open>0;
    const float Wind=B.Wind>0?FMath::Clamp(1.f-B.Wind/FMath::Max(.01f,B.WindMax),0.f,1.f):0.f;
    R.Filter=FMath::FInterpTo(R.Filter,B.Wind>0?.62f+.38f*Wind:Cracked?-.66f:0.f,Dt,8.6f);
    const float TellPose=R.Filter;
    const float Target=float(((B.Wind>0?B.Lock:F.GetActorLocation())-B.Pos).Rotation().Yaw);
    B.Turn=Dt<=0?Target:FMath::FixedTurn(B.Turn,Target,Dt*312.f);
    B.Stride=FMath::FInterpTo(B.Stride,FMath::Clamp(Speed/186.f,0.f,1.f),Dt,11.f);
    B.Lift=0;
    B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
    R.Cycle+=Dt*Speed*.069f/B.Scale;
    const double Sway=FMath::Sin(R.Cycle)*B.Stride;
    const double Bob=FMath::Sin(2.f*R.Cycle)*B.Stride;
    const double Idle=FMath::Sin(R.State.Time*3+B.Phase);
    const double Kick=FMath::Sin(FMath::Clamp(B.Strike/.38f,0.f,1.f)*UE_PI);
    const double Drop=Cracked?FMath::Min(1.f,R.State.Open*5.f):0.;
    const FVector Body(-6*Kick,2.6*Sway,(Crab?-12.:-9.)+2*Bob+1.5*Idle-9*Drop-(Crab?4*TellPose:0));
    auto Place=[&](int I,FVector Where,FRotator Angle=FRotator::ZeroRotator,double Scale=1.){
        if(auto* M=R.Part[I].Get()){
            M->SetRelativeLocationAndRotation(Where,Angle);
            if(I>=10||I==2||I==3)M->SetRelativeScale3D(FVector(Scale,1.,1.));
        }
    };
    auto Connect=[&](int I,FVector A,FVector End,double Unit){
        const FVector D=End-A;Place(I,A,D.Rotation(),D.Size()/Unit);
    };
    Place(0,Body,FRotator(2.4*Bob+5*Kick,0,3.6*Sway+Drop*11));
    if(Crab){
        Place(1,Body+FVector(36+8*TellPose+14*Drop,0,10+17*TellPose+22*Drop),FRotator(0,0,Idle*12+Wind*132));
        for(int J=0;J<2;++J){
            const int Side=2*J-1;
            const FVector Root=Body+FVector(19,41*Side,-3);
            const FVector Claw=Body+FVector(39+6*TellPose-8*Kick,Side*(60-12*TellPose),7+21*TellPose);
            Connect(2+J,Root,Claw,36);
            Place(4+J,Claw,FRotator(6-15*TellPose+9*Kick,8*Side,0));
            Place(6+J,Claw+FVector(8,0,-7),FRotator(-8-32*TellPose+2*Idle,8*Side,0));
            Place(8+J,Body+FVector(-23,25*Side,19+3*Idle),FRotator(13,0,16*Side));
        }
    }else{
        const FVector Base=Body+FVector(-30,0,10);
        const FVector Knuckle=Base+FVector(-17+20*TellPose,5*Sway,53-10*Drop);
        const FVector Port=Knuckle+FVector(44+16*TellPose-9*Kick+27*Drop,7*Sway,16-16*TellPose-18*Drop+2.5*Idle);
        Place(1,Port,FRotator(0,0,Idle*18+Wind*200));
        Connect(2,Base,Knuckle,48);Connect(3,Knuckle,Port,48);
        for(int J=0;J<2;++J){
            const int Side=2*J-1;
            Place(4+J,Port+FVector(0,Side*(16+4*TellPose),0),FRotator(-18-12*TellPose+16*Kick,-Side*2,0));
            Place(6+J,Body+FVector(-6,17*Side,6),FRotator(0,Side*(156-37*TellPose),21*Side+6*Idle));
            Place(8+J,Body+FVector(20,14*Side,-5),FRotator(-27-7*Sway,42*Side,0));
        }
    }
    // Two-bone solve in local space. Each left leg alternates with the
    // neighboring pair. Probe only nearby floors to avoid reaching off ledges.
    const auto World=B.Actor->GetActorTransform();
    for(int I=0;I<Legs(R.State.Family);++I){
        const int Pair=I/2,Side=2*(I%2)-1,Ax=Pair*(Crab?1:2)-1;
        const FVector Hip=Body+FVector(Ax*(Crab?26:21),Side*(Crab?37:26),-8);
        const double Phase=R.Cycle+UE_PI*((I+Pair)%2);
        FVector Foot(Ax*(Crab?59:54)+11*B.Stride*FMath::Cos(Phase),Side*(Crab?75:62),-81+13*B.Stride*FMath::Max(0.,FMath::Sin(Phase)));
        const FVector Ground=World.TransformPosition(Foot);
        if(F.Nav.Walkable(Ground)){
            const double Dz=F.Nav.OnFloor(Ground).Z-B.Pos.Z;
            if(FMath::Abs(Dz)<26)Foot.Z+=Dz/B.Scale;
        }
        const FVector Diff=Foot-Hip,Axis=Diff.GetSafeNormal();
        const FVector Across(Ax*.33,Side,0);
        const FVector Out=(Across-Axis*(Across|Axis)).GetSafeNormal();
        const double Run=(53*53-77*77+Diff.SizeSquared())/(2.*FMath::Max(1.,Diff.Size()));
        const FVector Knee=Hip+Axis*Run+Out*FMath::Sqrt(FMath::Max(0.,53*53-Run*Run));
        Connect(10+I*2,Hip,Knee,53);Connect(11+I*2,Knee,Foot,77);
    }
    const float Light=B.Flash>0?1.19f:B.Wind>0?.21f+.79f*Wind:0.f;
    if(FMath::Abs(R.Light-Light)>.025f||R.Cracked!=Cracked){
        R.Light=Light;R.Cracked=Cracked;
        const auto Color=Detail::Signal(Crab,Light,Cracked);
        // Keep the moving aperture brightest. A separate cool/warm trim
        // prevents the player mistaking a gun barrel for the weak point.
        const auto Trim=Crab?FLinearColor(.62f,.11f,.028f):FLinearColor(.045f,.48f,.63f);
        for(int I=0;I<10;++I)if(auto* Lamp=R.Lamp[I].Get()){
            Lamp->SetVectorParameterValue(TEXT("Color"),I==1?Color:Trim*(I==4||I==5?1.f+Wind:1.f));
        }
    }
}
}
