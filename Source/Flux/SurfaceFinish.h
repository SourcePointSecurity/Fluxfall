#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Finish.h"
#include "Lacquer.h"
#include "SilverLayer.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Optional, equip-only surface detail. All vertex data is scratch storage.
namespace FluxSurfaceFinish
{
struct FProfile
{
    float Scale,Skew;
    int32 Front;
};
// Third column is the support panel X in cm (0 for a pistol, negative for a vertical grip).
// Family order follows Finish.h. Unknown families retain their old finish.
inline constexpr FProfile Families[]={
    {1,.42f,-21},{1.28f,.11f,0},{.88f,.27f,32},{.79f,.56f,28},{1.14f,-.28f,-21},
    {.89f,.14f,33},{.97f,-.33f,27},{1.23f,.58f,0},{.91f,-.4f,32},{1.04f,.61f,33},
    {.78f,-.19f,28},{1.12f,.31f,-21},{1.06f,.48f,-21},{.87f,-.27f,33},{.81f,.52f,32},
    {1.16f,.18f,-21},{.76f,.42f,28},{1.07f,-.52f,-21},{1.12f,.58f,-21},{.83f,-.46f,32},
    {.92f,.16f,33},{.74f,-.38f,27},{1.09f,.35f,-21},{.86f,-.33f,32},{1.03f,.62f,-21},
    {.91f,-.43f,28},{1.08f,-.54f,-21},{.81f,.31f,35},{1.14f,.46f,-21},{.93f,-.22f,32},
    {1.23f,.16f,-21},{.79f,-.46f,30},{.95f,.32f,35},{1.14f,-.18f,-21},{.88f,.34f,30},
    {1.14f,.25f,27},{.75f,-.46f,34},{1.17f,.41f,-21},{1.04f,.26f,25},
    // Loomed stock on Sundog, brushed twin tubes, ceramic seed pod and the Krait belt feed.
    {1.13f,.54f,-21},{.85f,-.31f,32},{.97f,.32f,32},{.81f,-.56f,32},
    // Wound markers, cam and feed cover carry the same grain as the receiver.
    {.96f,-.42f,32},{.84f,.48f,32},{.79f,.36f,32},{1.22f,-.22f,0},
    // Celadon glass, pressure enamel, hot copper, blued plum, coastal blue and ceramic.
    {1.09f,.39f,35},{.84f,-.28f,32},{.98f,.55f,35},
    {.78f,-.38f,35},{.91f,.29f,35},{1.19f,-.36f,0},
    {1.07f,.51f,35},{1.17f,-.31f,0},{.76f,.4f,35},{.88f,-.61f,35}
};

struct FSurface
{
    int32 Id=INDEX_NONE;
    bool Frame=false;
    UMaterialInterface* Parent=nullptr;
    FSurface(const FString& Name,int32 Finish,bool IsGlove)
    {
        if(IsGlove||Finish<0||Finish>=int32(UE_ARRAY_COUNT(Enamel::Coats)))return;
        static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("NoSurfaceFinish"));
        if(Disabled)return;
        FString Prefix,Part;
        if(!Name.Split(TEXT("_"),&Prefix,&Part))return;
        if(Part==TEXT("machined_jacket"))Part=TEXT("frame");
        else if(Part==TEXT("machined_dial"))Part=TEXT("rotor");
        else if(Part==TEXT("machined_preview"))Part=TEXT("preview");
        // Preserve the ceramic finish mask and brushed metal of fitted collector parts.
        if((Prefix==TEXT("tapper")&&Part==TEXT("breaksong_frame"))||
           (Prefix==TEXT("longspur")&&Part==TEXT("northglass_frame"))||
           (Prefix==TEXT("tine")&&Part==TEXT("twinflash_frame")))Part=TEXT("frame");
        else if((Prefix==TEXT("tapper")&&Part==TEXT("breaksong_preview"))||
                (Prefix==TEXT("longspur")&&Part==TEXT("northglass_preview"))||
                (Prefix==TEXT("tine")&&Part==TEXT("twinflash_preview")))Part=TEXT("preview");
        else if((Prefix==TEXT("tapper")&&Part==TEXT("breaksong_choir"))||
                (Prefix==TEXT("longspur")&&Part==TEXT("northglass_rose"))||
                (Prefix==TEXT("tine")&&(Part==TEXT("twinflash_mirror_l")||Part==TEXT("twinflash_mirror_r")||
                  Part==TEXT("twinflash_key"))))Part=TEXT("rotor");
        Frame=Part==TEXT("cradle")||Part==TEXT("frame")||Part==TEXT("preview")||Part==TEXT("grip")||Part==TEXT("pump");
        if(!Frame&&Part!=TEXT("action")&&Part!=TEXT("mag")&&Part!=TEXT("rotor")&&
            Part!=TEXT("shuttle")&&Part!=TEXT("spindle")&&Part!=TEXT("cover")&&Part!=TEXT("trigger")&&
            Part!=TEXT("vent_l")&&Part!=TEXT("vent_r")&&Part!=TEXT("sleeve")&&
            Part!=TEXT("petal0")&&Part!=TEXT("petal1")&&Part!=TEXT("petal2")&&Part!=TEXT("fin_l")&&Part!=TEXT("fin_r")&&
            Part!=TEXT("carrier")&&Part!=TEXT("cam")&&Part!=TEXT("blade")&&Part!=TEXT("orbit")&&
            Part!=TEXT("belt")&&Part!=TEXT("roller")&&Part!=TEXT("shell")&&Part!=TEXT("mote")&&Part!=TEXT("pawl_l")&&Part!=TEXT("pawl_r"))return;
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Families));I++){
            if(Prefix==Enamel::Model(I)){Id=I;break;}
        }
        if(Id==INDEX_NONE)return;
        if(Finish>=SkyRuns::Coats&&!FParse::Param(FCommandLine::Get(),TEXT("ClassicPassageMetal"))){
            static TWeakObjectPtr<UMaterialInterface> Gilt;
            static bool Unavailable=false;
            if(!Gilt.IsValid()&&!Unavailable){
                Gilt=FluxSilver::Resolve(FluxSilver::ECoat::Award,TEXT("/Game/Finish/M_Passage.M_Passage"));
                Unavailable=!Gilt.IsValid();
            }
            if(Gilt.IsValid()){Parent=Gilt.Get();return;}
        }
        static TWeakObjectPtr<UMaterialInterface> Cached;
        static bool Missing=false;
        if(Missing)return;
        if(!Cached.IsValid()){
            auto* Base=FluxSilver::Resolve(FluxSilver::ECoat::Steel,TEXT("/Game/Finish/M_Workshop.M_Workshop"));
            if(!Base){
                Missing=true;
                UE_LOG(LogTemp,Display,TEXT("Workshop unavailable, retaining standard finishes"));
                return;
            }
            Cached=Base;
        }
        Parent=Cached.Get();
    }

    static bool Tangent(FVector N,FProcMeshTangent& Result)
    {
        if(N.ContainsNaN()||!N.IsNormalized())return false;
        const FVector A=N.GetAbs();
        const bool XY=A.Z>FMath::Max(A.X,A.Y);
        const FVector U=!XY&&A.X>A.Y?FVector::RightVector:FVector::ForwardVector;
        const FVector V=XY?FVector::RightVector:FVector::UpVector;
        FVector T=(V^N).GetSafeNormal();
        if((T|U)<0)T=-T;
        if(!T.IsNormalized())return false;
        Result=FProcMeshTangent(T,((N^T)|V)<0);
        return true;
    }

    UMaterialInstanceDynamic* Prepare(UProceduralMeshComponent* Mesh,int32 Finish,FColor C,
        const TArray<FVector>& Vertices,const TArray<FVector>& Normals,
        TArray<FColor>& Flags,TArray<FProcMeshTangent>& Basis) const
    {
        Flags.Reset();Basis.Reset();
        const int32 Num=Vertices.Num();
        if(!Parent||Num==0||Num%3||Num!=Normals.Num())return nullptr;
        auto* M=UMaterialInstanceDynamic::Create(Parent,Mesh);
        if(!M)return nullptr;
        auto* Map=Cast<UTexture2D>(M->K2_GetTextureParameterValue(TEXT("WorkshopTile")));
        if(!Map||Map->GetPathName()!=TEXT("/Game/Finish/T_Workshop.T_Workshop")||
           Map->SRGB||Map->GetSizeX()!=512||Map->GetSizeY()!=512||
           !FMath::IsNearlyEqual(M->K2_GetScalarParameterValue(TEXT("WorkshopDepth")),1.f))return nullptr;

        // Use the packed 4K brush grain on detailed equipment. The base 512 tile
        // remains valid for unsupported devices and for inspection comparisons.
        if(auto* Tile=FluxLacquer::Detail())M->SetTextureParameterValue(TEXT("WorkshopTile"),Tile);
        const auto& Cut=Families[Id];
        const int32 Sum=C.R+C.G+C.B;
        const bool Neutral=FMath::Max3(C.R,C.G,C.B)-FMath::Min3(C.R,C.G,C.B)<64;
        const bool Dark=Sum<=106;
        const bool Bronze=C==FColor(196,130,67)||C==FColor(195,129,64)||C==FColor(215,157,76);
        const bool Rail=Neutral&&Sum>=285&&Sum<598;
        const double SupportX=FMath::Abs(Cut.Front);
        Flags.Reserve(Num);Basis.Reserve(Num);
        for(int32 J=0;J<Num;J+=3)
        {
            const FVector N=Normals[J];
            FProcMeshTangent Axis;
            if(!Tangent(N,Axis)){Flags.Reset();Basis.Reset();return nullptr;}
            const FVector P=(Vertices[J]+Vertices[J+1]+Vertices[J+2])/3.;
            const bool Rear=P.X>=-8.&&P.X<=1.8&&P.Z<-2.5&&P.Z>-13.2;
            const bool Front=Cut.Front!=0&&FMath::Abs(P.X-SupportX)<(Cut.Front<0?3.4:6.6)
                &&P.Z<(Cut.Front<0?-3.2:-2.)&&P.Z>-13.;
            const bool Grip=Frame&&Neutral&&Sum<230&&FMath::Abs(P.Y)<5.8&&(Rear||Front);
            const double Facing=N.GetAbsMax();
            const bool Exposed=!Grip&&(Bronze||(Rail&&(Facing<.972||!Frame))||(Neutral&&Sum>=598&&Facing<.93));
            const bool Wear=!Grip&&!Dark&&!Exposed&&(Facing<.986||P.Z>3.2);
            const FColor Tag(Exposed?255:0,Grip?255:0,Wear?255:0,255);
            for(int32 I=0;I<3;++I){Basis.Add(Axis);Flags.Add(Tag);}
        }
        const auto& Style=Enamel::Coats[Finish];
        const FLinearColor Dye=FLinearColor::FromSRGBColor(C);
        const float Value=FMath::Clamp(Sum/240.f,.5f,1.38f);
        const bool Print=Finish!=0&&!Dark;
        M->SetVectorParameterValue(TEXT("Color"),Print?Enamel::RGB(Style.Body)*Value:Dye);
        M->SetVectorParameterValue(TEXT("Foil"),Enamel::RGB(Style.Detail)*Value);
        M->SetVectorParameterValue(TEXT("Substrate"),Dye);
        M->SetVectorParameterValue(TEXT("Alloy"),Bronze?FLinearColor(.61f,.324f,.11f):FLinearColor(.375f,.412f,.467f));
        M->SetVectorParameterValue(TEXT("CutProfile"),FLinearColor(Cut.Scale,Cut.Skew,((Id*17)%31)*.135f));
        M->SetScalarParameterValue(TEXT("Finish"),Print?float(Finish):0.f);
        return M;
    }
};
}

