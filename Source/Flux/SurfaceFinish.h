#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Finish.h"
#include "Lacquer.h"
#include "ArsenalMetal.h"
#include "SilverLayer.h"
#include "TideplateSurface.h"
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
    {1.07f,.51f,35},{1.17f,-.31f,0},{.76f,.4f,35},{.88f,-.61f,35},
    {.93f,-.45f,35},{1.21f,.38f,0},{.83f,-.57f,35},{1.12f,.39f,35},
    // Archipelago. Brushed ocean lacquer, machined brass and ceramic plates.
    {1.16f,.28f,35},{.82f,-.26f,0},{1.07f,.42f,35},
    {.98f,-.47f,35},{.79f,.39f,35},{.92f,-.34f,35},
    {1.063f,0.286f,35}, // 67 Tocsin
    {1.070f,-0.143f,0}, // 68 Caroler
    {1.062f,0.221f,35}, // 69 Calliope
    {0.947f,-0.364f,35}, // 70 Dulcet
    {1.101f,0.000f,35}, // 71 Campana
    {1.010f,0.494f,35}, // 72 Rattlepin
    {1.078f,0.143f,0}, // 73 Timbrel
    {1.053f,-0.234f,35}, // 74 Octave
    {1.051f,0.312f,35}, // 75 Chancery
    {1.130f,-0.429f,35}, // 76 Bellowsong
    {0.981f,0.533f,0}, // 77 Chorister
    {1.041f,-0.299f,35}, // 78 Sorrel
    {1.047f,0.507f,0}, // 79 Nectar
    {1.127f,0.442f,35}, // 80 Briar
    {1.081f,-0.325f,35}, // 81 Sundew
    {1.077f,0.481f,35}, // 82 Morel
    {1.041f,-0.130f,35}, // 83 Kumquat
    {0.962f,0.403f,35}, // 84 Hazel
    {1.150f,0.663f,35}, // 85 Wisteria
    {1.003f,-0.338f,35}, // 86 Croton
    {1.046f,0.221f,0}, // 87 Snappea
    {1.110f,0.364f,35}, // 88 Nightshade
    {1.051f,0.195f,35}, // 89 Tuyere
    {1.047f,-0.325f,0}, // 90 Quench
    {1.135f,0.156f,35}, // 91 Riser
    {1.027f,0.325f,35}, // 92 Striker
    {1.142f,0.559f,35}, // 93 Cruet
    {1.049f,-0.338f,35}, // 94 Kettle
    {0.985f,-0.169f,35}, // 95 Gritter
    {1.091f,0.377f,35}, // 96 Bessemer
    {1.068f,0.208f,35}, // 97 Hardpan
    {0.982f,0.416f,0}, // 98 Swage
    {1.106f,-0.247f,35}, // 99 Dross
    {1.164f,0.546f,35}, // 100 Nautilus
    {0.975f,-0.169f,35}, // 101 Skate
    {1.073f,-0.338f,35}, // 102 Barbel
    {1.069f,0.624f,0}, // 103 Murex
    {0.941f,-0.299f,35}, // 104 Pipefish
    {1.121f,0.312f,35}, // 105 Clawfoot
    {1.042f,0.143f,35}, // 106 Petrel
    {1.127f,0.208f,35}, // 107 Whalefall
    {1.015f,-0.598f,35}, // 108 Abyssal
    {0.971f,0.182f,35}, // 109 Mackerel
    {1.081f,0.000f,0}, // 110 Corsair
    {1.040f,-0.377f,0}, // 111 Cowrie
    {0.995f,0.351f,35}, // 112 Remora
    {1.079f,-0.195f,35}, // 113 Paddle
    {1.141f,0.247f,35}, // 114 Trawler
    {0.952f,0.637f,35}, // 115 Narwhal
    {1.082f,-0.663f,35}, // 116 Oarfish
    {1.061f,0.351f,35}, // 117 Orison
    {1.060f,-0.351f,0}, // 118 Scarab
    {1.030f,0.364f,35}, // 119 Estrella
    {1.078f,-0.234f,35}, // 120 Janus
    {1.047f,0.416f,35}, // 121 Lunette
    {1.125f,0.000f,35}, // 122 Obelisk
    {1.124f,-0.611f,35}, // 123 Serpentis
    {1.046f,0.169f,0}, // 124 Sundial
    {1.139f,0.468f,35}, // 125 Nebula
    {0.991f,-0.403f,35}, // 126 Gemina
    {1.070f,0.611f,35}, // 127 Analemma
    {1.028f,-0.364f,0}, // 128 Khepri
    {1.101f,-0.286f,35}, // 129 Equinox
    {1.054f,0.273f,35}, // 130 Coronet
    {1.143f,0.208f,35}, // 131 Ananke
    {1.082f,0.572f,35}, // 132 Meteora
    {1.139f,-0.442f,35}, // 133 Celestine
    {1.106f,0.494f,35}, // 134 Gantline
    {1.066f,-0.390f,0}, // 135 Lanyard
    {1.185f,0.559f,35}, // 136 Hawser
    {1.054f,0.273f,35}, // 137 Marline
    {1.107f,-0.507f,35}, // 138 Rigger
    {1.161f,0.572f,35}, // 139 Bowline
    {1.167f,-0.312f,35}, // 140 Splice
    {1.088f,-0.533f,35}, // 141 Ratline
    {1.174f,0.416f,35}, // 142 Halyard
    {1.134f,-0.286f,0}, // 143 Carrick
    {1.044f,0.429f,0}, // 144 Bower
    {1.178f,0.221f,35}, // 145 Shackle
    {1.046f,-0.481f,35}, // 146 Deadeye
    {1.052f,0.533f,35}, // 147 Clipper
    {1.180f,-0.455f,35}, // 148 Bobstay
    {1.070f,0.598f,35}, // 149 Flemish
    {1.186f,-0.273f,35}, // 150 Sailmaker
    {1.097f,-0.455f,35}, // 151 Rimeguard
    {1.086f,0.234f,0}, // 152 Floe
    {1.179f,-0.611f,35}, // 153 Albedo
    {1.132f,0.481f,35}, // 154 Moraine
    {1.067f,-0.312f,35}, // 155 Niveus
    {1.192f,-0.559f,35}, // 156 Icefall
    {1.020f,0.377f,35}, // 157 Firn
    {1.149f,0.533f,35}, // 158 Nunatak
    {1.176f,-0.455f,35}, // 159 Glissade
    {1.070f,0.559f,0}, // 160 Snowcap
    {1.136f,-0.273f,35}, // 161 Vitrice
    {1.173f,0.156f,35}, // 162 Rookery
    {1.050f,0.416f,0}, // 163 Facet
    {1.171f,-0.299f,35}, // 164 Driftglass
    {1.175f,0.208f,35}, // 165 Halite
    {1.071f,-0.494f,35}, // 166 Skater
    {1.110f,0.507f,35}, // 167 Whiteout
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
        if(Tideplate::Printed(Finish)&&Part.EndsWith(TEXT("_preview")))Part=TEXT("preview");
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
        if(Tideplate::Printed(Finish)){
   Parent=Tideplate::Resolve(Finish);
   if(Parent)return;
  }
  if(Finish>=SkyRuns::Coats&&!Tideplate::Printed(Finish)&&!FParse::Param(FCommandLine::Get(),TEXT("ClassicPassageMetal"))){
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
#if WITH_EDITOR
        if(Map&&Map->IsDefaultTexture())Map->BlockOnAnyAsyncBuild();
#endif
        if(!Map||Map->GetPathName()!=TEXT("/Game/Finish/T_Workshop.T_Workshop")||
           Map->SRGB||Map->GetSizeX()!=2048||Map->GetSizeY()!=2048||
           !FMath::IsNearlyEqual(M->K2_GetScalarParameterValue(TEXT("WorkshopDepth")),1.f))return nullptr;

        // Use the packed 4K brush grain on detailed equipment. The native 2K base tile
        // remains valid for unsupported devices and for inspection comparisons.
        if(auto* Die=ArsenalMetal::Family(Id))M->SetTextureParameterValue(TEXT("WorkshopTile"),Die);
        else if(auto* Tile=FluxLacquer::Detail())M->SetTextureParameterValue(TEXT("WorkshopTile"),Tile);
        else Map->bForceMiplevelsToBeResident=true;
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
  if(Tideplate::Printed(Finish))Tideplate::Prepare(Mesh,M,Finish);
        return M;
    }
};
}

