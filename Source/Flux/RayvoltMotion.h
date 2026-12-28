#pragma once
#include "Pursuit.h"
#include <cmath>

// All units are centimetres in the hostile's yaw frame. Lift and uniform
// scale are applied by the renderer. Pose data is shared with the studio.
namespace RayvoltMotion
{
    constexpr float Pi=3.14159265359f,Rad=Pi/180.f;
    constexpr float Clamp(float X,float Lo,float Hi){return X>Lo?(X<Hi?X:Hi):Lo;}
    constexpr float Limit(float X){return Clamp(X,0.f,1.f);}
    constexpr float Ease(float X){const float Q=Limit(X);return Q*Q*(3-2*Q);}
    constexpr float Mix(float X,float Y,float T){return X+(Y-X)*T;}

    struct V
    {
        float X=0,Y=0,Z=0;
        V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
        V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
        V operator*(float A)const{return {X*A,Y*A,Z*A};}
        float Dot(V B)const{return X*B.X+Y*B.Y+Z*B.Z;}
        V Cross(V B)const{return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
        V Normal()const{const float D=Dot(*this);return D>1.e-6f?*this*(1.f/std::sqrt(D)):V{};}
    };
    inline V Lerp(V A,V B,float X){return A+(B-A)*X;}

    enum EJoint:int
    {
        Keel,Mask,Eye,Brow,Cheek,
        HornL,HornR,ArmL,ArmR,SailL,SailR,FoilL,FoilR,
        CoilL,CoilR,HubL,HubR,ShutterAL,ShutterAR,ShutterBL,ShutterBR,ShutterCL,ShutterCR,
        Crown,ClasperL,ClasperR,Root,Spine,Fluke,Whip,Barb,Count
    };
    enum ELamp:int {Dark=-1,Vein,Wake,Iris,CellL,CellR,GuideL,GuideR,Prow,LampCount};
    struct FPart
    {
        const char* Name;
        int Parent;
        V Base;
        int Lamp=Dark,Aux=Dark;
    };
    inline constexpr FPart Parts[]={
        {"keel",-1,{0,0,150},Vein},
        {"mask",Keel,{52,0,4}},
        {"eye",Mask,{42,0,2},Iris,Vein},
        {"brow",Mask,{39,0,2}},
        {"cheek",Mask,{39,0,2}},
        {"horn_l",Mask,{-12,-38,-3},Prow},
        {"horn_r",Mask,{-12,38,-3},Prow},
        {"arm_l",Keel,{0,-43,0},Vein},
        {"arm_r",Keel,{0,43,0},Vein},
        {"sail_l",ArmL,{-3,-72,1},Vein},
        {"sail_r",ArmR,{-3,72,1},Vein},
        {"foil_l",SailL,{-10,-45,-2},Wake},
        {"foil_r",SailR,{-10,45,-2},Wake},
        {"coil",ArmL,{54,-75,6},CellL},
        {"coil",ArmR,{54,75,6},CellR},
        {"hub",CoilL,{12,0,0},CellL},
        {"hub",CoilR,{12,0,0},CellR},
        {"shutter",CoilL,{},GuideL},{"shutter",CoilR,{},GuideR},
        {"shutter",CoilL,{},GuideL},{"shutter",CoilR,{},GuideR},
        {"shutter",CoilL,{},GuideL},{"shutter",CoilR,{},GuideR},
        {"crown",Keel,{-16,0,34},Wake},
        {"clasper_l",Keel,{-56,-24,-6}},
        {"clasper_r",Keel,{-56,24,-6}},
        {"root",Keel,{-68,0,3}},
        {"spine",Root,{-30,0,1}},
        {"fluke",Spine,{-32,0,0}},
        {"whip",Fluke,{-31,0,0}},
        {"barb",Whip,{-27,0,0},Wake}
    };
    static_assert(sizeof(Parts)/sizeof(*Parts)==Count);
    struct FJoint
    {
        V At;
        float Pitch=0,Yaw=0,Roll=0;
        V Apply(V P)const
        {
            const float S=Pitch*Rad,H=Yaw*Rad,B=Roll*Rad;
            const float Y=P.Y*std::cos(B)+P.Z*std::sin(B);
            const float Z=P.Z*std::cos(B)-P.Y*std::sin(B);
            const float X=P.X*std::cos(S)-Z*std::sin(S);
            return At+V{X*std::cos(H)-Y*std::sin(H),Y*std::cos(H)+X*std::sin(H),P.X*std::sin(S)+Z*std::cos(S)};
        }
    };
    struct FSphere
    {
        int Part;
        V Center;
        float Radius;
    };
    // Gameplay samples the same optical and capacitor centres as the mesh.
    // Each projectile leaves from the cap of that lens rather than its hub.
    inline constexpr FSphere Targets[]={
        {Eye,{},32},{CoilL,{},34},{CoilR,{},34},
        {Keel,{-5,0,0},69},{ArmL,{-14,-57,0},45},{ArmR,{-14,57,0},45}
    };
    constexpr V Port(int Side){return Side==0?V{32,0,0}:V{36,0,0};}
    struct FPose
    {
        FJoint J[Count];
        V Glow[LampCount];
        float Arcs=0;
        V Place(int Index,V P={})const
        {
            for(;Index>=0;Index=Parts[Index].Parent)P=J[Index].Apply(P);
            return P;
        }
        V Body(int Slot)const{return Place(Targets[Slot].Part,Targets[Slot].Center);}
        V Tip(int Side)const{return Place(Targets[Side].Part,Port(Side));}
    };
    struct FInput
    {
        FPursuitState State;
        float Dt=0,Turn=0,Speed=0,Flash=1;
        bool Reduced=false;
    };

    // Exact response of a critically damped spring to a constant control
    // target over one step. This also handles a dropped frame without recoil
    // growing out of bounds. The actor never takes movement from this state.
    struct FSpring
    {
        float Value=0,Velocity=0;
        void Step(float Goal,float W,float Dt)
        {
            const float Error=Value-Goal;
            const float C=Velocity+W*Error;
            const float Drag=std::exp(-W*Dt);
            Value=Goal+(Error+C*Dt)*Drag;
            Velocity=(Velocity-W*C*Dt)*Drag;
        }
    };
    struct FDrive
    {
        float Age=0,Phase=0,Heading=0;
        FSpring Roll,Pace,Fold,Spread,Raise,Drop,Dash,Sting,Gate[2];
        bool Started=false;
        void Step(const FInput& I)
        {
            const auto& Q=I.State;
            const float Dt=Clamp(I.Dt,0,.125f);
            const float Speed=Clamp(I.Speed,0,4000);
            const float Rate=Started&&Dt>.00001f?std::remainder(I.Turn-Heading,360.f)/Dt:0.f;
            Heading=I.Turn;
            Roll.Step(Clamp(Rate/178.f,-1,1),9.f,Dt);
            Pace.Step(Limit(Speed/230.f),6.4f,Dt);
            Age+=Dt;
            Phase+=Dt*(3.26f+1.92f*Pace.Value+.52f*float(Q.Enraged));
            if(Phase>2*Pi)Phase-=2*Pi;
            const float Load=Ease(Q.Tell);
            // The lamp responds immediately. An independent slider on each
            // coil follows its target, even if a shot cuts the tell short.
            for(int K=0;K<2;++K)
            {
                const float Goal=Q.Side==K+1&&Q.Tell>0&&Q.Broken<=0?.68f+.32f*Load:0.f;
                if(!Started)Gate[K].Value=Goal;
                Gate[K].Step(Goal,32.f,Dt);
            }
            Started=true;
            const float Dive=Limit(Q.Rush)>0?std::sin(Pi*Limit(Q.Rush)):0.f;
            Fold.Step(Q.Pattern==2?Limit(Load+Q.Strike*.9f+Dive*1.6f):0,16.f,Dt);
            Spread.Step(Q.Pattern==1?Load:0,15.f,Dt);
            Raise.Step(Q.Pattern==3?Load:0,14.f,Dt);
            Drop.Step(Ease(Q.Broken*4.8f),16.f,Dt);
            Dash.Step(Limit(Dive*1.13f),24.f,Dt);
            Sting.Step(Limit(Q.Strike),24.f,Dt);
        }
    };
}

namespace RayvoltMotion
{
    inline bool LiveCoil(const FPursuitState& S,int Slot)
    {
        return Slot>=1&&Slot<=2&&S.Side==Slot&&S.Tell>0&&S.Broken<=0;
    }

    inline FPose Solve(const FDrive& D,const FInput& I)
    {
        const auto& S=I.State;
        FPose P{};
        for(int J=0;J<Count;++J)P.J[J].At=Parts[J].Base;
        const float Light=Limit(I.Flash);
        const float Motion=I.Reduced?0.f:1.f;
        const float Load=Ease(S.Tell),Release=Limit(S.Strike);
        const float Drop=Limit(D.Drop.Value),Fold=Limit(D.Fold.Value),Storm=Limit(D.Raise.Value);
        const float Dive=Limit(D.Dash.Value),Fan=Limit(D.Spread.Value);
        const float Impact=Limit(D.Sting.Value);
        const float Arrive=Ease(S.Arrival);
        const float Bank=D.Roll.Value*Motion;
        const float Lock=Ease(S.Tell*3.6f);
        const float Free=(1.f-Lock)*(1.f-Drop)*(1.f-Fold);
        const float Float=Free*Motion;
        const float T=D.Age,Beat=D.Phase;
        const float Breath=std::sin(Beat);
        const float Hit=Motion*Limit(S.Hit);
        const float Power=Light*(.53f*Load+.58f*Release+.25f*float(S.Enraged)+.31f*Limit(S.Hit));
        const float Jaw=Ease(S.Broken*5.f);
        const float Rest=I.Reduced?.45f:1.f;

        const float Ram=Ease(Fold*.91f+Dive);
        P.Glow[Vein]=Lerp({.032f,.69f,.94f},{.25f,.43f,1.04f},float(S.Enraged))*((.69f+Power)*(1.f-.57f*Ram));
        P.Glow[Wake]=V{.16f,.77f,1.21f}*((.42f+.25f*Light+Power)*(1.f-.68f*Ram));
        P.Glow[Iris]=Lerp({.67f,.146f,1.13f},{.77f,1.01f,1.07f},Jaw)*(.92f+Power+.65f*Light*(Jaw+Ram));
        P.Glow[Prow]=Lerp({.14f,.58f,.86f},{.61f,1.04f,1.16f},Ram)*(.71f+Power+1.13f*Ram*Light);
        // Independent of motion and flash settings, the only gold-white
        // aperture is the mechanical target that can currently interrupt.
        for(int N=0;N<2;++N)
        {
            const bool Active=LiveCoil(S,N+1);
            P.Glow[CellL+N]=Active?V{1.25f,.54f,.064f}*(1.f+Light*(.41f+.73f*Load)):
                                     V{.028f,.225f,.34f}*(1.f-.55f*Jaw);
            P.Glow[GuideL+N]=Active?V{1.16f,.979f,.74f}*(1.f+Light*(.44f+.23f*Load)):
                                      V{.041f,.119f,.158f};
        }
        if(!I.Reduced&&Light>.25f&&S.Broken<=0)
            P.Arcs=Light*Ease(Limit((S.Tell-.14f)*2.6f+1.18f*Release+Dive));

        auto& Body=P.J[Keel];
        Body.At.Z+=Float*(2.1f*Breath+1.5f*std::sin(Beat*.54f))+
            Rest*(16.f*Arrive-16.f*Drop-26.f*Dive+7.f*Storm-3.6f*Impact);
        Body.Roll=Float*(5.4f*Bank+1.8f*std::sin(Beat-.86f))+
            Rest*((S.Side==1?-1.f:1.f)*7.5f*Drop+3.f*Hit);
        Body.Pitch=Float*(2.f*std::cos(Beat+.53f))+Rest*(
            5.f*Fold-10.f*Dive-4.1f*Drop-4.f*Impact+2.f*Storm+1.2f*Hit);
        auto& Face=P.J[Mask];
        Face.Pitch=-Body.Pitch*.67f+Rest*(-4.f*Drop+2.7f*Impact);
        Face.Yaw=Float*(2.f*std::sin(T*1.74f)-4.f*Bank);
        Face.Roll=-Body.Roll*.36f;
        Face.At.X+=Rest*(3.7f*Impact-2.f*Load-2.6f*Hit);
        auto& Lens=P.J[Eye];
        Lens.Yaw=Float*3.4f*std::sin(Beat*.73f);
        Lens.Pitch=Float*2.41f*std::cos(Beat*.94f);
        Lens.Roll=Motion*(7.4f*std::sin(T*1.91f)+14.f*Storm-8.f*Fold+17.f*Hit);
        const float Blink=Float*(1.f-Ease(std::abs(std::fmod(T+1.2f,4.78f)-.14f)/.123f));
        P.J[Brow].Pitch=7.f-12.f*Blink-9.f*Load+15.f*Jaw+6.f*Impact;
        P.J[Cheek].Pitch=-6.f+7.f*Blink+6.f*Load-12.f*Jaw;

        for(int Side=0;Side<2;++Side)
        {
            const float Sign=Side?1.f:-1.f;
            const float Wave=Beat+Sign*.084f;
            auto& Horn=P.J[HornL+Side];
            const float Guard=Ease(S.Tell*5.f);
            Horn.Pitch=32.f+Float*4.7f*std::sin(Wave-1.15f)+4.f*Guard-Rest*(38.f*Drop+36.f*Dive+20.f*Impact+28.f*Arrive);
            Horn.Yaw=Sign*(3.f+Float*3.f*std::cos(Wave)-7.f*Guard+4.8f*Dive+2.f*Impact);
            Horn.Roll=-Sign*(11.f*Storm+5.7f*Fan+Float*6.f*std::sin(Wave+.74f));
            // The shoulder carries the weak point. Let its upstroke settle
            // for a shot while the more flexible outer web keeps moving.
            auto& Arm=P.J[ArmL+Side];
            Arm.Roll=-Sign*(Float*8.6f*std::sin(Wave)+2.71f*Load-11.f*Drop+6.1f*Arrive-4.5f*Impact);
            Arm.Yaw=Sign*(Float*1.7f*std::cos(Wave-.31f)+8.f*Dive);
            Arm.Pitch=Float*3.4f*std::sin(Wave+.74f)+4.f*Dive-4.f*Storm;
            auto& Sail=P.J[SailL+Side];
            const float Wash=Motion*(1.f-.77f*Drop)*(1.f-.72f*Fold)*(1.f-.43f*Storm);
            Sail.Roll=-Sign*(Wash*17.f*std::sin(Wave-.66f)+10.f+Rest*(35.f*Arrive+22.f*Storm-
                              31.f*Fan-29.f*Fold-11.f*Drop-10.f*Impact));
            Sail.Yaw=Sign*(1.f+32.f*Fold-3.f*Fan+8.f*Arrive+4.f*Drop);
            Sail.Pitch=Wash*5.3f*std::sin(Wave-.87f)-5.4f*Storm+7.3f*Fold;
            auto& Foil=P.J[FoilL+Side];
            Foil.Roll=-Sign*(Wash*19.f*std::sin(Wave-1.43f)+10.f+Rest*(29.f*Arrive+26.f*Storm-
                              16.f*Fan-24.f*Fold-10.f*Drop-15.f*Impact));
            Foil.Pitch=Wash*8.f*std::sin(Wave-.92f)-5.8f*Storm;
            Foil.Yaw=Sign*(3.f+24.f*Fold+6.f*Drop+5.f*Arrive-4.f*Fan);
            auto& Coil=P.J[CoilL+Side];
            const float Open=Limit(D.Gate[Side].Value);
            Coil.Pitch=-Body.Pitch-Arm.Pitch;
            Coil.Roll=-Body.Roll-Arm.Roll;
            Coil.Yaw=-Sign*5.f-Arm.Yaw;
            P.J[HubL+Side].Roll=Sign*Motion*(22.f*std::sin(.79f*T)+48.f*Load-19.f*Hit+27.f*Impact);
            for(int K=0;K<3;++K)
            {
                auto& Key=P.J[ShutterAL+2*K+Side];
                Key.Roll=120.f*K+Sign*Motion*(17.f*Open+4.f*Impact);
                const float Angle=Rad*Key.Roll,Radius=21.f+14.f*Open;
                Key.At={23.f+Open*2.f,Radius*std::sin(Angle),Radius*std::cos(Angle)};
            }
            auto& Clasp=P.J[ClasperL+Side];
            Clasp.Pitch=Wash*11.f*std::sin(Wave-1.52f)-7.f*Storm+10.f*Drop;
            Clasp.Yaw=-Sign*(2.f+9.f*Fan-8.f*Fold+4.f*Wash*std::cos(Wave-1.24f));
            Clasp.Roll=-Sign*(Wash*7.f*std::sin(Wave-.53f)+9.f*Storm);
        }
        auto& Crest=P.J[Crown];
        Crest.Pitch=12.f+38.f*Fold+19.f*Drop-27.f*Storm-11.f*Fan+Float*3.f*Breath;
        Crest.Roll=Float*5.f*Bank;
        constexpr float Curl[]={-11,-13,-8,7,12};
        constexpr float Raised[]={-17,-13,-5,4,5};
        for(int N=0;N<5;++N)
        {
            const float U=float(N);
            const float Delay=T*2.26f-.74f*U;
            const float Drift=Motion*(1.f-.76f*Dive);
            auto& Link=P.J[Root+N];
            Link.Yaw=Drift*((5.7f+U*2.3f)*std::sin(Delay)+Bank*(5.4f-U*.6f));
            Link.Pitch=Curl[N]*(1.f-.59f*Dive-.33f*Drop)+Storm*Raised[N]+Drift*(
                (3.f+U)*std::cos(Delay*.81f)+3.7f*Impact);
            Link.Roll=Drift*4.1f*std::sin(.81f*Delay+1.24f);
        }
        return P;
    }
}

namespace RayvoltMotion
{
    // Three anchored filament paths with one tapering fork apiece. No random
    // frame-to-frame flicker. They conduct behind the two target apertures.
    constexpr int Lines=3,Nodes=13,ForkNodes=5,Rails=3;
    constexpr int Vertices=Lines*(Nodes+ForkNodes)*Rails;
    constexpr int Faces=Lines*(Nodes+ForkNodes-2)*Rails*2;
    constexpr V Sender{ -28,0,43 };
    constexpr V Receiver{ -15,31,32 };
    constexpr V Electrode{ -27,0,4 };
    inline V Terminal(const FPose& P,int Path)
    {
        return Path==2?P.Place(Barb,Electrode):
            P.Place(ArmL+Path,{Receiver.X,Path?Receiver.Y:-Receiver.Y,Receiver.Z});
    }
    struct FWire
    {
        V Points[Vertices];
        inline void Form(const FPose& P,float Time)
        {
            const V Start=P.Place(Crown,Sender);
            int Out=0;
            for(int L=0;L<Lines;++L)
            {
                const float Side=L==0?-1.f:1.f;
                const V End=Terminal(P,L);
                const V Line=(End-Start).Normal();
                const V Right=Line.Cross({0,0,1}).Normal();
                const V Up=Right.Cross(Line);
                const float Omega=5.5f*Time+L*2.47f;
                V Center{};
                for(int K=0;K<2;++K)
                {
                    const int N=K?ForkNodes:Nodes;
                    for(int I=0;I<N;++I)
                    {
                        const float U=I/float(N-1);
                        const float Gate=std::sin(Pi*U);
                        const float Bend=I%2?1.f:-1.f;
                        const float Spark=Omega+2.21f*I;
                        V At;
                        if(!K)
                        {
                            const float Span=L==2?21.f:11.f;
                            At=Lerp(Start,End,U)+
                                Right*(Gate*(7.f*std::sin(Spark)+Bend*2.6f))+
                                Up*(Gate*(Span+5.15f*std::cos(Spark*.77f)+Bend*3.56f));
                            if(I==5+L)Center=At;
                        }
                        else At=Center+Line*(21.f*U)+Right*(Side*(13.f*U+Gate*Bend*3.5f))+Up*(9.1f*U+Gate*3.7f*std::cos(Spark));
                        At.Z=Clamp(At.Z,11.f,295.f);
                        const float Radius=K?.87f-.74f*U:1.01f+.61f*Gate;
                        Points[Out++]=At+Up*Radius;
                        Points[Out++]=At+(Right*.8660254f-Up*.5f)*Radius;
                        Points[Out++]=At-(Right*.8660254f+Up*.5f)*Radius;
                    }
                }
            }
        }
        template<class Writer>
        static void Topology(Writer Emit)
        {
            int Base=0;
            for(int L=0;L<Lines;++L)for(int K=0;K<2;++K)
            {
                const int N=K?ForkNodes:Nodes;
                for(int I=0;I<N-1;++I)for(int S=0;S<Rails;++S)
                {
                    const int A=Base+I*Rails+S,B=Base+I*Rails+(S+1)%Rails;
                    Emit(A,B,B+Rails);
                    Emit(A,B+Rails,A+Rails);
                }
                Base+=N*Rails;
            }
        }
    };
}
