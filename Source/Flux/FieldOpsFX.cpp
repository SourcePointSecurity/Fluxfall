#include "FieldOps.h"
#include "Field.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FFieldOps::Assemble(AField& F)
{
    auto* Owner=F.GetWorld()->SpawnActor<AActor>();
    if(!Owner)return;
    Rig=Owner;
    auto* Root=NewObject<USceneComponent>(Owner);
    Owner->SetRootComponent(Root);Root->RegisterComponent();
    auto Part=[&](const TCHAR* Asset,int Slot)
    {
        auto* M=NewObject<UProceduralMeshComponent>(Owner);
        M->SetupAttachment(Root);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);M->SetCanEverAffectNavigation(false);M->SetCastShadow(false);
        Lamps[Slot]=Carillon::Load(M,Asset);
        M->RegisterComponent();M->SetVisibility(false);
        return M;
    };
    Press=Part(TEXT("iron_press"),0);
    Head=Part(TEXT("iron_head"),1);
    Choice[0]=Part(TEXT("iron_cell"),2);
    Choice[1]=Part(TEXT("iron_cell"),3);
    Collar=Part(TEXT("iron_collar"),4);
    Display(F);
}
void FFieldOps::Remove(AField& F)
{
    for(auto& Part:Lines)if(Part.IsValid())F.Recycle(Part.Get());
    Lines.Reset();
    if(Rig.IsValid())Rig->Destroy();
    Rig.Reset();
}

void FFieldOps::Display(AField& F)
{
    using namespace Ironwork;
    if(!Rig.IsValid()||Phase<DrawAt)return;
    DrawAt=Phase+(Tell>0||Heat.Vent()?.033f:.058f);
    const bool Pick=Heat.Phase==EPhase::Offer;
    const bool Warn=Heat.Warn(),Hot=Heat.Vent();
    const FVector Up=FVector::UpVector,Side=FVector::CrossProduct(Up,Axis);
    const double Beat=.5+.5*FMath::Sin(Phase*6.4);
    const double Stroke=Heat.Work()?(1.-FMath::Pow(Beat,4.)):Pick?.91:.14;
    const auto Lamp=[&](int K,int Tint,int Grade)
    {
        const int Code=Tint*20+Grade;
        if(Code==Last[K])return;
        const FLinearColor Palette[]={{1.f,.44f,.06f},{.06f,.84f,1.f},{1.f,.042f,.025f},{.52f,.11f,.94f}};
        if(auto* M=Lamps[K].Get())M->SetVectorParameterValue(TEXT("Color"),Palette[Tint]*(.24f*Grade));
        Last[K]=Code;
    };
    const int Hue=Hot?2:Warn?0:Heat.Stoke?0:1;
    Lamp(0,Hue,Heat.Work()?8:5);
    Lamp(1,Hue,6+FMath::RoundToInt(Beat*9.));
    auto Place=[](TWeakObjectPtr<UProceduralMeshComponent>& Part,FVector At,double Yaw,bool Show)
    {
        if(auto* Piece=Part.Get())
        {
            if(Piece->IsVisible()!=Show)Piece->SetVisibility(Show);
            if(Show)Piece->SetWorldLocationAndRotation(At,FRotator(0,Yaw,0));
        }
    };
    const double Yaw=(-Center).Rotation().Yaw;
    const auto Lift=Center+Up*(216.+4.*Beat);
    Place(Press,Lift,Yaw,true);
    Place(Head,Lift+Up*(148.+54.*Stroke),Yaw+Phase*23.,true);
    int Used=0;
    auto Line=[&](FVector A,FVector B,int Tint,double Width)
    {
        const FVector D=B-A;
        if(Used>=80||D.Size()<.5)return;
        const auto At=(A+B)*.5;
        if(Used==Lines.Num())Lines.AddDefaulted();
        auto& Slot=Lines[Used++];
        if(!Slot.IsValid())Slot=F.Sprite(Tint,At,FVector(1));
        auto* M=Slot.Get();
        M->SetWorldTransform(FTransform(D.Rotation(),At,FVector(D.Size(),Width,Width)*.01));
        if(M->GetMaterial(0)!=F.Paints[Tint].Get())M->SetMaterial(0,F.Paints[Tint].Get());
    };
    auto Band=[&](FVector Point,double RingRadius,int N,int Tint,double Thickness,double Twist)
    {
        for(int J=0;J<N;++J)
        {
            const auto A=Twist+J*360./N;
            const auto Start=Point+FRotator(0,A,0).Vector()*RingRadius;
            const auto End=Point+FRotator(0,A+283./N,0).Vector()*RingRadius;
            if(RingRadius>650.&&(!F.Nav.Walkable((Start+End)*.5)||F.Nav.OnFloor(Start).Z>2.))continue;
            Line(Start,End,Tint,Thickness);
        }
    };
    // The overhead press leaves cover and normal navigation intact. Its
    // three columns are the only geometry below head level at the centre.
    Band(Center+Up*8.,Radius,22,Reached?1:0,5.,0.);
    Band(Center+Up*9.,107.,10,Pulse>0?1:Hue,5.5,Phase*23.);
    for(int J=0;J<3;++J)
    {
        const auto Base=Center+FRotator(0,Phase*31.+J*120.,0).Vector()*82.;
        Line(Base+Up*12,Base+Up*(73.+Beat*126.),Pulse>0?1:Hue,2.7);
    }
    for(int I=0;I<2;++I)
    {
        const int S=I?1:-1;
        const auto P=Socket(S);
        Place(Choice[I],P+Up*(18.+12.*Beat),Yaw+Phase*60.*S,Pick);
        Lamp(I+2,I?0:1,Heat.Selected==S?15:8);
        if(Pick)
        {
            Band(P+Up*9.,Touch,12,I?0:1,7.,Phase*19.*S);
            for(int J=0;J<3;++J)
            {
                const FVector Spot=Center+Axis*S*(135.+J*63.);
                Line(Spot+Side*26.+Up*9,Spot+Axis*(28.*S)+Up*9,I?0:1,6.);
                Line(Spot-Side*26.+Up*9,Spot+Axis*(28.*S)+Up*9,I?0:1,6.);
            }
        }
    }
    if(Hot||Warn)
    {
        const auto Dir=Axis*Heat.Side();
        for(int J=0;J<7;++J)
        {
            const double X=46.+J*117.;
            const double ReachY=FMath::Sqrt(Radius*Radius-X*X)*.88;
            const FVector Spot=Center+Dir*X+Up*(Hot?16.:8.);
            for(int S:{-1,1})
            {
                const FVector End=Spot+Side*(S*ReachY);
                if(F.Nav.Walkable((Spot+End)*.5))Line(Spot+Side*(S*21.),End,Hot?2:0,Hot?10.:4.);
            }
            if(Hot&&J==1+2*(int(Phase*10)%3))
                F.Particle(Spot+Side*(FMath::Sin(Phase*12.+J)*ReachY),Up*(176.+Beat*110.),FVector(29,3,3),.29f,false);
        }
    }
    const auto* Source=Tell>0&&Carrier.IsValid()?F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==Carrier.Get();}):nullptr;
    if(Source)
    {
        const auto Neck=Source->At(191),End=Center+Up*128;
        Place(Collar,Neck,Phase*185.,true);
        Lamp(4,Tell<.58f?2:0,12);
        const double Share=1.-Tell/Telegraph(Job);
        for(int I=0;I<12;++I)
        {
            const double T=I/12.;
            Line(FMath::Lerp(Neck,End,T),FMath::Lerp(Neck,End,T+.06),T<=Share?2:0,2.7+Beat*1.6);
        }
        for(int S:{-1,1})
        {
            const auto Arrow=Neck+Up*(45.+Beat*15.);
            Line(Arrow,Arrow+Up*28.+Side*(S*25.),0,5.);
        }
    }
    else Place(Collar,Center,0,false);
    while(Lines.Num()>Used)
    {
        auto Old=Lines.Pop(EAllowShrinking::No);
        if(Old.IsValid())F.Recycle(Old.Get());
    }
}
