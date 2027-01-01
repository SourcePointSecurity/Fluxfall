// Six independently articulated ornaments on a non-colliding rear mount.
// All engineering dimensions below are in neutral-chassis centimetres.
namespace Rivals
{
constexpr int Links=6;

static FColor Finish(int Id,int Swatch)
{
    // Deep lacquer, raised edge and the inlaid stripe share the die used by
    // the actual elemental attack. Existing chassis UVs and substrates survive.
    static constexpr unsigned Paint[][3]={
        {0x793940,0xe58846,0xffe0a4},{0x2e376b,0x6b9ea6,0xdfef73},
        {0x185260,0x3aafa9,0xffd494},{0x684232,0xeba43d,0xffefd1},
        {0x462657,0x99567f,0xd9bcfa},{0x37557c,0x9dbfd4,0xffdeb4}
    };
    const int Kind=int(Highcourt::Cards[Id].Kind);
    const int Band=Swatch==0||Swatch==1?0:Swatch==2||Swatch==3?1:2;
    auto C=FLinearColor::FromSRGBColor(Color(Paint[Kind][Band]));
    const float Gain=Swatch%2?.64f:1.f;
    return (C*Gain).ToFColor(false);
}

// Each strut is a tapered, closed extrusion. Build both the glazed metal and
// the recessed luminous filaments once when the actor enters the world.
struct FForge
{
    FBatch Sections[2];
    int Id=0,Triangles=0;
    void Spar(FVector2D A,FVector2D B,double Root,double Tip,double Depth,double X,int Channel)
    {
        const auto Axis=(B-A).GetSafeNormal();
        const FVector2D Cross(-Axis.Y,Axis.X);
        const FVector2D Edge[4]={A-Cross*Root,B-Cross*Tip,B+Cross*Tip,A+Cross*Root};
        FVector Corner[8];
        for(int K=0;K<8;++K)Corner[K]=FVector(X+(K<4?-Depth:Depth),Edge[K%4].X,Edge[K%4].Y);
        const FVector Center(X,(A.X+B.X)*.5,(A.Y+B.Y)*.5);
        const bool Live=Channel==3;
        auto Dye=Live?FColor::White:Finish(Id,Channel*2);
        if(!Live)Dye.A=uint8(Channel*32);
        auto Tri=[&](int I,int J,int K){
            FVector V[]={Corner[I],Corner[J],Corner[K]};
            auto N=((V[2]-V[0])^(V[1]-V[0])).GetSafeNormal();
            if((N|(V[0]-Center))<0.){Swap(V[1],V[2]);N=-N;}
            Sections[Live?1:0].Add(V,N,Dye,83.);
            ++Triangles;
        };
        Tri(0,1,2);Tri(0,2,3);Tri(4,5,6);Tri(4,6,7);
        for(int I=0;I<4;++I){
            const int J=(I+1)%4;
            Tri(I,J,J+4);Tri(I,J+4,I+4);
        }
    }
    void Rim(FVector2D Pivot,double Radius,double A,double B,int N,double Width,int Channel,double X)
    {
        auto PointAt=[&](int I){
            const double T=(A+(B-A)*double(I)/N)*UE_DOUBLE_PI/180.;
            return Pivot+FVector2D(FMath::Cos(T),FMath::Sin(T))*Radius;
        };
        for(int I=0;I<N;++I)Spar(PointAt(I),PointAt(I+1),Width,Width,Channel==3?.92:3.,X,Channel);
    }
    void Build(int Index)
    {
        const int Model=Highcourt::School(Id),Level=Index/2;
        // A socket and two concentric collars give each ornament a pivot.
        Rim({0,0},10.,0.,360.,12,3.6,0,0.);
        Rim({0,0},9.,0.,360.,12,1.6,2,4.);
        Rim({0,0},4.,0.,360.,8,1.9,3,5.);
        if(Model==0){ // Broadside. An engraved pennant with a forked tip.
            const double L=76.-Level*9.;
            Spar({3,0},{L,19},12.,5.,5.,0.,0);
            Spar({13,-2},{L-14.,-9.},10.,1.5,3.,1.,1);
            Spar({10,5},{L,23},2.7,.9,1.4,5.,2);
            Spar({19,2},{L-6.,17},1.7,.7,1.,6.,3);
            for(int I=0;I<3;++I)Spar({24.+I*8.,-4},{24.+I*8.,4.+I*2.},1.2,1.2,1.,6.,2);
        }else if(Model==1){ // Iris. Overlapping curved aperture blades.
            Rim({-4,39},39.,-85.,20.,10,10.,1,0.);
            Rim({-4,39},47.,-84.,20.,10,2.1,2,3.3);
            Rim({-4,39},39.,-69.,12.,10,1.9,3,3.4);
            Spar({32,37},{25,74},10.,.75,4.,0.,0);
        }else if(Model==2){ // Clock. Alternating hands with a weighted bob.
            const double L=Index%2?46.:78.;
            Spar({3,0},{L,0},6.,3.,4.,0.,1);
            Spar({L-7.,0},{L+16.,0},8.,.8,2.6,2.,2);
            Spar({12,0},{L+5.,0},2.,1.,.9,5.,3);
            Rim({-18,0},10.,0.,360.,12,3.,0,0.);
            Rim({-18,0},9.,0.,360.,12,1.35,3,4.);
            Spar({-11,0},{-4,0},4.,4.,3.,0.,2);
        }else if(Model==3){ // Undertow. Three hydrodynamic fins per side.
            Spar({4,0},{22,18},8.,12.,6.,0.,1);
            Spar({20,18},{63,29},12.,2.,6.,0.,0);
            Spar({15,23},{66,32},3.,.65,2.,5.,2);
            Spar({12,6},{59,28},1.7,1.,1.,7.,3);
            for(int J=0;J<3;++J)Spar({22.+J*9.,10.+J*2.},{31.+J*9.,-9.+J*6.},4.,1.5,2.,0.,1);
        }else if(Model==4){ // Lantern. Brass cage, token and hanging tassel.
            Spar({0,7},{0,28},3.,2.,2.2,0.,2);
            for(int S:{-1,1}){
                Spar({0,24},{S*16.,43},3.,2.,3.,0.,0);
                Spar({S*16.,43},{0,64},2.,3.,3.,0.,1);
            }
            Spar({0,30},{0,44},1.8,9.,3.,0.,3);
            Spar({0,44},{0,58},9.,1.8,3.,0.,3);
            Spar({0,61},{0,72},4.,1.3,2.,0.,2);
        }else{ // Spiral. A curled blade closes toward a luminous inner return.
            Spar({6,0},{39,0},7.,5.,4.,0.,1);
            Rim({39,23},23.,-90.,194.,21,5.,1,0.);
            Rim({39,23},27.,-90.,194.,21,1.7,2,3.);
            Rim({39,23},22.,-63.,185.,18,1.4,3,4.);
            Rim({36,23},11.,190.,435.,17,3.,3,0.);
            Spar({16,17},{27,21},4.,2.5,2.,0.,0);
        }
    }
};

static bool Fit(AActor* Owner,FRig& R,UMaterialInterface* Plate)
{
    if(R.Parts+Links>FRig::Capacity)return false;
    for(int J=0;J<Links;++J){
        auto* M=NewObject<UProceduralMeshComponent>(Owner);
        R.Mesh[R.Parts]=M;
        M->SetupAttachment(Owner->GetRootComponent());
        M->SetCanEverAffectNavigation(false);
        M->SetGenerateOverlapEvents(false);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCastShadow(false);
        M->SetReceivesDecals(false);
        FForge Forge;
        Forge.Id=R.Id;
        Forge.Build(J);
        for(int I=0;I<2;++I){
            auto& Batch=Forge.Sections[I];
            if(Batch.Section.ProcIndexBuffer.IsEmpty())return false;
            Batch.Finish(false);
            M->SetProcMeshSection(I,Batch.Section);
            M->SetMaterial(I,I?R.Light[J%2].Get():Plate);
        }
        R.Triangles+=Forge.Triangles;R.OverlayTriangles+=Forge.Triangles;
        R.Sections+=2;++R.Parts;
    }
    return true;
}

static void Pose(FRig& R,const Motion::FCard& Frame,double Time)
{
    const double Height=Frame.High.Z-Frame.Low.Z;
    const double Width=FMath::Max(-Frame.Low.Y,Frame.High.Y);
    const double Unit=Frame.Size;
    const int Model=Highcourt::School(R.Id);
    const double Wind=R.Signal[0],Open=R.Signal[2],Attack=R.Signal[1],Release=R.Signal[3];
    for(int I=0;I<Links;++I){
        auto* Part=R.Mesh[Frame.Count+I].Get();
        if(!Part)continue;
        const int Level=I/2,Sign=I%2?1:-1;
        const double Cover=FMath::Max(double(R.Cover[I%2]),double(FMath::Max(R.Cover[2],R.Cover[3])));
        const double Fold=Motion::Ease(Cover);
        const double Bob=FMath::Sin(Time*2.47+I*1.1);
        const double Scale=Unit*(1.+.12*Wind-.17*Open)*(1.-.75*Fold);
        double X=-.21*Width,Y=Sign*Width*(.58-.28*Fold);
        double Z=Frame.Low.Z+Height*(.57+.128*Level-.16*Fold);
        double Roll=Sign<0?180.:0.,Pitch=0.,Yaw=Sign*(7.+Attack*13.);
        if(Model==0){
            Roll+=Sign*(-8.-9.*Level+19.*Wind+42.*Open+3.*Bob);
            Y+=Sign*Unit*(17.*Wind-23.*Open);
        }else if(Model==1||Model==2||Model==5){
            const double Axis=I*60.+(Model==1?Wind*32.-Open*48.:Model==2?R.Rotor*(I%2?32.:-16.):R.Rotor*24.);
            const double Rad=Axis*UE_DOUBLE_PI/180.;
            X=-.41*Width;
            Y=Width*(.48+.12*Wind-.26*Fold)*FMath::Cos(Rad);
            Z=Frame.Low.Z+Height*(.72-.13*Fold)+Unit*(57.+14.*Wind)*FMath::Sin(Rad);
            Roll=-Axis+(Model==1?38.*Wind:Model==2?12.*Wind:22.*Bob-56.*Open);
            Yaw=Model==5?11.*Bob:0.;
            Pitch=9.*Release;
        }else if(Model==3){
            Pitch=Sign*(9.*Bob+21.*Wind);
            Roll+=Sign*(12.-9.*Level-35.*Wind+29.*Open);
            X-=Unit*(22.*Level+34.*Wind);
            Z+=Unit*(5.*Bob+9.*Release);
        }else{
            Y=Sign*Width*(.31+.22*Level)*(1.-.47*Fold);
            Z=Frame.Low.Z+Height*(.78+.055*Level-.16*Fold)+Unit*8.*Bob;
            Roll=180.+Sign*(9.*Bob+29.*Wind+31.*Open);
            Pitch=12.*Bob;
        }
        Part->SetRelativeTransform(FTransform(FRotator(Pitch,Yaw,Roll),FVector(X,Y,Z),FVector(Scale)));
    }
}
}
