#include "FluxGlassHUD.h"
#include "LensStroke.h"
#include "Field.h"
#include "ShotSweep.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"

namespace FluxGlass
{
FDesign Read(const AField& F)
{
    if(!F.P)return {};
    const auto& P=*F.P;
    return Design(Selected(P,P.Equipped),Pattern(P,P.Equipped),Color(P,P.Equipped));
}

float Meter(AField& F)
{
    if(!F.Eye)return -1.f;
    using namespace Nightglass::Projectile;
    const auto Origin=F.Eye->GetComponentLocation();
    const auto End=Origin+F.GetControlRotation().Vector()*12000.;
    auto Result=Query(F,Origin,End,0.);
    if(Result.Kind==EKind::Enemy&&(!F.Bots.IsValidIndex(Result.Index)||F.Bots[Result.Index].Cloaked))
        Result=Query(F,Origin,End,0.,false);
    return Result.Kind==EKind::Air?-1.f:float(Result.Travel*.01);
}

static FLinearColor Ink(int Id,float Alpha)
{
    static const FLinearColor Dye[]={
        {.86f,.95f,1.f},{1.f,.073f,.029f},{1.f,.63f,.035f},{.10f,1.f,.42f},
        {.048f,.92f,1.f},{.21f,.45f,1.f},{.72f,.27f,1.f},{1.f,.22f,.52f},{1.f,1.f,1.f}
    };
    static_assert(UE_ARRAY_COUNT(Dye)==Count+1);
    auto Tone=Dye[Safe(Id)];
    Tone.A=Alpha;
    return Tone;
}

static void Engrave(AFluxHUD& HUD,FVector2D Center,const FDesign& Design,int Group,double Radius,
                    double Unit,double Focal,double Kick,float Alpha,bool RailReady)
{
    if(Radius<=0.||Unit<=0.)return;
    const int Fallback=Group==2?Marksman:Group==1?Scout:Reflex;
    const int Shape=Design.Pattern?Design.Pattern:Fallback;
    const int Pigment=Design.Ink?Design.Ink:Group==2?8:Group==1?4:1;
    const auto Sign=Ink(Pigment,Alpha);
    const auto Pin=Design.Ink?Sign:Ink(Group==2?1:Pigment,Alpha);
    const FLinearColor Shadow(.001f,.003f,.007f,.94f*Alpha);
    // Batch shadows before ink, so a joint never erases a neighboring stroke.
    for(int Pass=0;Pass<2;++Pass)
    {
        auto Draw=[&](double X,double Y,double A,double B,double Width)
        {
            const float Thickness=FMath::Max(1.f,float(Unit*Width));
            HUD.DrawLine(float(Center.X+X),float(Center.Y+Y),float(Center.X+A),float(Center.Y+B),
                Pass?Sign:Shadow,Thickness+(Pass?0.f:FMath::Max(1.65f,float(Unit*2.15))));
        };
        Stroke(Shape,Radius,Unit,Focal,Kick,Draw);
        if(RailReady&&Radius>19.*Unit)
        {
            const double W=FMath::Min(Radius*.90,38.*Unit);
            Draw(-3.*Unit,-W,3.*Unit,-W,2.2);
        }
    }
    const float X=float(Center.X),Y=float(Center.Y);
    const float D=FMath::Max(1.25f,float(Unit*(Shape==Pinpoint?3.55:Shape>=Marksman?2.13:2.65)));
    const float Ring=D+FMath::Max(1.35f,float(Unit*1.83));
    HUD.DrawRect(Shadow,X-.5f*Ring,Y-.5f*Ring,Ring,Ring);
    HUD.DrawRect(Pin,X-.5f*D,Y-.5f*D,D,D);
}

void Preview(AFluxHUD& HUD,UCanvas& Canvas,int Preset,int ReticleId,int TintId,FVector2D Center,float Radius)
{
    if(!(Radius>3.f)||Canvas.SizeX<=0||Canvas.SizeY<=0)return;
    const auto Style=Design(Preset,ReticleId,TintId);
    const float Unit=Radius/42.f;
    const auto Line=Ink(Style.Ink,.57f);
    const bool Open=Style.Profile==Iron;
    for(int I=0;I<48;++I)
    {
        if(Open&&I>23)continue;
        if((I%12==0||I%12==11)&&Style.Profile<Marksman)continue;
        const auto At=[&](double Angle)
        {
            return Center+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*(Radius*.97);
        };
        const auto A=At(2.*UE_DOUBLE_PI*I/48),B=At(2.*UE_DOUBLE_PI*(I+1)/48);
        HUD.DrawLine(float(A.X),float(A.Y),float(B.X),float(B.Y),Line,FMath::Max(1.f,Unit*1.5f));
    }
    Engrave(HUD,Center,Style,1,Radius*.85,Unit,2300.*Unit,0.,1.f,false);
}

bool Draw(AField& F,AFluxHUD& HUD,UCanvas& Canvas,const FluxOptics::FReticle& Aim,int Group,float Degrees,double Seconds)
{
    const auto Style=Read(F);
    if(!F.P||Style.Default)return false;
    const double Unit=FMath::Min(Canvas.SizeX/1280.,Canvas.SizeY/720.);
    if(!(Unit>0.))return true;
    const FVector2D Center(Canvas.SizeX*.5,Canvas.SizeY*.5);
    const int Rail=F.Hardware.Modules[0].Part;
    const bool Ready=Rail>0&&F.Prism.Motion.Ready(Rail,F.Age,F.Aim,0.f);
    const float Alpha=float(Aim.Alpha);
    double Focal=Center.X/std::tan(FluxOptics::Limit(Degrees,10.,110.)*FluxOptics::HalfRad);
    if(Style.Pattern==Sniper&&F.Eye)
    {
        // Calibrate mil marks from the actual view matrix. The player can
        // use vertical or horizontal FOV on an ultrawide display.
        const auto Point=F.Eye->GetComponentLocation()+F.Eye->GetForwardVector()*1000.;
        const auto A=HUD.Project(Point),B=HUD.Project(Point+F.Eye->GetRightVector()*100.);
        const double Measured=FVector::Dist2D(A,B)*10.;
        if(A.Z>0&&B.Z>0&&Measured>100.&&FMath::IsFinite(Measured))Focal=Measured;
    }
    const double Radius=FMath::Min(Aim.Radius*.85,175.*Unit);
    const bool Quiet=F.Tune[6]<.5f;
    Engrave(HUD,Center,Style,Group,Radius,Unit,Focal,Quiet?0.:F.Kick*3.,Alpha,Ready);
    if(Alpha<.85f||Aim.HideReadout||F.BossPact.Prompt(F))return true;
    const bool Compact=F.OutputCab.Applied.Compact!=0;
    const bool Distance=Objective(Style.Profile).Range;
    if(Compact&&!Distance&&Seconds<=0.)return true;
    const auto Sign=Ink(Style.Ink,Alpha);
    const float U=float(Unit),X=float(Center.X),Y=float(Center.Y);
    const double Power=Apparent(Degrees);
    // Keep the engraved hundredths for iron and reflex at rest. Avoid
    // showing a jump between two decimal places during a power change.
    const bool Fine=Style.Profile==Iron||Style.Profile==Reflex;
    FString Label=Fine?FString::Printf(TEXT("%.2fx"),Power):FString::Printf(TEXT("%.1fx"),Power);
    if(!Compact||Seconds>0.)Label+=TEXT("   L3 / T");
    if(Distance)
    {
        const float Meters=Meter(F);
        Label+=Meters>=0?FString::Printf(TEXT("    %.1f m"),Meters):FString(TEXT("    120+ m"));
    }
    const float W=U*(Distance?(Compact&&Seconds<=0.?147.f:196.f):128.f);
    const auto Offset=Readout(X,Aim.Radius,Unit,W);
    const float Left=X+float(Offset.X),Top=Y+float(Offset.Y);
    HUD.DrawRect(FLinearColor(.002f,.008f,.017f,.84f),Left,Top,W,26.f*U);
    HUD.DrawRect(Sign,Left,Top,3.f*U,26.f*U);
    FluxText(&Canvas,Label,Left+W*.5f,Top+4.f*U,16.f*U,Sign,true);
    if(!Compact&&(Seconds>0||Style.Pattern==Sniper))
    {
        FString Detail=FString(Name(Style.Profile)).ToUpper();
        if(Style.Pattern==Sniper)Detail+=FString::Printf(TEXT("   /   %d mil"),TickMils(Focal/Unit));
        HUD.DrawRect(FLinearColor(.002f,.008f,.017f,.81f),Left,Top-21.f*U,W,21.f*U);
        FluxText(&Canvas,Detail,Left+W*.5f,Top-19.f*U,14.f*U,Sign,true);
    }
    return true;
}
}
