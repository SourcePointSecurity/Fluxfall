#include "Field.h"
#include "Camera/CameraTypes.h"
#include "GameFramework/PlayerController.h"

namespace FluxEyeClearance
{
// Cull only the intersected shell, in this player's view. Attack traces,
// damage, locomotion and every other camera continue to use the original actor.
static bool Intersects(const FHostile& Enemy,const FVector& Eye,bool Traveling)
{
    const double Size=FMath::Clamp(double(Enemy.Scale),.21,2.5);
    const double Radius=FMath::Min(132.,(Traveling?71.:32.)*Size+9.);
    if(FVector::DistSquared2D(Eye,Enemy.Pos)>Radius*Radius)return false;
    const double Z=Eye.Z-Enemy.Pos.Z-Enemy.Lift;
    return Z>=-14.&&Z<=225.*Size+(Traveling?46.:10.);
}
}

void AField::CalcCamera(float DeltaTime,FMinimalViewInfo& View)
{
    Super::CalcCamera(DeltaTime,View);
    Outlands.Camera(*this,View);
    auto* PC=::Cast<APlayerController>(GetController());
    if(!PC)return;
    // Relinquish only entries this pawn added to the player controller.
    for(auto& Actor:EyeShells)PC->HiddenActors.RemoveSingleSwap(Actor,EAllowShrinking::No);
    EyeShells.Reset();
    if(!Ready||Menu||Dead||Chart)return;
    const bool Fast=Evade>0.f||Slide>0.f||Slip.IsTethered();
    for(const auto& B:Bots)
    {
        if(!FluxEyeClearance::Intersects(B,View.Location,Fast)||!IsValid(B.Actor)||PC->HiddenActors.Contains(B.Actor))continue;
        PC->HiddenActors.Add(B.Actor);
        EyeShells.Add(B.Actor);
    }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxThroughTest,"Flux.Slipstream.Clearance",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxThroughTest::RunTest(const FString&)
{
    FHostile Target{};
    Target.Pos=FVector(17,-45,0);Target.Scale=1;
    using namespace FluxEyeClearance;
    TestFalse(TEXT("melee opponent remains visible at normal contact"),Intersects(Target,Target.Pos+FVector(54,0,158),false));
    TestTrue(TEXT("evade into a helmet"),Intersects(Target,Target.Pos+FVector(54,0,158),true));
    TestFalse(TEXT("above a grounded enemy"),Intersects(Target,Target.Pos+FVector(0,0,301),true));
    Target.Lift=304;
    TestFalse(TEXT("beneath a flier"),Intersects(Target,Target.Pos+FVector(0,0,160),true));
    int32 Errors=0;
    for(const double Scale:{.65,1.,1.35,1.9,2.3})
    for(int32 Frequency:{20,24,30,60,90,120,144})
    for(int32 Yaw=0;Yaw<360;Yaw+=15)
    {
        Target.Scale=float(Scale);
        const FVector D=FRotator(0,Yaw,0).Vector();
        int32 Visits=0;
        bool In=false;
        for(int32 J=-Frequency;J<=Frequency;++J){
            const auto Point=Target.At(124)+D*(J*2300./Frequency);
            const bool Next=Intersects(Target,Point,true);
            Visits+=int32(!In&&Next);
            In=Next;
        }
        Errors+=int32(In||Visits!=1);
    }
    TestEqual(TEXT("single clear crossing with immediate restoration"),Errors,0);
    return true;
}
#endif

