#include "WildsignalRig.h"
#include "WildsignalPose.h"
#include "Field.h"
#include "EscortMetal.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace Wildsignal
{
struct FRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Parts[WildsignalPose::Capacity];
    TWeakObjectPtr<UMaterialInstanceDynamic> Signal;
    FVector Bore=FVector::ZeroVector,Eye=FVector::ZeroVector,Elbow[2]={FVector::ZeroVector,FVector::ZeroVector};
    int Species=0,Dye=0,LampStep=-1;
    bool Distant=false,Fresh=true;
};

namespace
{
// Shell, ridge, underside, wing panels, trim. All variants of a species
// retain the same threat color so the warning is readable across districts.
struct FLivery { FColor Ink[5]; };
const FLivery Coat[3][4]={
    {
        {{{25,127,131},{69,212,188},{18,62,85},{49,89,120},{244,173,83}}},
        {{{174,80,32},{235,152,45},{85,42,42},{81,63,79},{217,231,207}}},
        {{{45,85,169},{116,171,230},{28,44,82},{50,91,150},{245,199,69}}},
        {{{176,177,154},{236,228,188},{53,68,75},{88,104,124},{205,74,38}}}
    },
    {
        {{{171,50,30},{234,102,50},{86,32,59},{127,82,107},{252,230,147}}},
        {{{61,104,65},{130,178,74},{40,63,61},{69,95,68},{255,201,85}}},
        {{{134,71,115},{211,132,166},{53,38,66},{100,76,94},{250,223,190}}},
        {{{57,68,81},{134,153,173},{28,38,54},{47,58,79},{245,130,62}}}
    },
    {
        {{{82,68,164},{154,135,232},{52,42,98},{83,68,130},{244,173,84}}},
        {{{160,45,85},{229,102,123},{63,36,69},{117,60,105},{244,211,129}}},
        {{{48,113,85},{99,173,108},{33,61,72},{54,89,88},{209,234,174}}},
        {{{165,147,104},{231,218,177},{82,52,53},{117,80,67},{218,91,61}}}
    }
};
const FColor Lamp[3]={{255,117,86},{255,213,88},{143,255,234}};
const FVector Sights[3]={FVector(13,0,3),FVector(19,0,5),FVector(23,0,3)};

FVector AtSocket(const FHostile& B,const FVector& Local)
{
    return B.At(85)+FRotator(0,B.Turn,0).RotateVector(Local*B.Scale);
}
bool Shadow(int Kind,int I)
{
    // Limit shadow casters to the trunk, head, and the striking silhouette.
    return I==0||I==1||(Kind!=2&&(I==5||I==6||I==7||I==8));
}
void Light(const AField& F,FRig& R,const FluxLife::FFrame& P)
{
    if(!R.Signal.IsValid())return;
    const float Flash=FMath::Clamp(F.OutputCab.Applied.Flash*.01f,0.f,1.f);
    const float Charge=FMath::Clamp(FMath::Max(P.Launch,P.Wind),0.f,1.f);
    const float Pulse=FMath::Clamp(P.Shot+P.Hit*.62f,0.f,1.f);
    const int Level=FMath::RoundToInt(12.f*(1.26f+Flash*(Charge*.83f+Pulse*.68f)));
    if(Level==R.LampStep)return;
    auto Color=FLinearColor::FromSRGBColor(Lamp[R.Species-1])*(Level/12.f);
    Color.A=1.f;
    R.Signal->SetVectorParameterValue(TEXT("Color"),Color);
    R.LampStep=Level;
}
}

bool Bind(AField& F,FHostile& B,int Kind,int Paint,bool Far)
{
    const int Size=WildsignalPose::Count(Kind);
    if(!Size||Paint<0||Paint>=4||B.Wildlife||!IsInGameThread())return false;
    auto R=MakeShared<FRig>();
    R->Species=Kind;
    R->Dye=Paint;
    R->Distant=Far;
    if(FApp::CanEverRender()){
        if(!IsValid(B.Actor)||!IsValid(B.Actor->GetRootComponent())||!B.Actor->GetWorld())return false;
        auto* Shader=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Shader)return false;
        auto* LampMat=UMaterialInstanceDynamic::Create(Shader,B.Actor);
        if(!LampMat)return false;
        R->Signal=LampMat;
        auto Rollback=[&](){
            for(auto& Slot:R->Parts)if(auto* Part=Slot.Get())Part->DestroyComponent();
            return false;
        };
        // Decode both levels before registering anything. Missing art must
        // leave the fallback enemy and its head attachment wholly intact.
        for(int I=0;I<Size;++I){
            auto* Part=NewObject<UProceduralMeshComponent>(B.Actor);
            R->Parts[I]=Part;
            Part->SetupAttachment(B.Actor->GetRootComponent());
            Part->SetCanEverAffectNavigation(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetReceivesDecals(false);
            Part->SetCastShadow(!Far&&Shadow(Kind,I));
            const FString Name=FString::Printf(TEXT("wildsignal_%d_%02d"),Kind,I);
            if(!EscortMetal::TintedPair(*Part,Name,LampMat,Coat[Kind-1][Paint].Ink))return Rollback();
            if(Far)EscortMetal::Detail(*Part,true);
        }
        for(int I=0;I<Size;++I){
            auto* Part=R->Parts[I].Get();
            Part->RegisterComponent();
            if(!Part->IsRegistered())return Rollback();
        }
        B.Core=R->Parts[1].Get();
    }
    B.Wildlife=R;
    Pose(F,B,{});
    return true;
}

void Pose(AField& F,FHostile& B,const FluxLife::FFrame& Frame)
{
    if(!B.Wildlife)return;
    auto& R=*B.Wildlife;
    const auto Sample=WildsignalPose::Sample(R.Species,Frame);
    if(!Sample.Size)return;
    const bool Visible=R.Parts[0].IsValid();
    bool Small=R.Distant;
    if(Visible&&!R.Fresh&&F.Eye){
        const double Dist2=FVector::DistSquared(B.At(85),F.Eye->GetComponentLocation());
        const double Limit=FMath::Clamp(double(B.Scale),.66,1.8)*(R.Distant?1540.:1860.);
        Small=Dist2>Limit*Limit;
    }
    FTransform Local[WildsignalPose::Capacity];
    for(int I=0;I<Sample.Size;++I){
        const auto& J=Sample.Link[I];
        Local[I]=FTransform(FRotator(J.Pitch,J.Yaw,J.Roll),FVector(J.At.X,J.At.Y,J.At.Z));
        if(J.Parent>=0)Local[I]=Local[I]*Local[J.Parent];
        if(!Visible)continue;
        auto* Part=R.Parts[I].Get();
        if(!Part)continue;
        if(Small!=R.Distant){
            EscortMetal::Detail(*Part,Small);
            if(Shadow(R.Species,I))Part->SetCastShadow(!Small);
        }
        Part->SetRelativeTransform(Local[I],false,nullptr,ETeleportType::TeleportPhysics);
    }
    R.Eye=Local[1].TransformPosition(Sights[R.Species-1]);
    R.Bore=Local[Sample.Socket].TransformPosition(FVector(Sample.Tip.X,Sample.Tip.Y,Sample.Tip.Z));
    for(int I=0;I<2;++I)R.Elbow[I]=R.Species==2?R.Eye:Local[6+2*I].GetLocation();
    R.Fresh=false;
    R.Distant=Small;
    Light(F,R,Frame);
}

FVector Muzzle(const FHostile& B){return B.Wildlife?AtSocket(B,B.Wildlife->Bore):B.At(85);}
FVector Lens(const FHostile& B){return B.Wildlife?AtSocket(B,B.Wildlife->Eye):B.At(85);}
FVector Wing(const FHostile& B,bool Right){return B.Wildlife?AtSocket(B,B.Wildlife->Elbow[Right?1:0]):B.At(85);}

#if !UE_BUILD_SHIPPING
bool Inspect(const FHostile& B)
{
    if(!B.Wildlife)return false;
    const auto& R=*B.Wildlife;
    const int Size=WildsignalPose::Count(R.Species);
    if(!Size||R.Dye<0||R.Dye>3||R.Fresh||R.Eye.ContainsNaN()||R.Bore.ContainsNaN()||
       Lens(B).ContainsNaN()||Muzzle(B).ContainsNaN()||!FMath::IsFinite(B.Scale)||B.Scale<=0)return false;
    if(!FApp::CanEverRender())return true;
    if(!IsValid(B.Actor)||!R.Signal.IsValid()||R.LampStep<0||R.Parts[1].Get()!=B.Core)return false;
    for(int I=0;I<WildsignalPose::Capacity;++I){
        auto* Part=R.Parts[I].Get();
        if(I>=Size){if(Part)return false;continue;}
        if(!Part||!Part->IsRegistered()||Part->GetOwner()!=B.Actor||Part->IsCollisionEnabled()||
           Part->GetAttachParent()!=B.Actor->GetRootComponent()||Part->GetComponentTransform().ContainsNaN())return false;
        const int N=Part->GetNumSections();
        const bool Lit=I==1||(R.Species!=2&&I==2)||(R.Species==3&&I>=11);
        if(N!=(Lit?4:2))return false;
        for(int J=0;J<N;++J){
            const auto* Section=Part->GetProcMeshSection(J);
            if(!Section||Section->ProcIndexBuffer.IsEmpty()||Section->bEnableCollision||
                Section->bSectionVisible!=((J>=N/2)==R.Distant)||!Part->GetMaterial(J)||
                (Lit&&J%2&&Part->GetMaterial(J)!=R.Signal.Get()))return false;
        }
    }
    // Validate against the real attached meshes as well as the solver. Local
    // space keeps this check independent of the caller's root update order.
    const auto Rest=WildsignalPose::Sample(R.Species,FluxLife::FFrame{});
    const auto& M=Rest.Tip;
    const FVector Eye=R.Parts[1]->GetRelativeTransform().TransformPosition(Sights[R.Species-1]);
    const FVector Bore=R.Parts[Rest.Socket]->GetRelativeTransform().TransformPosition(FVector(M.X,M.Y,M.Z));
    if(!Eye.Equals(R.Eye,.05)||!Bore.Equals(R.Bore,.05))return false;
    if(R.Species!=2)for(int I=0;I<2;++I)
        if(!R.Parts[6+2*I]->GetRelativeLocation().Equals(R.Elbow[I],.05))return false;
    return true;
}
#endif

void Scatter(AField& F,const FHostile& B)
{
    if(!B.Wildlife||!FApp::CanEverRender()||F.OutputCab.Applied.Flash<=0)return;
    const auto& R=*B.Wildlife;
    const bool Ground=R.Species==2;
    const int Count=R.Distant||F.OutputCab.Applied.Flash<=25?2:(R.Species==3?8:6);
    // Deterministic fan from the actual articulations. No combat RNG and
    // no free-flying physics bodies that would outlive scene cleanup.
    for(int I=0;I<Count;++I){
        const float Side=I%2?1.f:-1.f;
        const FVector Start=I<2?Lens(B):Ground?B.At(38):Wing(B,Side>0);
        const FVector Rate=FRotator(0,B.Turn,0).RotateVector(FVector(110-51*I,Side*(135+I*21),95+63*(I%3)));
        F.Particle(Start,Rate,FVector(11+I,1.8,1.2),.12f+.019f*I,R.Species==3);
    }
}
}


#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "AcousticBank.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildsignalArtTest,"Flux.Art.Wildsignal",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FWildsignalArtTest::RunTest(const FString&)
{
    using namespace Wildsignal;
    for(int Kind=1;Kind<=3;++Kind){
        const auto Rest=WildsignalPose::Sample(Kind,FluxLife::FFrame{});
        for(int Level=0;Level<=1;++Level){
            FVector Optical=FVector::ZeroVector;
            int Vertices=0;
            double Nearest=1.e8;
            const FVector Tip(Rest.Tip.X,Rest.Tip.Y,Rest.Tip.Z);
            // The aperture and both moving eyes must line up in each mesh
            // resolution. A color-only change cannot move these sockets.
            for(int I=1;I<=Rest.Socket;++I){
                TArray<FString> Rows;
                const FString File=FString::Printf(TEXT("wildsignal_%d_%02d%s.tri"),Kind,I,Level?TEXT("_lo"):TEXT(""));
                const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/File;
                if(!FFileHelper::LoadFileToStringArray(Rows,*Path))return TestTrue(*File,false);
                for(const auto& Row:Rows){
                    if(!Row.StartsWith(TEXT("255 53 92 ")))continue;
                    TArray<FString> Parts;
                    if(Row.ParseIntoArrayWS(Parts)!=12)return TestTrue(TEXT("Valid wildlife vertex row"),false);
                    for(int J=3;J<=9;J+=3){
                        const FVector P(FCString::Atod(*Parts[J]),FCString::Atod(*Parts[J+1]),FCString::Atod(*Parts[J+2]));
                        if(I==1&&FMath::Abs(P.Y)>5.){
                            Optical+=P;
                            ++Vertices;
                        }
                        if(I==Rest.Socket)Nearest=FMath::Min(Nearest,FVector::Distance(Tip,P));
                    }
                }
            }
            if(Vertices<42||(Optical/double(Vertices)-Sights[Kind-1]).Size()>6.5||
               Nearest>(Kind==2?8.5:4.6))return TestTrue(TEXT("Mesh light centers match lens and discharge sockets"),false);
        }
        for(int Tick=0;Tick<144;++Tick){
            FluxLife::FFrame Input;
            Input.Age=Tick/36.f;Input.Speed=225.f;Input.Phase=.38f*Tick;
            Input.Pitch=37*FMath::Sin(Tick*.1f);
            Input.Lean=FMath::Cos(Tick*.16f);Input.Air=(Tick%32)/32.f;
            Input.Wind=(Tick%12)/12.f;Input.Shot=Tick%21==0?1.f:0.f;
            Input.Hit=Tick%45==0?1.f:0.f;
            const auto P=WildsignalPose::Sample(Kind,Input);
            FTransform Links[WildsignalPose::Capacity];
            for(int I=0;I<P.Size;++I){
                const auto& Joint=P.Link[I];
                FTransform T(FRotator(Joint.Pitch,Joint.Yaw,Joint.Roll),FVector(Joint.At.X,Joint.At.Y,Joint.At.Z));
                if(Joint.Parent>=0)T=T*Links[Joint.Parent];
                Links[I]=T;
                const auto Probe=P.Map(I,{18,6,-3});
                if(!T.TransformPosition(FVector(18,6,-3)).Equals(FVector(Probe.X,Probe.Y,Probe.Z),.004))
                    return TestTrue(TEXT("Blender rig motion agrees with Unreal transforms"),false);
            }
        }
    }
    int Next=1417;
    for(int Kind=1;Kind<=5;++Kind)for(int Step=0;Step<3;++Step)
        if(FluxAcoustic::Fauna(Kind,Step)!=Next++)return TestTrue(TEXT("Unique hostile audio cues"),false);
    return TestTrue(TEXT("Walker morph cue slots"),FluxAcoustic::Morph(4)==Next&&FluxAcoustic::Morph(5)==Next+1&&
        FluxAcoustic::Morph(3)==-1&&FluxAcoustic::Fauna(6,0)==-1&&FluxAcoustic::Fauna(1,3)==-1);
}
#endif

