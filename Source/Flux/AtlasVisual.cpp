#include "AtlasVisual.h"
#include "AtlasCatalog.h"
#include "AtlasRelief.h"
#include "Fathom.h"
#include "Field.h"
#include "RailArt.h"
#include "SilverLayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace AtlasVisual
{
    bool Disabled()
    {
        static const bool Skip=FParse::Param(FCommandLine::Get(),TEXT("ClassicAtlas"))||
            FParse::Param(FCommandLine::Get(),TEXT("ClassicHorizon"))||
            FParse::Param(FCommandLine::Get(),TEXT("BasicRailArt"));
        return Skip||!FApp::CanEverRender();
    }

    bool Effects()
    {
        static const bool Rich=FluxAir::Mode()==2&&!FParse::Param(FCommandLine::Get(),TEXT("ClearSky"));
        return Rich;
    }

    namespace Assembly
    {
        using namespace AtlasArt;
        using namespace AtlasMotion;
        static_assert(UE_ARRAY_COUNT(AtlasArt::Hearthrift)==Pieces(AtlasMotion::Hearthrift));
        static_assert(UE_ARRAY_COUNT(AtlasArt::Frostharp)==Pieces(AtlasMotion::Frostharp));
        static_assert(UE_ARRAY_COUNT(AtlasArt::Rainwright)==Pieces(AtlasMotion::Rainwright));

        static TConstArrayView<FAsset> Assets(int32 Zone)
        {
            if(Zone==AtlasMotion::Hearthrift)return MakeArrayView(AtlasArt::Hearthrift);
            if(Zone==AtlasMotion::Frostharp)return MakeArrayView(AtlasArt::Frostharp);
            return MakeArrayView(AtlasArt::Rainwright);
        }
        static TConstArrayView<FSheet> Sheets(int32 Zone)
        {
            if(Zone==AtlasMotion::Hearthrift)return MakeArrayView(HearthriftAir);
            if(Zone==AtlasMotion::Frostharp)return MakeArrayView(FrostharpAir);
            return MakeArrayView(RainwrightAir);
        }
        static FVector Cm(V Q){return FVector(Q.X,Q.Y,Q.Z)*100.;}
        static FVector Units(const double* P){return FVector(P[0],P[1],P[2])*(100./Scale);}
        static FRotator Angles(const FJoint& P){return FRotator(P.Pitch,P.Yaw,P.Roll);}
        static FLinearColor LampColor(int32 Zone)
        {
            if(Zone==AtlasMotion::Hearthrift)return FLinearColor(1.f,.569f,.136f);
            if(Zone==AtlasMotion::Frostharp)return FLinearColor(1.f,.734f,.317f);
            return FLinearColor(1.f,.636f,.181f);
        }

        static UProceduralMeshComponent* Make(AActor* Owner,USceneComponent* Parent,bool Atmosphere)
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient);
            Mesh->SetupAttachment(Parent);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCastShadow(false);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetAffectDistanceFieldLighting(false);
            Mesh->SetVisibleInRayTracing(false);
            Mesh->SetReceivesDecals(false);
            Mesh->ComponentTags.Add(Atmosphere?TEXT("AtlasWake"):TEXT("AtlasRange"));
            return Mesh;
        }

        static UMaterialInterface* Finish()
        {
            static const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("ClassicAtlasFinish"));
            if(Plain||!FluxSilver::Enabled())return nullptr;
            static TWeakObjectPtr<UMaterialInterface> Cache;
            if(auto* Material=Cache.Get())return Material;
            // The ordinary RailArt materials are already present. Leave
            // them in place if either of the two new resources is absent.
            auto* Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Finish/T_AtlasStrata.T_AtlasStrata"),
                                                 nullptr,LOAD_NoWarn|LOAD_Quiet);
            if(!Texture)return nullptr;
            Cache=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasSurface.M_AtlasSurface"),
                                                nullptr,LOAD_NoWarn|LOAD_Quiet);
            return Cache.Get();
        }
        static AtlasRelief::FHeadwaters Springs()
        {
            AtlasRelief::FHeadwaters Flow{};
            int32 Count=0;
            auto XYZ=[](const double* P){return V{P[0],P[1],P[2]};};
            for(const auto& S:HearthriftAir)
            {
                if(S.Kind!=2)continue;
                const auto& Q=Edges[S.First];
                if(Count<3)Flow.Banks[Count++].Seat(XYZ(Q.Mid),XYZ(Q.Side),XYZ(Q.Bend));
            }
            check(Count==3);
            return Flow;
        }
        static bool Dress(AActor* Owner,FRange& Range)
        {
            auto* Paint=Finish();
            if(!Paint)return false;
            const bool Volcano=Range.Zone==AtlasMotion::Hearthrift;
            auto* Source=Range.Lamp.Get();
            auto* Ember=Volcano?UMaterialInstanceDynamic::Create(Paint,Owner):nullptr;
            if(Volcano&&!Ember)return false;
            static const auto Rivers=Springs();
            // RailArt has finished the contiguous section buffers. Fill
            // unused UV channels before any scene proxy is registered.
            for(int32 I=0;I<Pieces(Range.Zone);++I)
            {
                auto* C=Range.Parts[I].Get();
                check(C&&!C->IsRegistered());
                for(int32 K=0;K<C->GetNumSections();++K)
                {
                    const bool Flow=C->GetMaterial(K)==Source;
                    if(Flow&&!Volcano)continue;
                    auto* Shape=C->GetProcMeshSection(K);
                    for(auto& Vertex:Shape->ProcVertexBuffer)
                    {
                        const FVector P=Vertex.Position*(Scale/100.),N=Vertex.Normal;
                        const auto Map=AtlasRelief::Project(Range.Zone,I,Flow,{P.X,P.Y,P.Z},{N.X,N.Y,N.Z},Rivers);
                        Vertex.UV1=FVector2D(Map.U,Map.VCoord);
                        Vertex.UV2=FVector2D(Map.Kind,Map.Pitch);
                        Vertex.UV3=FVector2D(Map.Fill,Map.Lip);
                        if(Flow)Vertex.Color=FColor(27,4,1,0);
                    }
                    if(Ember)C->SetMaterial(K,Ember);
                    else C->SetMaterial(K,Paint);
                }
            }
            if(Ember)Range.Lamp=Ember;
            return true;
        }

        // Surfaces live in the same local frame as the emitter or stream
        // bed. Each strip is a sequence of bowed cross sections. The GPU
        // advances the material using one parameter, without vertex uploads.
        static UProceduralMeshComponent* Atmosphere(AActor* Owner,USceneComponent* Parent,
                                                      int32 Zone,UMaterialInstanceDynamic* Ink,bool Finished)
        {
            const auto List=Sheets(Zone);
            int32 Faces=0,Vertices=0;
            for(const auto& S:List)
            {
                Faces+=2*S.Across*(S.Count-1);
                Vertices+=(S.Across+1)*S.Count;
            }
            if(Faces>1500||Vertices>1200)return nullptr;
            FProcMeshSection Shape;
            Shape.ProcVertexBuffer.Reserve(Vertices);
            Shape.ProcIndexBuffer.Reserve(3*Faces);
            Shape.bEnableCollision=false;
            for(const auto& S:List)
            {
                for(int32 I=0;I<S.Count;++I)
                {
                    const auto& Guide=Edges[S.First+I];
                    const FVector Mid=Units(Guide.Mid),Span=Units(Guide.Side),Bend=Units(Guide.Bend);
                    for(int32 J=0;J<=S.Across;++J)
                    {
                        const double U=double(J)/S.Across,W=double(I)/(S.Count-1),X=U*2.-1.;
                        const int32 Index=Shape.ProcVertexBuffer.Num();
                        auto& Q=Shape.ProcVertexBuffer.AddDefaulted_GetRef();
                        Q.Position=Mid+Span*X+Bend*(1.-X*X);
                        Q.UV0=S.Cross?FVector2D(W,U):FVector2D(U,W);
                        Q.UV1=FVector2D(S.Kind,S.Phase);
                        Q.Color=FColor(S.R,S.G,S.B,(S.Kind==4&&J==0)?0:S.Opacity);
                        if(Finished&&S.Kind==2)Q.Color=FColor(225,27,4,uint8(AtlasRelief::Deposit(U,W,S.Phase)));
                        if(Finished&&S.Kind==3)Q.Color=FColor(240,57,8,217);
                        Shape.SectionLocalBox+=Q.Position;
                        if(I&&J)
                        {
                            const uint32 A=uint32(Index-2-S.Across),Z=uint32(Index);
                            Shape.ProcIndexBuffer.Append({A,Z,A+1,A,Z-1,Z});
                        }
                    }
                }
            }
            auto* Mesh=Make(Owner,Parent,true);
            Mesh->SetTranslucentSortPriority(-31);
            Mesh->SetProcMeshSection(0,Shape);
            Mesh->SetMaterial(0,Ink);
            return Mesh;
        }
        static const AField* Player(const AActor* Owner)
        {
            const auto* World=IsValid(Owner)?Owner->GetWorld():nullptr;
            const auto* PC=World?World->GetFirstPlayerController():nullptr;
            return PC?Cast<AField>(PC->GetPawn()):nullptr;
        }
    }

    void FRange::Rollback()
    {
        if(auto* Mesh=Air.Get())Mesh->DestroyComponent();
        Air.Reset();
        for(int32 I=AtlasMotion::MaxParts-1;I>=0;--I)
        {
            if(auto* Mesh=Parts[I].Get())Mesh->DestroyComponent();
            Parts[I].Reset();
        }
        Lamp.Reset();Wake.Reset();
        Zone=0;Clock={};PosedAt=-1.;Flash=-1;
    }

    void FRange::Install(AActor* Owner,int32 Climate,int32 Plan,int32 Weather,bool Shifted)
    {
        if(Present()||!AtlasMotion::Eligible(Climate,Plan,Weather)||Disabled()||
           !IsValid(Owner)||!IsValid(Owner->GetRootComponent()))return;
        const auto Assets=Assembly::Assets(Climate);
        for(const auto& Recipe:Assets)
        {
            if(!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Models")/(FString(Recipe.Name)+TEXT(".tri"))))
            {
                UE_LOG(LogTemp,Warning,TEXT("District skyline unavailable, missing %s"),Recipe.Name);
                return;
            }
        }
        for(int32 I=0;I<Assets.Num();++I)
        {
            auto* C=Assembly::Make(Owner,I?Parts[0].Get():Owner->GetRootComponent(),false);
            Parts[I]=C;
            const auto& Recipe=Assets[I];
            auto* Accent=RailArt::Load(C,Recipe.Name,Assembly::LampColor(Climate),0.f,false);
            if(I==0)Lamp=Accent;
            bool Ready=C->GetNumSections()==(Recipe.Pulse?2:1)&&IsValid(Accent)==Recipe.Pulse;
            int32 Faces=0;
            for(int32 K=0;K<C->GetNumSections();++K)
            {
                auto* Cell=C->GetProcMeshSection(K);
                if(!Cell||!C->GetMaterial(K)||Cell->bEnableCollision||Cell->ProcIndexBuffer.IsEmpty()){Ready=false;break;}
                Faces+=Cell->ProcIndexBuffer.Num()/3;
            }
            if(!Ready||Faces!=Recipe.Faces)
            {
                UE_LOG(LogTemp,Warning,TEXT("District skyline unavailable, incomplete %s"),Recipe.Name);
                Rollback();
                return;
            }
        }
        Zone=Climate;District=Plan;Mood=Weather;Split=Shifted;
        const bool Finished=Assembly::Dress(Owner,*this);
        if(Effects())
        {
            auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_AtlasWake.M_AtlasWake"),nullptr,LOAD_NoWarn|LOAD_Quiet);
            if(Master)
            {
                auto* Ink=UMaterialInstanceDynamic::Create(Master,Owner);
                if(Ink)
                {
                    Air=Assembly::Atmosphere(Owner,Parts[0].Get(),Zone,Ink,Finished);
                    if(Air.IsValid())Wake=Ink;
                }
            }
        }
        const auto* F=Assembly::Player(Owner);
        Draw(0.,F?F->OutputCab.Applied.Flash:100);
        for(int32 I=0;I<Assets.Num();++I)
        {
            auto* C=Parts[I].Get();
            if(!C){Rollback();return;}
            C->RegisterComponent();
            if(!C->IsRegistered()){Rollback();return;}
        }
        if(auto* C=Air.Get())
        {
            C->RegisterComponent();
            if(!C->IsRegistered()){C->DestroyComponent();Air.Reset();Wake.Reset();}
        }
    }
}

namespace AtlasVisual
{
    void FRange::Draw(double T,int32 Level)
    {
        const auto P=AtlasMotion::Pose(Zone,District,Mood,Split,T);
        if(PosedAt<0.||Zone==AtlasMotion::Rainwright)
            if(auto* Root=Parts[0].Get())
                Root->SetRelativeTransform(FTransform(Assembly::Angles(P.Base),Assembly::Cm(P.Base.P),
                                                      FVector(AtlasMotion::Scale*P.Extent)));
        for(int32 I=1;I<AtlasMotion::Pieces(Zone);++I)
        {
            const auto& Joint=P.Part[I];
            if(auto* C=Parts[I].Get())
                C->SetRelativeLocationAndRotation(Assembly::Cm(Joint.P)/AtlasMotion::Scale,Assembly::Angles(Joint));
        }
        const float Amount=FMath::Clamp(Level,0,100)*.01f;
        if(auto* Accent=Lamp.Get())
        {
            const FLinearColor Rest=Zone==AtlasMotion::Hearthrift?FLinearColor(1.03f,.177f,.032f):
                FLinearColor(.195f,.518f,.564f);
            const FLinearColor Color(float(P.Glow.X),float(P.Glow.Y),float(P.Glow.Z));
            Accent->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(Rest,Color,Amount));
        }
        if(auto* M=Wake.Get())
        {
            const float Power=FMath::Lerp(.24f,float(P.Power),Amount);
            M->SetVectorParameterValue(TEXT("AtlasState"),FLinearColor(float(T),Power,Amount));
        }
        Flash=Level;
        PosedAt=T;
    }

    void FRange::Advance(double Seconds)
    {
        if(!Present())return;
        const auto* Root=Parts[0].Get();
        if(!Root)return;
        const auto* F=Assembly::Player(Root->GetOwner());
        const int32 Level=F?F->OutputCab.Applied.Flash:100;
#if !UE_BUILD_SHIPPING
        if(ReviewAt>=0.)
        {
            if(PosedAt!=ReviewAt||Flash!=Level)Draw(ReviewAt,Level);
            return;
        }
#endif
        const bool Still=F&&F->Tune[6]<=.5f;
        if(Clock.Step(Seconds,Still)||Flash!=Level)Draw(Clock.Time,Level);
    }
}
