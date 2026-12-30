#include "GlassMarshal.h"
#include "ConvoyGiants.h"
#include "Field.h"
#include "RailArt.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace GlassMarshal
{
using ConvoyGiants::FRig;
namespace Mount
{
constexpr const TCHAR* Keys[]={
    TEXT("nave"),TEXT("lantern"),TEXT("lens"),TEXT("lens"),
    TEXT("port"),TEXT("starboard"),TEXT("portpin"),TEXT("starpin"),
    TEXT("caliper"),TEXT("caliper"),TEXT("visor"),TEXT("pendulum"),
    TEXT("thigh"),TEXT("shank"),TEXT("shoe"),TEXT("thigh"),TEXT("shank"),TEXT("shoe"),
    TEXT("thigh"),TEXT("shank"),TEXT("shoe"),TEXT("thigh"),TEXT("shank"),TEXT("shoe"),
    TEXT("piston"),TEXT("piston"),TEXT("piston"),TEXT("piston"),
    TEXT("crown"),TEXT("crown"),TEXT("crown"),TEXT("crown"),
    TEXT("stay"),TEXT("stay"),TEXT("stay"),TEXT("stay"),
    TEXT("dial"),TEXT("dial"),TEXT("seal")
};
static_assert(UE_ARRAY_COUNT(Keys)==Parts+Plates);
int Bright(const FRig& R){return R.Drive.Hands<0?2:3;}
FLinearColor Blue(){return FLinearColor(.12f,1.47f,1.72f);}
FLinearColor Gold(){return FLinearColor(2.93f,1.46f,.10f);}
FLinearColor Opened(){return FLinearColor(.19f,2.64f,.83f);}
void Paint(AField& F,FRig& R,float Heat)
{
    const auto& D=R.Drive;
    const bool Exposed=D.Exposed>0;
    const bool Hot=D.Live&&R.Survey.ShutterOpen();
    const int Fade=FMath::Clamp(FMath::RoundToInt(8*Heat),0,8);
    const int Key=Fade+10*Bright(R)+100*D.Phase+500*int(Hot)+1000*int(Exposed)+
                  2000*int(R.Survey.Folded)+4000*int(D.Live)+10000*F.OutputCab.Applied.Flash;
    if(Key==R.Glow)return;
    R.Glow=Key;
    const auto Signal=FluxOutput::Signal(F.OutputCab.Applied.Flash);
    for(int J=0;J<Parts;++J)if(auto* L=R.Lamp[J].Get()){
        auto Color=Blue()*.48f;
        if(J>=4&&J<=7)Color=(Exposed?Opened():R.Survey.Folded&&D.Live?Gold():Blue())*(.56f+Heat*.43f);
        if(J==10||J==11)Color=Exposed?Opened():D.Live&&R.Survey.Floor()?Gold():Blue();
        if(J==2||J==3){
            Color=J!=Bright(R)?FLinearColor(.065f,.07f,.17f):Exposed?Opened():Hot?
                Gold()*(1.05f+Heat*.25f):D.Live?Blue():Gold()*.55f;
        }
        if(J>=28&&J<32)Color=D.Phase>=1?FLinearColor(2.05f,.24f,.09f):Blue();
        L->SetVectorParameterValue(TEXT("Color"),Color*Signal);
    }
}
// Fold the glass away from walls. Measure the deck above the body and
// both pinions before raising the lantern. Compress an obstructed axis on
// contact and ease the original shape back out in open streets.
void Fit(AField& F,FHostile& B,FRig& R,float Dt)
{
    R.Probe-=Dt;
    if(Dt<=0||R.Probe<=0){
        R.Probe=.093f;
        const auto Facing=FRotator(0,B.Turn,0).Vector();
        const auto Side=FVector::CrossProduct(FVector::UpVector,Facing);
        const FCollisionQueryParams Ignore(NAME_None,false,&F);
        auto Space=[&](FVector Start,FVector Direction,double Radius){
            FHitResult H;
            if(!F.GetWorld()->LineTraceSingleByChannel(H,Start,Start+Direction*Radius,ECC_Visibility,Ignore))return 1.f;
            return FMath::Clamp(float((H.Distance-9.)/Radius),.29f,1.f);
        };
        const auto Mid=B.Pos+FVector(0,0,110);
        R.Length=FMath::Min(Space(Mid,Facing,140.),Space(Mid,-Facing,207.));
        R.Span=FMath::Min(Space(Mid,Side,230.),Space(Mid,-Side,230.));
        R.Height=1.f;
        for(int I:{-1,0,1}){
            const auto Via=B.Pos+FVector(0,0,9)+I*Side*(R.Span*90.);
            R.Height=FMath::Min(R.Height,Space(Via,FVector::UpVector,420.));
        }
    }
    auto Scale=[&](double Last,float Desired){
        return Dt<=0||Desired<=Last?Desired:FMath::FInterpTo(float(Last),Desired,Dt,7.f);
    };
    R.Size=FVector(Scale(R.Size.X,R.Length),Scale(R.Size.Y,R.Span),Scale(R.Size.Z,R.Height));
    B.Actor->SetActorScale3D(R.Size);
}
struct FFrame
{
    FRig& R;
    void Put(int I,FVector Position,FRotator Rotation=FRotator::ZeroRotator,double Length=1.)const
    {
        auto* M=R.Part[I].Get();if(!M)return;
        M->SetRelativeLocationAndRotation(Position,Rotation);
        if((I>=12&&I<28)||I==8||I==9||I>=32)M->SetRelativeScale3D(FVector(Length,1.,1.));
    }
    void Link(int I,FVector Start,FVector End)const
    {
        const auto D=End-Start;
        Put(I,Start,D.Rotation(),FMath::Clamp(D.Length()/72.,.08,3.));
    }
};
void Hinges(FRig& R,const FFrame& Body,const FVector& Core,double Sway,double Fire)
{
    const auto& D=R.Drive;
    const double Clock=D.Clock;
    const double Fold=FMath::Clamp((1.-R.Size.Y)*1.42,0.,1.);
    const double Wing=24.+24.*R.Filter-31.*R.Landing+Fold*17.;
    for(int J=0;J<2;++J){
        const int S=2*J-1;
        const auto Hinge=Core+FVector(-15,S*43,26);
        const FRotator Plane(0,S*Wing,S*(16.-27.*R.Filter+20.*R.Landing+3.*Sway));
        const auto Tip=Hinge+Plane.RotateVector(FVector(0,S*92,0));
        Body.Put(4+J,Hinge,Plane);
        Body.Put(6+J,Tip,Plane+FRotator(0,S*(27.-17.*R.Filter),13.*S));
        const double Radius=85.+35.*R.Filter+8.*FMath::Sin(Clock*3.)-14.*Fold;
        const double Slide=9.*S*FMath::Cos(Clock*3.1);
        const double Lift=R.Survey.ShutterOpen()?19.:0.;
        const auto Lens=Core+FVector(64.+7.*R.Filter-13.*Fire,S*Radius,-14.+Lift+23.*R.Filter+Slide-21.*R.Landing);
        Body.Put(2+J,Lens,FRotator(0,0,S*(Clock*(-79.-D.Phase*21.)-R.Filter*84.)));
        Body.Link(8+J,Hinge,Lens);
        for(int K=0;K<2;++K){
            const auto A=Core+FVector(-5,S*18,69+17*K);
            const auto End=Hinge+Plane.RotateVector(FVector(0,S*(51+30*K),26+52*K));
            Body.Link(32+2*J+K,A,End);
        }
    }
}
void Limbs(AField& F,FHostile& B,FRig& R,const FFrame& Body,const FVector& Core)
{
    const auto Facing=FRotator(0,B.Turn,0).Quaternion();
    for(int J=0;J<4;++J){
        // Opposite corners advance together. A planted shoe is kept at
        // local deck height and the two arms follow their shared knee.
        const int S=2*(J%2)-1,H=1-2*(J/2);
        const double T=R.Cycle+(S*H>0?UE_PI:0.);
        const double Step=R.Gait*FMath::Sin(T);
        const auto Hip=Core+FVector(H*38,S*42,-28);
        const auto Knee=FVector(H*89+12.*Step,S*(76.+8.*R.Filter),126.+8.*Step-14.*R.Landing);
        FVector Shoe(H*76+24.*Step,S*79,0.);
        const FVector Floor=B.Pos+Facing.RotateVector(Shoe*R.Size);
        const double Rise=F.Nav.OnFloor(Floor).Z-B.Pos.Z;
        Shoe.Z=18.*R.Gait*FMath::Max(0.,FMath::Cos(T))+(FMath::Abs(Rise)<44.?Rise/R.Size.Z:0.);
        Body.Link(12+J*3,Hip,Knee);Body.Link(13+J*3,Knee,Shoe+FVector(0,0,23));
        Body.Put(14+J*3,Shoe,FRotator(0,14.*S*H,0));
        Body.Link(24+J,Knee+FVector(-11*H,S*7,0),Shoe+FVector(-2*H,11*S,22));
        const double Yaw=J*90.+45.;
        const auto Tip=Core+FRotator(0,Yaw,0).RotateVector(FVector(44,0,38.+9.*R.Filter));
        Body.Put(28+J,Tip,FRotator(-15.-10.*R.Filter,Yaw,0));
    }
}
}
bool Assemble(FHostile& B)
{
    auto Rig=MakeShared<FRig>();
    Rig->Drive.Kind=ConvoyGiants::EKind::Marshal;
    for(int J=0;J<Parts+Plates;++J){
        auto* Piece=NewObject<UProceduralMeshComponent>(B.Actor);
        Piece->SetupAttachment(B.Actor->GetRootComponent());Rig->Part[J]=Piece;
        const bool Plate=J>=Parts;
        if(Plate){
            Piece->SetAbsolute(true,true,true);
            Piece->SetVisibility(false);Piece->SetWorldLocation(B.Pos);
        }
        const FString Key=FString(TEXT("marshal_"))+Mount::Keys[J];
        const auto Color=Plate?(J==Parts+2?Mount::Opened():Mount::Gold()):Mount::Blue();
        auto* L=RailArt::Load(Piece,Key,Color,0.f,true);
        Rig->Lamp[J]=L;
        if(!Piece->GetNumSections()||((Plate||J==2||J==3||J==10)&&!L)){
            for(auto& H:Rig->Part)if(H.IsValid())H->DestroyComponent();
            return false;
        }
        Piece->SetCastShadow(!Plate&&(J<=7||(J>=12&&J<24)));
        Piece->RegisterComponent();
    }
    B.Giant=MoveTemp(Rig);
    for(int J=0;J<4;++J)B.Limb[J]=B.Giant->Part[12+J*3].Get();
    B.Core=B.Giant->Part[2].Get();
    return true;
}
void Reset(FRig& R)
{
    for(auto& Lane:R.Lanes)Lane={};
    for(int J=0;J<Plates;++J)if(auto* P=R.Part[Parts+J].Get())P->SetVisibility(false);
}
void Display(FRig& R)
{
    for(int J=0;J<Plates;++J){
        auto* Part=R.Part[Parts+J].Get();if(!Part)continue;
        const auto& Lane=R.Lanes[J];
        Part->SetVisibility(Lane.Present);
        if(!Lane.Present)continue;
        Part->SetWorldLocationAndRotation(Lane.Floor+FVector(0,0,3.),R.Frame.Rotation());
        const double Scale=Lane.Mark.Radius/100.;
        Part->SetWorldScale3D(FVector(Scale,Scale,1.));
    }
}
void Animate(AField& F,FHostile& B,float Dt,float Speed)
{
    auto& R=*B.Giant;auto& D=R.Drive;
    const auto Target=((D.Live?B.Lock:F.GetActorLocation())-B.Pos).Rotation();
    B.Turn=Dt<=0?float(Target.Yaw):FMath::FixedTurn(B.Turn,float(Target.Yaw),Dt*203.f);
    B.Lift=0;
    B.Actor->SetActorLocationAndRotation(B.Pos,FRotator(0,B.Turn,0));
    Mount::Fit(F,B,R,Dt);
    const float Charge=D.Live?FMath::Clamp(1.f-B.Wind/FMath::Max(.01f,B.WindMax),0.f,1.f):0.f;
    R.Cycle=FMath::Fmod(R.Cycle+Dt*Speed/34.f,2.f*UE_PI);
    R.Gait=FMath::FInterpTo(R.Gait,FMath::Clamp(Speed/115.f,0.f,1.f),Dt,14.f);
    R.Filter=FMath::FInterpTo(R.Filter,D.Live?.42f+.58f*Charge:0.f,Dt,6.f);
    R.Landing=FMath::FInterpTo(R.Landing,D.Exposed>0?1.f:0.f,Dt,9.f);
    const double Strike=FMath::Sin(FMath::Clamp(B.Strike/.68f,0.f,1.f)*UE_PI);
    const double Sway=FMath::Sin(D.Clock*2.45)*((F.Tune[6]>.5f)?1.:.3);
    const FVector Core(3.*Sway-13.*Strike,0,162.+4.*Sway+17.*R.Filter-24.*R.Landing);
    const Mount::FFrame Body{R};
    Body.Put(0,Core,FRotator(6.*Strike,0,1.6*Sway));
    Body.Put(1,Core+FVector(-12,0,59.+12.*R.Filter),FRotator(0,11.*Sway,0));
    Body.Put(10,Core+FVector(55.+6.*R.Filter,0,8),FRotator(0,0,19.*Sway));
    Body.Put(11,Core+FVector(18,0,-40),FRotator(0,0,14.*Sway));
    Mount::Hinges(R,Body,Core,Sway,Strike);
    Mount::Limbs(F,B,R,Body,Core);
    Mount::Paint(F,R,Charge);
    B.Core=R.Part[Mount::Bright(R)].Get();
    if(D.Live&&F.Tune[6]>.5f)for(int I=0;I<Plates;++I)if(R.Lanes[I].Present)
        if(auto* M=R.Part[Parts+I].Get())M->SetWorldRotation(FRotator(0,R.Frame.Rotation().Yaw+Charge*(I==1?-95.:95.),0));
}
Wildhunt::FBodySample Sample(const FHostile& B,int Index)
{
    const auto& R=*B.Giant;
    const int Hot=Mount::Bright(R);
    const float W=FMath::Clamp(float(FMath::Min3(R.Size.X,R.Size.Y,R.Size.Z)),.42f,1.f);
    auto At=[&](int I,FVector Offset){
        auto* Part=R.Part[I].Get();
        return Part?Part->GetComponentTransform().TransformPosition(Offset):B.At(114);
    };
    if(Index==3)return {At(Hot,FVector(22,0,0)),W*34.f,true};
    if(Index==2)return {At(5-Hot,FVector(18,0,0)),W*32.f,false};
    if(Index==0)return {At(0,FVector(1,0,-4)),W*70.f,false};
    if(Index==1)return {At(1,FVector(0,0,45)),W*46.f,false};
    if(Index==4||Index==5)return {At(Index,FVector(1,Index==4?-50:50,39)),W*57.f,false};
    if(Index>=6&&Index<10)return {At(13+3*(Index-6),FVector(36,0,0)),W*34.f,false};
    if(Index==10)return {At(10,FVector(12,0,0)),W*39.f,false};
    return {At(11,FVector(0,0,-48)),W*25.f,false};
}
}

