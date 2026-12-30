#include "VocationEchoFX.h"
#include "VocationEchoes.h"
#include "VocationCast.h"
#include "Field.h"
#include "Camera/CameraComponent.h"

namespace FluxEncore
{
void Animate(AField& F,const FPathCast& S,int Step,const FVector& At)
{
    if(!S.Plan.Valid()||!FApp::CanEverRender()||!F.Eye||At.ContainsNaN())return;
    const auto& Play=Skill(S.Plan.Id,S.Plan.Col,Step);
    if(!Play.Valid())return;
    using A=FluxArts::EAction;
    using Cue=AetherFX::ECue;
    constexpr Cue Sparks[]={Cue::Crit,Cue::Coal,Cue::Ice,Cue::Spark,Cue::Sun,Cue::Mote,Cue::Thorn,Cue::Bloom,Cue::Brine};
    static_assert(UE_ARRAY_COUNT(Sparks)==int(FluxArts::ETone::Count));
    const int Tone=int(S.Tone());
    if(Tone<0||Tone>=int(FluxArts::ETone::Count))return;
    const FVector Eye=F.Eye->GetComponentLocation();
    const FVector Ahead=F.Eye->GetForwardVector();
    const FVector Across=F.Eye->GetRightVector();
    const FVector Up=F.Eye->GetUpVector();
    const FVector To=At-Eye;
    const double Range=To.Size();
    const bool Soft=F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<=25;
    const bool Compact=F.OutputCab.Applied.Compact!=0||F.Sparks.Num()>=196;
    // A self cast leaves a small wing on the upper left, clear of both
    // the lower focus marker and the gun. Never draw a marker behind a
    // wall, into the camera, or on top of an unseen enemy.
    const bool World=Play.First.Action<A::Heal&&Range>302.&&Range<2560.&&
        (To|Ahead)>.88*Range&&F.Calling.Visible(F,Eye,At);
    const double Unit=World?FMath::Clamp(.058*Range,17.,98.):12.2;
    const FVector Hub=World?At+Up*(1.54*Unit)+Across*(1.31*Unit)-Ahead*(.78*Unit):
        Eye+Ahead*170.-Across*67.+Up*18.;
    if(!F.Calling.Visible(F,Eye,Hub))return;
    // Reduced-flash mode gets a dim single marker and no secondary
    // particles. Both the corona and the optional Niagara burst draw from
    // existing, capacity-limited pools. No per-cast timers or actors.
    F.Flare(Hub,S.Color*(Soft?.31f:.86f),float(Unit*(Soft?.84:1.18)),
        Soft?.21f:.34f,Step%3,1.34f);
    if(Soft||F.Sparks.Num()>=218)return;
    auto Axis=[&](Ink::FVertex P){return (Across*P.X+Up*P.Y+Ahead*P.Z)*Unit;};
    const int Cap=Compact?3:Ink::Segments;
    const int Stride=Ink::Segments/Cap;
    for(int Side:{-1,1})
    {
        const auto Action=Side<0?Play.First.Action:Play.Second.Action;
        const int Hue=Action==A::Freeze?1:Action==A::Burn?0:Action==A::Shock?3:
            Action==A::Heal||Action==A::Guard?4:FluxArts::TraceTint(S.Tone());
        for(int Index=0;Index<Ink::Segments;Index+=Stride)
        {
            const auto Line=Ink::Segment(Play,Side,Index);
            const auto End=Compact?Ink::Vertex(Play,Side,Index+Stride):Line.End;
            const auto StartPoint=Hub+Axis(Line.Begin),EndPoint=Hub+Axis(End);
            if(((StartPoint-Eye)|Ahead)<143.||((EndPoint-Eye)|Ahead)<143.)continue;
            const int Before=F.Sparks.Num();
            F.TraceLight(StartPoint,EndPoint,Hue,FMath::Clamp(float(Unit*Line.Width),.64f,4.7f),Line.Life);
            if(F.Sparks.Num()==Before)continue;
            // The stock tracer already compensates for gravity over its
            // lifetime. Add only the intended flight of this one ribbon.
            auto& Mark=F.Sparks.Last();
            Mark.Velocity+=Axis(Line.Travel)/double(Line.Life);
            Mark.Spin=Line.Spin;
        }
    }
    if(World&&!Compact&&Range>452.)F.Motes.Emit(F,Sparks[Tone],Hub,Up+Across*(.17*Step-.34));
}
}
