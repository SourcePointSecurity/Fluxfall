#include "ConvoyGiants.h"
#include "GlassMarshal.h"
#include "WakeEngines.h"
#include "Field.h"
#include "RailArt.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace ConvoyGiants
{
namespace Assembly
{
constexpr int Plates=22;
constexpr const TCHAR* Ferry[]={TEXT("hull"),TEXT("bridge"),TEXT("vent"),TEXT("vent"),TEXT("drive"),TEXT("drive"),
    TEXT("rod"),TEXT("rod"),TEXT("hammer"),TEXT("hammer"),TEXT("stack"),TEXT("stack"),
    TEXT("wheel"),TEXT("wheel"),TEXT("wheel"),TEXT("wheel"),TEXT("wheel"),TEXT("wheel"),
    TEXT("visor"),TEXT("visor"),TEXT("anchor"),TEXT("anchor")};
constexpr const TCHAR* Ray[]={TEXT("hull"),TEXT("core"),TEXT("relay"),TEXT("relay"),TEXT("port"),TEXT("starboard"),
    TEXT("tail"),TEXT("tail"),TEXT("fork"),TEXT("fork"),TEXT("line"),TEXT("line"),
    TEXT("fin"),TEXT("fin"),TEXT("rotor"),TEXT("rotor"),TEXT("halo"),TEXT("halo"),TEXT("fin"),TEXT("fin")};
static_assert(UE_ARRAY_COUNT(Ferry)==Pieces(EKind::Ferry)&&UE_ARRAY_COUNT(Ray)==Pieces(EKind::Ray));

FLinearColor Tint(EKind Kind)
{
    return Kind==EKind::Ferry?FLinearColor(.86f,.18f,.036f):FLinearColor(.08f,.49f,1.02f);
}
int Hot(const FRig& R){return R.Drive.Hands<0?2:3;}
void Paint(FRig& R,float Wind,float Hurt)
{
    const auto& D=R.Drive;
    const int Bright=FMath::Clamp(FMath::RoundToInt(Wind*9),0,9);
    const int Key=Hot(R)*1000+int(Hurt>0)*500+100*int(D.Exposed>0)+50*int(D.Live)+Bright;
    if(Key==R.Glow)return;
    R.Glow=Key;
    const auto Accent=Tint(D.Kind);
    for(int I=0;I<Pieces(D.Kind);++I)if(auto* Light=R.Lamp[I].Get()){
        auto Color=Accent*.57f;
        if(I==Hot(R))Color=D.Exposed>0?FLinearColor(.17f,2.49f,1.27f):D.Live?
            FLinearColor(3.2f,1.55f,.19f)*(1.f+.057f*Bright):FLinearColor(1.75f,.59f,.06f);
        else if(I==2||I==3)Color=Accent*.17f;
        else if(I==8||I==9||I==10||I==11)Color=Accent*(.94f+Wind*.86f);
        if(Hurt>0)Color+=FLinearColor(.44f,.28f,.24f);
        Light->SetVectorParameterValue(TEXT("Color"),Color);
    }
}
// Each probe is in the actor's current heading. Arms and wings tuck into
// an available corridor before the full pose is scaled. Shrink immediately
// at a doorway, then ease back out on the far side.
void Fit(AField& F,FHostile& B,FRig& R,float Dt)
{
    const bool Boat=R.Drive.Kind==EKind::Ferry;
    R.Probe-=Dt;
    if(Dt<=0||R.Probe<=0){
        R.Probe=.115f;
        const FVector Aim=FRotator(0,B.Turn,0).Vector();
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Aim);
        const FCollisionQueryParams Ignore(NAME_None,false,&F);
        auto Space=[&](FVector Start,FVector Axis,double Distance){
            FHitResult Surface;
            if(!F.GetWorld()->LineTraceSingleByChannel(Surface,Start,Start+Axis*Distance,ECC_Visibility,Ignore))return 1.f;
            return FMath::Clamp(float((Surface.Distance-9.)/Distance),.27f,1.f);
        };
        const FVector Probe=B.Pos+FVector(0,0,Boat?116:146);
        const double Breadth=Boat?141.:169.;
        R.Length=FMath::Min(Space(Probe,Aim,Boat?115.:90.),Space(Probe,-Aim,Boat?110.:164.));
        R.Span=FMath::Min(Space(Probe,Across,Breadth),Space(Probe,-Across,Breadth));
        R.Height=1;
        for(int Side:{-1,0,1}){
            const FVector A=B.Pos+Across*(Side*R.Span*70.)+FVector(0,0,7);
            R.Height=FMath::Min(R.Height,Space(A,FVector::UpVector,257.));
        }
    }
    auto Scale=[&](double Current,float Requested){
        return Dt<=0||Requested<=Current?Requested:FMath::FInterpTo(float(Current),Requested,Dt,7.f);
    };
    R.Size=FVector(Scale(R.Size.X,R.Length),Scale(R.Size.Y,R.Span),Scale(R.Size.Z,R.Height));
    B.Actor->SetActorScale3D(R.Size);
}
struct FMount
{
    FRig& Rig;
    void Set(int I,FVector P,FRotator A=FRotator::ZeroRotator,double Scale=1.)const
    {
        if(auto* M=Rig.Part[I].Get()){
            M->SetRelativeLocationAndRotation(P,A);
            if((I>=4&&I<=7)||I==10||I==11)M->SetRelativeScale3D(FVector(Scale,1,1));
        }
    }
    void Span(int I,FVector A,FVector B)const
    {
        const auto D=B-A;Set(I,A,D.Rotation(),D.Size()/48.);
    }
};
void Deck(FRig& R,const FMount& M,double Wind,double Fire,double Drop)
{
    const double T=R.Drive.Clock,P=FMath::Sin(T*5.3),W=FMath::Sin(T*3.6);
    const auto Stage=R.Drive.Phase;
    const FVector Body(-8*Fire,0,82+1.8*P-9*Drop);
    M.Set(0,Body,FRotator(5.8*Fire,0,2.1*W));
    M.Set(1,Body+FVector(-6,0,49+6*Wind),FRotator(-8*Drop,0,-1.5*W));
    const double Space=FMath::Clamp((R.Size.Y-.44)*1.8,0.,1.);
    for(int I=0;I<2;++I){
        const int S=2*I-1;
        const bool Lit=R.Drive.Hands==S;
        const double Up=Lit?Wind:Wind*.61;
        M.Set(2+I,Body+FVector(63+14*Up+(Lit?14*Drop:0),32*S,53+10*Up),FRotator(0,0,-S*(34*Up+Stage*23+P*8)));
        const FVector Root=Body+FVector(9,54*S,39);
        const FVector Bend=Body+FVector(11-13*Up,S*(74+19*Space),39+48*Up+2*W);
        const FVector End=Body+FVector(63+21*Up,S*(80+31*Space),10+57*Up-40*Fire+P*4);
        M.Span(4+I,Root,Bend);M.Span(6+I,Bend,End);
        M.Set(8+I,End,FRotator(29*Up-13*Fire,0,6*S));
        M.Set(10+I,Body+FVector(-41,21*S,85+9*Wind+3*Stage),FRotator(5*Wind,0,-S*(4+Stage*4)));
        M.Set(18+I,Body+FVector(69,32*S,78+10*Up),FRotator(49*Up+20*Drop,0,0));
        M.Set(20+I,Body+FVector(-58,54*S,27),FRotator(-8*W-S*12,8*S,0));
    }
    for(int I=0;I<6;++I){
        const int S=I%2?1:-1;
        M.Set(12+I,FVector((I/2-1)*54,56*S,36),FRotator(S*R.Cycle,S>0?0.:180.,0));
    }
}
void Kite(FRig& R,const FMount& M,double Wind,double Fire,double Drop)
{
    const double T=R.Drive.Clock,P=FMath::Sin(T*4.2),W=FMath::Sin(T*3.2);
    const FVector Body(-7*Fire,5*W,146+6*W+12*Wind-35*Drop);
    M.Set(0,Body,FRotator(4*P-6*Drop,0,-5*W));
    M.Set(1,Body+FVector(60,0,0),FRotator(0,0,39*P));
    const FVector A=Body+FVector(-46,0,-4),B=A+FVector(-43,12*W,-16-10*Wind);
    const FVector C=B+FVector(-41,14*FMath::Sin(T*3.2-.5),-11+14*P);
    M.Span(6,A,B);M.Span(7,B,C);
    const double Tuck=FMath::Clamp((1.-R.Size.Y)*1.9,0.,1.);
    for(int I=0;I<2;++I){
        const int S=2*I-1;
        const FVector Pivot=Body+FVector(14,S*32,0);
        const FVector Limb=Body+FVector(34,50*S,6);
        const FVector Relay=Body+FVector(43+17*Wind,S*(73+4*W),-49+14*Wind+8*Drop);
        M.Set(2+I,Relay,FRotator(0,0,S*(17*W+Wind*70)));
        const FRotator Flap(0,17*Tuck*S,-S*(15*P-7+21*Wind-19*Tuck+3*R.Drive.Phase-14*Drop));
        M.Set(4+I,Pivot,Flap);
        M.Set(8+I,Pivot+Flap.RotateVector(FVector(-3,S*82,15)),Flap+FRotator(12*Wind,0,0));
        M.Span(10+I,Limb,Relay);
        M.Set(12+I,C,FRotator(0,S*112,-S*20));
        M.Set(14+I,Body+FVector(-40,S*31,0),FRotator(0,0,S*T*340));
        M.Set(16+I,Body+FVector(48+10*I,0,0),FRotator(0,7*S,S*T*(60+19*R.Drive.Phase)));
        M.Set(18+I,Body+FVector(6,S*29,-18),FRotator(-12,S*44,29*S));
    }
}
}

bool Assemble(FHostile& B,EKind Kind)
{
    if(LastWatch(Kind))return WakeEngines::Assemble(B,Kind==EKind::Chainwright);
    if(Kind==EKind::Marshal)return GlassMarshal::Assemble(B);
    auto R=MakeShared<FRig>();
    R->Drive.Kind=Kind;
    const bool Ferry=Kind==EKind::Ferry;
    const int N=Pieces(Kind);
    const auto Accent=Assembly::Tint(Kind);
    for(int J=0;J<N+Marks;++J){
        const bool Plate=J>=N;
        const int I=Plate?Assembly::Plates+(J-N):J;
        const bool Gap=Plate&&Ferry&&J-N==2;
        const TCHAR* Label=Plate?(Gap?TEXT("gap"):TEXT("mark")):Ferry?Assembly::Ferry[I]:Assembly::Ray[I];
        const auto Key=FString(Ferry?TEXT("convoy_ferry_"):TEXT("convoy_ray_"))+Label;
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        M->SetupAttachment(B.Actor->GetRootComponent());
        if(Plate){
            M->SetAbsolute(true,true,true);
            M->SetVisibility(false);M->SetWorldLocation(B.Pos);
        }
        R->Part[I]=M;
        R->Lamp[I]=RailArt::Load(M,Key,Plate?(Gap?FLinearColor(.09f,2.f,1.28f):FLinearColor(2.5f,.21f,.025f)):Accent,0,true);
        if(!M->GetNumSections()||((Plate||I==2||I==3)&&!R->Lamp[I].IsValid())){
            for(auto& P:R->Part)if(P.IsValid())P->DestroyComponent();
            return false;
        }
        M->SetCastShadow(!Plate&&(I<10||(Ferry&&I<18)));
        M->RegisterComponent();
    }
    B.Giant=MoveTemp(R);
    for(int I=0;I<4;++I)B.Limb[I]=B.Giant->Part[I+4].Get();
    B.Core=B.Giant->Part[1].Get();
    return true;
}
void ResetPlates(FRig& R)
{
    if(R.Davit){WakeEngines::Reset(R);return;}
    if(R.Drive.Kind==EKind::Marshal){GlassMarshal::Reset(R);return;}
    for(int I=0;I<Marks;++I){
        R.Lanes[I]={};
        if(auto* M=R.Part[Assembly::Plates+I].Get())M->SetVisibility(false);
    }
}
void Reveal(AField& F,FHostile& B)
{
    auto& R=*B.Giant;
    for(int I=0;I<Marks;++I){
        const auto& L=R.Lanes[I];
        auto* M=R.Part[Assembly::Plates+I].Get();
        if(!M||!L.Present)continue;
        M->SetVisibility(true);
        M->SetWorldLocationAndRotation(L.Floor+FVector(0,0,2),R.Frame.Rotation());
        M->SetWorldScale3D(FVector(L.Mark.Radius/100.,L.Mark.Radius/100.,.83));
        if(F.OutputCab.Applied.Flash>25)
            F.Flare(L.Floor+FVector(0,0,17),L.Mark.Safe?FLinearColor(.1f,1.8f,1.55f):FLinearColor(2.33f,.65f,.25f),
                40,.2f,2,1.36f,true);
    }
}
void Pose(AField& F,FHostile& B,float Dt,float Speed)
{
    if(B.Giant->Davit){WakeEngines::Animate(F,B,Dt,Speed);return;}
    if(B.Giant->Drive.Kind==EKind::Marshal){GlassMarshal::Animate(F,B,Dt,Speed);return;}
    auto& R=*B.Giant;auto& D=R.Drive;
    const double Target=((D.Live?B.Lock:F.GetActorLocation())-B.Pos).Rotation().Yaw;
    B.Turn=Dt<=0?float(Target):FMath::FixedTurn(B.Turn,float(Target),Dt*238.f);
    B.Lift=0;
    B.Actor->SetActorLocationAndRotation(B.Pos,FRotator(0,B.Turn,0));
    Assembly::Fit(F,B,R,Dt);
    R.Cycle=FMath::Fmod(R.Cycle+Dt*Speed*1.60f,360.f);
    const float Heat=D.Live?FMath::Clamp(1.f-B.Wind/FMath::Max(.01f,B.WindMax),0.f,1.f):0.f;
    R.Filter=FMath::FInterpTo(R.Filter,D.Live?.56f+.44f*Heat:0.f,Dt,D.Live?6.f:9.f);
    R.Landing=FMath::FInterpTo(R.Landing,D.Exposed>0?1.f:0.f,Dt,10.f);
    const double Strike=FMath::Sin(FMath::Clamp(B.Strike/.54f,0.f,1.f)*UE_PI);
    const Assembly::FMount Mount{R};
    if(D.Kind==EKind::Ferry)Assembly::Deck(R,Mount,R.Filter,Strike,R.Landing);
    else Assembly::Kite(R,Mount,R.Filter,Strike,R.Landing);
    Assembly::Paint(R,Heat,B.Flash);
    if(D.Live)for(int I=0;I<Marks;++I){
        const auto& L=R.Lanes[I];if(!L.Present)continue;
        if(auto* M=R.Part[Assembly::Plates+I].Get()){
            if(!L.Mark.Safe)M->SetWorldRotation(FRotator(0,R.Frame.Rotation().Yaw+Heat*135.,0));
            M->SetWorldScale3D(FVector(L.Mark.Radius/100.,L.Mark.Radius/100.,.58+.65*Heat));
        }
    }
}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    if(B.Giant->Davit)return WakeEngines::Sample(B,Slot);
    if(B.Giant->Drive.Kind==EKind::Marshal)return GlassMarshal::Sample(B,Slot);
    const auto& R=*B.Giant;
    const bool Ferry=R.Drive.Kind==EKind::Ferry;
    const float Scale=FMath::Clamp(float(FMath::Min(R.Size.Z,R.Size.Y)),.57f,1.f);
    const int Hot=Assembly::Hot(R);
    auto Site=[&](int I,double X){
        auto* Part=R.Part[I].Get();
        return Part?Part->GetComponentTransform().TransformPosition(FVector(X,0,0)):B.At(106);
    };
    if(Slot==3)return {Site(Hot,14.),Scale*(Ferry?26.f:25.f),true};
    if(Slot==2)return {Site(5-Hot,12.),Scale*24.f,false};
    if(Slot==1)return {Site(1,Ferry?16.:6.),Scale*(Ferry?46.f:31.f),false};
    if(Slot==0)return {Site(0,16.),Scale*(Ferry?60.f:48.f),false};
    const int I=Slot==4?0:1;
    if(Ferry)return {Site(8+I,0.),Scale*31.f,false};
    const auto* Wing=R.Part[4+I].Get();
    const auto V=Wing?Wing->GetComponentTransform().TransformPosition(FVector(-12,I?57:-57,18)):B.At(146);
    return {V,Scale*34.f,false};
}
}

