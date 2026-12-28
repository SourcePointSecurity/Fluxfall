#include "Field.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

// Release shapes live in the world. They never change the camera,
// muzzle, spell origin, traces, or damage. The same component is reused.
namespace LensLight
{
struct FStrokes
{
    TArray<FVector> V;
    TArray<int32> I;
    FStrokes(){V.Reserve(900);I.Reserve(3200);}
    // A closed, triangular wire with pointed ends. No camera-facing cards.
    void Wire(FVector A,FVector B,double W)
    {
        FVector D=(B-A).GetSafeNormal();
        if(D.IsNearlyZero()||W<=.016)return;
        const FVector R=(D^(FMath::Abs(D.Z)<.95?FVector::UpVector:FVector::ForwardVector)).GetSafeNormal();
        const FVector U=(R^D);
        const FVector C=(B+A)*.5;
        const int32 K=V.Num();
        V.Add(A);V.Add(B);V.Add(C+U*W);
        V.Add(C+(.8660254*R-.5*U)*W);V.Add(C+(-.8660254*R-.5*U)*W);
        for(int32 J=0;J<3;++J)
        {
            const int32 M=K+2+J,N=K+2+(J+1)%3;
            I.Append({K,N,M,K+1,M,N});
        }
    }
    static FVector Dir(double A){return {FMath::Cos(A),FMath::Sin(A),0.};}
    // Release, in the frame of the original camera yaw. Stays behind
    // when the player moves, with a quiet central sightline.
    void Release(int Spec,int Crown,double T)
    {
        if(T>=.83||T<0)return;
        const double Life=T/.83, Ease=1.-FMath::Pow(1.-Life,3.);
        const double Fade=1.-Life*Life;
        const double Rad=80.+296.*Ease;
        for(int J=0;J<18;++J)
        {
            const double A=UE_DOUBLE_TWO_PI*J/18.;
            const FVector Forward=Dir(A),Side=Dir(A+UE_DOUBLE_HALF_PI),Up=FVector::UpVector;
            double S=(J%3-1)*11.;
            if(Spec==0)
            {
                // Crossfire. Staggered casings of light and twin rakes.
                const double Z=42.+S-36.*Life;
                const FVector C=Forward*Rad+Up*Z;
                for(int Wing:{-1,1})
                {
                    const FVector Arm=Side*(Wing*16.)+Up*(Wing*17.);
                    Wire(C-Arm-Forward*8.,C+Forward*17.,2.5*Fade);
                    Wire(C-Arm-Forward*8.,C-Arm-Forward*43.,1.55*Fade);
                }
                if(Crown)Wire(C-Up*9.-Forward*5.,C+Forward*(Crown==1?16.:31.),1.4*Fade);
            }
            else if(Spec==1)
            {
                // Sanctuary. Rising crosses carried to a stationary perimeter.
                const FVector C=Forward*(118.+382.*Ease)+Up*(S+54.*Ease-21.);
                Wire(C-Up*17.,C+Up*17.,3.6*Fade);
                Wire(C-Side*13.+Up*3.,C+Side*13.+Up*3.,3.6*Fade);
                Wire(C-Up*34.,C-Up*58.-Forward*45.,1.5*Fade);
            }
            else
            {
                // Parallax. Counter-rotating orbital facets and three strands.
                const double Spin=(J%2?1.:-1.)*.9*Ease;
                const FVector Front=Dir(A+Spin),Tangent=Dir(A+Spin+UE_DOUBLE_HALF_PI);
                const FVector C=Front*(Rad+S)+Up*(32.+1.55*S+23.*FMath::Cos(A*3.+Life*5.));
                const FVector P=Up*19.+Front*6.,R=Tangent*11.;
                Wire(C+P,C+R,2.6*Fade);Wire(C+R,C-P,2.6*Fade);
                Wire(C-P,C-R,2.6*Fade);Wire(C-R,C+P,2.6*Fade);
                for(int L=0;L<3;++L)
                {
                    const double AL=J+L*.28;
                    auto Point=[&](double Q){return Dir(A+Spin-Q*.056)*((Rad+S)-7.*Q)+Up*(8.+L*12.+18.*FMath::Cos(AL+Q));};
                    Wire(Point(L),Point(L+.95),1.4*Fade);
                }
            }
        }
    }
    // The 5 m boundary is measured from the player capsule centre. The
    // waist-height dotted circle is the equator of that actual sphere.
    void Sanctuary(int Crown,double T,double Remaining,double Guard)
    {
        const double Alpha=FMath::Clamp((T-.25)*4.,0.,1.)*FMath::Clamp(Remaining*4.,0.,1.);
        if(Alpha<=.01)return;
        const double Strength=Alpha*FMath::Clamp(.42+Guard*4.,.4,1.2);
        for(int J=0;J<48;++J)
        {
            double A=UE_DOUBLE_TWO_PI*J/48.;
            const FVector C=Dir(A)*500.;
            Wire(Dir(A-.047)*500.,Dir(A+.047)*500.,1.95*Strength);
            if(J%4==0)
            {
                const FVector Tall=FVector::UpVector*(11.+FMath::Sin(T*3.+A*3.)*4.);
                Wire(C-Tall,C+Tall,2.45*Strength);
                if(!Crown)continue;
                const FVector Tip=C+Dir(A)*(Crown==1?-24.:24.);
                for(int D:{-1,1}) Wire(C+Dir(A+UE_DOUBLE_HALF_PI)*(D*13.),Tip,2.4*Strength);
            }
        }
    }
    void Flush(UProceduralMeshComponent& Mesh,int Slot,UMaterialInterface* Material) const
    {
        const FProcMeshSection* Old=Mesh.GetProcMeshSection(Slot);
        if(!V.Num())
        {
            if(Old&&Old->ProcVertexBuffer.Num())Mesh.ClearMeshSection(Slot);
            return;
        }
        // Every wire uses identical topology. Only transfer vertices while
        // the number of strokes is stable.
        if(Old&&Old->ProcVertexBuffer.Num()==V.Num())
            Mesh.UpdateMeshSection(Slot,V,{}, {}, {}, {});
        else
            Mesh.CreateMeshSection(Slot,V,I,{}, {}, {}, {},false);
        if(Mesh.GetMaterial(Slot)!=Material)Mesh.SetMaterial(Slot,Material);
    }
};
}
void AField::CloseLens()
{
    if(LensGlyph&&LensGlyph->IsVisible())
    {
        LensGlyph->SetVisibility(false);
        LensGlyph->ClearAllMeshSections();
    }
}
void AField::TickLens()
{
    if(!LensGlyph||!LensGlyph->IsVisible())return;
    const auto& R=Technique.Run;
    const double T=Age-R.Start;
    if(Dead||Clear||Wait>0||!Technique.Live(*this)||T<0.||(R.Spec!=1&&T>=.83))
    {
        CloseLens();
        return;
    }
    if(T>1.&&Age<NextLensFrame)return;
    NextLensFrame=Age+.04f;
    const int Crown=Lens::Pick(R.Code,3);
    LensLight::FStrokes Lines;
    if(T<.84)
    {
        Lines.Release(R.Spec,Crown,T);
        Lines.Flush(*LensGlyph,0,Paints[R.Spec==0?0:R.Spec==1?4:3]);
    }
    else if(LensGlyph->GetNumSections()>0&&LensGlyph->GetProcMeshSection(0)->ProcVertexBuffer.Num())
        LensGlyph->ClearMeshSection(0);
    if(R.Spec==1)
    {
        Lines.V.Reset();Lines.I.Reset();
        Lines.Sanctuary(Crown,T,R.End-Age,R.Guard);
        Lines.Flush(*LensGlyph,1,Paints[1]);
    }
}
void LensBurst(AField& F,int Spec,int Crown)
{
    F.CloseLens();
    if(!F.LensGlyph||F.Paints.Num()<5||Spec!=F.Technique.Run.Spec||Crown!=Lens::Pick(F.Technique.Run.Code,3))return;
    F.LensGlyph->SetWorldLocationAndRotation(F.Technique.Origin,FRotator(0,F.Eye->GetComponentRotation().Yaw,0));
    F.LensGlyph->SetVisibility(true);
    F.NextLensFrame=F.Age;
    F.TickLens();
}

void AField::PrepareLens()
{
    // Only first-person equipment. Studio turntables, lights, muzzle
    // transforms and all physical hit tests stay in scene coordinates.
    const bool Use=!FParse::Param(FCommandLine::Get(),TEXT("ClassicDepth"));
    if(!Use)return;
    Eye->SetEnableFirstPersonScale(true);
    Eye->SetFirstPersonScale(.25f);
    TArray<USceneComponent*> Attachments;
    Weapon->GetChildrenComponents(true,Attachments);
    Attachments.Add(Weapon);
    for(auto* Child:Attachments)
        if(auto* Pmc=::Cast<UProceduralMeshComponent>(Child))
            Pmc->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxLensForms,"Flux.Lens.Sigils",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxLensForms::RunTest(const FString&)
{
    int32 Samples=0;
    for(int S=0;S<3;++S)for(int K=0;K<3;++K)for(int N=0;N<=176;++N)
    {
        ++Samples;
        LensLight::FStrokes Lines;
        const double T=N*.04;
        Lines.Release(S,K,T);
        if(T<.7&&Lines.V.IsEmpty())return TestTrue(TEXT("Release is visible"),false);
        if(T>.83&&!Lines.V.IsEmpty())return TestTrue(TEXT("Burst expired"),false);
        if(S==1)Lines.Sanctuary(K,T,7.-T,.14);
        if(Lines.V.Num()>1100||Lines.I.Num()*5!=Lines.V.Num()*18)return TestTrue(TEXT("Wire budget"),false);
        for(const auto& P:Lines.V)
            if(P.ContainsNaN()||P.SizeSquared()>530.*530.)return TestTrue(TEXT("Finite local release bounds"),false);
        for(int32 J:Lines.I)if(!Lines.V.IsValidIndex(J))return TestTrue(TEXT("Wire triangle indices"),false);
        if(S==1&&T>1.&&T<6.)
        {
            if(Lines.V.Num()!=(K?84:60)*5)return TestTrue(TEXT("Compass points and crown arrows"),false);
            if(!TestTrue(TEXT("Boundary at 5 metres"),FMath::Abs(Lines.V[0].Size()-500.)<.001))return false;
        }
        if(T>=7.&&!Lines.V.IsEmpty())return TestTrue(TEXT("All shapes retire"),false);
    }
    return TestEqual(TEXT("All releases, nodes and boundary frames"),Samples,1593);
}
#endif

