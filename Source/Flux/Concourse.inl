// Included inside Galleria. The game and the offscreen trial use the same mounts.
namespace Trade
{
inline bool Active()
{
    static const bool Allowed=!FParse::Param(FCommandLine::Get(),TEXT("ClassicConcourse"));
    return Allowed&&!Classic();
}
static const TArray<Detail::FFace>& Read(int Family,FluxConcourse::EUnit Unit)
{
    static Detail::FTemplate Inventory[5][FluxConcourse::Count];
    auto& Model=Inventory[Family][Unit];
    if(Model.Attempted)return Model.Faces;
    Model.Attempted=true;
    static const TCHAR* const Names[]={TEXT("optic"),TEXT("press"),TEXT("aid"),TEXT("grow"),TEXT("folio")};
    static const TCHAR* const Files[]={TEXT("desk"),TEXT("header"),TEXT("tag"),TEXT("shutter"),TEXT("rib"),TEXT("vent")};
    const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/FString::Printf(TEXT("cc_%s_%s.tri"),Names[Family],Files[Unit]);
    static constexpr int Expected[][FluxConcourse::Count]={
        {418,144,48,318,80,84},
        {390,150,54,292,80,84},
        {394,150,54,286,80,84},
        {390,148,52,296,80,84},
        {418,150,54,302,80,84},
    };
    FString Data;
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path,FILEREAD_Silent));
    if(!Reader||Reader->TotalSize()<=0||Reader->TotalSize()>131072||
       !FFileHelper::LoadFileToString(Data,*Reader)||Data.IsEmpty())return Model.Faces;
    Model.Faces.Reserve(Expected[Family][Unit]);
    const bool Valid=FluxShapeData::ForEachFace(Data.GetCharArray().GetData(),Data.Len(),[&](FColor C,const FVector* P)
    {
        if(Model.Faces.Num()>=800)return false;
        for(int J=0;J<3;++J)
            if(P[J].X< -3.||P[J].X>18.5||FMath::Abs(P[J].Y)>FluxConcourse::Widths[Unit]*.5||
               P[J].Z<0||P[J].Z>FluxConcourse::Heights[Unit])return false;
        const FVector N=(P[2]-P[0])^(P[1]-P[0]);
        if(N.SizeSquared()<1.e-8)return false;
        const bool Lamp=C.R==255;
        if(C==FColor(255,99,236))C=FColor(88,240,250);
        auto& Face=Model.Faces.AddDefaulted_GetRef();
        Face.Tint=FLinearColor::FromSRGBColor(C).ToFColor(false);
        // Modest reflected light on the upper faces. Night halls retain their
        // local colors. Reserve the high channel for incandescent strips.
        Face.Tint.A=Lamp?129:uint8(N.Z>0?42:32);
        for(int J=0;J<3;++J)Face.P[J]=P[J];
        return true;
    });
    if(!Valid||Model.Faces.Num()!=Expected[Family][Unit])Model.Faces.Empty();
    return Model.Faces;
}

static bool Stamp(Detail::FBatch& B,int Family,const FluxConcourse::FMount& A)
{
    const auto& TemplateFaces=Read(Family,A.Unit);
    if(!TemplateFaces.Num())return false;
    constexpr double DX[]={1.,0.,-1.,0.},DY[]={0.,1.,0.,-1.};
    const FVector At(A.X,A.Y,A.Z);
    const FVector Normal(DX[A.Face],DY[A.Face],0.);
    const FVector Right(-Normal.Y,Normal.X,0.);
    const double W=A.W/FluxConcourse::Widths[A.Unit],H=A.H/FluxConcourse::Heights[A.Unit];
    auto Project=[&](const FVector& P){return At+Normal*(P.X*A.Depth)+Right*(P.Y*W)+FVector(0,0,P.Z*H);};
    for(const auto& F:TemplateFaces)
        B.Add(Project(F.P[0]),Project(F.P[1]),Project(F.P[2]),F.Tint);
    return true;
}

static bool Furniture(const FSite& Site,const Detail::FStamp& A,Detail::FBatch& Main,Detail::FBatch& Room)
{
    const int Family=int(Site.Kit);
    if(A.Module==2)
        Stamp(Main,Family,{FluxConcourse::Tag,A.Face,A.X,A.Y,A.Z+A.Height*.096,A.Width*.52,A.Height*.15,A.Depth});
    if(A.Module!=3)return false;
    if(Site.Shell!=EShell::Studio)
        Stamp(Room,Family,{FluxConcourse::Vent,A.Face,A.X,A.Y,13.,A.Width*.93,82.,A.Depth});
    // Keep the paired room's original landmark. Both versions share a socket.
    const bool FreeSide=Site.Shell==EShell::Studio?A.Face==2:A.Face<2;
    return FreeSide&&Stamp(Room,Family,{FluxConcourse::Desk,A.Face,A.X,A.Y,A.Z,A.Width,A.Height,A.Depth});
}
}
void FitConcourse(AActor* Owner,FVector Base,double Yaw,int32 PlanId,bool Major)
{
    if(!Owner||PlanId<0||PlanId>=24||!Trade::Active())return;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
    if(!Paint)return;
    const int Family=FluxConcourse::Trade(PlanId/6);
    const FSite Site{EShell::Terminal,Family==4?EKit::Haven:EKit(Family),Base,Yaw,0.,0};
    Detail::FBatch Room,Street;
    FluxConcourse::Hall(PlanId%6,Major,[&](const FluxConcourse::FMount& A,bool Exterior)
    {
        Trade::Stamp(Exterior?Street:Room,Family,A);
    });
    Room.Submit(Owner,Site,Paint,true,false,true);
    Street.Submit(Owner,Site,Paint,false,false,true);
}
