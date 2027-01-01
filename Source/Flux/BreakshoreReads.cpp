#include "BreakshoreReads.h"
#include "BreakshoreReadArt.h"
#include "BreakshoreFauna.h"
#include "StudioProjection.h"
#include "Field.h"
#include "FieldContacts.h"
#include "Highcourt.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

namespace BreakshoreReads
{
namespace Sight
{
using Species=FluxLife::EKind;
static_assert(int(Species::Regular)==0&&int(Species::Dart)==1&&int(Species::Skitter)==2&&
    int(Species::Kite)==3&&int(Species::Crawler)==4&&int(Species::Roller)==5&&
    int(Species::Raspjaw)==6&&int(Species::Gravebell)==7&&int(Species::Dreadwing)==8&&
    int(Species::BlindSun)==9&&int(Species::Headsman)==10&&int(Species::Slipfin)==11&&
    int(Species::Embermoth)==12&&int(Species::Rimehorn)==13&&int(Species::Forkfin)==14);
static bool Classic()
{
    static const bool Disabled=FParse::Param(FCommandLine::Get(),TEXT("ClassicReads"));
    return Disabled;
}
static ESign Symbol(const FHostile& B,double Range)
{
    if(B.Boss())return ESign::Warden;
    // These authored specials already carry a tactical prompt of their own.
    if(B.Patrol.Kind||B.Caravan.Kind||B.Court.Kind||B.Chorus||B.Pursuit.Kind||
       B.Shell||B.Giant||B.Moon.Active||B.Island)return ESign::None;
    if(B.Maneuver.Coastal){
        const auto& Rig=*B.Maneuver.Coastal;
        if(!Rig.Armed||!Rig.Mask)return ESign::None;
        return FirstOpen(BreakshoreFauna::Pattern(Rig.Species,Rig.Beat),Rig.Mask);
    }
    // SupportLine commits to a patient at the start of its forecast.
    // Its arm animation can look at a new arrival before the cast ends.
    const bool Healing=B.Signals.Forecast?B.Signals.Repair:B.Sight.Aiding;
    return Describe(B.Type,int(B.Maneuver.Kind),false,Healing,Range>160.);
}
static FVector Anchor(const FHostile& B)
{
    return B.Maneuver.Custom()?FluxLife::Body(B):B.At(B.Boss()?126.f:112.f);
}
static bool Winding(const FHostile& B)
{
    return (B.Wind>0&&B.WindMax>0)||(B.Diadem&&B.Diadem->Run.Live());
}
struct FLens
{
    FVector Eye,Forward,Across,Up;
    double Spread=2.,Aspect=16./9.;
    int Width=1280;
    FLens(APlayerController& PC,const UCameraComponent* Lens)
    {
        FRotator Turn;
        PC.GetPlayerViewPoint(Eye,Turn);
        const FRotationMatrix R(Turn);
        Forward=R.GetUnitAxis(EAxis::X);
        Across=R.GetUnitAxis(EAxis::Y);
        Up=R.GetUnitAxis(EAxis::Z);
        int32 W=0,H=0;
        PC.GetViewportSize(W,H);
        if(W>0&&H>0){Width=W;Aspect=double(W)/H;}
        if(PC.PlayerCameraManager){
            const double FOV=FMath::Clamp(double(PC.PlayerCameraManager->GetFOVAngle()),15.,155.);
            // The threat signs are sized as a fraction of the view width.
            // Keep them attached to the same ray on 4:3 and ultrawide displays.
            const double Unit=W>0&&H>0?FMath::Min(W/1280.,H/720.):1.;
            Spread=StudioProjection::Slope(Lens,&PC,FOV)*Width/Unit;
        }
    }
    FVector World(double X,double Y,double Depth)const
    {
        return Eye+(Forward+Across*(X*Spread)+Up*(Y*Spread))*Depth;
    }
};
static bool Visible(const APlayerController& PC,const FHostile& B)
{
    return B.HP>0&&!B.Cloaked&&IsValid(B.Actor)&&!B.Actor->IsHidden()&&
           !PC.HiddenActors.Contains(B.Actor);
}
}

struct FBatch
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> Position,Normal;
    TArray<FColor> Color;
    TArray<FProcMeshTangent> Tangent;
    FPlacement Marks[Slots];
    int Used=0,Count=0,Queries=0,Seen=0,Rejected=0,Overlaps=0,Response=0;
    FVector Origin,Axis,Right,Up;
    bool Failed=false;
#if !UE_BUILD_SHIPPING
    int Sign[Slots]{},Phase[Slots]{};
    FFragment Fragments[6];
    int FragmentCount=0;
    double Millis=0.;
    void TrackFragments(const Sight::FLens& View,int Begin)
    {
        // Every pair is the backing and its bright strip. Report the
        // exact projected endpoints for independent PNG measurements.
        for(int I=Begin+1;I<Used;I+=2){
            if(FragmentCount>=6){Failed=true;return;}
            const int K=I*4;
            const auto A=(Position[K]+Position[K+3])*.5-View.Eye;
            const auto B=(Position[K+1]+Position[K+2])*.5-View.Eye;
            const double Scale=(A|View.Forward)*View.Spread;
            if(!(Scale>0.)){Failed=true;return;}
            Fragments[FragmentCount++]={(A|View.Across)/Scale,(A|View.Up)/Scale,
                (B|View.Across)/Scale,(B|View.Up)/Scale,(Position[K]-Position[K+3]).Size()/Scale};
        }
    }
#endif
    void Hide()
    {
        if(auto* M=Mesh.Get();M&&M->IsVisible())M->SetVisibility(false);
        Count=Used=Queries=Seen=Rejected=Overlaps=Response=0;
    }
    void Start()
    {
        Count=Used=Queries=Seen=Rejected=Overlaps=Response=0;
#if !UE_BUILD_SHIPPING
        FragmentCount=0;
#endif
        if(Position.IsEmpty()){
            Position.SetNumUninitialized(Capacity*4);
            Normal.SetNumUninitialized(Capacity*4);
            Tangent.SetNum(Capacity*4);
            Color.SetNumUninitialized(Capacity*4);
        }
    }
    void PointAt(const Sight::FLens& Lens,FVector Center,double Extent)
    {
        Origin=Center;Axis=Lens.Forward;Right=Lens.Across*Extent;Up=Lens.Up*Extent;
    }
    void Add(const FFace& Shape)
    {
        if(Used>=Capacity){Failed=true;return;}
        const auto Ink=Shape.Color.RGB;
        const auto SRGB=FColor(uint8(Ink>>16),uint8(Ink>>8),uint8(Ink));
        auto Dye=FLinearColor::FromSRGBColor(SRGB).ToFColor(false);
        Dye.A=uint8(Shape.Color.Emission);
        const auto Along=FProcMeshTangent(Right.GetSafeNormal(),false);
        const auto At=Origin-Axis*(Shape.Depth*.45);
        for(int V=0;V<4;++V){
            const int K=Used*4+V;
            Position[K]=At+Right*Shape.Point[V].X+Up*Shape.Point[V].Z;
            Normal[K]=-Axis;Tangent[K]=Along;Color[K]=Dye;
        }
        ++Used;
    }
    void Upload(AField& F)
    {
        auto* M=Mesh.Get();
        if(!Used||Failed){if(M&&M->IsVisible())M->SetVisibility(false);return;}
        // Fixed topology permits an in-place GPU update. Empty tail quads
        // degenerate at the same point so they add no pixels or world bounds.
        for(int I=Used*4;I<Capacity*4;++I){
            Position[I]=Position[0];Normal[I]=Normal[0];
            Tangent[I]=Tangent[0];Color[I]=Color[0];
        }
        if(!M){
            auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Galleria.M_Galleria"),nullptr,LOAD_NoWarn);
            if(!Finish||!F.GetRootComponent()){Failed=true;return;}
            M=NewObject<UProceduralMeshComponent>(&F);
            M->SetupAttachment(F.GetRootComponent());
            M->SetAbsolute(true,true,true);
            M->SetCanEverAffectNavigation(false);
            M->SetGenerateOverlapEvents(false);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetVisibleInRayTracing(false);
            M->SetReceivesDecals(false);
            M->SetCastShadow(false);
            M->PrimaryComponentTick.bCanEverTick=false;
            M->PrimaryComponentTick.bStartWithTickEnabled=false;
            TArray<int32> Indices;
            Indices.Reserve(Capacity*6);
            for(int I=0;I<Capacity*4;I+=4){
                Indices.Add(I);Indices.Add(I+1);Indices.Add(I+2);
                Indices.Add(I);Indices.Add(I+2);Indices.Add(I+3);
            }
            M->CreateMeshSection(0,Position,Indices,Normal,{},Color,Tangent,false);
            M->SetMaterial(0,Finish);
            M->RegisterComponent();
            if(!M->IsRegistered()){M->DestroyComponent();Failed=true;return;}
            M->SetComponentTickEnabled(false);
            Mesh=M;
        }else M->UpdateMeshSection(0,Position,Normal,{},Color,Tangent);
        if(!M->IsVisible())M->SetVisibility(true);
    }
    void Render(AField& F,APlayerController& PC)
    {
        Start();
        const Sight::FLens View(PC,F.Eye.Get());
        const bool Compact=F.OutputCab.Applied.Compact!=0;
        const bool Still=F.Tune[6]<=.5f;
        const int Flash=FMath::Clamp(int(F.OutputCab.Applied.Flash),0,100);
        const int Light=57+Flash*77/100;
        const bool Busy=F.Bolts.Num()+F.Zones.Num()>16||F.Sparks.Num()>=170||F.Bots.Num()>20;
        const int Limit=Budget(Compact,Busy);
        const double Width=Compact?.02375:.0289;
        const double Span=Minimum(.034,Maximum(Width,19./View.Width));
        const auto* FieldWorld=F.GetWorld();
        const auto Blocked=[&](const FHostile& Enemy,const FVector& Point){
            ++Queries;
            FCollisionQueryParams Q(SCENE_QUERY_STAT(ThreatMark),false,&F);
            Q.AddIgnoredActor(Enemy.Actor);
            return FieldWorld->LineTraceTestByChannel(View.Eye,Point,ECC_Visibility,Q);
        };
        FSort Top;
        int Armor=-1;
        double Near=5600.;
        for(int I=0;I<F.Bots.Num();++I){
            const auto& B=F.Bots[I];
            // A gravity well slows ordinary movement, but only an order,
            // a support forecast or a creature cast fails on disruption.
            // In particular a Warden can still release its attack.
            const bool Interrupted=B.Disrupt>0&&(B.OrderWind||B.Signals.Forecast||B.Maneuver.Custom());
            const bool Tell=Sight::Winding(B)&&B.Stun<=0&&!Interrupted;
            const bool Impact=B.ArmorImpact.Amount(F.Age)>.045;
            if((!Tell&&!Impact)||!Sight::Visible(PC,B))continue;
            const auto At=Sight::Anchor(B);
            const auto Offset=At-View.Eye;
            const double Depth=Offset|View.Forward;
            if(Depth<94.||Depth>5450.||Offset.ContainsNaN())continue;
            const double Scale=View.Spread*Depth;
            const double X=(Offset|View.Across)/Scale,Y=(Offset|View.Up)/Scale;
            if(Abs(X)>.49||Abs(Y)>.449/View.Aspect)continue;
            if(Impact&&B.Boss()&&Depth<Near){Armor=I;Near=Depth;}
            if(!Tell)continue;
            const auto Shape=Sight::Symbol(B,FVector::Dist2D(B.Pos,F.GetActorLocation()));
            if(Shape==ESign::None)continue;
            const bool Mark=B.Diadem&&B.Diadem->Run.Live();
            const double Left=Mark?B.Diadem->Run.Left:B.Wind;
            const double Stage=1.-Clip(Mark?B.Diadem->Run.Fraction():B.Wind/B.WindMax);
            const double WidthCM=(B.Boss()?96.:B.Maneuver.Custom()?81.:62.)*B.Scale;
            const double Half=FMath::Clamp(WidthCM/Scale,.015,.254);
            Top.Push({I,Shape,X,Y,Half,Span,Depth,Stage,Priority(Left,Stage,X,Y,Depth,B.Boss())});
        }
        Seen=Top.Seen;
        const bool VisibleWeapon=F.Weapon&&F.Weapon->IsVisible()&&!F.Weapon->bHiddenInGame;
        TDrawing<FBatch> Draw{*this};
        for(int K=0;K<Top.Used&&Count<Limit;++K){
            const auto& Row=Top.Candidate[K];
            const auto& B=F.Bots[Row.Opponent];
            if(Blocked(B,Sight::Anchor(B))){++Rejected;continue;}
            FPlacement Site;
            // Prefer the outside shoulder. Never move a mark across the
            // sights to make room for a lower-priority mark.
            const int FirstSide=Row.X>.024?1:-1;
            for(int Side:{FirstSide,-FirstSide}){
                if(!Place(Top,K,Side,View.Aspect,Marks,Count,Site,VisibleWeapon)){++Overlaps;continue;}
                const auto Spot=View.World(Site.X,Site.Y,Row.Depth);
                if(Blocked(B,Spot)){++Rejected;continue;}
                Marks[Count]=Site;
#if !UE_BUILD_SHIPPING
                Sign[Count]=int(Row.Sign);Phase[Count]=Row.Segments();
#endif
                ++Count;
                // Test the complete sight line above, then draw on the near
                // face of this foe. A swinging mallet or outstretched hand
                // must not erase half a symbol during the attack it warns of.
                const double Front=Row.Depth-Minimum(Row.Depth*.46,(B.Boss()?139.:95.)*B.Scale);
                PointAt(View,View.World(Site.X,Site.Y,Front),Front*Site.Span*View.Spread);
                Draw.Insignia(Row,Still,Light);
                break;
            }
        }
        if(Armor>=0){
            const auto& B=F.Bots[Armor];
            const auto At=Sight::Anchor(B);
            if(!Blocked(B,At)){
                const double Force=B.ArmorImpact.Amount(F.Age);
                const bool Static=Still||Flash<20;
                const double Gap=Minimum(Maximum(67.*B.Scale,44.),Near*View.Spread*.24);
                const double Size=Minimum(Gap*.69,Near*View.Spread*.049);
                const auto Hub=At-View.Forward*Minimum(86.*B.Scale,Near*.13);
                for(double Side:{-1.,1.}){
                    const auto Spot=Hub+View.Across*(Side*Gap);
                    // A live attack beats a hit flourish. Decline this side
                    // if it would scrape a warning or cross the reticle.
                    const auto Ray=Spot-View.Eye;
                    const double Scale=(Ray|View.Forward)*View.Spread;
                    const double X=(Ray|View.Across)/Scale,Y=(Ray|View.Up)/Scale;
                    const double Extent=.58*Size/Scale;
                    if(X*X+Y*Y<(.025+Extent)*(.025+Extent))continue;
                    bool Clear=true;
                    for(int J=0;J<Count;++J){
                        const auto& Mark=Marks[J];
                        if(Maximum(Abs(Mark.X-X),Abs(Mark.Y-Y))<.54*Mark.Span+Extent){Clear=false;break;}
                    }
                    if(!Clear)continue;
                    if(Blocked(B,Spot))continue;
                    PointAt(View,Spot,Size*(Static?.91:.55+.5*Force));
#if !UE_BUILD_SHIPPING
                    const int StripStart=Used;
#endif
                    Draw.Splinter(Side,Force,B.ArmorImpact.Critical,Static,Light);
#if !UE_BUILD_SHIPPING
                    TrackFragments(View,StripStart);
#endif
                    ++Response;
                }
            }
        }
        Upload(F);
    }
};

void Hurt(FHostile& B,float Now,float Lost,bool Critical)
{
    if(B.Boss()&&B.HP>0&&!Sight::Classic())B.ArmorImpact.Catch(Now,Lost,B.Max,Critical);
}
void Reset(AField& F)
{
    if(!F.ThreatMarks)return;
    if(auto* Part=F.ThreatMarks->Mesh.Get())Part->DestroyComponent();
    F.ThreatMarks.Reset();
}
void Present(AField& F)
{
    const bool Needed=!Sight::Classic()&&F.Ready&&!F.Dead&&!F.Clear&&!F.Menu&&!F.Chart&&F.HP>0&&
        F.Bots.ContainsByPredicate([&](const FHostile& B){return Sight::Winding(B)||B.ArmorImpact.Amount(F.Age)>.045;});
    auto* PC=Needed?Cast<APlayerController>(F.GetController()):nullptr;
    if(!PC||!F.GetWorld()||!FApp::CanEverRender()){
        if(F.ThreatMarks)F.ThreatMarks->Hide();
        return;
    }
    if(!F.ThreatMarks)F.ThreatMarks=MakeShared<FBatch>();
    auto& R=*F.ThreatMarks;
    if(R.Failed)return;
#if !UE_BUILD_SHIPPING
    const double Started=FPlatformTime::Seconds();
#endif
    R.Render(F,*PC);
#if !UE_BUILD_SHIPPING
    R.Millis=(FPlatformTime::Seconds()-Started)*1000.;
#endif
}

#if !UE_BUILD_SHIPPING
bool Inspect(const AField& F,FAudit& Stats)
{
    Stats={};
    if(!F.ThreatMarks)return true;
    const auto& R=*F.ThreatMarks;
    if(R.Failed||R.Count<0||R.Count>Slots||R.Used>Capacity||R.Queries>3*Shortlist+3)return false;
    Stats.Count=R.Count;Stats.Seen=R.Seen;Stats.Rejected=R.Rejected;Stats.Response=R.Response;
    Stats.Queries=R.Queries;Stats.Overlaps=R.Overlaps;Stats.Millis=R.Millis;
    Stats.FragmentCount=R.Response?R.FragmentCount:0;
    for(int I=0;I<Stats.FragmentCount;++I)Stats.Fragments[I]=R.Fragments[I];
    for(int I=0;I<R.Count;++I){
        Stats.Marks[I]=R.Marks[I];
        Stats.Sign[I]=R.Sign[I];Stats.Phase[I]=R.Phase[I];
    }
    auto* M=R.Mesh.Get();
    if(!R.Used)return !M||!M->IsVisible();
    if(!M||!M->IsRegistered()||!M->IsVisible()||M->GetNumSections()!=1||M->IsComponentTickEnabled()||
       M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||M->GetGenerateOverlapEvents())return false;
    const auto* Batch=M->GetProcMeshSection(0);
    if(!Batch||!Batch->bSectionVisible||Batch->bEnableCollision||
       Batch->ProcVertexBuffer.Num()!=4*Capacity||Batch->ProcIndexBuffer.Num()!=6*Capacity)return false;
    for(const auto& V:Batch->ProcVertexBuffer)if(V.Position.ContainsNaN()||!V.Normal.IsNormalized())return false;
    Stats.Sections=1;Stats.Faces=Batch->ProcIndexBuffer.Num()/3;
    return true;
}
#endif
}
