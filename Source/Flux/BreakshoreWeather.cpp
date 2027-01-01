#include "BreakshoreWeather.h"
#include "BreakshoreVistaRules.h"
#include "AudioFX.h"
#include "Fathom.h"
#include "SkyLayers.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace FluxOutput {float WorldLamp(const UWorld* World);}
bool FluxIceRoof(UWorld* World,FVector Position);

namespace BreakshoreSky
{
namespace FarSky
{
static FLinearColor Light(int Kind)
{
    if(Kind==Storm)return {.533f,.747f,1.f};
    if(Kind==PolarNight)return {.19f,.957f,.798f};
    if(Kind==Cinders)return {1.f,.346f,.096f};
    return {1.f,.856f,.465f};
}

// One static, double-sided ribbon section rebuilt once per weather cycle.
// No collision, no per-frame tessellation, no dynamic shadow casters.
static void Draw(UProceduralMeshComponent& Mesh,const FForecast& Forecast,int Cycle,bool Sparse)
{
    FProcMeshSection Tile;
    Tile.bEnableCollision=false;
    uint32 R=Mix(Forecast.Key+uint32(Cycle)*0x9dc534adu);
    auto Signed=[&](){
        R=Mix(R+0xb135df19u);
        return double(R&65535u)/32767.5-1.;
    };
    auto Stroke=[&](FVector A,FVector B,double ThickA,double ThickB){
        const auto Run=(B-A).GetSafeNormal();
        const auto Wing=FVector(0.,-Run.Z,Run.Y).GetSafeNormal();
        const int Offset=Tile.ProcVertexBuffer.Num();
        for(auto Point:{A-Wing*ThickA,A+Wing*ThickA,B+Wing*ThickB,B-Wing*ThickB}){
            auto& V=Tile.ProcVertexBuffer.AddDefaulted_GetRef();
            V.Normal=FVector(-1,0,0);
            V.Tangent=FProcMeshTangent(Run,false);
            V.Position=Point;
            V.UV0=FVector2D(Point.Y*.001,Point.Z*.001);
            V.Color=FColor::White;
            Tile.SectionLocalBox+=Point;
        }
        for(int N:{0,1,2,0,2,3,2,1,0,3,2,0})Tile.ProcIndexBuffer.Add(Offset+N);
    };
    if(Forecast.Kind==Storm){
        // The principal leader descends beyond the perimeter. Secondary
        // branches end in the cloud and narrow toward their tips.
        FVector A(28400.,0.,19600.);
        const int Steps=Sparse?19:33;
        for(int I=0;I<Steps;++I){
            const double T=double(I)/Steps;
            const FVector B(A.X+Signed()*90.,A.Y+Signed()*881.+147.,A.Z-18450./Steps);
            Stroke(A,B,66.-37.*T,68.-37.*T);
            if(I%6==3&&I<Steps-3){
                auto From=B;
                const double Dir=Signed()>0.?1.:-1.;
                for(int J=0;J<(Sparse?4:8);++J){
                    const auto To=From+FVector(Signed()*88.,Dir*(516.+379.*Signed()),-417.+318.*Signed());
                    Stroke(From,To,26.-J*2.8,24.-J*2.8);From=To;
                }
            }
            A=B;
        }
    }else if(Forecast.Kind==PolarNight){
        // Ice-dust pillars with a taper at each end below a broad aurora.
        const int Num=Sparse?7:15;
        for(int I=0;I<Num;++I){
            const double Y=double(I-Num/2)*1120.+Signed()*217.;
            const double Z=8461.+2383.*FMath::Sin(Y*.00047)+Signed()*726.;
            const double D=3040.+Signed()*2150.;
            const FVector P(25119.+Signed()*369.,Y,Z);
            Stroke(P-FVector(0,241.,D),P,1.,49.);
            Stroke(P,P+FVector(0,427.,D*1.57),49.,1.);
        }
    }else if(Forecast.Kind==Cinders){
        // Parabolic incandescent ejecta from a furnace beyond the skyline.
        for(int I=0;I<(Sparse?4:9);++I){
            const double Y=Signed()*11600.,H=4296.+2228.*Signed(),W=2111.+Signed()*3533.;
            auto Point=[&](int J){
                const double T=J/9.;
                return FVector(26743.,Y+W*T,3488.+H*(1.-(T*2.-1.)*(T*2.-1.)));
            };
            for(int J=0;J<9;++J)Stroke(Point(J),Point(J+1),12.+3.*J,15.+3.*J);
        }
    }else{
        for(int I=0;I<(Sparse?3:6);++I){
            const FVector P(23940.+Signed()*1896.,Signed()*12841.,12755.+Signed()*4831.);
            const double D=1.+Signed()*.43;
            Stroke(P,P+FVector(0.,-3077.,1568.)*D,51.*D,2.);
            Stroke(P,P+FVector(0.,148.,-72.)*D,51.*D,12.*D);
        }
    }
    Mesh.SetProcMeshSection(0,Tile);
}
}

void FFront::Start(AActor* Owner,int Seed,int District,int Climate,int Mood,int Coast,const Nightglass::FStrata& Sky)
{
    const int Tier=FluxAir::Mode();
    auto* Material=Sky.Instance.Get();
    if(!IsValid(Owner)||!Owner->GetRootComponent()||!Material||Tier<1||Tier>2||
       FParse::Param(FCommandLine::Get(),TEXT("ClearSky"))||
       FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizon")))return;
    auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Master)return;
    auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
    auto* MID=UMaterialInstanceDynamic::Create(Master,Mesh);
    if(!MID){Mesh->DestroyComponent();return;}
    Mesh->SetupAttachment(Owner->GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(false);
    Mesh->SetReceivesDecals(false);
    Mesh->SetMaterial(0,MID);
    Mesh->SetVisibility(false);
    Mesh->ComponentTags.Add(TEXT("BreakshoreWeather"));
    Mesh->RegisterComponent();
    Arc=Mesh;Glow=MID;Sparse=Tier==1;
    Veil=Sky.Thickness;Aurora=Sky.Polar;
    Tint=Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Backlight")),Backlight)&&
        Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Strata")),CloudColor);
    // Pick up the district enamel in the sky. Narrow linear gains preserve
    // the climate's existing contrast, enemy lights and target colours.
    static const FLinearColor Reflection[]={
        {.93f,1.02f,1.06f},{1.08f,.98f,.91f},{.94f,1.06f,.96f},{1.01f,.94f,1.07f},
        {.91f,1.04f,1.02f},{1.06f,1.02f,.92f},{.95f,.98f,1.08f},{1.06f,.93f,1.01f}};
    const auto Paint=BreakshoreVista::Design(District,Climate,Coast);
    if(Tint&&Paint.Id>=0){
        Backlight=Backlight*Reflection[Paint.Paint];
        CloudColor=CloudColor*Reflection[Paint.Paint];
    }
    Weather.Set(uint32(Seed),District,Climate,Mood,Coast);
}

void FFront::Advance(double Time,Nightglass::FStrata& Sky)
{
    auto* Mesh=Arc.Get();
    auto* Paint=Glow.Get();
    if(!Mesh||!Paint||Time<Next)return;
    Next=Time+(Sparse?1./20.:1./30.);
    auto* World=Mesh->GetWorld();
    if(!World)return;
    State=Weather.Sample(Time,FluxOutput::WorldLamp(World));
    Sky.Thickness=FMath::Clamp(Veil+.182f*State.Cover-.027f,.22f,.797f);
    if(Weather.Kind==PolarNight)Sky.Polar=FMath::Min(1.f,Aurora+.63f*State.Cover);
    const auto Hue=FarSky::Light(Weather.Kind);
    if(auto* M=Sky.Instance.Get();M&&Tint){
        M->SetVectorParameterValue(TEXT("Backlight"),Backlight*(1.f-.17f*State.Cover)+Hue*(.33f*State.Glow));
        M->SetVectorParameterValue(TEXT("Strata"),CloudColor*(1.f-.23f*State.Cover)+Hue*(.092f*State.Glow));
    }
    const bool Show=State.Arc>.037f;
    if(Show){
        if(Built!=State.Cycle){
            FarSky::Draw(*Mesh,Weather,State.Cycle,Sparse);
            Built=State.Cycle;
        }
        const double Drift=Weather.Kind==Storm?0.:Weather.Kind==Sunshower?29.:6.;
        Heading=(State.Cycle?double(Mix(Weather.Key+uint32(State.Cycle))%360u):
            double(int(Weather.Key%57u)-28))+Drift*(State.Travel-.5);
        Mesh->SetRelativeRotation(FRotator(0.,Heading,0.));
        const double Rise=Weather.Kind==Cinders?2197.:Weather.Kind==Sunshower?-4003.:Weather.Kind==PolarNight?781.:0.;
        Mesh->SetRelativeLocation(FVector(0.,0.,Rise*(State.Travel-.5)));
        const float Power=Weather.Kind==Storm?4.3f:Weather.Kind==PolarNight?.75f:2.1f;
        Paint->SetVectorParameterValue(TEXT("Color"),Hue*(Power*State.Arc));
    }
    if(Visible!=Show){Visible=Show;Mesh->SetVisibility(Visible);}
    if(Heard==State.Cycle||State.Thunder<0.f||State.Thunder>.75f)return;
    Heard=State.Cycle;
    if(const auto* PC=World->GetFirstPlayerController())if(const auto* Pawn=PC->GetPawn().Get()){
        const auto Ear=Pawn->GetPawnViewLocation();
        const bool Inside=FluxIceRoof(World,Ear);
        const auto Near=Ear+FRotator(24.,Heading,0.).Vector()*1764.;
        const float Level=Weather.Kind==Storm?.51f:.37f;
        Voice=FluxWorldSound(World,2750+Weather.Kind,Near,Level*(Inside?.29f:1.f),5540.f);
    }
}
void FFront::Hush()
{
    if(Voice.IsValid())Voice->Stop();
    Voice.Reset();
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxFrontTest,"Flux.Breakshore.Weather",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxFrontTest::RunTest(const FString&)
{
    for(int District=0;District<450;++District)for(int Zone=0;Zone<4;++Zone){
        FForecast Plan;
        Plan.Set(757u+uint32(District)*7919u,District,Zone,District%3,0);
        FReading Previous;
        int Pulses=0,Cues=0;
        for(int I=0;I<=1440;++I){
            const double At=I/24.;
            const auto V=Plan.Sample(At,1.);
            const auto Dim=Plan.Sample(At,0.);
            if(V.Arc>.037f&&Previous.Arc<=.037f)++Pulses;
            if(V.Thunder>=0&&Previous.Thunder<0)++Cues;
            if(V.Lux<.84f||V.Lux>1.09f||V.Wind<1.f||V.Wind>1.39f||V.Mist<1.f||V.Mist>1.32f||
               Dim.Arc!=0||Dim.Glow!=0||Dim.Mist!=V.Mist||Dim.Cover!=V.Cover||
               (I&&FMath::Abs(V.Lux-Previous.Lux)>.05f))return TestTrue(TEXT("bounded sky and reduced light"),false);
            Previous=V;
        }
        if(Pulses<1||Pulses>3||Cues<1||Cues>3)
            return TestTrue(TEXT("separated weather events with one echo per cycle"),false);
    }
    return true;
}
#endif
}
