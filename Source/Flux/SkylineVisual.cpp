#include "SkylineVisual.h"
#include "SkylineMotion.h"
#include "SkylineArc.h"
#include "Field.h"
#include "Fathom.h"
#include "SummitSite.h"
#include "AudioFX.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);

namespace MoonsailSky
{
    static const TCHAR* const Shapes[Count]={
        TEXT("cradle"),TEXT("cradle"),TEXT("hand"),TEXT("hand"),
        TEXT("citadel"),TEXT("moon"),TEXT("charts"),TEXT("spindrift"),nullptr
    };

    static FLinearColor Tint(const FLinearColor& Key)
    {
        const FColor Token=(Key*.25f).ToFColorSRGB();
        // Red 255 denotes an emitter in the common loader. Recover the ink
        // before setting the final material, without changing any shared parent.
        const auto Dye=[](FColor C){return FLinearColor::FromSRGBColor(C);};
        if(Token.G==0)
        {
            if(Token.B==42)return Dye(FColor(81,109,149));
            if(Token.B==52)return Dye(FColor(29,34,72));
            return Token.B==72?Dye(FColor(52,69,101)):Dye(FColor(151,177,210));
        }
        if(Token.B==255)
            return Token.G>200?Dye(FColor(139,228,245)):Dye(FColor(165,169,255));
        return Dye(FColor(255,186,111));
    }

    struct FSignal
    {
        TWeakObjectPtr<UMaterialInstanceDynamic> Material;
        FLinearColor Ink;
    };

    struct FObject
    {
        TWeakObjectPtr<UProceduralMeshComponent> Part;
        TArray<FSignal,TInlineAllocator<6>> Lamps;
        FSite Last{};
        float Intensity=-1.f,LastHue=-1.f;

        void BuildArc(UProceduralMeshComponent* C)
        {
            // The same two-sided additive shader as the distant flares.
            // UVs put the hot core on the median of each tapering strip.
            auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Corona.M_Corona"));
            if(!Surface)return;
            auto* M=UMaterialInstanceDynamic::Create(Surface,C);
            if(!M)return;
            TArray<FVector> V;
            TArray<FVector2D> UV;
            TArray<int32> Indices;
            V.Reserve(640);UV.Reserve(640);Indices.Reserve(960);
            Filament::Weave([&](Filament::FPoint A,Filament::FPoint B,Filament::FPoint D,Filament::FPoint E)
            {
                const int32 At=V.Num();
                for(const auto& P:{A,B,D,E})
                {
                    V.Emplace(P.X,P.Y,P.Z);
                    UV.Emplace(P.S,P.T);
                }
                for(int32 I:{0,1,2,0,2,3})Indices.Add(At+I);
            });
            C->CreateMeshSection(0,V,Indices,{},UV,{},{},false);
            M->SetScalarParameterValue(TEXT("Kind"),3.f);
            C->SetMaterial(0,M);
            Lamps.Add(FSignal{M,FLinearColor(.194f,.713f,1.19f)});
        }

        bool Create(AActor* Owner,EPart Id)
        {
            auto* C=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient);
            C->SetupAttachment(Owner->GetRootComponent());
            C->SetAbsolute(true,true,true);
            C->SetMobility(EComponentMobility::Movable);
            C->SetGenerateOverlapEvents(false);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCanEverAffectNavigation(false);
            C->SetCastShadow(false);
            C->SetReceivesDecals(false);
            C->SetAffectDistanceFieldLighting(false);
            C->SetVisibleInRayTracing(false);
            C->ComponentTags.Add(TEXT("MoonsailObservatory"));
            if(Id==Prominence)BuildArc(C);
            else FluxLoadMesh(C,FString(TEXT("beacon_astrolabe_"))+Shapes[Id]);
            if(!C->GetNumSections())
            {
                C->DestroyComponent();
                return false;
            }
            if(Id!=Prominence)for(int32 I=0;I<C->GetNumMaterials();++I)
                if(auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(I)))
                {
                    const FLinearColor Key=M->K2_GetVectorParameterValue(TEXT("Color"));
                    if(Key.R>3.95f)Lamps.Add(FSignal{M,Tint(Key)});
                }
            Part=C;
            return true;
        }

        void Draw(const FSite& At,float Level,bool Start,float Hue)
        {
            auto* C=Part.Get();
            if(!C)return;
            const bool Visible=Level>.001f;
            if(Start||C->IsVisible()!=Visible)C->SetVisibility(Visible);
            if(Visible)
            {
                if(Start||FMath::Abs(At.Yaw-Last.Yaw)>.007f||FMath::Abs(At.Roll-Last.Roll)>.01f||
                   FMath::Abs(At.Z-Last.Z)>.8f)
                {
                    C->SetWorldLocationAndRotation(FVector(At.X,At.Y,At.Z),FRotator(At.Pitch,At.Yaw,At.Roll));
                    Last=At;
                }
                if(FMath::Abs(Level-Intensity)>.006f||FMath::Abs(Hue-LastHue)>.01f)
                {
                    for(const FSignal& Signal:Lamps)if(auto* M=Signal.Material.Get())
                    {
                        const auto Ink=Hue>0?FMath::Lerp(Signal.Ink,FLinearColor(1.31f,.604f,.191f),Hue):Signal.Ink;
                        FLinearColor Color=Ink*Level;Color.A=1;
                        M->SetVectorParameterValue(TEXT("Color"),Color);
                    }
                    Intensity=Level;LastHue=Hue;
                }
            }
            if(Start)C->RegisterComponent();
        }
    };

    // Tint only the arena's existing, uniquely tagged dome. The weather
    // system continues to own AirState, drift, fog, lights and exposure.
    struct FSkylight
    {
        TWeakObjectPtr<UMaterialInstanceDynamic> Sky;
        static constexpr int Params=4;
        static const FName& Key(int I)
        {
            static const FName Names[Params]={TEXT("Zenith"),TEXT("Horizon"),TEXT("Strata"),TEXT("Backlight")};
            return Names[I];
        }
        FLinearColor Source[Params]{},Written[Params]{};
        bool Owned[Params]{};
        float Mix=-1,Middle=-1,Final=-1;

        void Find(AActor* Owner)
        {
            TInlineComponentArray<UStaticMeshComponent*> Skies(Owner);
            for(auto* S:Skies)if(S&&S->ComponentHasTag(TEXT("NightglassStrata")))
            {
                auto* M=Cast<UMaterialInstanceDynamic>(S->GetMaterial(0));
                if(!M)return;
                for(int I=0;I<Params;++I)
                {
                    const FMaterialParameterInfo Info(Key(I));
                    if(!M->GetVectorParameterValue(Info,Source[I]))return;
                    Written[I]=Source[I];Owned[I]=true;
                }
                Sky=M;
                return;
            }
        }

        void Paint(float Weight,float Transition,float Last,bool Force=false)
        {
            auto* M=Sky.Get();
            if(!M)return;
            if(!Force&&FMath::Abs(Weight-Mix)<.009f&&FMath::Abs(Transition-Middle)<.012f&&FMath::Abs(Last-Final)<.012f)return;
            Mix=Weight;Middle=Transition;Final=Last;
            const FLinearColor Dawn[Params]={{.009f,.021f,.088f},{.039f,.075f,.170f},{.047f,.053f,.121f},{.113f,.219f,.309f}};
            const FLinearColor Arc[Params]={{.010f,.033f,.079f},{.022f,.106f,.156f},{.025f,.074f,.121f},{.147f,.277f,.286f}};
            const FLinearColor Dusk[Params]={{.071f,.025f,.098f},{.153f,.068f,.142f},{.093f,.054f,.132f},{.286f,.176f,.238f}};
            for(int I=0;I<Params;++I)if(Owned[I])
            {
                if(!M->K2_GetVectorParameterValue(Key(I)).Equals(Written[I],.00001f))
                {
                    Owned[I]=false;
                    continue;
                }
                const FLinearColor Goal=FMath::Lerp(FMath::Lerp(Dawn[I],Arc[I],Transition),Dusk[I],Last);
                const FLinearColor Value=Weight>0?FMath::Lerp(Source[I],Goal,Weight):Source[I];
                if(!Value.Equals(Written[I],.000001f))
                {
                    M->SetVectorParameterValue(Key(I),Value);
                    Written[I]=Value;
                }
            }
        }
    };

    struct FView
    {
        TWeakObjectPtr<AActor> Owner;
        FOptions Options;
        FObject Objects[Count];
        FClock Clock;
        FSkylight Canopy;
        int32 Cues=0;

        void Draw(AField& F,float Dt,int32 Phase,float Strength,bool Start=false)
        {
            Options.Motion=F.Tune[6]>.5f;
            Options.Flash=F.OutputCab.Applied.Flash;
            Options.Aim=F.Aim;
            const int Sound=Clock.Advance(Dt,Phase,Strength,Options);
            for(int I=0;I<Count;++I)
            {
                const auto Part=EPart(I);
                Objects[I].Draw(Clock.Pose(Part),Clock.Power(Part,Options),Start,Part==Prominence?Ease(Clock.Last()*1.7f):0.f);
            }
            Canopy.Paint(Clock.SkyMix(Options),Clock.Middle(),Clock.Last(),Clock.Level==0&&Canopy.Mix>0);
            if(Sound)
            {
                const float Gain=Sound==792?.36f:Sound==793?.30f:Sound==794?.33f:.30f;
                FluxSoundAtGain(F.GetWorld(),Sound,Gain*(Options.Quiet?.75f:1.f));
                ++Cues;
            }
        }

        bool Open(AField& F,AActor* Venue)
        {
            Owner=Venue;
            Options.Weather=FluxAir::Mode();
            Options.Quiet=FParse::Param(FCommandLine::Get(),TEXT("FluxSkylineQuiet"));
            Options.ClearSky=FParse::Param(FCommandLine::Get(),TEXT("ClearSky"))||
                             FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizon"));
            for(int I=0;I<Count;++I)if(Wants(EPart(I),Options)&&!Objects[I].Create(Venue,EPart(I)))return false;
            if(!Options.ClearSky)Canopy.Find(Venue);
            Draw(F,0,-1,0,true);
            return true;
        }

        void Release()
        {
            Canopy.Paint(0,0,0,true);
            Canopy.Sky.Reset();
            for(auto& Object:Objects)
                if(auto* C=Object.Part.Get())C->DestroyComponent();
            Owner.Reset();
        }
    };
}

void FSkylineVisual::Bind(AField& F)
{
    auto* World=F.GetWorld();
    auto* House=World&&F.Trek.Mode(F)&&FApp::CanEverRender()?SummitPlan::Find(World):nullptr;
    auto* Rotor=House&&House->Zone==5?House->Rotor.Get():nullptr;
    auto* Venue=Rotor?Rotor->GetOwner():nullptr;
    if(Venue&&View&&View->Owner.Get()==Venue)return;
    Clear();
    if(!IsValid(Venue)||!Venue->GetRootComponent()||Venue->IsActorBeingDestroyed())return;
    View=MakeShared<MoonsailSky::FView>();
    if(!View->Open(F,Venue))Clear();
}

void FSkylineVisual::Tick(AField& F,float Dt,int32 Phase,float Strength)
{
    if(!View)return;
    if(!View->Owner.IsValid()||!F.Trek.Mode(F)){Clear();return;}
    View->Draw(F,Dt,Phase,Strength);
}

void FSkylineVisual::Clear()
{
    if(View)View->Release();
    View.Reset();
}

#if !UE_BUILD_SHIPPING
MoonsailSky::FReadback FSkylineVisual::Read()const
{
    MoonsailSky::FReadback R;
    if(!View)return R;
    R.Quiet=View->Options.Quiet;R.ClearSky=View->Options.ClearSky;R.Weather=View->Options.Weather;
    R.HasSky=View->Canopy.Sky.IsValid();R.Mix=View->Canopy.Mix;
    R.Level=View->Clock.Level;R.Cues=View->Cues;R.Stage=View->Clock.Stage;
    R.Roll=View->Objects[MoonsailSky::WestHand].Last.Roll;R.Charge=View->Clock.Drive;
    R.Arc=View->Clock.Power(MoonsailSky::Prominence,View->Options);
    for(const auto& Piece:View->Objects)if(auto* C=Piece.Part.Get())
    {
        ++R.Parts;R.Sections+=C->GetNumSections();R.Signals+=Piece.Lamps.Num();
        for(int I=0;I<C->GetNumSections();++I)if(auto* Section=C->GetProcMeshSection(I))
            R.Triangles+=Section->ProcIndexBuffer.Num()/3;
    }
    return R;
}
#endif
