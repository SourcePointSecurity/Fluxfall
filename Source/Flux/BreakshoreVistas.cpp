#include "BreakshoreVistas.h"
#include "BreakshoreLandmarks.h"
#include "BreakshoreVistaRules.h"
#include "Fathom.h"
#include "Field.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace BreakshoreVista
{
namespace Artisan
{
struct FEnamel
{
    FColor Dark,Mid,Edge,Lens;
};
// Linear vertex pigments. Alpha is the backlight channel in M_Galleria.
static const FEnamel Dyes[]={
    {{5,12,24,1},{7,57,101,4},{198,132,48,14},{127,238,247,55}},
    {{24,8,8,2},{153,38,12,4},{240,165,57,15},{255,212,113,50}},
    {{7,25,19,2},{11,84,48,6},{146,178,68,12},{212,244,156,45}},
    {{18,12,36,2},{67,25,129,5},{187,100,174,16},{230,196,255,57}},
    {{6,20,27,2},{11,117,131,5},{167,198,187,14},{221,248,210,56}},
    {{34,17,7,1},{126,63,18,5},{255,191,67,11},{248,232,162,47}},
    {{12,18,42,1},{29,61,148,5},{142,191,246,16},{199,227,255,55}},
    {{32,9,30,1},{128,45,96,4},{235,143,74,13},{250,208,144,51}}};
static_assert(UE_ARRAY_COUNT(Dyes)==8);

// Fixed topology. Only positions and normals change after installation.
// No mesh owns a physics body, material instance or world-space light.
struct FBatch
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    bool Created=false;
    void Face(const FVector& A,const FVector& B,const FVector& C,FColor Ink,bool Two=true){
        const FVector Normal=((B-A)^(C-A)).GetSafeNormal();
        const int Base=Points.Num();
        Points.Add(A);Points.Add(C);Points.Add(B);
        for(int I=0;I<3;++I)Normals.Add(Normal);
        if(Created)return;
        for(int I=0;I<3;++I){Colors.Add(Ink);Indices.Add(Base+I);}
        UV.Add(FVector2D(.1,.1));UV.Add(FVector2D(.8,.1));UV.Add(FVector2D(.1,.8));
        if(Two){Indices.Add(Base+2);Indices.Add(Base+1);Indices.Add(Base);}
    }
    void Panel(FVector A,FVector B,FVector C,FVector D,FColor Ink,bool Two=true){
        Face(A,B,C,Ink,Two);Face(A,C,D,Ink,Two);
    }
    bool Mount(AActor* Host,UMaterialInterface* Surface,FName Label,float Cull){
        if(Points.IsEmpty()||Colors.Num()!=Points.Num()||Points.Num()>6900)return false;
        auto* Part=NewObject<UProceduralMeshComponent>(Host);
        Part->SetupAttachment(Host->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);Part->SetReceivesDecals(false);
        Part->SetVisibleInRayTracing(false);
        if(Cull>0.f)Part->SetCullDistance(Cull);
        Part->SetMaterial(0,Surface);Part->ComponentTags.Add(Label);
        Part->CreateMeshSection(0,Points,Indices,Normals,UV,Colors,{},false);
        Part->RegisterComponent();
        if(!Part->IsRegistered()){Part->DestroyComponent();return false;}
        Mesh=Part;Created=true;
        Colors.Empty();Indices.Empty();UV.Empty();
        return true;
    }
    void Begin(){Points.Reset();Normals.Reset();}
    void Send(){
        auto* Part=Mesh.Get();
        if(!Part||!Created)return;
        const auto* Data=Part->GetProcMeshSection(0);
        if(Data&&Data->ProcVertexBuffer.Num()==Points.Num())Part->UpdateMeshSection(0,Points,Normals,{},{},{});
    }
};

// Enamel insets attach immediately outside the existing gate's +/-118 cm
// steel envelope. Both posts stay inside each 210 cm wide solid silhouette.
static void Gate(FBatch& Art,const FDesign& Design,double Spin,double Swing)
{
    const auto& D=Dyes[Design.Paint];
    const double H=715.+(Design.Id%3)*73.;
    for(int Side:{-1,1})for(int Front:{-1,1}){
        const FVector Center(2370.+Front*120.,Side*737.,H*.547);
        auto P=[&](double X,double Y,double Z=0.){return Center+FVector(Front*Z,Front*X,Y);};
        auto Bar=[&](double X0,double Y0,double X1,double Y1,double Wide,double Z,FColor Ink){
            const double L=std::hypot(X1-X0,Y1-Y0);
            if(L<=.001)return;
            const double X=(Y1-Y0)*Wide/(2*L),Y=(X0-X1)*Wide/(2*L);
            Art.Panel(P(X0+X,Y0+Y,Z),P(X1+X,Y1+Y,Z),P(X1-X,Y1-Y,Z),P(X0-X,Y0-Y,Z),Ink);
        };
        // A swallowtail hangs below the shield. The lateral edge catches the gust last.
        auto Ribbon=[&](int N,double Across){
            const double U=N/6.;
            const double Flex=U*Swing*Side;
            return P(59.*Across+49.*Flex,-68.-U*125.+U*U*(28.*(1.-FMath::Abs(Across))+8.*Flex),
                1.1+U*(14.+11.*std::sin(Spin*2.+Across+4.*U)));
        };
        for(int J=0;J<6;++J)for(int I=0;I<6;++I){
            const double X=I/3.-1.,Y=(I+1)/3.-1.;
            Art.Panel(Ribbon(J,X),Ribbon(J,Y),Ribbon(J+1,Y),Ribbon(J+1,X),
                I==0||I==5?D.Edge:J==3||J==4?D.Dark:D.Mid);
        }
        auto Rim=[&](double A,double R,double Z){return P(R*std::cos(A),R*std::sin(A),Z);};
        for(int I=0;I<24;++I){
            const double A=I*Tau/24.,B=(I+1)*Tau/24.;
            Art.Face(P(0.,0.,4.2),Rim(A,85.,4.2),Rim(B,85.,4.2),D.Dark);
            Art.Panel(Rim(A,78.,6.),Rim(A,91.,2.),Rim(B,91.,2.),Rim(B,78.,6.),I%6?D.Edge:D.Lens);
            if(I%3)Art.Panel(Rim(A,52.,5.4),Rim(A,60.,6.),Rim(B,60.,6.),Rim(B,52.,5.4),D.Mid);
        }
        for(int I=0;I<Design.Teeth;++I){
            const double A=I*Tau/Design.Teeth+Spin*Side;
            Art.Face(Rim(A-.093,74.,7.),Rim(A+.093,74.,7.),Rim(A,59.,7.),I?D.Edge:D.Lens);
        }
        auto Stroke=[&](double X,double Y,double U,double V){Bar(X,Y,U,V,9.5,8.5,D.Lens);};
        // The mark stays upright even while the brass timing ring turns.
        switch(Design.Carving){
        case Star:case Compass:
            for(int I=0;I<(Design.Carving==Star?5:4);++I){
                const double A=I*Tau/(Design.Carving==Star?5.:4.)+Tau*.25;
                Art.Face(Rim(A,46.,9.),Rim(A-.86,14.,9.),Rim(A+.86,14.,9.),D.Lens);
            }
            Stroke(-7.,0.,7.,0.);break;
        case Anchor:
            Stroke(0,36,0,-39);Stroke(-19,22,19,22);
            for(int Sign:{-1,1}){Stroke(0,-38,Sign*33,-12);Stroke(Sign*33,-12,Sign*34,1);}
            break;
        case Weir:
            for(int I:{-1,0,1}){Stroke(-33,19*I,0,10+19*I);Stroke(0,10+19*I,33,19*I);}
            break;
        case Leaf:
            Stroke(-25,-31,20,28);Stroke(-19,-19,-26,18);Stroke(-26,18,18,33);
            Stroke(18,33,26,-12);Stroke(26,-12,-19,-19);break;
        case Bridge:
            Stroke(-38,-14,38,-14);Stroke(-29,-26,-29,25);Stroke(29,-26,29,25);
            Stroke(-29,25,0,1);Stroke(0,1,29,25);break;
        case Coal:
            Stroke(-26,-20,-5,37);Stroke(-26,-20,0,-36);Stroke(0,-36,28,-17);
            Stroke(28,-17,23,18);Stroke(23,18,1,-5);break;
        case Bell:
            Stroke(-35,-18,35,-18);Stroke(-35,-18,-16,24);Stroke(-16,24,16,24);
            Stroke(16,24,35,-18);Stroke(-6,-31,6,-31);break;
        case Reed:
            for(int I:{-1,0,1})Stroke(I*11,-32,I*32,I?21:41);
            break;
        case Arch:
            for(int I:{-1,1}){Stroke(I*27,-31,I*27,15);Stroke(I*27,15,0,36);}
            Stroke(0,-31,0,8);break;
        case Moon:
            for(int I=0;I<10;++I){
                const double A=1.04+I*.426,B=A+.426;
                Art.Panel(Rim(A,41.,9.),Rim(B,41.,9.),P(16.+34.*std::cos(B),34.*std::sin(B),9.),
                    P(16.+34.*std::cos(A),34.*std::sin(A),9.),D.Lens);
            }
            break;
        default:
            for(int I:{-1,1}){Stroke(0,41,I*30,0);Stroke(I*30,0,0,-41);}
            Stroke(-6,0,6,0);break;
        }
    }
}

static void Flight(FBatch& Art,const FDesign& Design,double Time,double Wind,int Total)
{
    const auto& D=Dyes[Design.Paint];
    const FColor Pearl(211,214,203,8),Slate(21,29,41,3),Gold(229,141,29,14);
    for(int I=0;I<Total;++I){
        const auto B=Passage(Design,I,Time);
        const double C=std::cos(B.Heading),S=std::sin(B.Heading),Tilt=std::cos(B.Bank),Lean=std::sin(B.Bank);
        const FVector Origin(C*B.Radius,S*B.Radius,B.Height);
        const FVector Tangent(-S,C,0.),Out(C,S,0.);
        const FVector Wing=Out*Tilt+FVector::UpVector*Lean;
        const FVector Up=FVector::UpVector*Tilt-Out*Lean;
        auto P=[&](double X,double Y,double Z){
            return Origin+B.Size*(Tangent*X+Wing*Y+Up*(Z+B.Nod*X));
        };
        if(Design.Flight==Terns){
            const auto Tail=P(-96,0,6),Chest=P(11,0,-24),Brow=P(48,0,18),Bill=P(104,0,3);
            for(int Sign:{-1,1}){
                const auto Shoulder=P(22,Sign*29,0);
                Art.Face(Shoulder,Brow,Tail,Pearl);
                Art.Face(Tail,Chest,Shoulder,Pearl);
                Art.Face(Chest,Brow,Shoulder,Pearl);
                Art.Face(Brow,Bill,Shoulder,Gold);
                Art.Face(Shoulder,Bill,Chest,Gold);
                Art.Face(Tail,P(-151,Sign*52,16),P(-52,Sign*19,5),Slate);
                const double Inner=.13+B.Flap*.57,Outer=Inner-.34+.32*std::cos(15.3*Time+I*1.71+.46*(Design.Id%37));
                const double Elbow=109.*std::cos(Inner),Lift=109.*std::sin(Inner);
                const auto A=P(38,Sign*Elbow,Lift),E=P(-41,Sign*Elbow,Lift-9.);
                const auto Heel=P(-46,Sign*22,3);
                const double Reach=Elbow+129.*std::cos(Outer),High=Lift+129.*std::sin(Outer);
                Art.Panel(Shoulder,A,E,Heel,Pearl);
                Art.Panel(A,P(-47,Sign*(Reach-26.),High),P(-104,Sign*(Reach-47.),High-8.),E,Pearl);
                Art.Panel(P(-47,Sign*(Reach-26.),High),P(-113,Sign*Reach,High-4.),
                    P(-132,Sign*(Reach-17.),High-10.),P(-104,Sign*(Reach-47.),High-8.),Slate);
            }
        }else if(Design.Flight==Gliders){
            // Tensioned cloth with a bowed leading edge, vents and a suspended keel.
            for(int Side:{-1,1}){
                auto SailPoint=[&](int U,int V){
                    const double A=U/7.,Hem=V*(.96+.035*std::sin(Time*2.31+I+A+Wind));
                    return P(341.-A*662.-Hem*(511.-332.*A),Side*A*676.,
                        95.+123.*std::sin(A*2.95)-56.*Hem+A*46.*B.Flap);
                };
                for(int J=0;J<7;++J){
                    const auto A=SailPoint(J,0),E=SailPoint(J+1,0),G=SailPoint(J+1,1),H=SailPoint(J,1);
                    Art.Panel(A,E,G,H,J==1||J==5?D.Edge:J==4?D.Dark:D.Mid);
                    Art.Panel(A,E,E-Up*17.,A-Up*17.,D.Lens);
                    if(J==3)Art.Face(P(-25.,0.,-155.),G,H,D.Dark);
                }
                Art.Face(P(301.,0.,60.),P(-85.,0.,-165.),P(-132.,Side*89.,66.),D.Edge);
                Art.Face(P(-85.,0.,-165.),P(-367.,0.,-14.),P(-132.,Side*89.,66.),D.Dark);
            }
        }else if(Design.Flight==Balloons){
            // Twelve sewn gores taper into a cable basket below the buoyant envelope.
            constexpr double Radius[]={43.,354.,424.,316.,108.};
            constexpr double Lift[]={545.,387.,93.,-191.,-431.};
            auto Gores=[&](int A,int H){
                const double T=Tau*A/12.;
                return P(std::cos(T)*Radius[H],std::sin(T)*Radius[H],Lift[H]);
            };
            for(int J=0;J<12;++J){
                for(int Row=0;Row<4;++Row)
                    Art.Panel(Gores(J,Row),Gores(J+1,Row),Gores(J+1,Row+1),Gores(J,Row+1),
                        Row==0||Row==3?D.Edge:J%3==1?D.Mid:J%3==2?D.Lens:D.Dark);
                Art.Face(Gores(J,0),Gores(J+1,0),P(0.,0.,545.),D.Lens);
                Art.Face(Gores(J,4),Gores(J+1,4),P(0.,0.,-431.),D.Edge);
            }
            for(int J=0;J<4;++J){
                auto Basket=[&](int A,int H){
                    const double Angle=Tau*A/4.;
                    const double R=H?129.:107.;
                    return P(R*std::cos(Angle)+26.*B.Flap,R*std::sin(Angle),H?-657.:-780.);
                };
                Art.Panel(Basket(J,0),Basket(J+1,0),Basket(J+1,1),Basket(J,1),D.Dark);
                const FVector Line=Gores(3*J,4),Latch=Basket(J,1);
                Art.Panel(Line,Line+Tangent*19.,Latch+Tangent*19.,Latch,D.Edge);
                Art.Panel(Line,Line+Wing*19.,Latch+Wing*19.,Latch,D.Edge);
            }
        }else{
            // Split-tail kites. The streamers lag behind the rigid bridle.
            const auto Nose=P(101.,0.,332.),Base=P(-110.,0.,-234.),Rib=P(134.,0.,42.);
            for(int Side:{-1,1}){
                const auto End=P(-53.,Side*328.,50.);
                Art.Face(Nose,Rib,End,D.Mid);
                Art.Face(Rib,Base,End,D.Edge);
                Art.Face(Nose,End,P(-80.,Side*347.,92.),D.Lens);
                auto Stripe=[&](int J,double Across){
                    const double U=J/12.;
                    const double A=I+U*8.6-Time*2.6+Wind;
                    return P(-110.-513.*U+63.*U*B.Flap,Side*(U*144.+Across)+U*116.*std::cos(A),
                        -234.-U*458.+80.*U*std::sin(A));
                };
                for(int J=0;J<12;++J)Art.Panel(Stripe(J,-17.),Stripe(J,17.),Stripe(J+1,17.),
                    Stripe(J+1,-17.),J%3?D.Mid:D.Lens);
            }
        }
    }
}
}

struct FDisplay
{
    Artisan::FBatch Medallion,Far;
    FDesign Plan;
    int Total=0;
    double Last=0.,Travel=0.,Swing=0.,Spin=0.,Near=0.;
    bool Sparse=false,Suspended=false;
};

TSharedPtr<FDisplay> Assemble(AActor* Owner,int District,int Climate,int Coast)
{
    const auto Plan=Design(District,Climate,Coast);
    const int Tier=FluxAir::Mode();
    BreakshoreLandmarks::Assemble(Owner,District,Climate,Coast,Tier);
    if(Plan.Id<0||!IsValid(Owner)||!Owner->GetRootComponent()||Tier<1||Tier>2||
       FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizon"))||
       FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizonKit"))||
       FParse::Param(FCommandLine::Get(),TEXT("ClearSky")))return nullptr;
    auto* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!Ink)return nullptr;
    auto Show=MakeShared<FDisplay>();
    Show->Plan=Plan;Show->Sparse=Tier==1;Show->Total=Plan.Fliers(Show->Sparse);
    Show->Spin=.13*District;
    Show->Swing=Sail(Plan,0.,1.,0.);
    Artisan::Gate(Show->Medallion,Plan,Show->Spin,Show->Swing);
    Artisan::Flight(Show->Far,Plan,0.,1.,Show->Total);
    if(!Show->Medallion.Mount(Owner,Ink,TEXT("BreakshoreGate"),8050.f))return nullptr;
    if(!Show->Far.Mount(Owner,Ink,TEXT("BreakshoreFlight"),0.f)){
        if(auto* Gate=Show->Medallion.Mesh.Get())Gate->DestroyComponent();
        return nullptr;
    }
    return Show;
}

void Advance(const TSharedPtr<FDisplay>& View,double Time,float Wind)
{
    if(!View)return;
    auto& S=*View;
    const double Elapsed=Time-S.Last;
    if(Elapsed<(S.Sparse?1./12.:1./24.)-1.e-6)return;
    S.Last=Time;
    auto* Gate=S.Medallion.Mesh.Get();
    if(!Gate||!S.Far.Mesh.IsValid())return;
    const auto* World=Gate->GetWorld();
    const auto* Controller=World?World->GetFirstPlayerController():nullptr;
    const auto* Player=Controller?Cast<AField>(Controller->GetPawn().Get()):nullptr;
    S.Suspended=Player&&Player->Tune[6]<=.5f;
    if(S.Suspended)return;
    const FVector Eye=Player?Player->GetActorLocation():FVector::ZeroVector;
    const double Distance=FVector::Dist2D(Eye,FVector(2370.,0.,0.));
    S.Travel+=Elapsed;
    S.Spin+=Elapsed*(.38+.25*Wind+.29*S.Near);
    // The cloth lifts as a runner passes through the gate. The filter
    // limits the motion even on a teleport or an abrupt direction change.
    const double Target=FMath::Clamp(1.-Distance/2100.,0.,1.);
    S.Near+=(Target-S.Near)*(1.-std::exp(-Elapsed*3.8));
    S.Swing=Sail(S.Plan,S.Travel,Wind,S.Near);
    if(Distance<8200.){
        S.Medallion.Begin();
        Artisan::Gate(S.Medallion,S.Plan,S.Spin,S.Swing);
        S.Medallion.Send();
    }
    S.Far.Begin();
    Artisan::Flight(S.Far,S.Plan,S.Travel,Wind,S.Total);
    S.Far.Send();
}

#if !UE_BUILD_SHIPPING
bool Inspect(const FDisplay* View,FStatus& Status)
{
    if(!View)return false;
    Status={};
    Status.District=View->Plan.Id;Status.Flight=View->Plan.Flight;
    Status.Travel=View->Travel;Status.Fliers=View->Total;Status.Palette=View->Plan.Paint;
    Status.Swing=View->Swing;Status.Suspended=View->Suspended;Status.Emblem=View->Medallion.Mesh;
    for(const auto* Batch:{&View->Medallion,&View->Far}){
        auto* Mesh=Batch->Mesh.Get();
        if(!Mesh||!Mesh->IsRegistered()||!Mesh->IsVisible()||Mesh->GetNumSections()!=1||!Mesh->GetMaterial(0)||
           Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Mesh->GetGenerateOverlapEvents())return false;
        const auto* Data=Mesh->GetProcMeshSection(0);
        if(!Data||Data->bEnableCollision||Data->ProcVertexBuffer.Num()!=Batch->Points.Num()||
           Data->ProcIndexBuffer.Num()%3!=0||Data->ProcIndexBuffer.Num()<90)return false;
        for(int I=0;I<Batch->Points.Num();++I){
            const auto& P=Batch->Points[I];
            if(P.ContainsNaN()||Batch->Normals[I].ContainsNaN()||
               !Data->ProcVertexBuffer[I].Position.Equals(P,.05))return false;
            if(Batch==&View->Medallion){
                const double Delta=FMath::Abs(P.X-2370.);
                if(Delta<119.||Delta>154.||FMath::Abs(FMath::Abs(P.Y)-737.)>101.||P.Z<156.||P.Z>582.)return false;
            }else if(P.Z<120.||P.Size2D()<15300.)return false;
        }
        Status.Triangles+=Data->ProcIndexBuffer.Num()/3;
        ++Status.MeshCount;
    }
    return Status.MeshCount==2&&Status.Triangles<3600;
}
#endif
}
