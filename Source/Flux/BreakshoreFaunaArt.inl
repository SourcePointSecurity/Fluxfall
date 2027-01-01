// Local coordinates are centimetres relative to each articulated part. The
// same transforms drive both the visible model and its target samples.
namespace Bodywork
{
enum EFinish : int { Hide,Plate,Edge,Under,Flare };
struct FBrush
{
    FProcMeshSection Sections[2];
    FColor Dyes[5];
    int Steps=9,Id=0;

    FBrush(int Species,int Paint,bool Low)
    {
        static constexpr uint32 Colors[4][4]={
            {0x09546b,0x16acaa,0xf2deb3,0x122e43},
            {0x582934,0xe35d28,0xffcb64,0x321d3c},
            {0x273e53,0x7599bd,0xd8fcff,0x102638},
            {0x463e76,0x8a72cb,0x8ef2ec,0x1f2350}
        };
        Id=Species;Steps=Low?6:10;
        for(int I=0;I<4;++I){
            const uint32 V=Colors[Id-Slipfin][I];
            auto Pigment=FLinearColor::FromSRGBColor({uint8(V>>16),uint8(V>>8),uint8(V)});
            Pigment*=float(.92+.076*((Paint+2*I)%4));
            Dyes[I]=Pigment.ToFColor(false);
            Dyes[I].A=uint8(I==Edge?104:I==Under?64:24);
        }
        Dyes[Flare]=FColor::White;
        for(auto& S:Sections)S.bEnableCollision=false;
    }
    void Triangle(FVector A,FVector B,FVector C,FVector Inside,int Dye)
    {
        FVector N=((C-A)^(B-A)).GetSafeNormal();
        if(N.IsNearlyZero())return;
        if((N|(A-Inside))<0.){Swap(B,C);N=-N;}
        auto& S=Sections[Dye==Flare?1:0];
        const uint32 Start=uint32(S.ProcVertexBuffer.Num());
        const auto Tangent=(B-A).GetSafeNormal();
        for(const auto& P:{A,B,C}){
            auto& V=S.ProcVertexBuffer.AddDefaulted_GetRef();
            V.Position=P;V.Normal=N;V.Tangent=FProcMeshTangent(Tangent,false);
            V.Color=Dyes[Dye];V.UV0=FVector2D((P|Tangent)/41.,(P|(N^Tangent))/41.);
            S.SectionLocalBox+=P;
        }
        S.ProcIndexBuffer.Append({Start,Start+1u,Start+2u});
    }
    void Frustum(FVector A,FVector B,double R,double Tip,int Dye,int Sides=6)
    {
        const auto Axis=(B-A).GetSafeNormal();
        const auto U=(Axis^(FMath::Abs(Axis.Z)>.76?FVector::RightVector:FVector::UpVector)).GetSafeNormal();
        const auto V=Axis^U;
        auto Ray=[&](int J){
            const double T=J*UE_DOUBLE_PI*2./Sides;
            return U*FMath::Cos(T)+V*FMath::Sin(T);
        };
        const auto Center=(A+B)*.5;
        for(int J=0;J<Sides;++J){
            const auto P=Ray(J),Q=Ray(J+1);
            const auto X=A+P*R,Y=A+Q*R,L=B+P*Tip,M=B+Q*Tip;
            Triangle(X,Y,M,Center,Dye);Triangle(X,M,L,Center,Dye);
            Triangle(X,Y,A,Center,Dye);Triangle(L,M,B,Center,Dye);
        }
    }
    void Pod(FVector P,FVector Radius,int Dye,int Segments=0)
    {
        const int N=Segments?Segments:Steps;
        auto Point=[&](int I,int J){
            const double A=2.*UE_DOUBLE_PI*I/N,H=(double(J)/5.-.5)*UE_DOUBLE_PI;
            return P+FVector(FMath::Cos(A)*FMath::Cos(H),FMath::Sin(A)*FMath::Cos(H),FMath::Sin(H))*Radius;
        };
        for(int J=0;J<5;++J)for(int I=0;I<N;++I){
            if(J>0)Triangle(Point(I,J),Point(I+1,J),Point(I+1,J+1),P,Dye);
            if(J<4)Triangle(Point(I,J),Point(I+1,J+1),Point(I,J+1),P,Dye);
        }
    }
    void Blade(FVector A,FVector B,FVector C,double Thickness,int Dye)
    {
        const auto N=((B-A)^(C-A)).GetSafeNormal()*Thickness;
        const auto Mid=(A+B+C)/3.;
        Triangle(A+N,B+N,C+N,Mid,Dye);Triangle(A-N,B-N,C-N,Mid,Dye);
        const FVector V[]={A,B,C,A};
        for(int J=0;J<3;++J){
            Triangle(V[J]-N,V[J]+N,V[J+1]+N,Mid,Dye);
            Triangle(V[J]-N,V[J+1]+N,V[J+1]-N,Mid,Dye);
        }
    }
    void Make(int Part)
    {
        const bool Fish=Id==Slipfin,Moth=Id==Embermoth,Bull=Id==Rimehorn;
        const double S=Part%2?1.:-1.;
        if(Part==Core){
            Pod({0,0,0},Bull?FVector(56,42,46):Moth?FVector(39,27,31):
                Fish?FVector(56,27,23):FVector(45,53,31),Hide);
            Pod({-2,0,-13},Bull?FVector(51,37,31):FVector(41,24,18),Under);
            for(int J=0;J<3;++J){
                const double D=Bull?39.:Moth?25.:Fish?16.:23.;
                Pod({18.-J*21.,0,D-J*2.},{18.,Bull?38.:Fish?20.:27.,9.},J==1?Edge:Plate,6);
            }
            if(Bull)for(int J=0;J<4;++J)
                Frustum({24.-J*19.,0,39.},{14.-J*20.,0,68.-5.*J},9.,1.8,Edge);
            if(!Fish&&!Moth&&!Bull)for(int J:{-1,1}){
                Frustum({-17,J*16.,19},{-24,J*28.,49},5.,3.8,Edge);
                Pod({-24,J*28.,49},{5,5,8},Flare,6);
            }
        }else if(Part==Face){
            Pod({0,0,0},Bull?FVector(36,37,30):FVector(25,26,20),Plate);
            if(Bull)Pod({15,0,-17},{29,28,15},Under,8);
            for(int J:{-1,1}){
                Frustum({4,J*11.,-7.},{25,J*21.,-18.},5.,2.,Edge);
                if(Moth){
                    Frustum({5,J*11.,10.},{31,J*29.,51.},2.7,1.4,Under);
                    Pod({31,J*29.,51.},{4,4,6},Flare,6);
                }else if(Fish)Blade({0,J*16.,0.},{-6,J*28.,11.},{-31,J*56.,9.},2.,Edge);
            }
        }else if(Part==Eye){
            const double D=Bull?20.:Moth?17.:15.;
            Pod({-5,0,0},{D*.86,D*1.19,D*1.17},Under);
            Pod({3,0,0},{D*.76,D,D*.97},Flare);
            Frustum({12,0,0},{16,0,0},D*.43,D*.41,Hide,8);
            Pod({17,-2,3},{2,4,3},Edge,6);
        }else if(Part==Tail){
            if(Bull){
                Frustum({0,0,0},{-31,0,-24},8.,4.,Hide);
                Pod({-33,0,-26},{9,8,12},Edge,6);
            }else if(Moth){
                Pod({-13,0,-2},{34,21,19},Under,8);
                for(int J=0;J<4;++J)Frustum({-13.-8.*J,0,-2},{-17.-8.*J,0,-2},
                    22.-2.*J,20.-2.*J,J==3?Flare:Plate,8);
            }else{
                Frustum({0,0,0},{-57,0,2},18.,5.,Plate);
                for(int J:{-1,1})Blade({-18,0,0},{-57,0,2},{-84,J*32.,11},2.8,J==1?Edge:Plate);
                Frustum({-36,0,11},{-77,0,7},3.6,2.3,Flare);
            }
        }else if(Bull){
            if(Part==LeftWing||Part==RightWing){
                Pod({-1,S*7.,0},{24,16,25},Plate,8);
                Frustum({0,S*8.,7.},{19,S*32.,39.},12.,4.,Edge);
            }else if(Part==LeftClaw||Part==RightClaw){
                Frustum({0,0,0},{24,S*18.,22.},14.,10.,Plate);
                Frustum({24,S*18.,22.},{53,S*14.,53.},10.,1.1,Edge);
                Frustum({21,S*15.,22.},{41,S*13.,44.},4.,2.,Flare);
            }else{
                Frustum({0,0,0},{-7,S*5.,-32},13.,11.,Hide);
                Pod({-5,S*6.,-28},{16,14,13},Plate,6);
                Frustum({-7,S*5.,-32},{7,S*6.,-65},9.,7.,Edge);
                Pod({9,S*6.,-69},{19,14,10},Under,7);
            }
        }else if(Part==LeftWing||Part==RightWing){
            const double Span=Moth?104.:Fish?99.:67.;
            const FVector Tip(Fish?-43.:Moth?37.:-24.,S*Span,Moth?19.:9.);
            const FVector A(24,0,0),B(-38,0,0),Elbow(Moth?51.:8.,S*Span*.57,12.);
            Blade(A,Elbow,Tip,3.1,Plate);
            Blade(A,B,Tip,3.2,Hide);
            Blade(B,Tip,{-56,S*Span*.57,1.},2.3,Plate);
            Frustum(A,Elbow,6.,4.,Edge);
            Frustum(Elbow,Tip,4.,1.3,Edge);
            Frustum(B,Tip,3.1,1.4,Under);
            if(Moth){
                Pod({7,60.*S,12},{18,17,4},Under,8);
                Pod({7,60.*S,16},{13,12,3},Edge,8);
                Pod({7,60.*S,18},{7,7,3},Flare,6);
            }else if(Fish){
                for(int J=0;J<3;++J)
                    Frustum({11.-J*11.,16.*S,5.},{-11.-J*12.,(61.-J*7.)*S,10.},2.,.9,Edge);
            }else Frustum(Elbow,Elbow+FVector(5.,S*47.,57.),6.,2.,Flare);
        }else if(Part==LeftFin||Part==RightFin){
            Blade({13,0,0},{-45,0,0},{-48,S*(Moth?74.:54.),6.},3.,Plate);
            Frustum({13,0,0},{-48,S*(Moth?74.:54.),6.},4.3,1.2,Edge);
            if(Moth)Pod({-29,S*31.,6.},{9,9,4},Flare,6);
        }else if(Part==LeftFoot||Part==RightFoot){
            if(Flying(Id)){
                Frustum({0,0,0},{-13,S*14.,-13},5.,3.,Under);
                Frustum({-13,S*14.,-13},{-4,S*14.,-27},4.,.9,Edge);
            }else{
                for(int J=0;J<3;++J){
                    const double X=21.-J*21.;
                    Frustum({X,0,0},{X-14.,S*21.,-26.},6.,5.,Plate);
                    Frustum({X-14.,S*21.,-26.},{X+11.,S*39.,-43.},5.,1.,Edge);
                }
            }
        }else{
            const double Long=Id==Forkfin?68.:34.;
            Frustum({0,0,0},{Long*.73,S*18.,-6.},9.,6.,Plate);
            Frustum({Long*.73,S*18.,-6.},{Long,S*12.,7.},6.,2.,Edge);
            Pod({Long,S*12.,7.},{5.,5.,6.},Flare,6);
            if(Id==Forkfin)Frustum({Long*.44,S*11.,0},{Long*.81,S*21.,33.},5.,1.2,Flare);
        }
    }
};
static FLinearColor Ink(int Id)
{
    if(Id==Slipfin)return {.129f,2.16f,1.93f};
    if(Id==Embermoth)return {3.66f,.746f,.084f};
    if(Id==Rimehorn)return {.36f,1.38f,2.92f};
    return {1.51f,.485f,2.98f};
}
static FVector WorldPoint(const FHostile& B,int Part,FVector Local=FVector::ZeroVector)
{
    const auto& R=*B.Maneuver.Coastal;
    const FVector P=R.Local[Part].TransformPosition(Local);
    return B.At(85)+FRotator(0,B.Turn,0).RotateVector(P*B.Scale);
}
}

bool Bind(FHostile& B,int Id,int Paint,bool Low)
{
    if(!Valid(Id)||!IsValid(B.Actor)||!B.Actor->GetRootComponent()||B.Maneuver.Coastal)return false;
    auto* Glaze=FluxSilver::Gear();
    auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Glaze||!Signal)return false;
    auto* Lamp=UMaterialInstanceDynamic::Create(Signal,B.Actor);
    if(!Lamp)return false;
    Lamp->SetVectorParameterValue(TEXT("Color"),Bodywork::Ink(Id));
    auto R=MakeShared<FRig>();
    R->Species=Id;R->Low=Low;R->Light=Lamp;
    auto Undo=[&](){
        for(auto& Ref:R->Mesh)if(auto* M=Ref.Get())M->DestroyComponent();
        return false;
    };
    for(int Part=0;Part<Parts;++Part){
        Bodywork::FBrush Maker(Id,Paint,Low);
        Maker.Make(Part);
        if(Maker.Sections[0].ProcIndexBuffer.IsEmpty())return Undo();
        auto* M=NewObject<UProceduralMeshComponent>(B.Actor);
        R->Mesh[Part]=M;
        M->SetupAttachment(B.Actor->GetRootComponent());
        M->SetMobility(EComponentMobility::Movable);
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetReceivesDecals(false);
        M->SetCastShadow(!Low&&Part<=Tail);
        for(int I=0;I<2;++I){
            const auto& Section=Maker.Sections[I];
            if(Section.ProcIndexBuffer.IsEmpty())continue;
            M->SetProcMeshSection(I,Section);
            M->SetMaterial(I,I?static_cast<UMaterialInterface*>(Lamp):Glaze);
            R->Triangles+=Section.ProcIndexBuffer.Num()/3;
        }
        M->RegisterComponent();
        if(!M->IsRegistered())return Undo();
    }
    B.Maneuver.Coastal=R;
    B.Core=R->Mesh[Eye].Get();
    Pose(B,{});
    return true;
}

void Pose(FHostile& B,const FluxLife::FFrame& Frame)
{
    auto& R=*B.Maneuver.Coastal;
    const int Id=R.Species;
    const bool Bull=Id==Rimehorn,Air=Flying(Id),Moth=Id==Embermoth;
    const double W=Frame.Wind,Q=Frame.Shot;
    const double Flap=FMath::Sin(Frame.Age*(Moth?23.:7.2)+B.Maneuver.Style);
    const double Stride=FMath::Clamp(double(Frame.Speed)/250.,0.,1.);
    const double Gait=Frame.Phase;
    const double Bank=12.*Frame.Lean;
    const double Lean=Air?Bank:0.;
    const double Tilt=FMath::Clamp(double(Frame.Pitch)*.29,-9.,9.);
    const double Z=Air?Flap*(Moth?4.:7.):(Bull?-1.:-37.)+Stride*3.*FMath::Cos(Gait*2.)-W*5.;
    auto Apply=[&](int K,FVector Point,double Pitch=0.,double Yaw=0.,double Roll=0.){
        R.Local[K]=FTransform(FRotator(Pitch,Yaw,Roll),Point);
        if(auto* P=R.Mesh[K].Get())P->SetRelativeTransform(R.Local[K]);
    };
    const double X=Bull?44.:Moth?29.:36.;
    Apply(Core,{-5.-Q*6.,0.,Z},Tilt*.3,0.,Lean);
    Apply(Face,{X-Q*5.,0.,Z+6.-W*3.},Tilt-(Bull?W*21.:0.),0.,Lean);
    Apply(Eye,{X+(Bull?31.:22.)-Q*7.,0.,Z+(Bull?17.:10.)-W*4.},Tilt,0.,Lean);
    Apply(Tail,{-39.,0.,Z},Tilt*.4+Flap*7.,Flap*(Id==Slipfin?22.:7.),Lean);
    for(int I=0;I<2;++I){
        const double S=I?1.:-1.;
        if(Bull){
            Apply(LeftWing+I,{9,S*33.,Z+14.},W*15.,0.,S*W*13.);
            Apply(LeftClaw+I,{39.-Q*7.,S*24.,Z+6.-W*5.},-W*37.+Q*18.,S*(8.+W*11.),0.);
            for(int J=0;J<2;++J){
                const double U=(J?1.:-1.)*S;
                const double Step=FMath::Sin(Gait)*U*Stride;
                const double Lift=FMath::Max(0.,FMath::Cos(Gait)*U)*Stride;
                Apply((J?LeftFoot:LeftFin)+I,{(J?21.:-32.)+Step*11.,S*23.,-5.+Lift*24.},Step*12.);
            }
        }else{
            const double Beat=Air?(Moth?Flap*41.:Flap*19.)-8.:W*31.+Flap*4.;
            Apply(LeftWing+I,{0,S*13.,Z+2.},Tilt,S*(W*18.+Q*8.),Lean-S*Beat);
            Apply(LeftFin+I,{-26,S*14.,Z+3.},Tilt,-S*W*13.,Lean-S*Beat*.67);
            const double Step=Air?Flap:FMath::Sin(Gait)*Stride;
            Apply(LeftFoot+I,{Air?0.:5.+Step*S*11.,S*(Air?10.:27.),Z-(Air?7.:2.)},Step*S*9.);
            Apply(LeftClaw+I,{17.-Q*13.,S*16.,Z-3.},Tilt+W*16.,S*(W*22.-Q*7.),Lean);
        }
    }
    if(auto* Ink=R.Light.Get()){
        const auto Dye=Bodywork::Ink(Id);
        const auto Bright=FMath::Lerp(Dye,FLinearColor(3.71f,1.31f,.31f),float(W));
        Ink->SetVectorParameterValue(TEXT("Color"),Bright*float(.71+.82*W+.56*Q+.45*Frame.Hit));
    }
}
FVector Body(const FHostile& B){return Bodywork::WorldPoint(B,Core);}
FVector Lens(const FHostile& B){return Bodywork::WorldPoint(B,Eye,FVector(4,0,0));}
FVector Port(const FHostile& B,int Side)
{
    if(!Side)return Bodywork::WorldPoint(B,Face,FVector(27.,0.,-6.));
    const int Id=B.Maneuver.Coastal->Species;
    const double X=Id==Forkfin?68.:Id==Rimehorn?53.:34.;
    return Bodywork::WorldPoint(B,Side<0?LeftClaw:RightClaw,FVector(X,Side*12.,Id==Rimehorn?53.:7.));
}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    const int Id=B.Maneuver.Coastal->Species;
    const bool Bull=Id==Rimehorn;
    const float Size=B.Scale;
    if(Slot==3)return {Lens(B),Size*(Bull?22.f:18.f),true};
    if(Slot==1)return {Body(B),Size*(Bull?43.f:Id==Forkfin?38.f:29.f),false};
    if(Slot==0)return {Bodywork::WorldPoint(B,Tail,FVector(-12.,0.,0.)),Size*(Bull?23.f:20.f),false};
    if(Slot==2)return {Bodywork::WorldPoint(B,Face),Size*(Bull?30.f:21.f),false};
    const double S=Slot%2?1.:-1.;
    const int Part=FMath::Clamp(Slot,4,int(Parts)-1);
    FVector Offset=FVector::ZeroVector;
    float Radius=18.f;
    if(Slot<6){Offset=FVector(-3.,S*(Bull?8.:Id==Forkfin?37.:49.),7.);Radius=Bull?22.f:26.f;}
    else if(Slot<8){Offset=Bull?FVector(0.,S*7.,-31.):FVector(-23.,S*23.,4.);Radius=Bull?20.f:15.f;}
    else if(Slot<10)Offset=FVector(0.,S*7.,Bull?-32.:-15.);
    else{Offset=FVector(Id==Forkfin?44.:23.,S*12.,Bull?21.:-3.);Radius=Bull?15.f:12.f;}
    return {Bodywork::WorldPoint(B,Part,Offset),Size*Radius,false};
}
