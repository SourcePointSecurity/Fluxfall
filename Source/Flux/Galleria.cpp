#include "Galleria.h"
#include "ConcourseLayout.h"
#include "FluxShapeData.h"
#include "HAL/FileManager.h"
#include "Serialization/Archive.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Galleria
{
bool Classic()
{
    static const bool bOld = FParse::Param(FCommandLine::Get(),TEXT("ClassicBuildings"));
    return bOld;
}
EKit Region(int32 District)
{
    // Major halls pick up the prevailing craft of each district. Smaller
    // buildings always use the trade of their occupant.
    constexpr EKit Z=EKit::Zenith,K=EKit::Kiln,H=EKit::Haven,A=EKit::Arbour;
    constexpr EKit Regions[]={Z,K,A,H, Z,K,H,A, H,Z,A,K, A,K,Z, K,H,K,A};
    if(District>=64&&District<80)return Regions[15+(District-64)/4];
    if(District>=52&&District<64)return Regions[12+(District-52)/4];
    if(District>=44&&District<52)return Regions[8+(District-44)/2];
    if(District>=36&&District<44)return Regions[District-36];
    constexpr EKit Inner[]={Z,K,A,H,Z,K,H,A};
    return Inner[uint32(District)&7u];
}
namespace Detail
{
struct FStamp
{
    int32 Module,Face;
    double X,Y,Z,Width,Height,Depth;
    bool Inside,Roof;
};
struct FRange { const FStamp* Data; int32 Count; };
#include "GalleriaSites.inl"
static_assert(UE_ARRAY_COUNT(Ranges)==int32(EShell::Tram)+1);
constexpr int32 PartCount=10;
constexpr double Widths[]={300,600,300,360,600,100,600};
constexpr double Heights[]={400,100,400,245,74,130,150};
constexpr const TCHAR* Families[]={TEXT("zenith"),TEXT("kiln"),TEXT("haven"),TEXT("arbour")};
constexpr const TCHAR* Parts[]={TEXT("pier"),TEXT("crown"),TEXT("bay"),TEXT("inside"),TEXT("rail"),TEXT("way"),TEXT("clerestory")};
struct FFace
{
    FVector P[3];
    FColor Tint;
};
struct FTemplate
{
    bool Attempted=false;
    TArray<FFace> Faces;
    void Read(int32 Kit,int32 Unit)
    {
        Attempted=true;
        static const TCHAR* const Guides[]={TEXT("crumb_sill.tri"),TEXT("crumb_race.tri"),TEXT("crumb_diamond.tri")};
        const FString Name=Unit>=7?FString(Guides[Unit-7]):FString::Printf(TEXT("gall_%s_%s.tri"),Families[Kit],Parts[Unit]);
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Models")/Name)) || Data.Num()>128*1024)return;
        // Decimal coordinates, no locale conversion and no procedural randomness.
        if(Data.IsEmpty())return;
        const uint8* P=Data.GetData();
        const uint8* End=P+Data.Num();
        auto Skip=[&](){while(P<End&&(*P==' '||*P=='\r'||*P=='\n'||*P=='\t'))++P;};
        auto ReadValue=[&](double& Out)
        {
            Skip();
            bool Neg=P<End&&*P=='-';
            if(Neg)++P;
            if(P>=End||*P<'0'||*P>'9')return false;
            int32 V=0,Div=1;
            while(P<End&&*P>='0'&&*P<='9')
            {
                V=V*10+(*P++-'0');
                if(V>512)return false;
            }
            if(P<End&&*P=='.')
            {
                ++P;
                while(P<End&&*P>='0'&&*P<='9')
                {
                    if(Div>=1000)return false;
                    V=V*10+(*P++-'0');Div*=10;
                }
            }
            Out=(Neg?-V:V)/double(Div);
            return true;
        };
        TArray<FFace> Parsed;
        const FColor Light[]={FColor(255,203,114),FColor(255,134,72),FColor(109,251,255),FColor(255,142,170)};
        Skip();
        while(P<End)
        {
            if(Parsed.Num()>=(Unit==9?1200:768))return;
            double A[12];
            for(double& D:A)if(!ReadValue(D))return;
            for(int32 I=0;I<3;++I)if(A[I]<0||A[I]>255||A[I]!=int32(A[I]))return;
            FColor C{uint8(A[0]),uint8(A[1]),uint8(A[2]),255};
            const bool Signal=C==FColor(255,250,255);
            const bool Key=C==FColor(255,184,74);
            if(Signal)C=Light[Kit];
            if(Key)C=FColor(245,235,210);
            FFace& F=Parsed.AddDefaulted_GetRef();
            F.Tint=FLinearColor::FromSRGBColor(C).ToFColor(false);
            const bool Aqua=Unit>=7&&C==FColor(86,255,239);
            const bool Ceramic=Unit==7&&C==FColor(235,234,207);
            // A dim backplate behind instruments keeps their relief readable
            // beneath roofs. Only the lamps reach the 112+ emissive range.
            F.Tint.A=Aqua?210:Ceramic?39:Signal?160:Key?112:Unit==3?15:0;
            for(int32 I=0;I<3;++I)
            {
                const int32 J=3+I*3;
                F.P[I]={A[J],A[J+1],A[J+2]};
                if(Unit>=7)
                {
                    const auto& V=F.P[I];
                    const double R2=V.X*V.X+V.Y*V.Y;
                    if(Unit==7)
                    {
                        if(FMath::Abs(V.Y)>236.||V.Z<3.||V.Z>132.)return;
                        if(V.Z>5.)
                        {
                            if(FMath::Abs(V.Y)<203.||V.X>0.||V.X< -8.)return;
                        }
                        else if(FMath::Abs(V.X)>76.||FMath::Abs(V.Y)>197.)return;
                    }
                    if(Unit==8&&(R2>285.*285.||V.Z< -1.||V.Z>.1))return;
                    if(Unit==9&&(R2>110.*110.||V.Z<250.||V.Z>462.))return;
                }
                else if(A[J]<-4||A[J]>26||FMath::Abs(A[J+1])>Widths[Unit]*.5+.01||A[J+2]<-.01||A[J+2]>Heights[Unit]+.01)return;
            }
            if(Unit==7)
            {
                const bool Upper=F.P[0].Z>5.;
                for(const auto& Pnt:F.P)
                    if((Pnt.Z>5.)!=Upper||(Upper&&Pnt.Y*F.P[0].Y<=0.))return;
            }
            if(FVector::CrossProduct(F.P[2]-F.P[0],F.P[1]-F.P[0]).SizeSquared()<1.e-10)return;
            Skip();
        }
        if((Unit==7&&Parsed.Num()!=72)||(Unit==8&&Parsed.Num()!=280)||(Unit==9&&Parsed.Num()!=1040))return;
        Faces=MoveTemp(Parsed);
    }
};
static const TArray<FFace>& Surface(EKit Kit,int32 Unit)
{
    static FTemplate Cache[4][PartCount];
    FTemplate& Item=Cache[int32(Kit)][Unit];
    if(!Item.Attempted)Item.Read(int32(Kit),Unit);
    return Item.Faces;
}
struct FBatch
{
    FProcMeshSection Mesh;
    int32 LastA=0, LastB=0;
    void Add(const FVector& A,const FVector& B,const FVector& C,FColor Color)
    {
        const FVector N=FVector::CrossProduct(C-A,B-A).GetSafeNormal();
        const FVector U=FVector::CrossProduct(FMath::Abs(N.Z)>.97?FVector::ForwardVector:FVector::UpVector,N).GetSafeNormal();
        const FVector V=FVector::CrossProduct(N,U);
        auto AddVertex=[&](const FVector& P)
        {
            const int32 Id=Mesh.ProcVertexBuffer.AddDefaulted();
            FProcMeshVertex& Vertex=Mesh.ProcVertexBuffer[Id];
            Vertex.Position=P;Vertex.Normal=N;Vertex.Color=Color;
            Vertex.Tangent=FProcMeshTangent(U,false);
            Vertex.UV0={FVector::DotProduct(P,U)/150.,FVector::DotProduct(P,V)/150.};
            Mesh.SectionLocalBox+=P;
            return Id;
        };
        // Triangle fans arrive consecutively. Weld only identical coplanar corners.
        const auto& Vert=Mesh.ProcVertexBuffer;
        const bool Reuse=!Vert.IsEmpty() && Vert[LastA].Position==A && Vert[LastB].Position==C
            && Vert[LastA].Normal.Equals(N,1.e-8) && Vert[LastA].Color==Color;
        const int32 OldB=LastB;
        if(!Reuse)LastA=AddVertex(A);
        LastB=AddVertex(B);
        const int32 Third=Reuse?OldB:AddVertex(C);
        Mesh.ProcIndexBuffer.Add(LastA); Mesh.ProcIndexBuffer.Add(LastB); Mesh.ProcIndexBuffer.Add(Third);
    }
    void Stamp(const FSite& Site,const FStamp& S)
    {
        constexpr double X[]={1.,0.,-1.,0.},Y[]={0.,1.,0.,-1.};
        const FVector P(S.X,S.Y,S.Z+(S.Roof?Site.Height:0.));
        const FVector Normal(X[S.Face],Y[S.Face],0.);
        const FVector Right(-Normal.Y,Normal.X,0.);
        const double W=S.Width/Widths[S.Module],H=S.Height/Heights[S.Module];
        auto Project=[&](FVector Q)
        {
            return P+Normal*(S.Depth*Q.X)+Right*(W*Q.Y)+FVector(0.,0.,Q.Z*H);
        };
        for(const auto& F:Surface(Site.Kit,S.Module))
            Add(Project(F.P[0]),Project(F.P[1]),Project(F.P[2]),F.Tint);
    }
    void Submit(AActor* Owner,const FSite& Site,UMaterialInterface* Material,bool Interior,bool Station=false,bool Hall=false) const
    {
        if(Mesh.ProcVertexBuffer.IsEmpty())return;
        auto* C=NewObject<UProceduralMeshComponent>(Owner);
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(Owner->GetRootComponent());
        C->SetRelativeLocationAndRotation(Site.Base,FRotator(0.,Site.Yaw,0.));
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCastShadow(false);
        C->SetReceivesDecals(false);
        C->ComponentTags.Add(Hall?TEXT("ConcourseHall"):Station?TEXT("WaymarkStation"):TEXT("Galleria"));
        if(Interior)C->ComponentTags.Add(TEXT("GalleriaRoom"));
        C->SetProcMeshSection(0,Mesh);
        C->SetMaterial(0,Material);
        // Add bounding radius to measured distance so large halls don't vanish
        // at the camera-facing end. Original architecture is always underneath.
        const float Radius=float(Mesh.SectionLocalBox.GetExtent().Size());
        C->SetCullDistance(Radius+(Interior?3550.f:6850.f));
        C->RegisterComponent();
    }
};
}
#include "BreadcrumbMarks.inl"
#include "Concourse.inl"
void FBlocks::Build(AActor* Owner) const
{
    if(!Owner||Classic()||Sites.IsEmpty())return;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"));
    if(!Paint)return;
    for(const auto& S:Sites)
    {
        Detail::FBatch Main,Room;
        const auto& List=Detail::Ranges[int32(S.Shell)];
        for(int32 I=0;I<List.Count;++I)
        {
            const auto& A=List.Data[I];
            if(Trade::Active()&&Trade::Furniture(S,A,Main,Room))continue;
            (A.Inside?Room:Main).Stamp(S,A);
        }
        for(int32 J=0;J<S.Floors;++J)
        for(int32 Side:{0,1})
        {
            const double Width=952.-131.*J;
            Main.Stamp(S,{4,Side*2,(1-2*Side)*(Width*.5),0.,283.+280*J,794.,52.,.71,false,true});
            Main.Stamp(S,{4,Side*2+1,0.,(1-2*Side)*472.5,283.+280*J,Width-67.,52.,.71,false,true});
        }
        if(Trade::Active())
            FluxConcourse::Inside(int(S.Shell),[&](const FluxConcourse::FMount& A){Trade::Stamp(Room,int(S.Kit),A);});
        Breadcrumb::Stamp(Main,S.Kit,int32(S.Shell));
        Main.Submit(Owner,S,Paint,false);
        Room.Submit(Owner,S,Paint,true);
    }
}
}

