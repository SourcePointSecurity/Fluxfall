// Included inside namespace Outland, after the marker constructors.
// A single static registration is shared by all walls, equipment and the quay.
// Vertices are relative to the fixed dock root, never its moving lamp or skiff.
namespace Yard
{
static const FColor Iron(26,47,69),Slate(57,88,104),Clay(156,95,61),Ivory(235,222,181);
static const FColor Bronze(212,152,70),Lemon(246,215,142);

static FColor Accent(const FPlan& Plan)
{
    static const FColor CoastPaint[]={
        {101,165,208},{99,185,167},{209,142,78},{151,167,98},{184,133,176},
        {108,156,196},{99,161,170},{185,130,87},{174,106,127},{129,154,191}};
    static const FColor CinderPaint[]={
        {47,174,160},{70,147,159},{209,107,65},{231,146,56},{115,181,212},
        {129,125,192},{71,163,161},{206,103,108},{113,137,189},{199,115,85}};
    const auto C=Plan.Reach?CinderPaint[Plan.Row]:CoastPaint[Plan.Row];
    const int Shift=6*(Plan.Shade-2);
    return FColor(uint8(int(C.R)+Shift),C.G,uint8(int(C.B)-Shift));
}

struct FStamp
{
    FProcMeshSection Part;
    const FVector Pivot;
    FVector Origin=FVector::ZeroVector,Across=FVector::ForwardVector,Out=FVector::RightVector;
    int32 Models=0,Missing=0;
    bool Valid=true;

    explicit FStamp(const FVector& Start):Pivot(Start)
    {
        Part.bEnableCollision=false;
        Part.bSectionVisible=true;
        Part.ProcIndexBuffer.Reserve(3*9300);
        Part.ProcVertexBuffer.Reserve(3*9300);
    }
    int32 Faces()const{return Part.ProcIndexBuffer.Num()/3;}
    void Frame(FVector Position,FVector SpanWidth)
    {
        Origin=Position-Pivot;
        Across=SpanWidth;
        Out=FVector(-SpanWidth.Y,SpanWidth.X,0.);
    }
    FVector Rotate(const FVector& P)const{return Across*P.X+Out*P.Y+FVector(0,0,P.Z);}
    static FColor Pigment(const FColor& Tint,uint8 Level)
    {
        auto C=FLinearColor::FromSRGBColor(Tint).ToFColor(false);
        C.A=Level;
        return C;
    }
    void Tri(const FVector& A,const FVector& B,const FVector& C,FColor Ink)
    {
        if(!Valid)return;
        const FVector DX=(B-A).GetSafeNormal(1.e-14);
        const FVector N=((C-A)^(B-A)).GetSafeNormal(1.e-14);
        if(!DX.IsNormalized()||!N.IsNormalized()||Faces()>=MaxFaces){Valid=false;return;}
        const FVector DY=N^DX;
        const FProcMeshTangent Basis(DX,false);
        for(const FVector& P:{A,B,C})
        {
            Part.ProcIndexBuffer.Add(uint32(Part.ProcVertexBuffer.Num()));
            auto& Point=Part.ProcVertexBuffer.AddDefaulted_GetRef();
            Point.Position=P;Point.Normal=N;Point.Color=Ink;
            Point.Tangent=Basis;Point.UV0=FVector2D(DX|P,DY|P)/145.;
            Part.SectionLocalBox+=P;
        }
    }
    void Face(const FVector& Mid,const FVector& U,const FVector& V,FColor Ink)
    {
        const FVector A=Mid-U-V,C=Mid+U+V;
        Tri(A,C,Mid+U-V,Ink);Tri(A,Mid-U+V,C,Ink);
    }
    void Solid(FVector Center,FVector HalfX,FVector HalfY,FVector HalfZ,FColor Ink)
    {
        Center=Origin+Rotate(Center);
        HalfX=Rotate(HalfX);HalfY=Rotate(HalfY);HalfZ=Rotate(HalfZ);
        Face(Center+HalfX,HalfY,HalfZ,Ink);Face(Center-HalfX,HalfZ,HalfY,Ink);
        Face(Center+HalfY,HalfZ,HalfX,Ink);Face(Center-HalfY,HalfX,HalfZ,Ink);
        Face(Center+HalfZ,HalfX,HalfY,Ink);Face(Center-HalfZ,HalfY,HalfX,Ink);
    }
    void Box(FVector Center,FVector Size,FColor Dye,uint8 Glow=9)
    {
        Solid(Center,{Size.X*.5,0,0},{0,Size.Y*.5,0},{0,0,Size.Z*.5},Pigment(Dye,Glow));
    }
    void Stay(FVector A,FVector B,double SpanWidth,FColor Dye)
    {
        const FVector H=(B-A)*.5;
        const FVector X=(H^(FMath::Abs(H.Z)<H.Size()*.94?FVector::UpVector:FVector::ForwardVector)).GetSafeNormal();
        const FVector Y=(H^X).GetSafeNormal();
        Solid((A+B)*.5,X*(SpanWidth*.5),Y*(SpanWidth*.5),H,Pigment(Dye,12));
    }
    bool Model(const FString& Key,FVector Offset,double Scale,
               const FRotator& Rot=FRotator::ZeroRotator,FVector Anchor=FVector::ZeroVector)
    {
        const auto& Data=FluxModelParts(Key);
        if(Data.IsEmpty()){++Missing;return false;}
        const FQuat Q=Rot.Quaternion();
        const auto Map=[&](const FVector& P){return Origin+Rotate(Offset+Q.RotateVector((P-Anchor)*Scale));};
        for(const auto& Pair:Data)
        {
            const auto& Vertices=Pair.Value.V;
            if(Vertices.Num()%3){Valid=false;return false;}
            const auto Colour=Pigment(Pair.Key,Pair.Key==FColor(255,233,160)?48:12);
            for(int32 J=0;J<Vertices.Num();J+=3)
                Tri(Map(Vertices[J]),Map(Vertices[J+1]),Map(Vertices[J+2]),Colour);
        }
        ++Models;
        return true;
    }
};

// Lantern Coast keeps its working cranes and signal yards. Five different
// rigging patterns and ten distinct cap profiles mark the original 50 sites.
// Every point of the whole structure is outside the gameplay perimeter.
static void Derrick(FStamp& G,const FPlan& Plan,FColor Paint)
{
    const double Ceiling=1860.+Plan.Berth*80.;
    const double Boom=Ceiling+350.;
    const double Side=Plan.Sign;
    const double HookX=(Plan.Berth-2)*178.;
    G.Box({0,0,270},{1690,899,540},Slate);
    G.Box({0,0,539},{1760,960,78},Iron);
    G.Box({0,0,585},{1890,1010,42},Bronze);
    for(double X:{-754.,754.})
    {
        G.Box({X,474,277},{172,133,555},Clay);
        G.Box({X,501,470},{185,137,67},Ivory);
        G.Box({X,0,(Ceiling+590)*.5},{132,255,Ceiling-571},Iron);
        G.Box({X,112,(Ceiling+590)*.5},{70,78,Ceiling-689},Paint);
        G.Box({X,0,736},{231,361,262},Slate);
        G.Stay({X-85.*Side,0,Ceiling-508},{X*.48,0,Ceiling},68.,Bronze);
        G.Stay({X,0,1330},{X,395,612},61.,Slate);
        G.Stay({X,0,1330},{X,-395,612},61.,Slate);
        G.Box({X,0,Ceiling+122},{177,281,131},Paint);
    }
    G.Box({0,0,Ceiling},{1850,310,121},Slate);
    G.Box({0,164,Ceiling},{1600,33,70},Paint);
    // The cable and wheel stay visible through the open trusses.
    G.Box({HookX,112,Ceiling-85},{261,192,177},Clay);
    G.Stay({HookX,170,Ceiling-104},{HookX,170,Ceiling-542},27.,Iron);
    G.Model(TEXT("estuary_wheel"),{HookX,171,Ceiling-542},3.1,FRotator(0,0,90));
    for(double X:{-442.,382.})
    {
        if((X>0)==(Side>0))G.Model(TEXT("estuary_crate"),{X,152,606},1.04);
        else G.Model(TEXT("estuary_barrel"),{X,202,606},1.26);
    }

    const double Run=Plan.Berth==0?-520.:Plan.Berth==1?380.:Plan.Berth==2?0.:Plan.Berth==3?-240.:520.;
    const double Peak=Boom+216.+(Plan.Row%5)*72.;
    const double Foot=Ceiling+60.;
    if(Plan.Row%5==0)
    {
        for(int32 K=-1;K<=1;++K)
        {
            const double X=K*353.;
            const double H=Peak-185.*FMath::Abs(K);
            G.Box({X,-5,(H+Foot)*.5},{176,178,H-Foot},Paint);
            G.Box({X,-5,H},{223,204,86},Ivory);
            G.Box({X,-5,H-145},{195,200,43},Iron);
        }
    }
    else if(Plan.Row%5==1)
    {
        G.Stay({Run,0,Foot},{Run,0,Peak},96.,Paint);
        G.Stay({-814,0,Boom},{814,0,Boom},91.,Slate);
        for(double X:{-767.,767.})G.Stay({X,4,Boom},{Run,4,Peak},23.,Bronze);
        G.Stay({Run,0,Boom},{-Run,0,Foot},49.,Iron);
        G.Box({-Run,0,Boom-107},{206,180,139},Ivory);
    }
    else if(Plan.Row%5==2)
    {
        G.Model(TEXT("estuary_gantry"),{0,0,Foot},1.03,FRotator(0,90,0));
        G.Stay({-392,20,Foot},{392,20,Foot+645},42.,Paint);
    }
    else if(Plan.Row%5==3)
    {
        for(double X:{-660.,660.})
        {
            G.Stay({X,0,Foot},{Run*.61,0,Peak},112.,Slate);
            G.Stay({X,7,Foot},{Run*.61,7,Peak-162},46.,Bronze);
        }
        G.Box({Run*.61,0,Peak},{239,174,191},Paint);
    }
    else
    {
        G.Box({0,0,Foot+144},{1172,284,297},Paint);
        for(int K=-2;K<=2;++K)G.Box({K*213.,151,Foot+145},{144,32,139},Ivory);
        G.Box({0,0,Foot+312},{1322,372,72},Iron);
        G.Stay({Run,0,Foot+318},{Run,0,Peak},76.,Bronze);
        G.Stay({Run-249,0,Peak-146},{Run+249,0,Peak-146},55.,Ivory);
    }
    if(Plan.Row>=5)
    {
        const double X=Side*754.;
        G.Stay({X,0,Ceiling+85},{X,0,Peak+173},44.,Bronze);
        G.Box({X,0,Peak+141},{132,133,154},Lemon,38);
        G.Box({X,0,Peak+231},{170,168,47},Paint);
    }
}

// A gate's east upright has tie plates at 12 and 106 cm. The display stays
// entirely between them, clear of the illuminated posts, opening and ferry.
static void Gates(FStamp& G,const FPlan& Plan,const FState& S,FColor Paint)
{
    for(int32 Way=0;Way<4;++Way)
    {
        const auto& M=S.Marker[Gate+Way];
        if(!M.Actor.IsValid())continue;
        const auto Key=Draw(Plan.Seed,42u+uint32_t(Way));
        const auto Axis=FRotator(0,Way*90.,0).RotateVector(FVector::RightVector);
        G.Frame(M.Pos+Axis*265.,Axis);
        for(double X:{-24.,24.})
        {
            G.Box({X,0,59},{8,18,96},Slate);
            G.Box({X,0,30},{10,20,11},Bronze);
        }
        G.Stay({-23,0,17},{23,0,98},8.,Paint);
        G.Box({0,6,60},{49,9,9},Iron);
        G.Box({0,0,91},{55,16,11},Paint);
        for(int32 I=0;I<=Plan.Berth;++I)G.Box({I*9.-18.,9,91},{5,3,6},Ivory);
        switch(Key%3)
        {
        case 0:
            G.Model(TEXT("convoy_ferry_anchor"),{0,13,57},1.04,FRotator(0,0,0),{-20.5,0,-7.7});break;
        case 1:
            G.Model(TEXT("beacon_sextant"),{0,13,58},.60,FRotator(0,90,0),{0,0,2.4});break;
        default:
            G.Model(TEXT("estuary_wheel"),{0,13,57},.34,FRotator(0,0,90));break;
        }
    }
}

static void Rack(FStamp& G,const FSpot& P,FColor Paint)
{
    // Wall cleats. The rear casting beds into the wall by 1.5 cm, enough
    // to follow the existing cladding and keep the thin hanger flush.
    const double Flip=(P.Key&1)?-1.:1.;
    G.Box({0,5,0},{222,13,116},Slate);
    G.Box({0,12,1},{209,5,104},Iron);
    for(double H:{-55.,55.})G.Box({0,12,H},{232,9,8},Paint);
    for(double X:{-101.,101.})
    {
        G.Box({X,14,0},{6,7,114},Clay);
        for(double Z:{-49.,49.})G.Box({X,17,Z},{8,6,8},Bronze);
    }
    const auto Variety=Draw(P.Key,3)%4u;
    const double Hanger=-40.*Flip;
    G.Box({Hanger,16,0},{23,7,97},Paint);
    if(Variety==0)G.Model(TEXT("kerb_coil"),{Hanger,20,0},.51,FRotator::ZeroRotator,{0,92,130});
    else if(Variety==1)G.Model(TEXT("estuary_wheel"),{Hanger,23,0},.656,FRotator(0,0,90));
    else if(Variety==2)G.Model(TEXT("beacon_sextant"),{Hanger,22,0},1.08,FRotator(0,90,0),{0,0,2.45});
    else G.Model(TEXT("convoy_ferry_anchor"),{Hanger,23,0},1.98,FRotator::ZeroRotator,{-20.5,0,-7.7});
    // Insulated tool bank. Individual rack heights are fixed for this wall.
    for(int32 J=0;J<4;++J)
    {
        const double X=Flip*(28.+J*18.);
        const double H=42.+double(Draw(P.Key,11u+uint32_t(J))%37u);
        G.Box({X,18,0},{11,11,H},J%2?Ivory:Paint);
        G.Box({X,18,H*.5},{13,13,10},Bronze);
        G.Box({X,18,-H*.5},{12,11,8},Clay);
    }
    for(double Z:{-14.,14.})G.Box({55.*Flip,25,Z},{82,7,7},Slate);
}
static void Stow(FStamp& G,const FSpot& P,FColor Paint)
{
    // The low rubber mat and both bands are part of the load. The tallest
    // dry-deck item is below 35 cm; nothing has a shield-sized silhouette.
    const bool Cargo=P.Seat==ESeat::Freight;
    const double Sign=(P.Key&1)?-1.:1.;
    const double Shift=Cargo?double(Draw(P.Key,3)%87u)-43.:0.;
    const double Size=Cargo?.31:.209;
    const double Bed=Cargo?4.:3.;
    const double W=Cargo?216.:178.,D=Cargo?82.:62.;
    G.Box({Shift,0,Bed*.5-.38},{W,D,Bed+.76},Iron);
    for(double EdgeSide:{-1.,1.})
    {
        G.Box({Shift,EdgeSide*(D*.5-1),Bed},{W+2,4,3.5},Paint);
        G.Box({Shift+EdgeSide*(W*.5-7),0,Bed},{5,D+2,3.5},Bronze);
    }
    const double Offset=Cargo?54.:42.;
    const bool Drum=(Draw(P.Key,2)%3u)==0;
    G.Model(Drum?TEXT("estuary_barrel"):TEXT("estuary_crate"),{Shift-Offset*Sign,0,Bed},Size);
    if(Cargo&&(P.Key&2u)&&!Drum)
        G.Model(TEXT("estuary_barrel"),{Shift+Offset*Sign,0,Bed},.269);
    else
    {
        G.Model(TEXT("estuary_rope"),{Shift+Offset*Sign,0,Bed},Cargo?.47:.316);
        // Low chocks keep the coil off the stack without adding an ammo cue.
        for(double Y:{-1.,1.})
            G.Box({Shift+Offset*Sign,Y*(Cargo?31.:22.),Bed+3.},{Cargo?43.:32.,7,6},Clay);
    }
}
static FBounds Read(const FFluxMapRect& Rect)
{
    return {Rect.Center.X,Rect.Center.Y,Rect.Center.Z,Rect.Half.X,Rect.Half.Y,Rect.Half.Z,Rect.Kind};
}

static bool Fits(const FSpot& P,const AField& F,const TArray<FVector>& Used,
                 const TArray<FFluxMapRect>& Rectangles)
{
    if(!Footprint(P))return false;
    const FVector Mid(P.X,P.Y,0);
    if(Highline::Reserved(F.Nav.Spans,Mid,P.Radius()))return false;
    for(const FVector& Q:Used)
        if(!ClearOf(P,Q.X,Q.Y,960.)||!AwayFromLane(P,0.,0.,Q.X,Q.Y))return false;
    // A dry container roof and a wall fixture require a clear approach on
    // the exterior. A mat additionally needs its entire footprint on deck.
    const bool Rim=P.Seat==ESeat::Rim;
    for(double Side:{-119.,0.,119.})
    {
        const FVector Front(P.XAt(Side,P.WalkOut()),P.YAt(Side,P.WalkOut()),0);
        if(!F.Nav.Connected(Front)||FMath::Abs(F.Nav.OnFloor(Front).Z)>1.)return false;
        if(Rim)
        {
            for(double Y:{-49.,49.})
            {
                const FVector At(P.XAt(Side,Y),P.YAt(Side,Y),0);
                if(!F.Nav.Connected(At)||FMath::Abs(F.Nav.OnFloor(At).Z)>1.)return false;
            }
        }
    }
    for(int32 I=0;I<Rectangles.Num();++I)
        if(I!=P.Source&&Intrudes(P,Read(Rectangles[I])))return false;
    return true;
}
static FAllocation Gather(const FPlan& Plan,const AField& F,const TArray<FVector>& Used,bool Dry)
{
    const auto& Rectangles=FluxMap(F.GetWorld());
    TArray<FSpot> Options;
    Options.Reserve(64);
    for(int32 I=0;I<Rectangles.Num();++I)
    {
        const auto B=Read(Rectangles[I]);
        if(Socket(B)==ESeat::Empty)continue;
        for(int32 Side=0;Side<2;++Side)Options.Add(Mount(Plan,B,I,Side));
    }
    if(Dry)for(int32 I=0;I<MaxOffsets;++I)Options.Add(Edge(Plan,I));
    // Fair shuffle within both bands. Wall and roof accents get the first
    // seats so an abundance of edge positions cannot crowd out the interior.
    Options.Sort([](const FSpot& A,const FSpot& B){
        if((A.Seat==ESeat::Rim)!=(B.Seat==ESeat::Rim))return B.Seat==ESeat::Rim;
        return A.Key<B.Key;
    });
    FAllocation Seats;
    for(const auto& P:Options)
    {
        if(Seats.Total>=MaxLoose)break;
        if((P.Seat==ESeat::Rim&&Seats.Edges>=EdgeLimit)||
           (P.Seat==ESeat::Freight&&Seats.Containers>=CargoLimit)||
           (P.Seat==ESeat::Frieze&&Seats.Friezes>=WallLimit))continue;
        if(Fits(P,F,Used,Rectangles))Seats.Accept(P);
    }
    return Seats;
}

static FPlan BuildPlan(const AField& F,const FState& S)
{
    const UFluxSave& Profile=*F.P;
    return Select(uint32(Profile.CampaignSeed),Profile.ProfileSlot,Profile.OutlandsCycle,
                  Profile.OutlandsReach,S.Site,uint32(F.LayoutSeed));
}
static void Dress(AField& F,const FState& S,const TArray<FVector>& Used)
{
    auto* Owner=S.Marker[Depot].Actor.Get();
    if(!Owner||!F.P||!Valid(S.Site)||FParse::Param(FCommandLine::Get(),TEXT("ClassicOutlandsYard")))return;
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!Finish)return;
    const FPlan Plan=BuildPlan(F,S);
    const auto Paint=Accent(Plan);
    const auto Seats=Gather(Plan,F,Used,WaterAt(*F.P,S.Site)==0);
    FStamp G(Owner->GetActorLocation());
    // The same fixed bearing on either side of north, outside every wall,
    // rail and the old north markers. The piles extend below the water skin.
    const FVector Base(Plan.QuayX,Plan.QuayY,-146.);
    bool Landmark=false;
    if(Plan.Reach==1)
    {
        G.Frame(Base,-FVector::RightVector);
        Landmark=G.Model(FString::Printf(TEXT("outlands_yard_%02d"),Plan.Site),FVector::ZeroVector,1.);
    }
    if(!Landmark)
    {
        G.Frame(Base,FVector::RightVector);
        Derrick(G,Plan,Paint);
    }
    Gates(G,Plan,S,Paint);
    for(int32 J=0;J<Seats.Total;++J)
    {
        const FSpot& P=Seats.Spots[J];
        G.Frame({P.X,P.Y,P.Z},FVector(P.U(),P.V(),0));
        if(P.Seat==ESeat::Frieze)Rack(G,P,Paint);
        else Stow(G,P,Paint);
    }
    if(!G.Valid||!G.Faces())
    {
        UE_LOG(LogTemp,Warning,TEXT("OutlandsYard rejected invalid section site=%d faces=%d"),S.Site,G.Faces());
        return;
    }
    auto* Mesh=Harbor::Part<UProceduralMeshComponent>(*Owner);
    Mesh->SetVisibleInRayTracing(false);Mesh->SetReceivesDecals(false);Mesh->SetCastShadow(false);
    Mesh->PrimaryComponentTick.bCanEverTick=false;
    Mesh->PrimaryComponentTick.bStartWithTickEnabled=false;
    Mesh->SetComponentTickEnabled(false);
    Mesh->ComponentTags.Add(FName(TEXT("OutlandsYard")));
    Mesh->SetProcMeshSection(0,G.Part);
    Mesh->SetMaterial(0,Finish);
    Mesh->RegisterComponent();
    if(!Mesh->IsRegistered()){Mesh->DestroyComponent();return;}
    Mesh->SetComponentTickEnabled(false);
#if !UE_BUILD_SHIPPING
    if(F.Test)UE_LOG(LogTemp,Display,TEXT("OutlandsYard reach=%d site=%d seed=%08x landmark=%d "
        "walls=%d cargo=%d edge=%d models=%d faces=%d sections=1 missing=%d"),
        Plan.Reach,Plan.Site,Plan.Seed,int32(Landmark),Seats.Friezes,Seats.Containers,Seats.Edges,G.Models,G.Faces(),G.Missing);
#endif
}

#if !UE_BUILD_SHIPPING
// Test cameras use a genuine connected standing point and the installed
// building's height. Stop visibility queries short of the invisible sea wall.
bool Vantage(AField& F,const FState& S,FVector& Focus,FVector& Feet)
{
    auto* Owner=S.Marker[Depot].Actor.Get();
    if(!Owner||!F.P||!Valid(S.Site)||!F.GetWorld())return false;
    TInlineComponentArray<UProceduralMeshComponent*> Pieces;
    Owner->GetComponents(Pieces);
    const FProcMeshSection* Section=nullptr;
    for(auto* Piece:Pieces)
    {
        if(!Piece||!Piece->ComponentHasTag(FName(TEXT("OutlandsYard"))))continue;
        if(Section||!Piece->IsRegistered()||!Piece->IsVisible()||Piece->GetNumSections()!=1||
            Piece->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Piece->CanEverAffectNavigation())return false;
        Section=Piece->GetProcMeshSection(0);
    }
    if(!Section||Section->bEnableCollision||!Section->bSectionVisible||
       Section->ProcIndexBuffer.IsEmpty()||Section->ProcIndexBuffer.Num()>MaxFaces*3)return false;
    const FPlan Plan=BuildPlan(F,S);
    const double Peak=Owner->GetActorLocation().Z+Section->SectionLocalBox.Max.Z;
    if(Peak<1770.||Peak>3940.)return false;
    const FVector Aim(Plan.QuayX,Plan.QuayY,Peak*.54+115.);
    const FCollisionQueryParams Query(NAME_None,false,&F);
    const auto& Footprints=FluxMap(F.GetWorld());
    const auto ClearCamera=[&](FVector P)
    {
        // Collision checks alone miss signs and projecting cladding around
        // the room bounds. Reserve a little extra space on both shoulders.
        for(const auto& R:Footprints)
            if(R.Kind<3&&FMath::Abs(P.X-R.Center.X)<R.Half.X+182.&&
               FMath::Abs(P.Y-R.Center.Y)<R.Half.Y+182.)return false;
        return true;
    };
    int32 BestScore=0;
    FVector BestStand=FVector::ZeroVector;
    for(double Distance:{3790.,4130.,3470.,4580.,5040.,5560.,6100.})
    {
        for(int32 Try=0;Try<23;++Try)
        {
            const double Delta=(Try%2?1.:-1.)*((Try+1)/2)*294.;
            const FVector Candidate=F.Nav.OnFloor({Aim.X-Distance,Aim.Y+Plan.Sign*(Delta-1130.),0});
            if(FMath::Abs(Candidate.Y)>9720.||!F.Nav.Connected(Candidate)||
               Highline::Reserved(F.Nav.Spans,Candidate,114.))continue;
            if(!F.Nav.Connected(Candidate+FVector(109,0,0))||!F.Nav.Connected(Candidate-FVector(109,0,0))||
               !F.Nav.Connected(Candidate+FVector(0,109,0))||!F.Nav.Connected(Candidate-FVector(0,109,0)))continue;
            const FVector Eye=Candidate+FVector(0,0,174);
            const FVector Forward=(Aim-Eye).GetSafeNormal();
            const FVector Side=FVector(-Forward.Y,Forward.X,0).GetSafeNormal();
            const FVector Behind=Eye-Forward*299.+FVector(0,0,32.);
            const FVector Left=Behind-Side*110.,Right=Behind+Side*110.;
            if(!ClearCamera(Eye)||!ClearCamera(Behind)||!ClearCamera(Left)||!ClearCamera(Right))continue;
            const auto Sees=[&](const FVector& From,const FVector& Goal)
            {
                const FVector End=From+(Goal-From)*((10320.-From.X)/(Goal.X-From.X));
                return !F.GetWorld()->LineTraceTestByChannel(From,End,ECC_Visibility,Query);
            };
            if(!Sees(Eye,Aim)||!Sees(Eye,{Aim.X,Aim.Y,Peak})||
               !Sees(Left,Aim)||!Sees(Right,Aim))continue;
            int32 Score=1;
            for(double Offset:{-680.,0.,680.})
            {
                const FVector Band(Aim.X,Aim.Y+Offset*1.4,Aim.Z);
                if(Sees(Eye,Band)&&Sees(Left,Band)&&Sees(Right,Band))Score+=3;
                if(Sees(Eye,{Aim.X,Aim.Y+Offset,871.})&&Sees(Right,{Band.X,Band.Y,Peak*.86}))Score+=2;
            }
            for(const auto& Mark:S.Marker)
                if(Mark.Actor.IsValid()&&FVector::DistSquared2D(Candidate,Mark.Pos)<820.*820.)Score-=4;
            if(Score>BestScore){BestScore=Score;BestStand=Candidate;}
            if(Score==16){Focus=Aim;Feet=Candidate;return true;}
        }
    }
    if(BestScore<7)return false;
    Focus=Aim;Feet=BestStand;return true;
}
#endif
}
