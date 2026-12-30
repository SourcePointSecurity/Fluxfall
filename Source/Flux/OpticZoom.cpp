#include "OpticZoom.h"
#include "Field.h"
#include "OpticMount.h"
#include "FluxGlassHUD.h"
#include "Type.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"

void FOpticZoom::Equip(int32 Family)
{
    Ring.Equip(Family);
    View=94.f;Gain=1;Allow=false;
}

void FOpticZoom::Step(AField& F,APlayerController& PC,int32 Family,float Degrees,float Dt,bool Held)
{
    using namespace FluxOptics;
    Ring.Equip(Family);
    Allow=!FOpticMount::Classic()&&F.Sights.Ready();
    const bool Aiming=Held&&F.Reload<=0&&F.Swap<=0&&!F.Dead&&!F.Clear&&
        F.Wait<=0&&!F.Slip.Traveling()&&!F.Proof.Console&&!F.Menu&&!F.Settings;
    const bool Click=PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick)&&!F.PadFeel.BlockClick&&!F.Rejoin.BlockPad;
    const bool Toggle=Click||PC.WasInputKeyJustPressed(EKeys::T);
    // A deliberate click can arrive on the first frame of aim. Ratio still
    // eases through the glass. Keep scroll detents gated until the sight rises.
    const bool Changed=Ring.Step(Dt,Allow,CanAdjust(Aiming,F.Aim,Toggle),Toggle,
        PC.WasInputKeyJustPressed(EKeys::MouseScrollUp),PC.WasInputKeyJustPressed(EKeys::MouseScrollDown));
    if(Changed)FluxSoundAtGain(F.GetWorld(),400,.57f);
    const int Preset=Allow&&F.P?FluxGlass::Selected(*F.P,F.P->Equipped):0;
    const auto Camera=FluxGlass::Zoom(Preset,FOpticMount::Group(Family),Degrees,F.Aim,Ring);
    View=float(Camera.Angle);
    Gain=Camera.Gain;
}

FluxOptics::FReticle FOpticZoom::Read(const AField& F,AFluxHUD& HUD,UCanvas& Canvas)const
{
    if(!Allow||!F.Sights.Ready()||F.Aim<=.42f||F.Swap>0.f||F.Reload>0.f||F.Dead||F.Clear||
       F.Wait>0.f||F.Slip.Traveling()||F.Cast>0.f||F.Menu||!F.Ready)return {};
    const auto Axis=HUD.Project(F.Sights.Center());
    const auto Edge=HUD.Project(F.Sights.Rim());
    if(Axis.Z<=0||Edge.Z<=0||Axis.ContainsNaN()||Edge.ContainsNaN())return {};
    const double X=Axis.X-.5*Canvas.SizeX,Y=Axis.Y-.5*Canvas.SizeY;
    const double U=FMath::Min(Canvas.SizeX/1280.,Canvas.SizeY/720.);
    return FluxOptics::Read(F.Aim,X,Y,FVector::Dist2D(Edge,Axis),U);
}

void FOpticZoom::Shade(const AField& F,UCanvas& Canvas,const FluxOptics::FReticle& Aim)const
{
    if(!Aim.Inside)return;
    const int Profile=F.P?FluxGlass::Safe(FluxGlass::Selected(*F.P,F.P->Equipped)):0;
    if(Profile?FluxGlass::Objective(Profile).Shade<=0.:FOpticMount::Group(Ring.Family)!=2)return;
    // Tint the periphery from the projected bore outwards. This single
    // canvas batch sits behind damage warnings, objectives and hit markers.
    // The picture through the centre is always the live game camera.
    const float Weight=float(Aim.Alpha*(Profile?FluxGlass::Objective(Profile).Shade*(.75+.36*Ring.Mix):.43+.31*Ring.Mix));
    const bool Cool=Profile==FluxGlass::Nocturne;
    const FLinearColor Clear(.002f,.005f,.014f,0),Rim(.002f,Cool?.16f:.004f,Cool?.21f:.011f,Weight),
        Corner(.001f,Cool?.046f:.003f,Cool?.067f:.008f,Weight*.83f);
    const FVector2D At(Canvas.SizeX*.5,Canvas.SizeY*.5);
    const double Outer=At.Size()*1.025;
    const double Radius=Aim.Radius;
    constexpr int32 Sides=56;
    static const auto Directions=[]{
        TStaticArray<FVector2D,Sides+1> Angles;
        for(int32 I=0;I<=Sides;++I)
        {
            const double A=2.*UE_DOUBLE_PI*I/Sides;
            Angles[I]=FVector2D(FMath::Cos(A),FMath::Sin(A));
        }
        return Angles;
    }();
    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(Sides*4);
    auto Band=[&](double Inner,double End,FLinearColor A,FLinearColor B)
    {
        for(int32 I=0;I<Sides;++I)
        {
            const FVector2D L=Directions[I],R=Directions[I+1];
            FCanvasUVTri First{},Second{};
            First.V0_Pos=At+L*Inner;First.V1_Pos=At+L*End;First.V2_Pos=At+R*End;
            First.V0_Color=A;First.V1_Color=First.V2_Color=B;
            Second.V0_Pos=First.V0_Pos;Second.V1_Pos=First.V2_Pos;Second.V2_Pos=At+R*Inner;
            Second.V0_Color=Second.V2_Color=A;Second.V1_Color=B;
            Tris.Add(First);Tris.Add(Second);
        }
    };
    const double End=FMath::Min(Radius*1.75,Outer*.75);
    Band(Radius*.91,End,Clear,Rim);
    Band(End,Outer,Rim,Corner);
    if(!GWhiteTexture||!Canvas.Canvas)return;
    FCanvasTriangleItem Vignette(At,At,At,GWhiteTexture);
    Vignette.BlendMode=SE_BLEND_Translucent;
    Vignette.TriangleList=MoveTemp(Tris);
    Canvas.DrawItem(Vignette);
}

void FOpticZoom::Draw(AField& F,AFluxHUD& HUD,UCanvas& Canvas,const FluxOptics::FReticle& Aim)const
{
    if(!Aim.Inside)return;
    const int32 Group=FOpticMount::Group(Ring.Family);
    if(FluxGlass::Draw(F,HUD,Canvas,Aim,Group,View,Ring.Seconds))return;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float X=Canvas.SizeX*.5f,Y=Canvas.SizeY*.5f;
    const float Opacity=float(Aim.Alpha);
    const FLinearColor Shadow(.001f,.003f,.009f,.92f*Opacity);
    const FLinearColor Sign=Group==0?FLinearColor(1,.32f,.10f,Opacity):
        Group==1?FLinearColor(.08f,1.f,.84f,Opacity):FLinearColor(.94f,.99f,1.f,Opacity);
    const FLinearColor Dot=Group==2?FLinearColor(1.f,.18f,.055f,Opacity):Sign;
    const float R=FMath::Min(float(Aim.Radius)*.86f,(Group==2?152.f:50.f)*U);
    auto Segment=[&](float A,float B,float C,float D,float Width)
    {
        HUD.DrawLine(X+A,Y+B,X+C,Y+D,Shadow,(Width+2.3f)*U);
        HUD.DrawLine(X+A,Y+B,X+C,Y+D,Sign,FMath::Max(1.f,Width*U));
    };
    const float Gap=FMath::Min(Group==2?8.f*U:7.f*U,R*.28f);
    if(Group==0)
    {
        // Open ring leaves moving targets visible between the brackets.
        const float Radius=FMath::Min(R,17.f*U);
        for(int Side:{-1,1})for(int I=-5;I<5;++I)
        {
            const float A=I*.18326f,B=(I+1)*.18326f;
            Segment(Side*Radius*FMath::Cos(A),Radius*FMath::Sin(A),
                Side*Radius*FMath::Cos(B),Radius*FMath::Sin(B),1.6f);
        }
    }
    else if(Group==1)
    {
        const float Width=FMath::Min(R,18.f*U);
        for(int Side:{-1,1})Segment(Side*Gap,Gap*.64f,Side*Width,Width*.72f,1.55f);
        if(R>19*U)Segment(0,13*U,0,FMath::Min(R,26*U),1.2f);
    }
    else
    {
        for(float Side:{-1.f,1.f})
        {
            Segment(Side*Gap,0,Side*R,0,1.1f);
            Segment(0,Side*Gap,0,Side*R,1.1f);
            for(int Tick=1;Tick<=6;++Tick)
            {
                const float D=Tick*16.f*U;
                if(D+6*U>R)break;
                const float L=Tick%2?2.3f*U:4.8f*U;
                Segment(Side*D,-L,Side*D,L,1.f);
                if(Side>0)Segment(-L,D,L,D,1.f);
            }
        }
    }
    const float Mark=(Group==2?2.5f:3.2f)*U;
    HUD.DrawRect(Shadow,X-Mark,Y-Mark,Mark*2,Mark*2);
    HUD.DrawRect(Dot,X-Mark*.5f,Y-Mark*.5f,Mark,Mark);
    // Keep the reticle live while the lower callout is teaching a dodge.
    if(Opacity<.85f||Aim.HideReadout||F.BossPact.Prompt(F)||(F.OutputCab.Applied.Compact&&Ring.Seconds<=0))return;
    const bool Long=Ring.Seconds>0;
    const float W=(Long?180.f:137.f)*U;
    const auto Offset=FluxGlass::Readout(X,Aim.Radius,U,W);
    const float Left=X+float(Offset.X),Top=Y+float(Offset.Y);
    HUD.DrawRect(FLinearColor(.002f,.008f,.017f,.81f),Left,Top,W,26.f*U);
    HUD.DrawRect(Sign,Left,Top,3.f*U,26.f*U);
    const float Full=View;
    FluxText(&Canvas,FString::Printf(TEXT("%.1fx   L3 / T%s"),
        FluxOptics::Power(Full),Long?TEXT("  zoom"):TEXT("")),Left+W*.5f,Top+4.f*U,16.f*U,Sign,true);
}
