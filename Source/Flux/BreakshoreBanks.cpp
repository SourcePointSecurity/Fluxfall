#include "BreakshoreBanks.h"
#include "BreakshoreBankRules.h"
#include "Breakshore.h"
#include "Field.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"

namespace Breakshore::Banks
{
namespace Flora
{
struct FPatch
{
    FVector Root{},WindAxis{},Shock{};
    double Last=-2.;
    int Seed=0;
    bool Active=false;
    double Strength=0.;
};

static FColor Pigment(int Red,int Green,int Blue)
{
    auto C=FLinearColor::FromSRGBColor(FColor(uint8(Red),uint8(Green),uint8(Blue))).ToFColor(false);
    C.A=5;
    return C;
}

struct FPalette
{
    FColor Earth,Edge,Low,Mid,Blade,Tip,Stalk,Seed,Cap;
};
static FPalette Palette(int Form)
{
    if(Form==Strand)return {
        Pigment(108,75,46),Pigment(206,168,124),Pigment(26,70,59),Pigment(66,127,85),
        Pigment(110,163,80),Pigment(196,216,110),Pigment(151,151,65),Pigment(203,140,61),Pigment(250,219,121)};
    if(Form==Delta)return {
        Pigment(30,39,34),Pigment(69,81,67),Pigment(20,74,62),Pigment(39,122,78),
        Pigment(79,163,82),Pigment(155,205,123),Pigment(124,158,54),Pigment(104,56,40),Pigment(182,108,61)};
    return {
        Pigment(22,37,37),Pigment(53,93,106),Pigment(68,52,35),Pigment(105,102,44),
        Pigment(144,133,48),Pigment(205,177,69),Pigment(50,80,80),Pigment(94,126,125),Pigment(216,205,172)};
}

struct FBuilder
{
    TArray<FVector>& Rest;
    TArray<float>& Weight;
    TArray<FVector> Normals;
    TArray<FVector2D> UV;
    TArray<FColor> Ink;
    TArray<int32> Tri;
    FPalette Dye;
    int Water;
    FVector Up=FVector::UpVector;
    FBuilder(TArray<FVector>& V,TArray<float>& W,int CoastKind,int N)
        :Rest(V),Weight(W),Dye(Palette(CoastKind)),Water(CoastKind)
    {
        const int Size=N*VerticesPerPatch;
        Rest.Reserve(Size);Weight.Reserve(Size);UV.Reserve(Size);
        Normals.Reserve(Size);Ink.Reserve(Size);Tri.Reserve(Size*6);
    }
    int Vertex(FVector P,FVector Normal,FColor C,double Power)
    {
        Weight.Add(float(Power));Normals.Add(Normal);Ink.Add(C);
        UV.Emplace((P.X+P.Z*.72)/24.,(P.Y-P.Z*.37)/24.);
        return Rest.Add(P);
    }
    void Face(int A,int B,int C)
    {
        Tri.Append({A,B,C,C,B,A});
    }
    void Shade(FVector P,int Seed)
    {
        // Three tapering rootlets. The short intervening vertices are
        // sheltered by the lower leaves and the tips match the substrate.
        const int Base=Vertex(P+Up*1.09,Up,Dye.Earth,0.);
        for(int J=0;J<6;++J){
            const double A=Seed*.135+UE_DOUBLE_PI*J/3.+.049*((Seed+J*3)%9-4);
            const double Spread=J%2?4.7+.35*((Seed+J)%6):11.4+.93*((Seed*5+J)%7);
            Vertex(P+FVector(Spread*FMath::Cos(A),.79*Spread*FMath::Sin(A),0.),Up,Dye.Edge,0.);
        }
        for(int J=0;J<6;++J)Face(Base,Base+1+J,Base+1+(J+1)%6);
    }
    void Leaf(FVector Center,FVector Axis,int K,int Seed)
    {
        // Five facets meet on the central fold. Delta leaves rise almost
        // vertically. Sea oats fan out, while the kelp turns back on itself.
        const int Age=Seed+K*29;
        const double Scale=.78+.019*(Age%12);
        const FVector Across(-Axis.Y,Axis.X,0.);
        const FVector P=Center+Axis*(2.+Age%3);
        const double ReachOut=Water==Delta?9.+Age%10:18.+Age%7;
        const double Tall=(Water==Strand?15.+Age%13:Water==Delta?24.+Age%13:13.+Age%12)*Scale;
        const double Wide=(Water==Delta?2.1:Water==Strand?4.3:5.1)*Scale;
        const double Curl=(K%2?-1.:1.)*(.73+.068*(Age%9));
        const double Bend=(Water==Offshore?6.1:Water==Strand?3.3:2.9)*Curl;
        const double Flex=(Water==Strand?.78:Water==Delta?.96:.74)*(.85+.018*(Age%9));
        const double Rise=Water==Offshore?.83:Water==Strand?.68:.57;
        const FVector Mid=P+Axis*(ReachOut*(.36+.016*(Age%6)))+Across*Bend+Up*(Tall*Rise);
        const FVector Tip=P+Axis*(ReachOut*Scale)-Across*(Bend*.47)+Up*Tall;
        const auto Lit=(Up*.79-Axis*.37+Across*.49).GetSafeNormal();
        const auto Dark=(Up*.56-Axis*.27-Across*.79).GetSafeNormal();
        const int Base=Vertex(P-Across*(Wide*.51),Dark,Dye.Low,0.);
        Vertex(P+Across*(Wide*.51),Lit,Dye.Low,0.);
        Vertex(Mid-Across*Wide,Dark,Dye.Mid,.27*Flex);
        Vertex(Mid+Up*1.3-Axis*1.21,Lit,K%3?Dye.Blade:Dye.Tip,.27*Flex);
        Vertex(Mid+Across*Wide,Lit,Dye.Mid,.27*Flex);
        Vertex(Tip,Lit,K%4?Dye.Tip:Dye.Blade,Flex);
        Face(Base,Base+1,Base+3);Face(Base,Base+3,Base+2);Face(Base+3,Base+1,Base+4);
        Face(Base+2,Base+3,Base+5);Face(Base+3,Base+4,Base+5);
    }
    void Head(FVector Center,FVector Axis,int Seed)
    {
        const FVector Across(-Axis.Y,Axis.X,0.);
        if(Water==Offshore){
            // The pale ribbed limpets are attached to the pier, never the
            // moving kelp. Their nine asymmetric facets suggest a spiral.
            const FVector P=Center+Axis*(12.+Seed%7)+Up*.36;
            const double R=4.8+(Seed%7)*.43;
            const int Base=Vertex(P+Up*7.6+Axis*1.64,Up,Dye.Cap,0.);
            for(int J=0;J<9;++J){
                const double A=UE_DOUBLE_PI*2.*J/9.;
                const FVector V=Axis*FMath::Cos(A)+Across*FMath::Sin(A);
                const double W=J%3==0?.87:1.;
                Vertex(P+V*(R*W),(V+Up).GetSafeNormal(),J%3==1?Dye.Stalk:Dye.Seed,0.);
            }
            for(int J=0;J<9;++J)Face(Base,Base+1+J,Base+1+(J+1)%9);
            return;
        }
        const FVector P=Center+Axis*2.;
        const double H=(Water==Strand?28.:31.)+Seed%8;
        const double Bow=Water==Strand?11.+Seed%6:5.+Seed%4;
        const FVector Tip=P+Up*H+Axis*Bow+Across*(.84*(Seed%7-3));
        const FVector Shoulder=P+Up*(H*.64)+Axis*(Bow*.5);
        const auto Lit=(Up+Across).GetSafeNormal();
        const FVector Stem=Across*1.12;
        const int Base=Vertex(P-Stem,Lit,Dye.Low,0.);
        Vertex(P+Stem,Lit,Dye.Low,0.);
        Vertex(Shoulder-Stem,Lit,Dye.Stalk,.39);
        Vertex(Shoulder+Stem,Lit,Dye.Stalk,.39);
        Face(Base,Base+1,Base+2);Face(Base+2,Base+1,Base+3);
        const FVector Chest=FMath::Lerp(Shoulder,Tip,Water==Strand?.39:.52);
        const double R=(Water==Strand?2.75:2.31)+.14*(Seed%5);
        Vertex(Shoulder,Lit,Dye.Seed,.39);
        Vertex(Chest-Axis*R,Up,Dye.Seed,.65);
        Vertex(Chest+Across*R,Lit,Dye.Cap,.65);
        Vertex(Chest+Axis*R,Up,Dye.Seed,.65);
        Vertex(Chest-Across*R,Lit,Dye.Seed,.65);
        Vertex(Tip,Lit,Dye.Cap,1.);
        for(int J=0;J<4;++J){
            const int A=Base+5+J,B=Base+5+(J+1)%4;
            Face(Base+4,A,B);Face(Base+9,B,A);
        }
    }
    void Row(FVector Center,int Seed)
    {
        Shade(Center,Seed);
        for(int K=0;K<FanSize+2;++K){
            const double Spread=.042*((Seed+K*5)%11-5);
            const double Yaw=(Seed%83)*.21+(K<FanSize?K*.8976:K==FanSize?.81:4.13)+Spread;
            const FVector Axis(FMath::Cos(Yaw),FMath::Sin(Yaw),0.);
            if(K<FanSize)Leaf(Center,Axis,K,Seed);
            else Head(Center,Axis,Seed+(K-FanSize)*3);
        }
    }
};
}

// One component per coastal map. Only the flexible vertices of nearby
// clumps change and UpdateMeshSection keeps the original index and UV data.
struct FGarden
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<Flora::FPatch> Rows;
    TArray<FVector> Rest,Live;
    TArray<float> Weight;
    FVector Focus=FVector::ZeroVector;
    double Next=0.;
    int Water=0,Count=0;
    bool Sparse=false,Quiet=false,HasView=false,HadFooting=false;
#if !UE_BUILD_SHIPPING
    int Uploads=0,Updated=0,Footsteps=0,Sprays=0,NearCount=0;
    double TimeSpent=0.;
#endif
    void Push(int Start,int End,FVector A,FVector B,double Speed,bool Spray,double T)
    {
        if(Quiet||!HasView||Start<0||End>Rows.Num())return;
        const FVector Line=B-A;
        const double Length2=Line.SizeSquared2D();
        const double Inv=Length2>.0001?1./Length2:0.;
        const double Range=Spray?218.:127.;
        for(int K=Start;K<End;++K){
            auto& Row=Rows[K];
            if(T-Row.Last<.23)continue;
            const auto To=Row.Root-A;
            const double U=Unit((To.X*Line.X+To.Y*Line.Y)*Inv);
            const auto V=To-Line*U;
            if(V.SizeSquared2D()>=Range*Range)continue;
            const double Power=Spring(V.Size2D(),Spray,Speed);
            if(Power<.35)continue;
            FVector Axis=V.GetSafeNormal2D();
            if(!Spray)Axis=(Axis+Line.GetSafeNormal2D()*.44).GetSafeNormal2D();
            if(Axis.IsNearlyZero())Axis=Row.WindAxis;
            Row.Last=T;
            Row.Shock=Axis*Power;
#if !UE_BUILD_SHIPPING
            if(Spray)++Sprays;
            else ++Footsteps;
#endif
        }
    }
};

TSharedPtr<FGarden> Plant(AActor* Owner,const FSite& Site)
{
    const int Water=Coast(Site.District);
    if(!Water||Site.Channels.IsEmpty()||!IsValid(Owner)||!Owner->GetRootComponent()||
       FParse::Param(FCommandLine::Get(),TEXT("ClassicBanks")))return {};
    int Tier=0;
    FParse::Value(FCommandLine::Get(),TEXT("FluxWeather="),Tier);
    const bool Sparse=Tier==1;
    const int PerSide=Density(Water,Sparse);
    const int Total=2*PerSide*Site.Channels.Num();
    if(Total*VerticesPerPatch>MaxVertices)return {};
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!Paint)return {};
    auto State=MakeShared<FGarden>();
    auto& G=*State;
    G.Count=PerSide;G.Water=Water;G.Sparse=Sparse;G.Rows.Reserve(Total);
    Flora::FBuilder Kit(G.Rest,G.Weight,Water,Total);
    for(int Seat=0;Seat<Site.Channels.Num();++Seat){
        const auto& Lane=Site.Channels[Seat];
        for(int Side:{-1,1})for(int K=0;K<PerSide;++K){
            const auto Layout=Place(Site.District,Seat,Side,K,Sparse);
            auto& Row=G.Rows.AddDefaulted_GetRef();
            Row.Root=Lane.At(Layout.X,Layout.Y,Layout.Ground);
            Row.WindAxis=(Lane.Forward*.69+Lane.Side*(.48*Side)).GetSafeNormal2D();
            Row.Seed=Layout.Seed;
            Kit.Row(Row.Root,Row.Seed);
        }
    }
    if(G.Rest.Num()!=Total*VerticesPerPatch||G.Weight.Num()!=G.Rest.Num())return {};
    auto* Part=NewObject<UProceduralMeshComponent>(Owner);
    Part->SetupAttachment(Owner->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCastShadow(false);
    Part->SetVisibleInRayTracing(false);
    Part->SetReceivesDecals(false);
    Part->PrimaryComponentTick.bCanEverTick=false;
    Part->SetMaterial(0,Paint);
    Part->CreateMeshSection(0,G.Rest,Kit.Tri,Kit.Normals,Kit.UV,Kit.Ink,{},false);
    Part->RegisterComponent();
    if(!Part->IsRegistered()){
        Part->DestroyComponent();
        return {};
    }
    G.Mesh=Part;
    G.Live=G.Rest;
    return State;
}

void Visit(FGarden* Garden,AField& Field,bool Ground,double T)
{
    if(!Garden)return;
    auto& G=*Garden;
    const auto Here=Field.GetActorLocation();
    const auto Speed=Field.GetVelocity().Size2D();
    const auto Before=G.Focus;
    const bool WasGrounded=G.HadFooting;
    G.Quiet=Field.Tune[6]<=.5f;
    G.HasView=true;
    G.Focus=Here;
    G.HadFooting=Ground&&Here.Z>45.&&Here.Z<156.;
    // A respawn or a jump between layers is not a brush with the bank.
    if(!G.Quiet&&G.HadFooting&&WasGrounded&&Speed>=90.&&
       FVector::DistSquared2D(Here,Before)<500.*500.){
        G.Push(0,G.Rows.Num(),Before,Here,Speed,false,T);
    }
}

void Splash(FGarden* Garden,FVector Point,int Seat,double T)
{
    if(!Garden||Seat<0)return;
    auto& G=*Garden;
    // A splash can only push growth belonging to its own channel.
    const int BeginRow=Seat*2*G.Count;
    G.Push(BeginRow,BeginRow+2*G.Count,Point,Point,0.,true,T);
}

void Wind(FGarden* Garden,double T)
{
    if(!Garden||!Garden->HasView||T+1.e-8<Garden->Next)return;
    auto& G=*Garden;
    auto* Part=G.Mesh.Get();
    if(!Part||!Part->IsRegistered())return;
    G.Next=T+Period;
#if !UE_BUILD_SHIPPING
    const double Started=FPlatformTime::Seconds();
    G.NearCount=0;
#endif
    bool Changed=false;
    for(int K=0;K<G.Rows.Num();++K){
        auto& Row=G.Rows[K];
        const double D2=FVector::DistSquared2D(G.Focus,Row.Root);
        const bool Active=!G.Quiet&&D2<2960.*2960.;
        if(!Active&&!Row.Active)continue;
        Changed=true;
        Row.Active=Active;
        const int BeginVertex=K*VerticesPerPatch;
        if(!Active){
            for(int I=BeginVertex;I<BeginVertex+VerticesPerPatch;++I)G.Live[I]=G.Rest[I];
            Row.Last=-2.;Row.Strength=0.;
            continue;
        }
#if !UE_BUILD_SHIPPING
        ++G.NearCount;
#endif
        const double Amount=Smooth(Unit((2960.-FMath::Sqrt(D2))/875.));
        const auto Draft=Breeze(T,Row.Seed,G.Water,Row.Root.X,Row.Root.Y);
        const double Force=Recoil(T-Row.Last);
        const FVector Gust=(Row.WindAxis*Draft.Sway+Row.Shock*Force)*Amount;
        const FVector Side(-Row.WindAxis.Y,Row.WindAxis.X,0.);
        const FVector Eddy=(Row.WindAxis*Draft.Along+Side*Draft.Across)*Amount;
        const FVector Cross(-Eddy.Y,Eddy.X,0.);
        Row.Strength=Row.Shock.Size2D()*FMath::Abs(Force)*Amount;
        // The two feet of a blade or stalk stay anchored. All four
        // vertices on a seed's shoulder move together to keep its volume.
        auto SwayArm=[&](int Begin,int End,double Along,double Across){
            const FVector Move=Gust+Eddy*Along+Cross*Across;
            const double Lean=Move.SizeSquared2D()*.016;
            for(int I=BeginVertex+Begin+2;I<BeginVertex+End;++I){
                const double W=G.Weight[I];
                G.Live[I]=G.Rest[I]+Move*W-FVector(0.,0.,W*W*Lean);
#if !UE_BUILD_SHIPPING
                ++G.Updated;
#endif
            }
        };
        // Rotate the secondary gust around the fan once per cycle. These
        // unit-bounded phases need no per-vertex trig or extra mesh data.
        static constexpr double Phase[FanSize][2]={
            {1.,0.},{.623,.781},{-.222,.974},{-.900,.433},
            {-.900,-.433},{-.222,-.974},{.623,-.781}};
        for(int J=0;J<FanSize;++J){
            const auto& Petal=Phase[(J+Row.Seed)%FanSize];
            SwayArm(LeafStart(J),LeafStart(J+1),Petal[0],Petal[1]);
        }
        if(G.Water!=Offshore){
            SwayArm(HeadStart(0),HeadStart(1),-.83,.53);
            SwayArm(HeadStart(1),HeadStart(2),-.51,-.85);
        }
    }
    if(!Changed)return;
    Part->UpdateMeshSection(0,G.Live,{},{},{},{});
#if !UE_BUILD_SHIPPING
    G.TimeSpent+=FPlatformTime::Seconds()-Started;
    ++G.Uploads;
#endif
}

#if !UE_BUILD_SHIPPING
bool Inspect(FStage& Stage,int Seat,FProbe& View,bool Full)
{
    auto* Garden=Growth(Stage);
    if(!Garden||!Stage.Sites.Channels.IsValidIndex(Seat))return false;
    const auto& G=*Garden;
    auto* Part=G.Mesh.Get();
    if(!Part||!Part->IsRegistered()||!Part->IsVisible()||Part->GetNumSections()!=1||
       Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Part->GetGenerateOverlapEvents()||
       Part->CanEverAffectNavigation()||Part->CastShadow||Part->IsComponentTickEnabled()||!Part->GetMaterial(0))return false;
    const auto* Data=Part->GetProcMeshSection(0);
    if(!Data||Data->bEnableCollision||Data->ProcIndexBuffer.Num()%3||Data->ProcVertexBuffer.Num()!=G.Live.Num()||
       G.Live.Num()!=G.Rest.Num()||G.Rest.Num()>MaxVertices||G.Rest.Num()!=VerticesPerPatch*G.Rows.Num()||
       G.Rows.Num()!=Stage.Sites.Channels.Num()*2*G.Count||G.Count!=Density(G.Water,G.Sparse))return false;
    const int Focus=(Seat*2+1)*G.Count+(G.Count-1)/2;
    if(!G.Rows.IsValidIndex(Focus))return false;
    const int Tip=Focus*VerticesPerPatch+LeafStart(1)-1;
    const auto& Subject=G.Rows[Focus];
    View={};
    View.Mesh=Part;
    View.Root=Subject.Root;View.Tip=G.Live[Tip];View.StaticTip=G.Rest[Tip];
    View.Patches=G.Rows.Num();View.Vertices=G.Live.Num();View.Faces=Data->ProcIndexBuffer.Num()/3;
    View.Uploads=G.Uploads;View.Updated=G.Updated;View.Footsteps=G.Footsteps;View.Sprays=G.Sprays;
    View.NearCount=G.NearCount;View.Sparse=G.Sparse;View.Quiet=G.Quiet;
    View.Cost=G.Uploads?G.TimeSpent*1000000./G.Uploads:0.;
    View.Force=Subject.Strength;View.Offset=FVector::Dist(View.Tip,View.StaticTip);
    if(!Data->ProcVertexBuffer[Tip].Position.Equals(View.Tip,.01))return false;
    auto Drift=[&](int Stop){
        const int Slot=Focus*VerticesPerPatch+Stop-1;
        const auto DeltaV=Data->ProcVertexBuffer[Slot].Position-G.Rest[Slot];
        return G.Weight[Slot]>0.f?DeltaV*(1./G.Weight[Slot]):DeltaV;
    };
    View.Fan=(Drift(LeafStart(1))-Drift(LeafStart(2))).Size2D();
    View.Heads=(Drift(HeadStart(1))-Drift(HeadStart(2))).Size2D();
    if(!Full)return true;
    for(const auto Index:Data->ProcIndexBuffer)if(Index>=uint32(G.Live.Num()))return false;
    for(int K=0;K<G.Rows.Num();++K){
        const auto& Row=G.Rows[K];
        const int Cell=K/(2*G.Count),Sign=K/G.Count%2?1:-1;
        const auto& Lane=Stage.Sites.Channels[Cell];
        const auto Placed=Place(Stage.Sites.District,Cell,Sign,K%G.Count,G.Sparse);
        if(!Lane.At(Placed.X,Placed.Y,Placed.Ground).Equals(Row.Root,.001))return false;
        for(int J=0;J<VerticesPerPatch;++J){
            const int I=K*VerticesPerPatch+J;
            const auto V=G.Live[I];
            if(V.ContainsNaN()||!Data->ProcVertexBuffer[I].Position.Equals(V,.01)||
               ((!Row.Active||G.Weight[I]==0.f)&&!V.Equals(G.Rest[I],.001))||
               FVector::DistSquared2D(V,Row.Root)>MaxRadius*MaxRadius)return false;
            const FVector Local=V-Lane.Origin;
            const double X=Local|Lane.Forward;
            const double Y=Local|Lane.Side;
            if(FMath::Abs(X)>Reach||FMath::Abs(Y)>Reach||Local.Z<Placed.Ground-.01||Local.Z>MaxHeight)return false;
            const double Space=Y*Sign-Bank(G.Water,X,Cell);
            View.Gap=FMath::Min(View.Gap,Space);
            View.Height=FMath::Max(View.Height,Local.Z);
        }
    }
    return View.Gap>=20.&&View.Height>=12.&&View.Faces>0;
}
#endif
}
