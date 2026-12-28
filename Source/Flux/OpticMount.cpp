#include "OpticMount.h"
#include "SilverLayer.h"
#include "Field.h"
#include "FluxShapeData.h"
#include "Materials/MaterialInterface.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/Archive.h"

namespace OutriderGlass
{
// Each entry uses the live Prism receiver index. The five fits in a row
// are the standard sight followed by the four existing Prism rail pieces.
struct FWindow
{
    double Length,Width,Radius,Floor;
};
struct FSeat
{
    double X,Z,Top,Width;
    int32 Kind;
    FWindow Variant[5];
};
static constexpr FSeat Survey[]={
#include "OpticFits.inl"
};
static_assert(UE_ARRAY_COUNT(Survey)==62);

// The cached shapes, inventory previews and their collision bounds never change.
// Each run names complete triangle islands on a private first-person component.
struct FCut { int32 First,End; };
struct FSignature { int32 Faces; uint32 Key; int32 First,Count; bool Slide; };
#include "OpticCuts.inl"
static_assert(UE_ARRAY_COUNT(CutList)==UE_ARRAY_COUNT(Survey));

static bool Matches(UProceduralMeshComponent* Mesh,const FSignature& S)
{
    if(!IsValid(Mesh)||S.First<0||S.Count<=0||S.First+S.Count>int32(UE_ARRAY_COUNT(Runs)))return false;
    int32 At=0;
    for(int32 I=0;I<S.Count;++I)
    {
        const auto& Span=Runs[S.First+I];
        if(Span.First<At||Span.End<=Span.First||Span.End>S.Faces)return false;
        At=Span.End;
    }
    int32 Faces=0;
    uint32 Key=2166136261u;
    for(int32 J=0;J<Mesh->GetNumSections();++J)
    {
        const auto* Q=Mesh->GetProcMeshSection(J);
        if(!Q||Q->ProcVertexBuffer.Num()%3||Q->ProcIndexBuffer.Num()!=Q->ProcVertexBuffer.Num())return false;
        Faces+=Q->ProcVertexBuffer.Num()/3;
        if(Faces>S.Faces)return false;
        Key=(Key^uint32(Q->ProcVertexBuffer.Num()))*16777619u;
        for(int32 K=0;K<Q->ProcVertexBuffer.Num();++K)
        {
            if(Q->ProcIndexBuffer[K]!=uint32(K))return false;
            const auto& P=Q->ProcVertexBuffer[K].Position;
            for(int32 D=0;D<3;++D)
            {
                const float V=float(P[D]);
                uint32 Bits=0;
                if(V!=0.f)FMemory::Memcpy(&Bits,&V,sizeof(Bits));
                Key=(Key^Bits)*16777619u;
            }
        }
    }
    return Faces==S.Faces&&Key==S.Key;
}

static void RetireIron(UProceduralMeshComponent& Mesh,const FSignature& S)
{
    // Called once during RefreshSkin, always after a fresh Shape. No rebind
    // on a shot, aim transition, power change or slide travel.
    int32 Face=0,Run=S.First;
    const int32 Last=S.First+S.Count;
    for(int32 J=0;J<Mesh.GetNumSections()&&Run<Last;++J)
    {
        auto& Section=*Mesh.GetProcMeshSection(J);
        auto& Indices=Section.ProcIndexBuffer;
        const int32 Size=Indices.Num();
        int32 Kept=0;
        for(int32 I=0;I<Size;I+=3,++Face)
        {
            if(Run<Last&&Face==Runs[Run].End)++Run;
            if(Run<Last&&Face>=Runs[Run].First)continue;
            if(Kept!=I)for(int32 K=0;K<3;++K)Indices[Kept+K]=uint32(I+K);
            Kept+=3;
        }
        if(!Kept)Section.bSectionVisible=false;
        else if(Kept<Size)Indices.SetNum(Kept,EAllowShrinking::No);
    }
    Mesh.MarkRenderStateDirty();
}

struct FPanel
{
    FVector3f V[3];
    FColor Tint;
};
struct FCasting
{
    bool Tried=false;
    TArray<FPanel> Panels;
    bool Load(int Index)
    {
        static constexpr const TCHAR* Keys[]={TEXT("quay"),TEXT("beacon"),TEXT("zenith"),TEXT("shoe")};
        static constexpr int32 Required[]={1778,4546,6732,728};
        if(Index<0||Index>=4)return false;
        const int32 Goal=Required[Index];
        if(Tried)return Panels.Num()==Goal;
        Tried=true;
        const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/FString::Printf(TEXT("optic_%s.tri"),Keys[Index]);
        TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
        FString Data;
        if(!Reader||Reader->TotalSize()<=0||Reader->TotalSize()>1024*1024||
            !FFileHelper::LoadFileToString(Data,*Reader)||Data.IsEmpty())return false;
        Panels.Reserve(Goal);
        const bool Valid=FluxShapeData::ForEachFace(Data.GetCharArray().GetData(),Data.Len(),[&](FColor Ink,const FVector* Points)
        {
            FPanel P;
            if(Panels.Num()>=Goal)return false;
            for(int J=0;J<3;++J)
            {
                const FVector& A=Points[J];
                if(A.GetAbsMax()>6.)return false;
                if(Index==3&&(A.Z<-.001||A.Z>1.001||FMath::Abs(A.X)>1.36||FMath::Abs(A.Y)>1.03))return false;
                P.V[J]=FVector3f(A);
            }
            if(((P.V[2]-P.V[0])^(P.V[1]-P.V[0])).SizeSquared()<1.e-15f)return false;
            const bool Signal=Ink==FColor(255,169,84)||Ink==FColor(85,231,254)||Ink==FColor(133,245,190);
            P.Tint=FLinearColor::FromSRGBColor(Ink).ToFColor(false);
            P.Tint.A=Signal?229:36;
            Panels.Add(P);
            return true;
        });
        if(!Valid||Panels.Num()!=Goal)Panels.Empty();
        return Panels.Num()==Goal;
    }
};
struct FPress
{
    FProcMeshSection Section;
    void Stamp(const FCasting& Model,const FVector& Scale,double Z)
    {
        auto& V=Section.ProcVertexBuffer;
        auto& I=Section.ProcIndexBuffer;
        int32 L=INDEX_NONE,R=INDEX_NONE;
        for(const auto& Part:Model.Panels)
        {
            const FVector Offset(0,0,Z);
            const FVector A=FVector(Part.V[0])*Scale+Offset;
            const FVector B=FVector(Part.V[1])*Scale+Offset;
            const FVector C=FVector(Part.V[2])*Scale+Offset;
            const FVector N=((C-A)^(B-A)).GetSafeNormal(1.e-18);
            const FVector U=FVector::CrossProduct(FMath::Abs(N.Z)>.97?FVector::ForwardVector:FVector::UpVector,N).GetSafeNormal();
            const FVector W=N^U;
            auto Emit=[&](const FVector& P)
            {
                const int32 J=V.AddDefaulted();
                auto& Vertex=V[J];
                Vertex.Position=P;
                Vertex.Tangent=FProcMeshTangent(U,false);
                Vertex.Normal=N;
                Vertex.UV0={FVector::DotProduct(P,U)/9.,FVector::DotProduct(P,W)/9.};
                Vertex.Color=Part.Tint;
                Section.SectionLocalBox+=P;
                return J;
            };
            const bool Share=L>=0&&V[L].Position==A&&V[R].Position==C&&
                V[L].Normal.Equals(N,1.e-7)&&V[L].Color==Part.Tint;
            if(!Share)L=Emit(A);
            const int32 J=Share?R:Emit(C);
            R=Emit(B);
            I.Add(L);I.Add(R);I.Add(J);
        }
    }
};
static UProceduralMeshComponent* Attach(AField& F,bool Pane=false)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>(&F);
    Mesh->SetupAttachment(F.Weapon.Get());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(false);
    Mesh->SetReceivesDecals(false);
    Mesh->ComponentTags.Add(Pane?TEXT("OutriderPane"):TEXT("OutriderSight"));
    if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicDepth")))
        Mesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    Mesh->RegisterComponent();
    return Mesh;
}
static void Clear(TWeakObjectPtr<UProceduralMeshComponent>& Weak)
{
    if(auto* Mesh=Weak.Get())
    {
        if(Mesh->IsVisible())Mesh->SetVisibility(false);
        if(Mesh->GetNumSections())Mesh->ClearAllMeshSections();
    }
}
static void FitPrism(PrismHardware::FModule& Module,const FSeat& Seat,const FWindow& Window)
{
    // Use the original physical prism including its powered beacon, gold
    // finish and visibility rules. Only first-person local transforms change.
    Module.Piece=FTransform(FQuat::Identity,FVector(Seat.X,0,Seat.Z),FVector(Window.Length,Window.Width,Window.Width));
    Module.Mount=FTransform(FQuat::Identity,FVector(Seat.X,0,Seat.Top-.072),FVector(2.67*Seat.Width,2.02*Seat.Width,.446));
}
static void Present(UProceduralMeshComponent& Mesh,const FTransform& Local,bool On)
{
    if(!Mesh.GetRelativeTransform().Equals(Local,.0001))Mesh.SetRelativeTransform(Local);
    if(Mesh.IsVisible()!=On)Mesh.SetVisibility(On);
}
// An annular objective behind the bezel. Open, split and powered rails are
// kept open. At least the inner 40 percent of the aperture has no translucent
// primitives, even at the lowest quality and with temporal AA disabled.
static FProcMeshSection Objective(int32 Style,const FWindow& Window)
{
    constexpr int Segments=48;
    static constexpr double Depth[]={.70,2.74,4.28,2.54};
    static constexpr double Bore[]={2.36,2.144,2.288,1.787};
    const double X=Depth[Style]*Window.Length;
    const double Width=Bore[Style]*Window.Width;
    const double HalfHeight=Style==0?2.128*Window.Width:Width;
    FProcMeshSection Mesh;
    auto& V=Mesh.ProcVertexBuffer;auto& T=Mesh.ProcIndexBuffer;
    V.Reserve(2*Segments);T.Reserve(6*Segments);
    for(int I=0;I<Segments;++I)
    {
        const double Theta=2.*UE_DOUBLE_PI*I/Segments;
        double Y=FMath::Cos(Theta),Z=FMath::Sin(Theta);
        if(Style==0){
            // Profile of the octagonal reflex guard, including corner cuts.
            const double S=FMath::Max3(FMath::Abs(Y),FMath::Abs(Z),.566*(FMath::Abs(Y)+FMath::Abs(Z)));
            Y/=S;Z/=S;
        }
        for(int R=0;R<2;++R)
        {
            const double K=R?1.:.403;
            auto& P=V.AddDefaulted_GetRef();
            P.Position=FVector(X,Width*K*Y,HalfHeight*K*Z);
            P.UV0={.5+.5*Y*K,.5+.5*Z*K};P.UV1={double(Style),0.};
            P.Normal=FVector(-1,0,0);
            P.Tangent=FProcMeshTangent(FVector::RightVector,true);
            P.Color=FColor::White;
            Mesh.SectionLocalBox+=P.Position;
        }
        const int A=2*I,B=2*((I+1)%Segments);
        T.Add(A);T.Add(A+1);T.Add(B+1);
        T.Add(B+1);T.Add(B);T.Add(A);
    }
    return Mesh;
}
static void Glaze(AField& F,int32 Kind,int32 RailPart,const FWindow& Window,bool Pair,
                  TWeakObjectPtr<UProceduralMeshComponent>& Primary,TWeakObjectPtr<UProceduralMeshComponent>& Twin)
{
    UMaterialInterface* Film=nullptr;
    if(RailPart<=1&&FluxSilver::Enabled())
        Film=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Diopter.M_Diopter"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Film){Clear(Primary);Clear(Twin);return;}
    const int Style=RailPart?3:Kind;
    const FProcMeshSection Lens=Objective(Style,Window);
    auto Fit=[&](TWeakObjectPtr<UProceduralMeshComponent>& Weak)
    {
        if(!Weak.IsValid())Weak=Attach(F,true);
        Weak->SetProcMeshSection(0,Lens);Weak->SetMaterial(0,Film);
    };
    Fit(Primary);
    if(Pair)Fit(Twin);else Clear(Twin);
}
static void PlaceLens(TWeakObjectPtr<UProceduralMeshComponent>& Weak,const FTransform& Local,bool Show)
{
    if(Weak.IsValid()&&Weak->GetNumSections())Present(*Weak.Get(),Local,Show);
}
}

bool FOpticMount::Classic()
{
    static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("ClassicSights"));
    return Old;
}
bool FOpticMount::Ready() const
{
    const auto* Sight=Right.Get();
    return Index>=0&&Sight&&Sight->IsVisible()&&Sight->IsRegistered()&&Sight->GetNumSections()==1;
}
FVector FOpticMount::Center() const
{
    const auto* Sight=Right.Get();
    return Sight?Sight->GetComponentLocation():FVector::ZeroVector;
}
FVector FOpticMount::Rim() const
{
    const auto* Sight=Right.Get();
    return Sight?Sight->GetComponentTransform().TransformPosition(FVector(0,Radius,0)):FVector::ZeroVector;
}

void FOpticMount::Equip(AField& F,int32 Model)
{
    using namespace OutriderGlass;
    // Always called after Hardware.Equip, which has restored the original
    // rail and coupler. A failed read leaves that hardware completely intact.
    auto ClearDisplay=[&]()
    {
        Index=Attachment=INDEX_NONE;
        Clear(Right);Clear(Left);Clear(ObjectiveR);Clear(ObjectiveL);
    };
    if(Adjusted&&F.Weapon&&F.Weapon->GetRelativeTransform().Equals(LastPose,.000001))
        F.Weapon->SetRelativeLocation(LastRaw.GetTranslation());
    Adjusted=false;
    const int32 Current=F.Hardware.Receiver;
    const auto* Base=PrismHardware::Find(Current);
    if(Classic()||(AuroraBook::Handles(Model)&&!F.AuroraView.Active())||
       (AfterstormBook::Handles(Model)&&!F.AfterstormView.Active())||!F.Weapon||!Base||Current<0||Current>=int32(UE_ARRAY_COUNT(Survey))||
        F.Fittings.Num()!=PrismHardware::Count||!F.Weapon->GetNumSections())
    {
        ClearDisplay();return;
    }
    const FSeat& Seat=Survey[Current];
    auto& Module=F.Hardware.Modules[0];
    const int32 Part=Module.Part;
    if(Seat.Kind!=Group(Model)||Part<0||Part>4||
       (Part&&(!F.Fittings[0]->GetNumSections()||!F.Fittings[1]->GetNumSections())))
    {
        ClearDisplay();return;
    }
    const auto& Window=Seat.Variant[Part];
    const bool Pair=Model==35&&F.GlassView.Paired();
    if(Pair&&Part&&(!F.Fittings[PrismHardware::Twin]->GetNumSections()||
        !F.Fittings[PrismHardware::Twin+1]->GetNumSections()||
        F.Hardware.Modules[PrismHardware::Twin/2].Part!=Part))
    {
        ClearDisplay();return;
    }
    // Reject unrecognized sections before changing either mirror or module.
    const FSignature& Cut=CutList[Current];
    auto* Parent=Cut.Slide?F.Hardware.Slide.Get():F.Weapon.Get();
    auto* Mirror=Pair&&F.VectorParts.Num()>=2?F.VectorParts[Cut.Slide?1:0].Get():nullptr;
    if(Cut.Count&&(!Matches(Parent,Cut)||(Pair&&!Matches(Mirror,Cut))))
    {
        ClearDisplay();return;
    }
    const double Root=Seat.Top+(Part?.124:-.268);
    const double Rise=Seat.Z+Window.Floor*Window.Width+.024-Root;
    if(Rise<.1||Rise>16.){ClearDisplay();return;}
    if(Current!=Index||Part!=Attachment||!Right.IsValid()||!Right->GetNumSections()||
        (Pair&&(!Left.IsValid()||!Left->GetNumSections())))
    {
        auto* Finish=FluxSilver::Gear();
        static FCasting Library[4];
        if(!Finish||!Library[3].Load(3)||(!Part&&!Library[Seat.Kind].Load(Seat.Kind))){ClearDisplay();return;}
        FPress Press;
        const int32 Budget=Library[3].Panels.Num()+(Part?0:Library[Seat.Kind].Panels.Num());
        Press.Section.ProcVertexBuffer.Reserve(2*Budget+128);
        Press.Section.ProcIndexBuffer.Reserve(3*Budget);
        Press.Stamp(Library[3],FVector(Seat.Width,Seat.Width,Rise),Root-Seat.Z);
        if(!Part)Press.Stamp(Library[Seat.Kind],FVector(Window.Length,Window.Width,Window.Width),0.);
        auto Install=[&](TWeakObjectPtr<UProceduralMeshComponent>& Weak)
        {
            if(!Weak.IsValid())Weak=Attach(F);
            Weak->SetProcMeshSection(0,Press.Section);
            Weak->SetMaterial(0,Finish);
        };
        Install(Right);
        if(Pair)Install(Left);
        else Clear(Left);
        Glaze(F,Seat.Kind,Part,Window,Pair,ObjectiveR,ObjectiveL);
    }
    if(!Right.IsValid()||!Right->IsRegistered()||!Right->GetNumSections()||
        (Pair&&(!Left.IsValid()||!Left->IsRegistered()||!Left->GetNumSections())))
    {
        ClearDisplay();return;
    }
    if(Cut.Count)
    {
        RetireIron(*Parent,Cut);
        if(Pair)RetireIron(*Mirror,Cut);
    }
    if(Part)
    {
        FitPrism(Module,Seat,Window);
        if(Pair)FitPrism(F.Hardware.Modules[PrismHardware::Twin/2],Seat,Window);
        F.Hardware.Move(F);
    }
    Index=Current;Attachment=Part;Height=Seat.Z;Rail=Seat.X;Radius=Window.Radius;
    Raise=Height-Base->Axis;
    // Set child transforms now for menu closure and inspection. The receiver
    // correction is applied only to the presented pose after the shot sample.
    Pose(F,0.f);
}

void FOpticMount::Pose(AField& F,float Aim)
{
    using namespace OutriderGlass;
    auto* Primary=Right.Get();
    if(!Primary||Index==INDEX_NONE||!F.Weapon)return;
    const auto* Base=PrismHardware::Find(Index);
    if(!Base)return;
    const bool Show=F.Weapon->IsVisible()&&F.StyleView<0;
    FVector Socket(Rail,0,Height);
    FVector Actual=Socket;
    if(Base->Traveling&&F.Hardware.Slide.IsValid())
        Actual+=F.Hardware.Slide->GetRelativeLocation();
    Present(*Primary,FTransform(Actual),Show);
    PlaceLens(ObjectiveR,FTransform(Actual),Show);
    if(Left.IsValid()&&F.GlassView.Paired()&&F.VectorParts.Num()>1)
    {
        const FTransform& Twin=F.VectorParts[1]->GetRelativeTransform();
        Present(*Left.Get(),FTransform(Twin.GetRotation(),Twin.TransformPosition(Socket),FVector(1,-1,1)),
            Show&&F.VectorParts[0]->IsVisible());
        PlaceLens(ObjectiveL,Left->GetRelativeTransform(),Show&&F.VectorParts[0]->IsVisible());
    }
    // Field restores the logical transform every update before shooting.
    // Replaying this presentation hook on an unchanged pose is idempotent.
    auto Raw=F.Weapon->GetRelativeTransform();
    if(Adjusted&&Raw.Equals(LastPose,.000001))Raw=LastRaw;
    LastRaw=Raw;
    FVector P=Raw.GetTranslation();
    const double Up=Show?FMath::SmoothStep(.07,1.,double(Aim)):0.;
    P.Z-=Raise*Up;
    if(Up>0.&&F.Reload<=0.f&&F.Cast<=0.f&&F.Swap<=0.f)
    {
        // Remove only lateral and vertical wobble while settled. Let slide
        // travel, shoulder recoil, roll, kick and sprint remain authored.
        const double Align=FMath::SmoothStep(.50,.998,double(Aim))*
            FMath::Clamp(1.-double(F.Kick)*6.,0.,1.);
        const FVector Error=Raw.TransformVector(Actual)+P;
        P.Y-=Error.Y*Align;P.Z-=Error.Z*Align;
    }
    if(!F.Weapon->GetRelativeLocation().Equals(P,.000001))F.Weapon->SetRelativeLocation(P);
    Adjusted=Up>0.;
    LastPose=F.Weapon->GetRelativeTransform();
}
