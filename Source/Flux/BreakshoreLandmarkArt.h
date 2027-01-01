#pragma once
#include "BreakshoreLandmarkRules.h"

namespace BreakshoreLandmarks
{
// One measured northern silhouette plus four unobtrusive cardinal crowns.
// The game and the native geometry audit use exactly the same builder.
template<class TSink>
class TWorkshop
{
    TSink& Out;
    const FPlan& Plan;
    const FDye Trim;
    const double Span,Roof;
    const bool Full;
    int Group=0;
    bool Valid=true;
    FPoint Locate(FPoint Point)const
    {
        if(!Group)return Point+FPoint{NorthX,Plan.Offset,0.};
        return Point.Turn(Group-1);
    }
    void Print(FPoint A,FPoint B,FPoint C,FDye Dye)
    {
        A=Locate(A);B=Locate(B);C=Locate(C);
        if(!Within(Group,A)||!Within(Group,B)||!Within(Group,C)){Valid=false;return;}
        Out.Face(Group,FFace{A,B,C,Dye});
    }
    void Cap(FPoint A,FPoint B,FPoint C,FPoint Inside,FDye Dye)
    {
        if((C-A).Cross(B-A).Dot(A-Inside)>=0)Print(A,B,C,Dye);
        else Print(A,C,B,Dye);
    }
    void Panel(FPoint A,FPoint B,FPoint C,FPoint D,FPoint Inside,FDye Dye)
    {
        Cap(A,B,C,Inside,Dye);Cap(A,C,D,Inside,Dye);
    }
    void Block(FPoint Mid,FPoint U,FPoint V,FPoint H,FDye Dye)
    {
        for(double S:{-1.,1.}){
            const auto A=Mid+U*S,B=Mid+V*S,C=Mid+H*S;
            Panel(A-V-H,A+V-H,A+V+H,A-V+H,Mid,Dye);
            Panel(B-U-H,B+U-H,B+U+H,B-U+H,Mid,Dye);
            Panel(C-U-V,C+U-V,C+U+V,C-U+V,Mid,Dye);
        }
    }
    void Box(FPoint Mid,double X,double Y,double Z,FDye Dye)
    {
        Block(Mid,{X*.5,0.,0.},{0.,Y*.5,0.},{0.,0.,Z*.5},Dye);
    }
    void Beam(FPoint A,FPoint B,double Width,FDye Dye,double Depth=0.)
    {
        const auto V=(B-A).Unit();
        const auto U=V.Cross(std::abs(V.X)>.90?FPoint{0.,0.,1.}:FPoint{1.,0.,0.}).Unit();
        Block((A+B)*.5,(B-A)*.5,U*(Width*.5),U.Cross(V)*(.5*(Depth>0.?Depth:Width)),Dye);
    }
    void Post(double X,double Y,double Bottom,double Top,double Base,double End,FDye Dye,int Edges=8)
    {
        const FPoint A{X,Y,Bottom},B{X,Y,Top};
        const auto Center=(A+B)*.5;
        auto Vertex=[&](int J){
            const auto T=BreakshoreVista::Tau*J/Edges;
            return FPoint{std::cos(T),std::sin(T),0};
        };
        for(int J=0;J<Edges;++J){
            const auto U=Vertex(J),V=Vertex(J+1);
            const auto M=A+U*Base,N=A+V*Base,P=B+V*End,Q=B+U*End;
            Panel(M,N,P,Q,Center,Dye);Cap(M,N,A,Center,Dye);Cap(P,Q,B,Center,Dye);
        }
    }
    void Hoop(FPoint Hub,double Radius,double Width,FDye Dye,int Steps,double Start=0.,double Extent=1.)
    {
        auto At=[&](int J){
            const double T=BreakshoreVista::Tau*(Start+Extent*J/Steps);
            return Hub+FPoint{0.,std::cos(T)*Radius,std::sin(T)*Radius};
        };
        for(int J=0;J<Steps;++J)Beam(At(J),At(J+1),Width,Dye);
    }
    // The source is kept in normalized local space. Each instance stays
    // inside a pre-sized bounding box, including the hanging parts.
    void Stamp(int Source,FPoint Mid,FPoint Half,int Quarter=0)
    {
        if(!Valid)return;
        if(!Out.Original(Source,[&](const FFace& Face){
            auto P=[&](FPoint V){return Mid+V.Turn(Quarter)*Half;};
            auto Pigment=Face.Pigment;
            // In the distance a scarlet train body can mimic a threat
            // highlight. Keep the silhouette and use a muted copper skin.
            if(Pigment.R>164&&Pigment.G<96&&Pigment.B<128){
                Pigment.G=std::uint8_t((Pigment.G+179)/2);
                Pigment.R=std::uint8_t((Pigment.R+134)/2);
            }
            Print(P(Face.A),P(Face.B),P(Face.C),Pigment);
        }))Valid=false;
    }
    void Sign(int Side)
    {
        Group=1+Side;
        // A 10.55 m ceiling keeps the direction plates under train cars.
        Box({10684.,0.,721.},258.,373.,282.,Steel);
        // The existing cord pole starts at X=10517.5. Keep each front
        // surface ahead of it while staying outside the collision wall.
        Box({10605.,0.,890.},180.,538.,280.,Shadow);
        Box({10601.,0.,750.},180.,616.,40.,Brass);
        Box({10601.,0.,1029.},180.,586.,43.,Side?Trim:Ivory);
        if(Full)for(double S:{-1.,1.}){
            Box({10588.,S*254.,891.},154.,27.,238.,Brass);
            Beam({10580.,S*283.,772.},{10580.,S*342.,952.},24.,Nickel,72.);
        }
        const auto Draw=[&](double Y,double Z,double U,double V,double Thick,FDye Color){
            const FPoint P{10507.,Y,890.+Z},Q{10507.,U,890.+V};
            const auto W=FPoint{0.,V-Z,Y-U}.Unit()*(.5*Thick);
            Panel(P+W,Q+W,Q-W,P-W,{10630.,0.,890.},Color);
        };
        const auto Stroke=[&](double Y,double Z,double U,double V){Draw(Y,Z,U,V,28.,Porcelain);};
        switch(Side){
            case 0:
                Stroke(-71,-93,-71,93);Stroke(71,-93,71,93);Stroke(-69,85,69,-85);
                for(double S:{-1.,1.}){
                    Draw(S*146,-24,S*193,23,17.,Ivory);
                    Draw(S*193,23,S*240,-24,17.,Ivory);
                }
                break;
            case 1:
                Stroke(-65,-93,-65,93);Stroke(-65,80,70,80);Stroke(-65,0,49,0);Stroke(-65,-80,70,-80);
                Draw(157,52,213,0,17.,Ivory);Draw(213,0,157,-52,17.,Ivory);
                break;
            case 2:
                Stroke(75,80,-58,80);Stroke(-58,93,-58,-12);Stroke(-58,0,58,0);
                Stroke(58,12,58,-93);Stroke(58,-80,-75,-80);
                Draw(-209,22,-171,-23,17.,Ivory);Draw(-171,-23,-133,22,17.,Ivory);
                Draw(209,22,171,-23,17.,Ivory);Draw(171,-23,133,22,17.,Ivory);
                break;
            default:
                Stroke(-107,89,-59,-90);Stroke(-59,-89,0,44);Stroke(0,44,59,-89);Stroke(59,-90,107,89);
                Draw(-157,52,-213,0,17.,Ivory);Draw(-213,0,-157,-52,17.,Ivory);
                break;
        }
    }
    void Foundation()
    {
        Group=0;
        Box({0.,0.,Roof*.5},863.,2.*Span-55.,Roof,Steel);
        Box({0.,0.,Roof-4.},940.,2.*Span,97.,Shadow);
        Box({0.,0.,Roof+61.},1002.,2.*Span+69.,42.,Brass);
        for(int J=0;J<Plan.Ribs;++J){
            const double Y=(2.*J/(Plan.Ribs-1)-1.)*(Span-117.);
            Box({-448.,Y,Roof-209.},83.,56.,318.,Trim);
        }
        if(Full){
            Box({-448.,0.,Roof-97.},109.,2.*Span+40.,34.,Nickel);
            const double Bay=2.*(Span-117.)/(Plan.Ribs-1);
            for(int J=1;J<Plan.Ribs;++J){
                const double Y=117.-Span+(J-.5)*Bay;
                Box({-443.,Y,Roof-225.},32.,Bay-68.,156.,Shadow);
                Box({-465.,Y,Roof-203.},16.,Bay-97.,47.,Brass);
                Box({-465.,Y,Roof-269.},16.,Bay-97.,24.,Nickel);
                if(Bay>350.)Box({-479.,Y,Roof-225.},23.,40.,159.,Steel);
            }
            for(double S:{-1.,1.}){
                Box({0.,S*(Span-64.),Roof-184.},932.,107.,481.,Shadow);
                Box({-482.,S*(Span-64.),Roof-201.},40.,76.,309.,Brass);
            }
        }
    }
    void Observatory()
    {
        Stamp(Fair,{0.,0.,Roof+406.},{422.,510.,340.});
        Post(0.,0.,Roof+666.,Roof+1015.,175.,92.,Shadow);
        const FPoint Center{-139.,0.,Roof+1167.};
        Hoop(Center,428.,51.,Brass,Full?28:14);
        Hoop(Center,298.,25.,Ivory,Full?22:12);
        for(int J=0;J<8;++J){
            const double Angle=J*BreakshoreVista::Tau/8.;
            const FPoint Radial{0.,std::cos(Angle),std::sin(Angle)};
            Beam(Center+Radial*98.,Center+Radial*(J%2?348.:549.),J%2?32.:61.,J%2?Nickel:Trim);
        }
        Box(Center,170.,208.,208.,Ivory);
        if(Full)Stamp(Wings,{-366.,0.,Roof+488.},{131.,927.,246.});
    }
    void Harbor()
    {
        Stamp(Skiff,{0.,0.,Roof+691.},{317.,Span*.82,151.},1);
        for(double S:{-1.,1.}){
            Box({0.,S*(Span-72.),Roof+603.},190.,132.,1052.,Trim);
            Beam({0.,S*(Span-72.),Roof+1062.},{0.,S*282.,Roof+1270.},92.,Brass,175.);
            Beam({0.,S*484.,Roof+1191.},{0.,S*484.,Roof+694.},23.,Shadow);
            if(Full)for(double X:{-271.,271.})
                Beam({0.,S*(Span-72.),Roof+430.},{X,S*539.,Roof+673.},54.,Steel);
        }
        Box({0.,0.,Roof+1273.},176.,602.,101.,Shadow);
        Beam({0.,0.,Roof+731.},{0.,0.,Roof+1741.},43.,Ivory);
        if(Full)Stamp(Flag,{0.,173.,Roof+1542.},{46.,186.,168.},1);
    }
    void Locks()
    {
        Box({0.,0.,Roof+495.},644.,1328.,826.,Trim);
        Stamp(Pump,{-351.,0.,Roof+616.},{206.,543.,516.},3);
        for(double S:{-1.,1.}){
            Post(0.,746.*S,Roof+80.,Roof+1254.,207.,161.,Steel);
            for(int K=0;K<3;++K){
                const double Z=Roof+353.+391.*K;
                Post(0.,746.*S,Z,Z+57.,217.,217.,K==1?Ivory:Brass);
            }
            Post(0.,746.*S,Roof+1254.,Roof+1503.,214.,32.,Trim);
        }
        Box({0.,0.,Roof+1231.},237.,1548.,126.,Shadow);
        if(Full)Stamp(Archive,{-149.,0.,Roof+1229.},{25.,588.,94.});
    }
    void Arbor()
    {
        Box({0.,0.,Roof+226.},851.,1551.,296.,Trim);
        Stamp(Nursery,{0.,0.,Roof+638.},{513.,684.,272.});
        for(double S:{-1.,1.}){
            Post(0.,S*829.,Roof+77.,Roof+1237.,77.,46.,Brass);
            Beam({0.,S*829.,Roof+1235.},{0.,0.,Roof+1581.},89.,Ivory,205.);
            Beam({0.,S*798.,Roof+881.},{0.,S*521.,Roof+1347.},42.,Steel);
        }
        if(Full){
            Stamp(Garden,{0.,0.,Roof+1071.},{439.,533.,198.});
            Box({0.,0.,Roof+883.},513.,1677.,54.,Steel);
            for(double S:{-1.,1.})Beam({0.,S*401.,Roof+881.},{0.,S*401.,Roof+1407.},22.,Brass);
        }
        else Post(0.,0.,Roof+837.,Roof+1231.,219.,83.,Trim);
        Box({0.,0.,Roof+1531.},523.,272.,117.,Brass);
    }
    void Viaduct()
    {
        for(double S:{-1.,1.}){
            Box({0.,S*(Span-223.),Roof+378.},472.,177.,620.,Steel);
            Beam({0.,S*(Span-223.),Roof+130.},{0.,S*153.,Roof+617.},112.,Trim,267.);
        }
        Box({0.,0.,Roof+663.},745.,2.*Span+76.,142.,Shadow);
        Box({-371.,0.,Roof+672.},56.,2.*Span+80.,71.,Brass);
        if(Full){
            Stamp(Engine,{0.,-Span*.36,Roof+1095.},{281.,Span*.61,367.},1);
            Stamp(Wagon,{0.,Span*.621,Roof+1033.},{272.,Span*.348,308.},1);
        }else Stamp(Engine,{0.,0.,Roof+1137.},{325.,Span*.89,409.},1);
    }
    void Kiln()
    {
        Stamp(Furnace,{-231.,0.,Roof+269.},{306.,Span*.83,204.});
        for(int J=-1;J<=1;++J){
            const double Y=J*546.,H=J?1108.:1460.;
            Post(117.,Y,Roof+72.,Roof+H,219.,127.,J?Steel:Trim);
            for(double Gap:{0.,175.})Post(117.,Y,Roof+H-Gap,Roof+H-Gap+76.,184.,184.,Gap?Brass:Shadow);
            if(Full){
                Post(117.,Y,Roof+H+74.,Roof+H+123.,153.,153.,Ivory);
                Beam({117.,Y,Roof+762.},{-369.,Y,Roof+421.},55.,Nickel);
            }
        }
    }
    void Belfry()
    {
        Stamp(Bell,{0.,0.,Roof+740.},{439.,465.,468.});
        for(double S:{-1.,1.}){
            Box({0.,S*636.,Roof+659.},245.,133.,1164.,Trim);
            Beam({0.,S*908.,Roof+1237.},{0.,0.,Roof+1590.},105.,Brass,824.);
            Beam({0.,S*636.,Roof+721.},{0.,S*324.,Roof+1191.},86.,Steel);
        }
        Box({0.,0.,Roof+1182.},433.,1509.,115.,Shadow);
        if(Full)for(double S:{-1.,1.}){
            Stamp(Chime,{0.,S*871.,Roof+636.},{98.,146.,305.},1);
            Beam({0.,S*871.,Roof+912.},{0.,S*871.,Roof+1249.},26.,Brass);
        }
    }
    void PipeOrgan()
    {
        for(int J=-2;J<=2;++J){
            const double H=1430.-187.*std::abs(J),Y=364.*J;
            Post(163.,Y,Roof+71.,Roof+H,132.,105.,J%2?Steel:Trim);
            Post(163.,Y,Roof+H-73.,Roof+H,141.,141.,Brass);
        }
        Box({-43.,0.,Roof+225.},587.,1714.,295.,Shadow);
        Stamp(Chime,{-331.,0.,Roof+871.},{144.,264.,531.},1);
        Box({-102.,0.,Roof+1371.},574.,87.,63.,Brass);
        if(Full)for(double S:{-1.,1.}){
            Stamp(Chime,{-272.,S*511.,Roof+714.},{136.,211.,400.},1);
            Beam({-296.,S*511.,Roof+1087.},{177.,S*364.,Roof+1087.},44.,Brass);
        }
    }
    void Tracking()
    {
        Post(0.,0.,Roof+77.,Roof+279.,477.,307.,Steel,12);
        Stamp(Dish,{0.,0.,Roof+934.},{466.,563.,697.},2);
        for(double S:{-1.,1.}){
            Post(0.,S*764.,Roof+76.,Roof+841.,102.,72.,Trim);
            Post(0.,S*764.,Roof+836.,Roof+964.,115.,29.,Brass);
            Beam({0.,S*764.,Roof+541.},{0.,S*184.,Roof+233.},51.,Nickel);
            if(Full)Stamp(Flag,{0.,S*764.+156.,Roof+1030.},{47.,169.,145.},1);
        }
    }
    void Arcade()
    {
        Stamp(Arc,{0.,0.,Roof+585.},{336.,Span*.91,511.});
        for(double S:{-1.,1.}){
            Box({0.,S*761.,Roof+586.},135.,86.,1012.,Trim);
            Beam({0.,S*809.,Roof+1094.},{0.,0.,Roof+1443.},83.,Brass,236.);
        }
        Box({0.,0.,Roof+1084.},640.,Span*1.75,82.,Shadow);
        if(Full)Stamp(Wings,{-253.,0.,Roof+1213.},{81.,556.,242.});
    }
    void Meridian()
    {
        Post(0.,0.,Roof+71.,Roof+531.,282.,116.,Steel);
        const FPoint Hub{0.,0.,Roof+849.};
        Stamp(Needle,Hub,{166.,497.,497.});
        Hoop(Hub,611.,71.,Brass,Full?28:13,.19,.72);
        for(double S:{-1.,1.})Beam({0.,S*558.,Roof+76.},{0.,0.,Roof+584.},83.,Trim,164.);
    }
    void Press()
    {
        Stamp(Ink,{0.,0.,Roof+513.},{416.,630.,442.});
        const double Base=Roof+902.;
        Post(0.,0.,Base,Base+417.,188.,406.,Trim,6);
        Post(0.,0.,Base+417.,Base+843.,406.,16.,Nickel,6);
        Post(0.,0.,Base+382.,Base+451.,426.,426.,Brass,6);
        for(double S:{-1.,1.}){
            Beam({0.,S*627.,Roof+126.},{0.,S*766.,Base+312.},131.,Steel);
            Beam({0.,S*766.,Base+312.},{0.,S*332.,Base+473.},85.,Brass);
        }
        if(Full)Stamp(Archive,{-441.,0.,Roof+537.},{82.,518.,177.});
    }
public:
    TWorkshop(TSink& To,const FPlan& Job):Out(To),Plan(Job),Trim(Lacquer[Job.Paint&7]),Span(Job.Half),
        Roof(Job.Rise),Full(!Job.Sparse){}
    bool Build()
    {
        if(Plan.District<0||Plan.District>=Coverage)return false;
        Foundation();
        switch(Plan.Kind){
            case BreakshoreVista::Star:Observatory();break;
            case BreakshoreVista::Anchor:Harbor();break;
            case BreakshoreVista::Weir:Locks();break;
            case BreakshoreVista::Leaf:Arbor();break;
            case BreakshoreVista::Bridge:Viaduct();break;
            case BreakshoreVista::Coal:Kiln();break;
            case BreakshoreVista::Bell:Belfry();break;
            case BreakshoreVista::Reed:PipeOrgan();break;
            case BreakshoreVista::Compass:Tracking();break;
            case BreakshoreVista::Arch:Arcade();break;
            case BreakshoreVista::Moon:Meridian();break;
            case BreakshoreVista::Prism:Press();break;
            default:return false;
        }
        for(int Side=0;Side<4;++Side)Sign(Side);
        return Valid;
    }
};
}
