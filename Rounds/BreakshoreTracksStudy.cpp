// BreakshoreTracks.py inserts the game pose and heel branches. The adapter
// replaces the actor and piece transforms and camera with a measured plane.
#include "GroundKinetics.h"
#include "ShoreKinematics.h"
#include "WeatherlineMarks.h"
#include "BreakshoreBankRules.h"
#include "BondPose.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <string>

using int32=int;
using FVector=Weatherline::V;
// POSE TYPE
namespace GroundPet
{
// OUTPUT TYPE
}
// SHORE CROSSING

namespace Tracks
{
using ShoreRig::FPivot;
using GroundPet::FHeels;
int Checks=0,Id=0,Hz=0,Style=0,FrameNow=0;
std::ofstream Guides;
double Worst=0,MaximumHeightError=0;
void Check(bool Good,int Line,const char* Test)
{
    ++Checks;
    if(Good)return;
    std::fprintf(stderr,"Tracks FAIL species=%d hz=%d style=%d frame=%d line=%d %s\n",Id,Hz,Style,FrameNow,Line,Test);
    std::exit(1);
}
#define TEST(Q) Check(bool(Q),__LINE__,#Q)
constexpr int Limbs[]={0,4,6,0,0,4,4,4,0,4,0,4,0,4,0,6,0,6,0,4,0};
static_assert(Weatherline::Species==20&&FieldPet::Count==20);
FVector ToWorld(ShoreRig::V A){return {A.X,A.Y,A.Z};}
struct FTangent
{
    double Yaw=0.;
    FTangent Rotator()const{return *this;}
};
struct FAnchor
{
    const FPivot& Root;
    const FPivot& Joint;
    bool Live=true;
    bool IsRegistered()const{return Live;}
    const FAnchor& GetComponentTransform()const{return *this;}
    FVector TransformPosition(FVector P)const
    {
        return ToWorld(Root.Place(Joint.Place({P.X,P.Y,P.Z})));
    }
    FTangent GetRotation()const
    {
        const auto F=Root.Rotate(Joint.Rotate({1.,0.,0.}));
        return {std::atan2(F.Y,F.X)/ShoreRig::Rad};
    }
};
struct FOwner
{
    const FPivot& Root;
    FPivot Joint{};
    bool IsValid()const{return true;}
    const FOwner* operator->()const{return this;}
    FAnchor GetActorTransform()const{return {Root,Joint};}
    FTangent GetActorRotation()const{return {Root.Yaw};}
};
struct FRig {int Id;FOwner Owner;};
void Ground(FRig R,const FEscortPose& P,FHeels* Heels)
{
// GROUND POSE
}
void Coastal(FRig Rig,const FEscortPose& Frame,FHeels* Heels,int Detached=-1)
{
    using namespace ShoreRig;
    const auto VectorOf=[](ShoreRig::V P){return ToWorld(P);};
// SHORE POSE
    for(int J=0;J<Body.Num;++J)
    {
        const auto& Item=Body.Bone[J];
        if(Item.Kind!=EPart::Sole)continue;
        TEST(Item.Parent<0&&Item.Side>=0&&Item.Side<Body.Legs);
        const auto& Joint=Step.J[J];
        const auto Anchor=FAnchor{Rig.Owner.Root,Joint,Detached!=Item.Side};
        const auto* Piece=&Anchor;
// SHORE HEELS
        const auto S=Joint.Place(Tread(Rig.Id));
        if(Heels&&(Heels->Mask&(1<<Item.Side))){
            TEST(std::abs(S.Z-Frame.FootZ[Item.Side])<.001);
            TEST(std::abs(Joint.Pitch)<.001);
        }
    }
}
FHeels Collect(const FPivot& Root,const FEscortPose& P)
{
    FHeels S{};
    const FRig Rig{P.Id,{Root}};
    if(ShoreRig::Known(P.Id))Coastal(Rig,P,&S);
    else if(GroundKinetics::Count(P.Id))Ground(Rig,P,&S);
    return S;
}

struct FPlane
{
    FVector Origin,N;
    Weatherline::EBed Kind=Weatherline::EBed::Dry;
    bool Supported=true;
    bool Center(FVector P,Weatherline::FProbe& H)const
    {
        H.Bed=Kind;H.Normal=N;
        H.At=P-Weatherline::Up*((P-Origin).Dot(N)/N.Z);
        return true;
    }
    bool Edge(FVector P,Weatherline::FProbe& H)const{return Supported&&Center(P,H);}
    bool Empty(const Weatherline::FStamp&,double,double,double)const{return Supported;}
};

struct FStats
{
    int Routes=0,Frames=0,Plants=0,Prints=0,Soaked=0,Salt=0,Turns=0,Cards=0;
    int BySpecies[21]{},ByFoot[21][6]{};
    int Peak=0,Gaps=0;
};
// Shoot a vertical ray at each bearing point in the actual exported meshes.
// A root or a knee can satisfy the gait timing yet leave a floating mark.
void Meshes(const char* Folder)
{
    int Pads=0,Triangles=0;
    double Gap=0.;
    for(Id=ShoreRig::FirstID;Id<=ShoreRig::LastID;++Id){
        const auto& Body=ShoreRig::Shape(Id);
        const auto Point=ShoreRig::Tread(Id);
        int Mask=0;
        for(int Slot=0;Slot<Body.Num;++Slot){
            const auto& Part=Body.Bone[Slot];
            if(Part.Kind!=ShoreRig::EPart::Sole)continue;
            TEST(Part.Side>=0&&Part.Side<Body.Legs&&!(Mask&(1<<Part.Side)));
            Mask|=1<<Part.Side;
            for(const char* Variant:{"","_lo"}){
                const auto Name=std::string(Folder)+"/"+Part.Key+Variant+".tri";
                std::ifstream File(Name);
                TEST(File.good());
                double Bottom=1.e9;
                int R,G,B;
                while(File>>R){
                    ShoreRig::V A,D,C;
                    TEST(File>>G>>B>>A.X>>A.Y>>A.Z>>D.X>>D.Y>>D.Z>>C.X>>C.Y>>C.Z);
                    ++Triangles;
                    TEST(std::min({A.Z,D.Z,C.Z})>=Point.Z-.01);
                    const auto U=A-C,W=D-C,Offset=Point-C;
                    const double Det=U.X*W.Y-W.X*U.Y;
                    if(std::abs(Det)<1.e-8)continue;
                    const double AWeight=(W.Y*Offset.X-W.X*Offset.Y)/Det;
                    const double DWeight=(U.X*Offset.Y-U.Y*Offset.X)/Det;
                    const double CWeight=1.-AWeight-DWeight;
                    if(std::min({AWeight,DWeight,CWeight})<-.000001)continue;
                    Bottom=std::min(Bottom,A.Z*AWeight+D.Z*DWeight+C.Z*CWeight);
                }
                TEST(File.eof()&&Bottom>=Point.Z-.01&&Bottom-Point.Z<.5);
                Gap=std::max(Gap,Bottom-Point.Z);
                ++Pads;
            }
        }
        TEST(Mask==(1<<Body.Legs)-1);
    }
    TEST(Pads==48);
    std::printf("Tracks sole meshes=%d triangles=%d maximum vertical gap=%.3fcm\n",Pads,Triangles,Gap);
}
void Guards()
{
    using namespace Weatherline;
    FPivot Root;
    for(Id=1;Id<=20;++Id){
        const int N=Limbs[Id];
        TEST(Legs(Id)==N&&Tripod(Id)==(N==6));
        TEST((ShoreRig::Known(Id)?ShoreRig::Shape(Id).Legs:
            GroundKinetics::Count(Id)?GroundKinetics::Feet(Id):0)==N);
        FEscortPose Pose;
        Pose.Id=Id;Pose.Move=1.f;Pose.Speed=510.f;
        Pose.Low=true;
        TEST(!Collect(Root,Pose).Id&&!Collect(Root,Pose).Mask);
        Pose.Low=false;Pose.Air=.20f;
        TEST(!Collect(Root,Pose).Id&&!Collect(Root,Pose).Mask);
        if(!ShoreRig::Known(Id))continue;
        Pose.Air=0.;Pose.Move=0.;Pose.Speed=0.;
        const FRig Rig{Id,{Root}};
        FHeels H{};
        H.Id=9;H.Mask=63;
        Coastal(Rig,Pose,&H);
        TEST(H.Id==(N?Id:0)&&H.Mask==(1<<N)-1);
        if(!N)continue;
        for(int J=0;J<N;++J){
            Pose.FootZ[J]=float(((J+Id)%13)-6);
            Coastal(Rig,Pose,&H,J);
            TEST(!(H.Mask&(1<<J))&&H.Mask==((1<<N)-1)-(1<<J));
        }
        Coastal(Rig,Pose,nullptr);
        Pose.Id=1;
        Coastal(Rig,Pose,&H);
        TEST(!H.Id&&!H.Mask);
    }
}

void Travel(FStats& Stats,bool Quiet)
{
    using namespace Weatherline;
    ++Stats.Routes;
    const int N=Limbs[Id];
    const double Gait=ShoreRig::Known(Id)?ShoreRig::Gait(Id):GroundKinetics::Stride(Id);
    const double Speed=Style==1?85.:Style==2?680.:0.;
    const double Pivot=Style==3?.71:Style==4?-.84:0.;
    const double Rate=std::min(4.1,Speed/Gait+std::abs(Pivot)*4.1);
    const double Circle=Id==1?30.:Id==2?36.:Id==6?22.:Id==7?24.4:Id==9?19.7:24.;
    FStride History;
    FSole Sole;
    FStream Stream;
    double Prior=-5.,Residue=1.01;
    int Marks=0,Wet=0,Left=0,Dry=0;
    bool Discontinuous=false;
    int PriorMask=0;
    // Both AField::Tick and FPetEscort::Tick bound a hitch to 50 ms.
    const double Dt=std::min(1./Hz,.05);
    for(FrameNow=0;FrameNow<int(std::ceil(5./Dt));++FrameNow){
        ++Stats.Frames;
        const double T=FrameNow*Dt;
        FPivot Root;
        Root.Yaw=41.+T*Pivot*Gait*4.1/Circle/ShoreRig::Rad;
        Root.Pitch=Style==1?6.:Style==2?-7.:0.;
        Root.Roll=Style==1?-3.:Style==2?2.5:0.;
        Root.At=ShoreRig::V{285.,-371.,39.}+Root.Rotate({T*Speed,0.,0.});
        FPlane Plane{ToWorld(Root.At),ToWorld(Root.Rotate({0.,0.,1.}))};
        FEscortPose P;
        P.Id=Id;P.Time=float(T);P.Dt=float(Dt);
        P.Move=Speed>0?1.f:0.f;P.Stride=float(std::fmod(T*Rate,1.));
        P.Speed=float(Speed);P.Pivot=float(Pivot);P.Reduced=Quiet;
        P.Wind=float(std::max(0.,1.-std::abs(T-.52)*5.));
        P.LinkLeft=.6f;P.ArtLoad=.45f;P.ArtPulse=.81f;P.Flash=Quiet?.12f:1.f;
        const auto H=Collect(Root,P);
        TEST(H.Id==(N?Id:0)&&!(H.Mask&~((1<<N)-1)));
        const int Rising=H.Mask&~PriorMask;
        PriorMask=H.Mask;
        for(int K=0;K<N;++K)if(H.Mask&(1<<K)){
            const auto D=H.At[K]-Plane.Origin;
            const double Error=std::abs(D.Dot(Plane.N));
            TEST(std::isfinite(H.Yaw[K])&&D.Squared()<170.*170.&&Error<8.);
            MaximumHeightError=std::max(MaximumHeightError,Error);
            ++Stats.Plants;
        }
        int Events=0;
        History.Paws(H,T,[&](const FRequest& R){
            ++Events;
            TEST(R.Pet==Id&&R.Event==EContact::Pet&&T-Prior>=.080-1.e-8&&Style>0);
            Prior=T;
            int Selected=-1;
            for(int K=0;K<N;++K)if((Rising&(1<<K))&&(H.At[K]-R.Foot).Squared()<.0001)Selected=K;
            TEST(Selected>=0&&R.Side==((Selected%2)?1:-1));
            TEST(std::abs(R.Facing.Squared()-1.)<.0001);
            ++Stats.ByFoot[Id][Selected];
            ++Stats.BySpecies[Id];
            const bool InWater=T<1.35;
            Plane.Kind=InWater?EBed::Wet:EBed::Dry;
            FStamp Mark;
            TEST(Contact(R,T,Mark,Plane));
            TEST(Mark.Pet==R.Pet&&Mark.Side==R.Side&&Mark.Event==EContact::Pet);
            TEST(Mark.Shape==(Id==1?EShape::Hoof:N==6?EShape::Scuff:EShape::Paw));
            const double Error=std::abs(R.Foot.Z-Mark.Base.Z);
            TEST(Error<=8.);
            Worst=std::max(Worst,Error);
            const double Life=Mark.Life;
            if(!InWater&&!Dry){
                Discontinuous=(Mark.Base-Sole.Last).Squared()>440.*440.||T-Sole.At>4.;
                // Sparse polling of a very short stance can skip an entire
                // span. A gap this large must suppress the wet imprint.
                if(Discontinuous)++Stats.Gaps;
            }
            Sole.Contact(Mark,InWater);
            TEST(Mark.Salt>=0.&&Mark.Salt<=1.);
            if(InWater){
                TEST(Mark.Salt==0.);
                ++Wet;++Stats.Soaked;
            }else{
                if(!Dry)TEST((Mark.Salt>0.)!=Discontinuous);
                ++Dry;
                TEST(Mark.Salt<=Residue);
                if(Mark.Salt>0.){
                    TEST(Mark.Salt<Residue&&Mark.Life>Life&&Mark.Radius==0.);
                    ++Left;++Stats.Salt;
                }
                Residue=Mark.Salt;
            }
            ++Marks;++Stats.Prints;
            if(Pivot!=0.)++Stats.Turns;
            Stream.Push(Mark);
            const FView View{Mark.Base+V{-165.,0.,125.},{0.,1.,0.},T+.052,Quiet?.1:1.,Quiet};
            const int Cards=Stream.Paint(View,[&](const FCard& Card){
                ++Stats.Cards;
                TEST(Card.Alpha>0.&&Card.Alpha<=.700001&&std::isfinite(Card.Mid.Z));
            });
            TEST(Cards>0&&Cards<=Batch);
            Stats.Peak=std::max(Stats.Peak,Cards);
        });
        TEST(Events<=1);
    }
    if(!Style||!N)TEST(Marks==0);
    else if(!(Marks>3&&Wet>0&&Dry>0&&(Discontinuous?Left==0:Left>=1)&&Left<=5&&Residue==0.)){
        std::fprintf(stderr,"contact series marks=%d wet=%d salt=%d residual=%.3f\n",Marks,Wet,Left,Residue);
        TEST(false);
    }
    TEST(!Stream.Active(14.));
}

void Boundaries()
{
    using namespace Weatherline;
    for(Id=1;Id<=20;++Id)if(Limbs[Id]){
        const auto Request=FRequest{{0,0,0},{1,0,0},EContact::Pet,Id,1,.5};
        FPlane Plane{{0,0,0},Up,EBed::Dry};
        FStamp Base;
        TEST(Contact(Request,0.,Base,Plane));
        Plane.Supported=false;
        TEST(!Contact(Request,0.,Base,Plane));
        Plane.Supported=true;Plane.Origin.Z=8.01;
        TEST(!Contact(Request,0.,Base,Plane));
        for(int Break=0;Break<6;++Break){
            FSole Trail;
            Base={};Base.Pet=Id;Base.At=10.;
            Trail.Contact(Base,true);
            Base.At=10.12;
            if(Break==0)Base.Pet=Id==1?2:1;
            if(Break==1)Base.At=15.;
            if(Break==2)Base.At=9.;
            if(Break==3)Base.Base.X=441.;
            if(Break==4)Base.Bed=EBed::Kiln;
            if(Break==5)Base.Bed=EBed::Snow;
            Trail.Contact(Base,false);
            TEST(Base.Salt==0.);
        }
    }
    for(int I:{-1,0,3,4,8,10,12,14,16,18,20,21,9999}){
        FStride Walk;
        FHeels H{};
        H.Id=I;H.Speed=520.f;
        for(int J=0;J<6;++J){
            H.Mask=J%2?63:0;
            Walk.Paws(H,J*.21,[](const auto&){TEST(false);});
        }
    }
}

// Give every foot the same chance on a straight, supported lane. The old
// cyclic search starved the middle left foot of the new six-legged rigs.
void Alternation()
{
    using namespace Weatherline;
    FStride Walk;
    for(Id=1;Id<=20;++Id)if(Limbs[Id]){
        const int N=Limbs[Id],All=(1<<N)-1;
        const int Side=N==6?0b011001:0b1001;
        FHeels H{};
        H.Id=Id;H.Speed=515.f;
        int Used[6]{};
        auto None=[](const FRequest&){TEST(false);};
        Walk.Paws(H,0.,None);
        for(int J=0;J<72;++J){
            const double T=.125*(J+1);
            H.Mask=(J%2)?Side:All^Side;
            for(int K=0;K<N;++K)H.At[K]={J*55.,K*12.,0.};
            int Count=0;
            Walk.Paws(H,T,[&](const FRequest& R){
                const int K=int(R.Foot.Y/12.);
                TEST(R.Pet==Id&&K>=0&&K<N&&(H.Mask&(1<<K)));
                ++Used[K];++Count;
            });
            TEST(Count==1);
            Walk.Paws(H,T+.031, None);
            Walk.Paws(H,T+.072, None);
        }
        for(int K=0;K<N;++K)TEST(Used[K]==72/N);
        for(int K=0;K<N;++K)H.At[K]=Walk.LastPaw;
        H.Mask=All^H.Mask;
        Walk.Paws(H,10.,None);
        H.Speed=0.f;H.Mask=All^H.Mask;
        Walk.Paws(H,11.,None);
    }
}

void LandingPair()
{
    using namespace Weatherline;
    FSole Boots;
    FStamp Inlet;
    Inlet.At=1.;Boots.Contact(Inlet,true);
    FStamp Left,Right;
    Left.At=Right.At=1.31;
    Left.Event=Right.Event=EContact::Land;
    Left.Base={42.,-10.,0.};Right.Base={42.,10.,0.};
    Right.Quiet=true;
    Boots.Contact(Left,false);
    const double After=Boots.Wetness;
    Boots.Contact(Right,false);
    TEST(Left.Salt>.8&&Left.Salt<1.&&Left.Salt==Right.Salt);
    TEST(Left.Life==Right.Life&&Boots.Wetness==After&&After<Left.Salt);
    FStamp Next=Left;Next.At=1.48;Next.Base.X+=18.;
    Boots.Contact(Next,false);
    TEST(Next.Salt>0.&&Next.Salt<After);
}

void SplitLandings()
{
    using namespace Weatherline;
    // A boot can land on a different surface from its mate when the
    // player crosses a wet rim at an angle. Mix each pair in both orders.
    for(const auto Cold:{EBed::Snow,EBed::Kiln}){
        for(const bool ColdFirst:{false,true})for(const bool OnWater:{false,true}){
            FSole Boots;
            FStamp Inlet;Inlet.At=.6;
            Boots.Contact(Inlet,true);
            FStamp A,B;
            A.At=B.At=.86;
            A.Event=B.Event=EContact::Land;
            A.Base={31.,-11.,0.};B.Base={19.,11.,0.};B.Quiet=true;
            (ColdFirst?A:B).Bed=Cold;
            Boots.Contact(A,ColdFirst&&OnWater);
            Boots.Contact(B,!ColdFirst&&OnWater);
            TEST(ColdFirst?A.Salt==0.:A.Salt>.8);
            TEST(B.Salt==0.&&Boots.Wetness==0.);
            FStamp Dry;Dry.At=1.03;Dry.Base.X=58.;
            Boots.Contact(Dry,false);
            TEST(Dry.Salt==0.);
        }
    }
    for(const bool WetFirst:{false,true}){
        FSole Boots;
        FStamp A,B;
        A.At=B.At=.82;
        A.Event=B.Event=EContact::Land;
        A.Base={27.,-9.,0.};B.Base={15.,9.,0.};B.Quiet=true;
        (WetFirst?A:B).Bed=EBed::Wet;
        Boots.Contact(A,WetFirst);
        Boots.Contact(B,!WetFirst);
        TEST(A.Salt==0.&&B.Salt==(WetFirst?1.:0.)&&Boots.Wetness==1.);
        FStamp Dry;Dry.At=.99;Dry.Base.X=50.;
        Boots.Contact(Dry,false);
        TEST(Dry.Salt>.9&&Dry.Salt<1.);
    }
}
// Replay the same staged wet-sand crossing as the editor. The positive
// epoch is important when a freshly opened sector still has Age == 0.
void Crossing()
{
    using namespace Weatherline;
    using namespace ShoreFootTest;
    namespace B=Breakshore;
    constexpr int Seat=8;
    constexpr int District=B::ShoreCard(B::Strand,0);
    int Shots=0,MaxCards=0,Total[2]{},Carry[2]{};
    double Closest=1000.;
    Hz=60;
    Style=5;
    for(int SpeciesId:GroundIds){
        Id=SpeciesId;
        FStride History;
        FSole Soil[2];
        FStream Stream;
        int Wet[2]{},Dry[2]{};
        double Previous[2]{1.,1.};
        FPlane Ground{{0.,0.,0.},Up,EBed::Dry};
        const auto PlaneY=[](double X){return B::Bank(B::Strand,X,Seat);};
        for(int I=0;I<=LastStep;++I){
            FrameNow=I;
            FPivot Actor;
            Actor.Yaw=90.;
            Actor.At={PetX,PathY(true,Seat,I),0.};
            const auto P=Stride(Id,I);
            const auto Heels=Collect(Actor,P);
            TEST(Heels.Id==Id&&Heels.Mask&&Heels.Mask<(1<<Limbs[Id])&&Heels.Speed==450.);
            const double Time=P.Time;
            TEST(Time>0.&&Time==float(When(I)));
            int Added=0;
            const auto Plant=[&](const FRequest& R){
                ++Added;
                const int Who=R.Pet?1:0;
                FStamp Mark;
                TEST(Contact(R,Time,Mark,Ground));
                TEST(Mark.Pet==(Who?Id:0));
                TEST(Mark.Event==(Who?EContact::Pet:EContact::Walk));
                TEST(Mark.Shape==(Who?(Tripod(Id)?EShape::Scuff:EShape::Paw):EShape::Sole));
                const auto Base=Mark.Base;
                const bool Inside=B::InShallows(Base.X,Base.Y,Base.Z,PlaneY(Base.X));
                const double Before=Mark.Life;
                Soil[Who].Contact(Mark,Inside);
                if(Inside){
                    TEST(!Dry[Who]&&Mark.Salt==0.&&Soil[Who].Wetness==1.);
                    ++Wet[Who];
                }else{
                    TEST(Wet[Who]>0&&Mark.Salt>0.&&Mark.Salt<Previous[Who]&&Mark.Life>Before);
                    Previous[Who]=Mark.Salt;
                    ++Dry[Who];
                    ++Carry[Who];
                }
                for(bool Sparse:{false,true}){
                    for(int K=0;K<B::Banks::Density(B::Strand,Sparse);++K){
                        const auto Root=B::Banks::Place(District,Seat,1,K,Sparse);
                        const double Near=(Base-V{Root.X,Root.Y,0.}).Len()-std::hypot(Mark.Length,Mark.Width);
                        Closest=std::min(Closest,Near);
                        TEST(Near>B::Banks::MaxRadius);
                    }
                }
                Stream.Push(Mark);
                ++Total[Who];
            };
            History.Advance({{BootX,PathY(false,Seat,I),1.8},Heading(90.),Time,0.,true,false},Plant);
            History.Paws(Heels,Time,Plant);
            TEST(Added<=2&&Stream.Count<Capacity);
        }
        TEST(Wet[0]&&Wet[1]&&Dry[0]>=2&&Dry[1]>=2&&Soil[0].Owner==0&&Soil[1].Owner==Id);
        TEST(!Stream.Active(When(LastStep+8)+7.));
        std::printf("ShoreTracks plan id=%d wet=%d/%d carry=%d/%d\n",Id,Wet[0],Wet[1],Dry[0],Dry[1]);
        for(bool Reduced:{false,true})for(double Height:{54.,68.,84.}){
            FView View;
            View.Eye=CameraSite+Up*Height;
            const auto Direction=(TargetSite-View.Eye).Unit();
            View.Right=Up.Cross(Direction).Unit();
            View.Quiet=Reduced;
            View.Flash=Reduced?0.:1.;
            for(int J=1;J<=8;++J){
                View.Time=float(When(LastStep+J));
                int Seen[2]{};
                const int Cards=InFrame(Id,Stream,View,Direction,Direction.Cross(View.Right),Seen);
                TEST(Cards>=4&&Cards<=Batch);
                TEST(Seen[0]>=1&&Seen[0]<=Dry[0]&&Seen[1]>=1&&Seen[1]<=Dry[1]);
                if(Guides.is_open()&&!Reduced&&Height==68.&&J==5){
                    // Registered camera and plane are shared with the close-up.
                    // Record normalized positions without touching the images.
                    const auto Project=[&](V P){
                        const auto Offset=P-View.Eye;
                        const double Factor=.5/(Offset.Dot(Direction)*std::tan(37.*Radians));
                        Guides<<' '<<Offset.Dot(View.Right)*Factor
                              <<' '<<-Offset.Dot(Direction.Cross(View.Right))*Factor;
                    };
                    int Wrote[2]{};
                    Stream.Paint(View,[&](const FCard& Card){
                        if(Card.Alpha<.04)return;
                        for(int K=0;K<Stream.Count;++K){
                            const auto& Mark=Stream.Stamps[K];
                            if(Mark.Shape!=Card.Kind||!Mark.Salt||
                               (Card.Mid-Mark.Base).Squared()>16.||
                               std::abs(Card.U.Len()-Mark.Width)>.01)continue;
                            Guides<<Id<<' '<<Mark.Pet<<' '<<Card.Alpha;
                            Project(Card.Mid);
                            Project(Card.Mid+Card.U);
                            Project(Card.Mid+Card.W);
                            Guides<<'\n';
                            ++Wrote[Mark.Pet?1:0];
                            break;
                        }
                    });
                    TEST(Wrote[0]>=Seen[0]&&Wrote[0]<=Dry[0]&&Wrote[1]>=Seen[1]&&Wrote[1]<=Dry[1]);
                }
                MaxCards=std::max(MaxCards,Cards);
                ++Shots;
            }
        }
    }
    std::printf("ShoreTracks plane PASS views=%d boots=%d paws=%d dry=%d/%d peak=%d nearestRoot=%.2f\n",
        Shots,Total[0],Total[1],Carry[0],Carry[1],MaxCards,Closest);
}
void Run()
{
    Guards();
    Boundaries();
    Alternation();
    LandingPair();
    SplitLandings();
    Crossing();
    FStats S;
    for(Id=1;Id<=20;++Id){
        for(int Rate:{12,15,20,24,30,45,60,72,90,120,144,240}){
            Hz=Rate;
            for(Style=0;Style<5;++Style)for(bool Reduced:{false,true})Travel(S,Reduced);
        }
        TEST((S.BySpecies[Id]>0)==bool(Limbs[Id]));
        for(int K=0;K<6;++K)TEST((S.ByFoot[Id][K]>0)==(K<Limbs[Id]));
        if(Id==15||Id==17){
            std::printf("Tracks species=%d feet=",Id);
            for(int K=0;K<6;++K){
                const double Share=6.*S.ByFoot[Id][K]/S.BySpecies[Id];
                TEST(Share>.85&&Share<1.15);
                std::printf("%s%d",K?"/":"",S.ByFoot[Id][K]);
            }
            std::puts("");
        }
    }
    std::printf("Tracks routes=%d frames=%d planted=%d prints=%d pivot=%d wet=%d carried=%d skippedGaps=%d cards=%d peak=%d planeError=%.5f heightError=%.5f\n",
        S.Routes,S.Frames,S.Plants,S.Prints,S.Turns,S.Soaked,S.Salt,S.Gaps,S.Cards,S.Peak,MaximumHeightError,Worst);
    std::printf("Breakshore tracks PASS species=20 walkers=11 flyers=9 rates=12 checks=%d\n",Checks);
}
}
int main(int argc,char** argv)
{
    if(argc<2||argc>3)return 2;
    if(argc==3){
        Tracks::Guides.open(argv[2]);
        if(!Tracks::Guides.is_open())return 2;
    }
    Tracks::Meshes(argv[1]);
    Tracks::Run();
    if(Tracks::Guides.is_open()){
        Tracks::Guides.close();
        if(!Tracks::Guides)return 2;
    }
}
