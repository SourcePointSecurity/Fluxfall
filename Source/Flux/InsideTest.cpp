#include "Field.h"
#include "PolarGallery.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace FluxInside
{
// The final sections of BuildFixtures are the active Blender model, merged
// by finish. These signatures are measured from the eight source .tri files.
struct FKit { const TCHAR* Name; int Wave,Rooms,Copies,Triangles,Finishes; };
constexpr FKit Kits[]={
    {TEXT("Lantern Court"),38,4,4,688,6},
    {TEXT("Floodgate"),14,2,4,832,6},
    {TEXT("Dry Dock"),68,2,1,1172,5},
    {TEXT("Helix Station"),94,3,1,1176,5},
    {TEXT("Archive"),7,4,12,260,5},
    {TEXT("Furnace Mile"),9,2,4,1000,5},
    {TEXT("Sky Garden"),71,4,4,548,6},
    {TEXT("Relay Keep"),12,4,4,784,6}
};
struct FProp
{
    FBox Box{ForceInit};
    TArray<FVector,TInlineAllocator<72>> Witness;
};
struct FRoom
{
    FVector Center{}, Along{}, Across{};
    int Blind=0;
    TArray<FProp> Props;
    FVector Point(double X,double Y,double Z) const { return Center+Along*X+Across*Y+FVector(0,0,Z); }
};
struct FView
{
    FVector Eye{}, Target{};
    int Score=-1;
};
struct FRun
{
    TWeakObjectPtr<AField> Owner;
    FView Frame[3];
    int Step=0, Count=0, TotalRooms=0, TotalProps=0;
    float Since=0;
    bool Placed=false, Captured=false, Done=false;
};
struct FSurvey
{
    AField& Pawn;
    UWorld* World;
    FCollisionQueryParams Params;
    FCollisionShape Capsule;
    float Half;
    TArray<FRoom> Rooms;
    int Batches=0, Instances=0, Sections=0, Triangles=0;
    explicit FSurvey(AField& In)
        : Pawn(In), World(In.GetWorld()), Params(NAME_None,false,&In)
    {
        float Radius;
        Pawn.GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
        Capsule=FCollisionShape::MakeCapsule(Radius,Half);
    }
    bool Blocked(FVector A,FVector B,ECollisionChannel Channel=ECC_Visibility) const
    {
        return World->LineTraceTestByChannel(A,B,Channel,Params);
    }
    bool Stand(FVector Eye) const
    {
        const FVector P(Eye.X,Eye.Y,Half+4.);
        return FMath::Abs(P.X)<10280. && FMath::Abs(P.Y)<10280. && Pawn.Nav.Walkable(P) &&
            !World->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,Capsule,Params);
    }
    bool Lane(FVector A,FVector B) const
    {
        const FVector Lift(0,0,Half+4.);
        return !World->SweepTestByChannel(A+Lift,B+Lift,FQuat::Identity,ECC_Pawn,Capsule,Params);
    }
    bool Windows(FRoom& R,bool Reversed)
    {
        int Sill=0,Sight=0;
        for(int D=0;D<4;++D)
        {
            const FVector Direction=FRotator(0,90*D,0).Vector();
            auto Cross=[&](double Z,ECollisionChannel C)
            {
                FVector A=R.Center+Direction*1490.+FVector(0,0,Z);
                return Blocked(A,A+Direction*370.,C);
            };
            if(Cross(83,ECC_Pawn))Sill|=1<<D;
            if(Cross(183,ECC_Visibility))Sight|=1<<D;
            if(Cross(183,ECC_Pawn))return false;
        }
        if((Sill!=5 && Sill!=10) || FPlatformMath::CountBits64(uint64(Sight))!=1 || !(Sight&Sill))return false;
        if(Reversed)return (R.Blind|Sight)==Sill;
        R.Blind=Sight;
        R.Along=Sill==5?FVector::RightVector:FVector::ForwardVector;
        R.Across=FVector::CrossProduct(FVector::UpVector,R.Along);
        if(!Lane(R.Point(-1870,0,0),R.Point(1870,0,0)))return false;
        for(int S:{-1,1})
        {
            if(!Blocked(R.Point(0,S*1515.,0)+FVector(0,0,80),R.Point(0,S*1840.,80),ECC_Visibility))return false;
            if(Lane(R.Point(0,S*1515.,0),R.Point(0,S*1840.,0)))return false;
            for(int K:{-1,1})
                if(!Lane(R.Point(K*888.,S*1480.,0),R.Point(K*888.,S*1870.,0)))return false;
        }
        return true;
    }
    bool Geometry(UProceduralMeshComponent* Mesh,const FKit& Kit)
    {
        int Start=Mesh->GetNumSections()-Kit.Finishes;
        if(Start<0 || !Mesh->IsVisible() || !Mesh->IsRegistered() ||
           Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
        const int Copies=Kit.Rooms*Kit.Copies;
        int Faces=0;
        for(int I=Start;I<Mesh->GetNumSections();++I)
        {
            const auto* Part=Mesh->GetProcMeshSection(I);
            if(!Part || !Part->bSectionVisible || !Mesh->GetMaterial(I) ||
               Part->ProcIndexBuffer.Num()!=Part->ProcVertexBuffer.Num() ||
               Part->ProcIndexBuffer.IsEmpty() || Part->ProcIndexBuffer.Num()%(Copies*3))return false;
            Faces+=Part->ProcIndexBuffer.Num()/3;
        }
        if(Faces!=Copies*Kit.Triangles)return false;
        for(int Copy=0;Copy<Copies;++Copy)
        {
            FProp Prop;
            for(int I=Start;I<Mesh->GetNumSections();++I)
            {
                const auto& V=Mesh->GetProcMeshSection(I)->ProcVertexBuffer;
                const int N=V.Num()/Copies;
                const int Offset=N*Copy;
                for(int J=0;J<N;++J)
                {
                    const FVector P=Mesh->GetComponentTransform().TransformPosition(V[Offset+J].Position);
                    if(P.ContainsNaN())return false;
                    Prop.Box+=P;
                    if(J==0 || (J*12)/N!=((J-1)*12)/N)Prop.Witness.Add(P);
                }
            }
            if(Prop.Box.GetSize().GetMax()<30. || Prop.Box.Min.Z< -5. || Prop.Box.Max.Z>655.)return false;
            const FVector At=Prop.Box.GetCenter();
            FRoom* Room=Rooms.FindByPredicate([&](const FRoom& R){
                return FMath::Abs(At.X-R.Center.X)<1700. && FMath::Abs(At.Y-R.Center.Y)<1700.;
            });
            if(!Room)return false;
            Room->Props.Add(MoveTemp(Prop));
        }
        return true;
    }

    bool Inspect(AActor* Arena,const FKit& Kit)
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> Batch(Arena);
        for(auto* C:Batch)
        {
            if(!C->GetStaticMesh() || !C->IsRegistered())return false;
            ++Batches;
            Instances+=C->GetInstanceCount();
        }
        TInlineComponentArray<UProceduralMeshComponent*> Meshes(Arena);
        int Matches=0;
        for(auto* Mesh:Meshes)
        {
            for(int I=0;I<Mesh->GetNumSections();++I)
            {
                const auto* Part=Mesh->GetProcMeshSection(I);
                if(Part && Part->bSectionVisible)
                {
                    ++Sections;
                    Triangles+=Part->ProcIndexBuffer.Num()/3;
                }
            }
            if(Geometry(Mesh,Kit))++Matches;
        }
        // Generous global caps catch per-placement component regressions.
        // The exact section and face budgets above apply to the room kit.
        if(Matches!=1 || Instances<500 || Instances>250000 || Batches<1 || Batches>512 ||
           Kit.Copies*Kit.Rooms*Kit.Triangles>13000)return false;
        TInlineComponentArray<UPointLightComponent*> Lights(Arena);
        TInlineComponentArray<UTextRenderComponent*> Signs(Arena);
        for(const auto& R:Rooms)
        {
            if(R.Props.Num()!=Kit.Copies)return false;
            int FoundLights=0,FoundSigns=0;
            for(auto* Light:Lights)
            {
                const FVector P=Light->GetComponentLocation()-R.Center;
                if(Light->IsRegistered() && Light->IsVisible() && P.Z>250. && P.Z<425. &&
                   (P.Size2D()<1. || FMath::Abs(P.Size2D()-892.8387)<3.))++FoundLights;
            }
            for(auto* Sign:Signs)
            {
                const FVector P=Sign->GetComponentLocation()-R.Center;
                if(Sign->IsRegistered() && Sign->IsVisible() && FMath::Abs(P.Z-413.)<1. &&
                   FMath::Abs(P.Size2D()-1761.)<1.)++FoundSigns;
            }
            if(FoundLights<3 || FoundSigns!=2)return false;
        }
        return true;
    }
    int Visible(const FProp& Prop,const FVector& EyeAt,const FVector& Focus) const
    {
        const FVector Forward=(Focus-EyeAt).GetSafeNormal();
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward).GetSafeNormal();
        const FVector Up=FVector::CrossProduct(Forward,Right);
        int Seen=0;
        for(const FVector& Sample:Prop.Witness)
        {
            const FVector D=Sample-EyeAt;
            const double Depth=Forward|D;
            if(Depth<65. || FMath::Abs(Up|D)>.49*Depth || FMath::Abs(Right|D)>.94*Depth)continue;
            if(!Blocked(EyeAt,Sample) && ++Seen>=24)break;
        }
        return Seen;
    }
    bool Compose(FRun& Run)
    {
        auto& Street=Run.Frame[0];
        auto& Inside=Run.Frame[1];
        auto& Detail=Run.Frame[2];
        Street=Inside=Detail=FView{};
        const FRoom* Best=nullptr;
        // Look across an entrance, preferring a view where both the overhead
        // sign and the central aisle are in frame and visible from the street.
        for(const auto& R:Rooms)
        for(int Side:{-1,1})
        for(double Distance:{3160.,2790.,2480.,2190.})
        for(double Offset:{372.,-372.,112.,0.})
        {
            FVector At=R.Point(Side*Distance,Offset,168.);
            if(!Stand(At) || Blocked(At,R.Point(Side*1765.,0,413.)) ||
               Blocked(At,R.Point(Side*1390.,0,164.)))continue;
            int Score=int(Distance)+int(FMath::Abs(Offset)*.35);
            for(int Width:{-920,920})
                if(!Blocked(At,R.Point(Side*1762.,Width,274)))Score+=126;
            if(Score>Street.Score)
            {
                Street={At,R.Point(Side*1660.,0,324.),Score};
                Best=&R;
            }
        }
        if(!Best)return false;
        const FRoom& R=*Best;
        // Use the physical aisle and frame the greatest number of separate
        // Blender placements with actual vertex-to-camera visibility.
        for(int End:{-1,1})
        for(int Side:{-1,1})
        {
            FVector At=R.Point(End*1330.,-Side*105.,163.);
            FVector Look=R.Point(0,Side*246.,262.);
            if(!Stand(At))continue;
            int Score=0;
            for(const auto& Prop:R.Props)
            {
                int Count=Visible(Prop,At,Look);
                if(Count>0)Score+=Count+25;
            }
            if(Score>Inside.Score)Inside={At,Look,Score};
        }
        if(Inside.Score<=0)return false;
        for(const auto& Prop:R.Props)
        {
            const FVector AimPoint=Prop.Box.GetCenter();
            const bool Suspended=AimPoint.Z>398. && R.Props.Num()==1;
            const double Radius=Suspended?1240.:FMath::Clamp(Prop.Box.GetSize().GetMax()*.75+200.,460.,883.);
            for(int I=0;I<8;++I)
            {
                const FVector Direction=R.Along.RotateAngleAxis(45.*I,FVector::UpVector);
                FVector At=AimPoint+Direction*Radius;
                At.Z=168.;
                const FVector Local=At-R.Center;
                if(FMath::Abs(Local.X)>1520 || FMath::Abs(Local.Y)>1520 || !Stand(At))continue;
                const int Count=Visible(Prop,At,AimPoint);
                if(Count<2)continue;
                const double Offset=FVector::Dist2D(At,Inside.Eye);
                const int Profile=Suspended?int(450*FMath::Abs(Direction|R.Across)):0;
                const int Score=Count*20+int(FMath::Min(Offset/53.,30.))+(I%2?8:0)+Profile;
                if(Score>Detail.Score)Detail={At,AimPoint,Score};
            }
        }
        return Detail.Score>0;
    }
};
}
#endif

void AField::InsideTest(float Previous)
{
#if !UE_BUILD_SHIPPING
    static FluxInside::FRun Tour;
    if(Tour.Owner.Get()!=this || Previous<=0)
    {
        Tour=FluxInside::FRun{};
        Tour.Owner=this;
    }
    if(Tour.Done)return;
    auto Stop=[&](const TCHAR* Why)
    {
        Tour.Done=true;
        if(Why || TrialFail)
        {
            TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("InsideTest complete FAIL district=%s step=%d reason=%s"),
                *District,Tour.Step,Why?Why:TEXT("external failure"));
        }
        else UE_LOG(LogTemp,Display,TEXT("InsideTest complete PASS views=%d rooms=%d props=%d"),
            Tour.Count,Tour.TotalRooms,Tour.TotalProps);
        FPlatformMisc::RequestExit(false);
    };
    if(!Test || !TrialMode || Practice || !P || Seed!=757 || P->CampaignSeed!=757 || !Controller ||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) ||
       !FParse::Param(FCommandLine::Get(),TEXT("FluxInteriors")))
    {
        Stop(TEXT("requires disposable offscreen trial"));return;
    }
    if(Clock>58.f){ Stop(TEXT("gallery timeout"));return; }
    if(Clock<.13f)return;
    const bool CaptureFrames=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
    if(Tour.Step>=24)
    {
        Stop(Tour.Count==24 && Tour.TotalRooms==25 && Tour.TotalProps==117?nullptr:TEXT("incomplete room coverage"));
        return;
    }
    const int Index=Tour.Step/3, View=Tour.Step%3;
    const auto& Kit=FluxInside::Kits[Index];
    const auto& Camera=Tour.Frame[View];
    Ready=true;SavePending=false;
    if(!Tour.Placed)
    {
        auto* PC=CastChecked<APlayerController>(Controller);
        if(View==0)
        {
            P->Wave=Kit.Wave;
            PolarGallery::Restore44(*P);
            Sector();
            Spawn=999;Left=1;Anomaly=0;BossPending=false;
            for(auto& Enemy:Bots)if(Enemy.Actor)Enemy.Actor->Destroy();
            Bots.Reset();
            GetCharacterMovement()->StopMovementImmediately();
            GetCharacterMovement()->DisableMovement();
            Weapon->SetHiddenInGame(true,true);
            if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
            if(District!=Kit.Name){ Stop(TEXT("district selector mismatch"));return; }
            AActor* ArenaOwner=nullptr;
            for(TActorIterator<AActor> It(GetWorld()); It; ++It)
                if(It->ActorHasTag(TEXT("FluxArena")) && !It->IsActorBeingDestroyed())
                {
                    if(ArenaOwner){ Stop(TEXT("residual arena owner"));return; }
                    ArenaOwner=*It;
                }
            if(!ArenaOwner){ Stop(TEXT("missing arena owner"));return; }
            FluxInside::FSurvey Survey(*this);
            for(const auto& Rect:FluxMap(GetWorld()))
                if(Rect.Kind==2 && Rect.Half.X>1730. && Rect.Half.Y>1730.)
                    Survey.Rooms.AddDefaulted_GetRef().Center=Rect.Center;
            if(Survey.Rooms.Num()!=Kit.Rooms){ Stop(TEXT("atrium count"));return; }
            for(auto& Room:Survey.Rooms)if(!Survey.Windows(Room,false))
            {
                UE_LOG(LogTemp,Error,TEXT("InsideTest blocked at %s"),*Room.Center.ToString());
                Stop(TEXT("entrance, capsule aisle, sill or shutter"));return;
            }
            TickArena(GetWorld(),5.f);
            for(auto& Room:Survey.Rooms)if(!Survey.Windows(Room,true))
            {
                Stop(TEXT("opposite shutter did not exchange live sight"));return;
            }
            if(!Survey.Inspect(ArenaOwner,Kit))
            {
                UE_LOG(LogTemp,Error,TEXT("InsideTest mesh audit batches=%d instances=%d sections=%d triangles=%d"),
                    Survey.Batches,Survey.Instances,Survey.Sections,Survey.Triangles);
                Stop(TEXT("kit geometry, lights, sign or batching budget"));return;
            }
            if(!Survey.Compose(Tour))
            {
                UE_LOG(LogTemp,Error,TEXT("InsideTest placement street=%d inside=%d detail=%d"),
                    Tour.Frame[0].Score,Tour.Frame[1].Score,Tour.Frame[2].Score);
                Stop(TEXT("no clear gallery view of geometry"));return;
            }
            const int Props=Kit.Copies*Kit.Rooms;
            Tour.TotalRooms+=Kit.Rooms;
            Tour.TotalProps+=Props;
            UE_LOG(LogTemp,Display,TEXT("InsideTest OK district=%d wave=%d rooms=%d props=%d kitFaces=%d kitSections=%d batches=%d instances=%d procSections=%d procTriangles=%d"),
                Index+24,P->Wave,Kit.Rooms,Props,Props*Kit.Triangles,Kit.Finishes,Survey.Batches,Survey.Instances,
                Survey.Sections,Survey.Triangles);
        }
        SetActorLocation(Camera.Eye-FVector(0,0,68),false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation((Camera.Target-Camera.Eye).Rotation());
        Tour.Since=Clock;Tour.Placed=true;
        return;
    }
    const float Elapsed=Clock-Tour.Since;
    if(Elapsed<.63f)return;
    if(!Tour.Captured)
    {
        const FVector Direction=(Camera.Target-Camera.Eye).GetSafeNormal();
        if(FVector::Dist(Camera.Eye,Eye->GetComponentLocation())>6. || (Direction|GetControlRotation().Vector())<.998)
        {
            Stop(TEXT("camera departed selected pose"));return;
        }
        const TCHAR* Suffix=View==0?TEXT("Street"):View==1?TEXT("Inside"):TEXT("Detail");
        const FString Id=FString::Printf(TEXT("Vector%d%s"),24+Index,Suffix);
        if(CaptureFrames)
        {
            if(FScreenshotRequest::IsScreenshotRequested())return;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Id+TEXT(".png")),false,false);
        }
        UE_LOG(LogTemp,Display,TEXT("InsideTest shot %s capture=%d eye=%s target=%s score=%d"),
            *Id,int(CaptureFrames),*Camera.Eye.ToString(),*Camera.Target.ToString(),Camera.Score);
        ++Tour.Count;Tour.Captured=true;
        return;
    }
    if(Elapsed<.86f || (CaptureFrames && FScreenshotRequest::IsScreenshotRequested()))return;
    ++Tour.Step;Tour.Captured=Tour.Placed=false;
#endif
}
