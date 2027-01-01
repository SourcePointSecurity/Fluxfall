// Two sections per post. The icon and the A/B cap share one muted signal
// material. The silhouette identifies the perk even with no color contrast.
namespace Workshop
{
static FLinearColor Hue(ECard Card)
{
    if(Card==ECard::Guard)return {.22f,1.37f,1.82f};
    if(Card==ECard::Spotter)return {1.84f,1.12f,.29f};
    return {.51f,1.66f,.78f};
}
struct FDie
{
    FProcMeshSection Part[2];
    FColor Dye[5];
    FDie(ECard Card)
    {
        const uint32 Stock[]={0x14253a,0x51657b,0xe7d7aa,
            Card==ECard::Guard?0x2988aau:Card==ECard::Spotter?0xe18b26u:0x439e74u,0xffffff};
        for(int J=0;J<5;++J){
            const auto N=Stock[J];
            Dye[J]=FLinearColor::FromSRGBColor({uint8(N>>16),uint8(N>>8),uint8(N)}).ToFColor(false);
            Dye[J].A=0;
        }
        for(auto& S:Part)S.bEnableCollision=false;
    }
    void Face(FVector A,FVector B,FVector C,FVector Inner,int Tone)
    {
        auto N=((C-A)^(B-A)).GetSafeNormal();
        if(N.IsNearlyZero())return;
        if((N|(A-Inner))<0){Swap(B,C);N=-N;}
        auto& S=Part[Tone==4];
        const auto Base=uint32(S.ProcVertexBuffer.Num());
        const auto U=(B-A).GetSafeNormal();
        for(auto P:{A,B,C}){
            auto& V=S.ProcVertexBuffer.AddDefaulted_GetRef();
            V.Position=P;V.Color=Dye[Tone];V.Normal=N;V.Tangent=FProcMeshTangent(U,false);
            V.UV0=FVector2D((P|U)/30.,(P|(N^U))/30.);
            S.SectionLocalBox+=P;
        }
        S.ProcIndexBuffer.Append({Base,Base+1u,Base+2u});
    }
    void Shaft(FVector A,FVector B,double Width,double Tip,int Tone,int N=6)
    {
        const auto D=(B-A).GetSafeNormal();
        const auto U=(D^(FMath::Abs(D.Z)>.76?FVector::RightVector:FVector::UpVector)).GetSafeNormal();
        const auto V=D^U,Mid=(A+B)*.5;
        auto Ray=[&](int J){const double T=2.*UE_DOUBLE_PI*J/N;return U*FMath::Cos(T)+V*FMath::Sin(T);};
        for(int J=0;J<N;++J){
            const auto L=Ray(J),R=Ray(J+1);
            const auto X=A+Width*L,Y=A+Width*R,Z=B+Tip*L,Q=B+Tip*R;
            Face(X,Y,Q,Mid,Tone);Face(X,Q,Z,Mid,Tone);Face(X,Y,A,Mid,Tone);Face(Z,Q,B,Mid,Tone);
        }
    }
    void Print(ECard Card,int Seat)
    {
        Shaft({0,0,0},{0,0,8},36,31,0,10);
        Shaft({0,0,8},{0,0,14},30,27,2,10);
        Shaft({0,0,14},{0,0,23},27,20,3,10);
        Shaft({0,0,22},{0,0,75},11,13,1,8);
        Shaft({0,0,66},{0,0,88},17,12,0,8);
        Shaft({0,0,44},{0,0,48},14,14,4,8);
        Shaft({-7,0,118},{7,0,118},36,36,3,8);
        Shaft({-8,0,118},{8,0,118},30,30,0,8);
        for(int Sign:{-1,1}){
            const double D=Sign;
            Shaft({0,19*D,13},{0,17*D,75},5,4,2,6);
            Shaft({0,17*D,75},{0,31*D,114},6,5,1);
            Shaft({0,19*D,23},{0,18*D,43},6,6,3);
            auto Stroke=[&](double U,double V,double X,double Y,double R,int Tone=4){
                Shaft({10*D,U*D,118+V},{10*D,X*D,118+Y},R,R,Tone,5);
            };
            if(Card==ECard::Guard){
                for(int J:{-1,1}){
                    Stroke(0,20,18*J,13,3);
                    Stroke(18*J,14,15*J,-7,3);
                    Stroke(15*J,-6,0,-20,3);
                }
                Stroke(0,-9,0,10,3,2);
            }else if(Card==ECard::Spotter){
                for(int J=0;J<4;++J){
                    const auto A=FRotator(0,90.*J,0).Vector();
                    Stroke(22*A.X,22*A.Y,10*A.X,10*A.Y,3);
                    Stroke(12*A.X-9*A.Y,12*A.Y+9*A.X,-12*A.Y+9*A.X,12*A.X+9*A.Y,2,2);
                }
                Shaft({8*D,0,118},{14*D,0,118},5,4,4);
            }else{
                for(int J:{-8,6}){
                    Stroke(-18,J-5,0,J+6,3);
                    Stroke(18,J-5,0,J+6,3);
                }
                Stroke(0,-20,0,-13,2.5,2);
            }
            // The mast reaches x=17. Keep the bevel, badge and lettering
            // in three separate planes, all in front of the mast.
            auto Letter=[&](double U,double V,double X,double Y,double R){
                Shaft({21.5*D,-U*D,118+V},{21.5*D,-X*D,118+Y},R,R,4,5);
            };
            if(!Seat){
                Letter(-8,-61,0,-39,2);
                Letter(0,-39,8,-61,2);
                Letter(-5,-52,5,-52,1.8);
            }else{
                Letter(-6,-61,-6,-39,2);
                for(int V:{-39,-50}){
                    Letter(-6,V,5,V,2);Letter(5,V,8,V-5,2);
                    Letter(8,V-5,5,V-11,2);Letter(5,V-11,-6,V-11,2);
                }
            }
        }
        Shaft({-17,0,68},{17,0,68},19,19,2,8);
        Shaft({-19,0,68},{19,0,68},17,17,0,8);
        if(Card==ECard::Guard){
            for(int Sign:{-1,1}){
                Shaft({0,34.*Sign,107},{0,41.*Sign,139},9,6,3,5);
                Shaft({0,41.*Sign,139},{0,37.*Sign,151},6,3,2,5);
            }
        }else if(Card==ECard::Spotter){
            Shaft({0,0,148},{0,0,168},4,3,1);
            Shaft({0,-16,166},{0,16,166},6,6,2);
            for(int Sign:{-1,1})Shaft({0,15.*Sign,166},{0,22.*Sign,166},7,7,3);
        }else for(int Sign:{-1,1})for(int J=0;J<3;++J)
            Shaft({0,30.*Sign,106.+10*J},{0,(42.+6*J)*Sign,117.+14*J},6,2,J==1?2:3);
    }
};
static bool Build(UWorld* World,FStation& Post,ECard Kind,int Seat,FVector Foot,FRotator Rotation)
{
    auto* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!Ink||!Glow)return false;
    auto* Frame=World->SpawnActor<AActor>();
    if(!Frame)return false;
    auto* Mesh=NewObject<UProceduralMeshComponent>(Frame);
    auto* Light=UMaterialInstanceDynamic::Create(Glow,Mesh);
    if(!Light){Frame->Destroy();return false;}
    Frame->SetRootComponent(Mesh);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);Mesh->SetVisibleInRayTracing(false);
    Mesh->SetReceivesDecals(false);
    FDie Die(Kind);Die.Print(Kind,Seat);
    Mesh->SetProcMeshSection(0,Die.Part[0]);Mesh->SetProcMeshSection(1,Die.Part[1]);
    Mesh->SetMaterial(0,Ink);Mesh->SetMaterial(1,Light);
    Mesh->ComponentTags.Add(TEXT("FluxFieldStation"));
    Mesh->RegisterComponent();
    if(!Mesh->IsRegistered()){Frame->Destroy();return false;}
    Frame->SetActorLocationAndRotation(Foot,Rotation);
    Post.Body=Frame;Post.Signal=Light;Post.Floor=Foot;Post.Tone=-1;
    return true;
}
}
