#include "Railhead.h"
#include "Galleria.h"
#include "RailArt.h"
#include "Field.h"
#include "ProceduralMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ExhibitLight.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Type.h"

namespace Railhead
{
namespace Signs
{
static const FLinearColor Warm(2.96f,.73f,.085f),Sea(.15f,2.73f,1.62f),Idle(.39f,.78f,1.22f);

template<class T>
T* Part(AActor* Owner)
{
    T* Mesh=NewObject<T>(Owner);
    Mesh->SetupAttachment(Owner->GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    return Mesh;
}
}
void FLine::Begin(AActor* Owner,FPlan&& Spec)
{
    Plan=MoveTemp(Spec);
    const int R=Plan.Region();
    const TCHAR* Routes[]={TEXT("leaf"),TEXT("oxide"),TEXT("codex"),TEXT("dusk")};
    const FLinearColor Display[]={{.38f,2.64f,1.18f},{.18f,2.31f,2.41f},{.32f,1.83f,3.41f},{3.4f,1.52f,.29f}};
    const FString Name=FString(TEXT("rail_"))+Routes[R]+TEXT("_");
    auto Create=[&](FString Item,const Longreach::FPort& Port,float End,int Cue=-1)
    {
        auto* Mesh=Signs::Part<UProceduralMeshComponent>(Owner);
        Mesh->SetRelativeLocationAndRotation(Port.At,FRotator(0,Port.Yaw,0));
        auto* MID=RailArt::Load(Mesh,Name+Item,Display[R],End,Cue>=0&&Cue<=2);
        if(Cue>=0)Signals[Cue]=MID;
        Sections+=Mesh->GetNumSections();
        Mesh->RegisterComponent();
        return Mesh;
    };
    if(Plan.Story.Num())for(const auto& Hall:Plan.Halls)
        Galleria::FitConcourse(Owner,Hall.At,Hall.Yaw,Plan.Id,FVector::Dist2D(Plan.Story[0].At,Hall.At)<2100.);
    for(auto& Mount:Plan.Doors)Create(TEXT("portal"),Mount,12800.f);
    for(auto& Mount:Plan.Facades)Create(TEXT("facade"),Mount,11600.f);
    Create(FString::Printf(TEXT("story%d"),Plan.Id%6),Plan.Story[0],7570.f);
    const FLinearColor Tone[]={{1.f,.93f,.74f},{1.f,.78f,.62f},{.72f,.92f,1.f},{1.f,.8f,.94f}};
    Showcase=FluxExhibit::Illuminate(Owner,Plan.Story[0].At,Plan.Story[0].Yaw,Tone[R],R==2?115.f:82.f);
    for(int I=0;I<2;++I)
    {
        Create(TEXT("landing"),Plan.Stations[I],12200.f,I+3);
        Towers[I]=Create(TEXT("beacon_lo"),Plan.Markers[I],20800.f);
    }
    Towers[2]=Create(TEXT("beacon"),Plan.Markers[0],8000.f);
    Towers[2]->SetVisibility(false);
    const Longreach::FPort Launch{Plan.Track.At(Run.Car(),0,1310),Plan.Track.Yaw};
    Cars[0]=Create(TEXT("car"),Launch,10000.f,0);
    Cars[1]=Create(TEXT("rotor"),Launch,10000.f,1);
    Cars[2]=Create(TEXT("car_lo"),Launch,29300.f,2);
    Cars[0]->SetVisibility(false);Cars[1]->SetVisibility(false);
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Lamp=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    if(Cube&&Lamp)for(int I=0;I<2;++I)
    {
        auto* Mesh=Signs::Part<UInstancedStaticMeshComponent>(Owner);
        Mesh->SetStaticMesh(Cube);
        auto* Paint=UMaterialInstanceDynamic::Create(Lamp,Owner);
        Mesh->SetMaterial(0,Paint);
        Mesh->SetCullDistances(6980,8130);
        Strip[I]=Mesh;Lights[I]=Paint;
        Mesh->RegisterComponent();
    }
    Shapes.Reserve(80);
    Animate(FVector::ZeroVector);
    Loop.Begin(Owner,248+R,Plan.Track.Start,.21f,12200.f);
}
void FLine::Animate(FVector Eye)
{
    const double A=FVector::DistSquared(Eye,Plan.Markers[0].At);
    const double B=FVector::DistSquared(Eye,Plan.Markers[1].At);
    const double Radius=Tall<0?4780.:5530.;
    int Best=A<B?0:1;
    if(Tall>=0&&FMath::Abs(FMath::Sqrt(A)-FMath::Sqrt(B))<460.)Best=Tall;
    if((Best?B:A)>Radius*Radius)Best=-1;
    if(Best!=Tall&&Towers[2].IsValid())
    {
        Tall=Best;
        if(Best>=0)
        {
            const auto& Marker=Plan.Markers[Best];
            Towers[2]->SetRelativeLocationAndRotation(Marker.At,FRotator(0,Marker.Yaw,0));
        }
        Towers[2]->SetVisibility(Best>=0);
        for(int I=0;I<2;++I)if(Towers[I].IsValid())Towers[I]->SetVisibility(I!=Tall);
    }
    const auto P=Plan.Track.At(Run.Car(),0,1310);
    const double Range=Close?6520.:5890.;
    const bool Show=FVector::DistSquared(P,Eye)<Range*Range;
    if(Show!=Close)
    {
        Close=Show;
        for(int I=0;I<3;++I)if(Cars[I].IsValid())Cars[I]->SetVisibility(Close==(I!=2));
    }
    const double Heading=Plan.Track.Yaw+Run.Heading();
    if(Close&&Cars[1].IsValid())
        Cars[1]->SetRelativeLocationAndRotation(P+FVector(0,0,310),FRotator(0,Heading+Angle,0));
    if(auto* Body=Cars[Close?0:2].Get())Body->SetRelativeLocationAndRotation(P,FRotator(0,Heading,0));
    const int Code=Run.Green()?2:(Run.Warning()||Run.Sweeping()?1:0);
    const bool Changed=Tint!=Code;
    if(Changed)
    {
        Tint=Code;
        const auto Color=Code==2?Signs::Sea:Code==1?Signs::Warm:Signs::Idle;
        for(auto& Cue:Signals)if(Cue.IsValid())Cue->SetVectorParameterValue(TEXT("Color"),Color);
        if(Lights[0].IsValid())Lights[0]->SetVectorParameterValue(TEXT("Color"),Color);
        if(Lights[1].IsValid())Lights[1]->SetVectorParameterValue(TEXT("Color"),Code==1?Signs::Sea:Color);
    }
    if(UntilNext>0&&!Changed)return;
    UntilNext=Run.Sweeping()?.025:.05;
    const auto Local=Plan.Track.Local(Eye);
    const bool Visible=FMath::Abs(Local.X)<9800&&FMath::Abs(Local.Y)<7690;
    for(auto& Part:Strip)if(Part.IsValid()&&Part->IsVisible()!=Visible)Part->SetVisibility(Visible);
    if(!Visible)return;
    Mark(Eye,false);
    Mark(Eye,true);
}
// Each batch keeps a fixed count throughout the pass. Nothing is spawned
// on a hit, and no collision query is performed for decorative particles.
void FLine::Mark(FVector Eye,bool Motion)
{
    auto* Mesh=Strip[Motion?1:0].Get();
    if(!Mesh)return;
    Shapes.Reset();
    const auto& Lane=Plan.Track;
    const double Time=Run.Time;
    auto Piece=[&](double X,double Y,double Z,double L,double W,double H,double Yaw=0.,double Pitch=0.)
    {
        Shapes.Emplace(FRotator(Pitch,Lane.Yaw+Yaw,0),Lane.At(X,Y,Z),FVector(L,W,H)*.01);
    };
    if(!Motion)
    {
        for(int S:{-1,1})
        {
            for(int J=0;J<16;++J)
            {
                const double Q=J/16.+Time*(Run.Warning()?.79:.29);
                const double X=Run.Sign*(Q-FMath::FloorToDouble(Q)-.5)*4930.;
                Piece(X,S*436.,Run.Warning()?14.+7.*(J%3):5.,Run.Warning()?164.:91.,11,5);
            }
            const double Sweep=Run.Bar();
            for(int J=0;J<5;++J)
            {
                const double Y=S*(39+91.*J);
                Piece(Sweep,Y,Run.Sweeping()?14.+(J%2)*18.:3.51,Run.Sweeping()?51.:22.,84.,Run.Sweeping()?17.:1.7);
            }
            // On a returned pass the end lamps reach out beyond the lane.
            for(int J=0;J<8;++J)
            {
                if(Run.Green()&&Run.Sweeping())
                    Piece(Sweep,S*(514.+110.*J),15.,39.,71.,8.);
                else Piece(Sweep,S*(41.+54.*J),2.91,16.,31.,.13);
            }
            // Two slanting projection edges reach from the underside of
            // the rail to the moving threshold. They are narrow and hollow.
            const double DX=Run.Car()-Sweep,DY=-S*418.,DZ=1179.;
            const double XY=FMath::Sqrt(DX*DX+DY*DY);
            const double AngleYaw=FMath::RadiansToDegrees(FMath::Atan2(DY,DX));
            const double Pitch=FMath::RadiansToDegrees(FMath::Atan2(DZ,XY));
            if(Run.Sweeping())
                Piece(Sweep+DX*.5,S*209.,12.+DZ*.5,FMath::Sqrt(XY*XY+DZ*DZ),4,4,AngleYaw,Pitch);
            else Piece(Sweep,S*411.,6.,61,21,4);
            for(int K=0;K<9;++K)
            {
                const double T=Time*1.9+K/9.;
                const double Phase=T-FMath::FloorToDouble(T);
                if(Run.Sweeping())
                    Piece(Sweep+DX*Phase,S*418.*(1.-Phase),26.+DZ*Phase,47.,6.,6.,AngleYaw,Pitch);
                else Piece(Sweep-S*6.,S*(76.+41.*K),Run.Warning()?23.+(K%2)*32.:4.,7,29,5);
            }
        }
    }
    else
    {
        const FVector Local=Lane.Local(Eye);
        Guided=FVector::DistSquared2D(Eye,Plan.Pad(0))<FVector::DistSquared2D(Eye,Plan.Pad(1))?0:1;
        // These are actual floor chevrons along a guaranteed clear elbow.
        // Preserve the entry sightline and draw nothing over a target.
        const auto C=Lane.Start;
        const double Span=C.Size2D(),Heading=FMath::RadiansToDegrees(FMath::Atan2(C.Y,C.X));
        for(int J=0;J<10;++J)for(int K:{-1,1})
        {
            const double Phase=Time*1.71;
            const double N=(J+Phase-FMath::FloorToDouble(Phase))*.1;
            const double X=329.+(Span-566.)*N;
            if(Run.Warning()&&!Run.Captured)
                Shapes.Emplace(FRotator(0,Heading+K*35.,0),
                    C*(X/Span)+FVector(-C.Y,C.X,0)*(K*32./Span)+FVector(0,0,3.93),
                    FVector(.138,.717,.013));
            else Piece(-189.+J*42.,K*463.,3.01,11,7,.15);
        }
        for(int I=0;I<2;++I)
        {
            const double S=I?1.:-1.;
            const bool Call=I==Guided&&Run.Warning()&&!Run.Captured;
            const double X=S*1430.,Y=S*235.;
            for(int K=0;K<16;++K)
            {
                const double Theta=K*.3926990817+Time*(Run.Green()?-1.:1.);
                const double Z=Call?19.+13.*FMath::Sin(Theta*4.-Time*6.):9.;
                Piece(X+171.*FMath::Cos(Theta),Y+171.*FMath::Sin(Theta),Z,9.,48.,Call?12.:6.,FMath::RadiansToDegrees(Theta));
            }
            for(int J=0;J<5;++J)
            {
                const double Height=Run.Warning()?173.+J*38.:174.+J*11.;
                Piece(X,S*712.,Height,121.-J*19.,23,11);
            }
            const double AngleTo=FMath::Atan2(Y-Local.Y,X-Local.X);
            for(int D:{-1,1})for(int J=0;J<3;++J)
            {
                const double Yaw=Call?FMath::RadiansToDegrees(AngleTo):0.;
                const double A=Yaw*.017453292519943;
                Piece(X-(461.-J*69.)*FMath::Cos(A)-D*34.*FMath::Sin(A),
                      Y-(461.-J*69.)*FMath::Sin(A)+D*34.*FMath::Cos(A),Call?14.:5.,
                      13.,78.,Call?12.:3.,Yaw+38.*D);
            }
        }
    }
    if(!Mesh->GetInstanceCount())Mesh->AddInstances(Shapes,false,false,false);
    else Mesh->BatchUpdateInstancesTransforms(0,Shapes,false,true,true);
}

void FLine::Step(AField& F,float Dt,bool Sprint)
{
    if(!Plan.Present()||Dt<=0||F.Dead||F.Wait>0||F.Menu||!F.Ready||F.Clear||F.Proof.Active)return;
    auto* World=F.GetWorld();
    auto* Move=F.GetCharacterMovement();
    if(!World||!Move)return;
    Loop.Feed();
    const auto& Lane=Plan.Track;
    const FVector Here=F.GetActorLocation();
    const FVector Local=Lane.Local(Here);
    FCollisionQueryParams Params(NAME_None,false,&F);
    auto Covered=[&](FVector Location)
    {
        const FVector Top(Location.X,Location.Y,961.);
        return World->LineTraceTestByChannel(Top,Location,ECC_Visibility,Params);
    };
    const bool Exposed=FMath::Abs(Local.Y)<=HalfStrip&&FMath::Abs(Local.X)<=HalfTrack;
    const bool Riding=F.Slide>0||F.Slip.Traveling();
    const FSignal Input{Local.X,Local.Y,Local.Z,F.GetVelocity().Size2D(),Sprint,
        Move->IsMovingOnGround()&&!Riding,F.Evade>0||Riding,Exposed&&Covered(Here)};
    const auto Last=Run;
    Run.Tick(Dt,Input);
    if(Run.Alerts!=Last.Alerts)
    {
        FluxWorldSound(World,256,Lane.At(-Run.Sign*1370.,0,417),.56f,6720.f);
        for(const auto& S:Plan.Stations)FluxWorldSound(World,257,S.At+FVector(0,0,136),.44f,3700.f);
    }
    if(Run.Switched!=Last.Switched)
    {
        FluxSound(World,258);
        F.LineOps.Feedback(F,.29f,.097f,false);
    }
    if(Run.Passes!=Last.Passes)
    {
        Tagged.Reset();
        FluxWorldSound(World,Run.Captured?259:260,Lane.At(Run.Bar(),0,232),.54f,5360.f);
    }
    if(Last.Time<8.3&&Run.Time>=8.3)
        FluxWorldSound(World,252+Plan.Region(),Lane.At(0,0,1140),.73f,10010.f);
    if(Run.Tags!=Last.Tags)
    {
        FluxSound(World,261);
        F.LineOps.Feedback(F,.19f,.067f,false);
    }
    if(Run.Slow>0&&!Riding&&Move->IsMovingOnGround())Move->MaxWalkSpeed*=Rate;
    if(Run.Captured&&Run.Time>=Live&&Last.Time<ClearAt)
    {
        for(auto& B:F.Bots)
        {
            if(!IsValid(B.Actor)||B.HP<=0||B.Boss()||B.Flying()||B.Lift>107.)continue;
            const auto Spot=Lane.Local(B.Pos);
            if(!Touched(Spot.X,Spot.Y,Run.LastBar,Run.Bar(),ReturnReach)||Tagged.Contains(TWeakObjectPtr<AActor>(B.Actor)))continue;
            Params.AddIgnoredActor(B.Actor);
            const auto Source=Lane.At(Spot.X,0,122.);
            if(World->LineTraceTestByChannel(Source,B.At(89),ECC_Visibility,Params))continue;
            Tagged.Add(B.Actor);
            B.Stun=FMath::Max(B.Stun,Stagger);
            if(Tagged.Num()<=3)FluxWorldSound(World,262,B.At(88),.47f,3700.f);
            ++Stuns;
        }
    }
    if(Last.Time<ClearAt&&Run.Time>=ClearAt)
        FluxWorldSound(World,263,Lane.At(Run.Bar(),0,121),.4f,3610.f);
    Angle=FMath::Fmod(Angle+Dt*(Run.Green()?-202.:Run.Warning()?131.:67.),360.);
    UntilNext-=Dt;
    Animate(Here);
}
void FLine::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas,bool Chart)const
{
    if(!HUD||!Canvas||!F.Ready||F.Dead||F.Clear||F.Proof.Active||F.Wait>0)return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if(U<=0)return;
    const float C=Canvas->SizeX/(2*U),M=Canvas->SizeY/(2*U);
    const auto& Lane=Plan.Track;
    const FLinearColor Paper(.9f,.96f,1),Amber(1.f,.64f,.17f),Green(.33f,1.f,.74f),Dark(.006f,.017f,.034f,.93f);
    const FLinearColor Ink=Run.Green()?Green:Run.Warning()||Run.Sweeping()?Amber:Paper;
    if(Chart)
    {
        if(F.Foundry.Panel||F.TrailHunt.Details||F.Soundings.Panel)return;
        const float K=548.f/(2*FluxWorldHalf);
        for(int S:{-1,1})
        {
            const FVector A=Lane.At(-HalfTrack,S*HalfStrip),B=Lane.At(HalfTrack,S*HalfStrip);
            HUD->DrawLine((C+220+A.Y*K)*U,(M-A.X*K)*U,(C+220+B.Y*K)*U,(M-B.X*K)*U,Ink,2*U);
            const FVector Stop=Plan.Pad(S>0?1:0);
            const float X=(C+220+Stop.Y*K)*U,Y=(M-Stop.X*K)*U;
            HUD->DrawRect(Dark,X-10*U,Y-9*U,20*U,18*U);
            FluxText(Canvas,TEXT("R"),X,Y-8*U,15*U,Green,true);
        }
        const auto Label=[&](const TCHAR* Msg,int Offset,FLinearColor Color)
        {FluxText(Canvas,Msg,(C-304)*U,(M+Offset)*U,15*U,Color);};
        Label(TEXT("RAIL     /     16s per run"),-17,Ink);
        Label(TEXT("Amber    /    jump or step clear"),5,Amber);
        Label(TEXT("Avoid a brief slowdown."),27,Paper);
        Label(TEXT("R    /    sprint over green rings"),51,Green);
        Label(TEXT("during the warning to stun"),73,Paper);
        Label(TEXT("exposed ground troops."),95,Paper);
        return;
    }
    if(F.Menu||F.Chart)return;
    const FVector Here=F.GetActorLocation();
    const auto P=Lane.Local(Here);
    if(FMath::Abs(P.X)>HalfTrack+1400.||FMath::Abs(P.Y)>(Run.Passes==0?4290.:3360.))return;
    if(!Run.Warning()&&!Run.Sweeping()&&Run.Slow<=0)return;
    const float X=(C*2-306.f),Y=M-48;
    const float Wait=float(Run.Warning()?Live-Run.Time:ClearAt-Run.Time);
    const int I=FVector::DistSquared2D(Here,Plan.Pad(0))<FVector::DistSquared2D(Here,Plan.Pad(1))?0:1;
    const FString Detail=Run.Slow>0?TEXT("Brief slowdown"):
        Run.Green()?TEXT("Exposed ground troops stagger"):
        Run.Warning()?FString::Printf(TEXT("Sprint over green ring   %.0fm"),FVector::Dist2D(Here,Plan.Pad(I))*.01):
        TEXT("Jump or step outside the stripes");
    const TCHAR* State=Run.Green()?TEXT("RAIL REVERSED"):Run.Slow>0?TEXT("RAIL CONTACT"):
        Run.Warning()?TEXT("RAIL SWEEP IN"):TEXT("RAIL SWEEP");
    HUD->DrawRect(Dark,X*U,Y*U,278*U,49*U);
    HUD->DrawRect(Ink,X*U,Y*U,3*U,49*U);
    FluxText(Canvas,State,(X+13)*U,(Y+4)*U,15*U,Ink);
    FluxText(Canvas,FString::Printf(TEXT("%.1fs"),Run.Slow>0?Run.Slow:Wait),(X+220)*U,(Y+4)*U,15*U,Ink);
    FluxText(Canvas,Detail,(X+13)*U,(Y+25)*U,14*U,Paper);
}
}
