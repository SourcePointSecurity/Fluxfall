// Included inside EscortMetal::Fabrication. Seven casting marks indicate the
// local drawing plane. No texture work is done per-frame. The shared riveted
// metal material supplies the fine wear above this per-vertex enamel layer.
#include "PartnerGlaze.inl"
struct FPartnerSurface
{
    int32 Plate=INDEX_NONE;
    float Advance=0,Shift=0;
    explicit FPartnerSurface(const FString& Key)
    {
        if(!Key.StartsWith(TEXT("partner_"),ESearchCase::CaseSensitive))return;
        static const TCHAR* Prefixes[]={TEXT("partner_rime_"),TEXT("partner_brim_"),
            TEXT("partner_fin_"),TEXT("partner_mica_"),TEXT("partner_lux_")};
        static_assert(UE_ARRAY_COUNT(Prefixes)==UE_ARRAY_COUNT(DyeRGB));
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Prefixes));++I)
            if(Key.StartsWith(Prefixes[I],ESearchCase::CaseSensitive)){Plate=I;break;}
        if(Key.Contains(TEXT("_elbow_"))){Advance=14.5f;Shift=-.8f;}
        if(Key.Contains(TEXT("_tip_"))){Advance=27.f;Shift=-3.f;}
    }
    bool Printed(FColor C)const
    {
        return Plate!=INDEX_NONE&&C.R==153&&C.G==92&&C.B>=192&&C.B<=198;
    }
    FColor Sample(uint8 Layer,const FVector& P,FVector2D& UV)const
    {
        const float X=float(P.X),Y=float(P.Y),Z=float(P.Z);
        float U=0,V=0;
        switch(Layer)
        {
            case 192:U=(X+25)/50;V=(Y+18)/36;break;
            case 193:U=(Y+17)/34;V=(Z+14)/28;break;
            case 194:U=FMath::Abs(Y)/18;V=(Z+3)/27;break;
            case 195:U=(FMath::Abs(Y)+Advance)/42;V=(X+Shift+22)/43;break;
            case 196:U=(X+25)/50;V=(Z+15)/33;break;
            case 197:U=(X+13)/27;V=FMath::Abs(Y)/18;break;
            case 198:U=(X+14)/18;V=(Z+8)/16;break;
        }
        UV=FVector2D(FMath::Clamp(U,0.f,1.f),1.f-FMath::Clamp(V,0.f,1.f));
        const float A=FMath::Clamp(U*DyeWidth-.5f,0.f,float(DyeWidth-1));
        const float B=FMath::Clamp(V*DyeHeight-.5f,0.f,float(DyeHeight-1));
        const int32 I=int32(A),J=int32(B),I1=FMath::Min(I+1,DyeWidth-1),J1=FMath::Min(J+1,DyeHeight-1);
        auto Swatch=[&](int32 S,int32 T)
        {
            const uint32 RGB=DyeRGB[Plate][S+DyeWidth*T];
            return FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
        };
        const float H=A-I,K=B-J;
        const auto Row0=Swatch(I,J)*(1-H)+Swatch(I1,J)*H;
        const auto Row1=Swatch(I,J1)*(1-H)+Swatch(I1,J1)*H;
        auto Tone=(Row0*(1-K)+Row1*K).ToFColor(false);
        Tone.A=0;
        return Tone;
    }
    void Paint(RailArt::Detail::FBatch& Batch,const RailArt::Detail::FFace& Face)const
    {
        // Opaque placeholder cannot match a previous painted (alpha 0) fan.
        // That keeps seams between drawing planes separate at shared corners.
        auto& Vertices=Batch.Data.ProcVertexBuffer;
        const int32 First=Vertices.Num();
        Batch.Add(Face,FColor(0,0,0,255));
        for(int32 I=First;I<Vertices.Num();++I)
        {
            auto& V=Vertices[I];
            const FVector P(V.Position);
            V.Color=RailArt::Detail::Finish(Sample(Face.Swatch.B,P,V.UV1),P,FVector(V.Normal));
            V.UV2=FVector2D(1.,float(Face.Swatch.B-192));
        }
    }
    UMaterialInterface* Resolve(UMaterialInterface* Fallback)const
    {
        static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicPartners"))||
            FParse::Param(FCommandLine::Get(),TEXT("NoSurfaceFinish"));
        if(Plate==INDEX_NONE||Classic||!FluxSilver::Enabled())return Fallback;
        static const TCHAR* Sources[]={
            TEXT("/Game/Finish/T_Partner_Rime.T_Partner_Rime"),TEXT("/Game/Finish/T_Partner_Brim.T_Partner_Brim"),
            TEXT("/Game/Finish/T_Partner_Fin.T_Partner_Fin"),TEXT("/Game/Finish/T_Partner_Mica.T_Partner_Mica"),
            TEXT("/Game/Finish/T_Partner_Lux.T_Partner_Lux")};
        static_assert(UE_ARRAY_COUNT(Sources)==UE_ARRAY_COUNT(DyeRGB));
        static TWeakObjectPtr<UMaterialInstanceDynamic> Plates[UE_ARRAY_COUNT(Sources)];
        static bool Missing[UE_ARRAY_COUNT(Sources)]{};
        if(Missing[Plate])return Fallback;
        if(auto* Existing=Plates[Plate].Get())return Existing;
        auto* Film=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Partner.M_Partner"),nullptr,LOAD_NoWarn|LOAD_Quiet);
        auto* Map=LoadObject<UTexture2D>(nullptr,Sources[Plate],nullptr,LOAD_NoWarn|LOAD_Quiet);
#if WITH_EDITOR
        if(Film)Film->EnsureIsComplete();
        if(Map)Map->BlockOnAnyAsyncBuild();
#endif
        if(Film&&Map&&Map->SRGB&&!Map->VirtualTextureStreaming&&Map->GetSizeX()==2048&&Map->GetSizeY()==2048)
        {
            if(auto* Coat=UMaterialInstanceDynamic::Create(Film,GetTransientPackage()))
            {
                // Components share a single species instance. Only local UVs
                // vary between body, head and wings, including both LODs.
                Map->bForceMiplevelsToBeResident=true;
                Coat->SetTextureParameterValue(TEXT("PartnerEnamel"),Map);
                Plates[Plate]=Coat;
                return Coat;
            }
        }
        Missing[Plate]=true;
        UE_LOG(LogTemp,Display,TEXT("Partner enamel fallback %s film=%s size=%dx%d"),
            Sources[Plate],*GetNameSafe(Film),Map?Map->GetSizeX():0,Map?Map->GetSizeY():0);
        return Fallback;
    }
};
