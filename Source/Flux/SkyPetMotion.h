#pragma once
#include <cmath>

// The same local joints drive the habitat, gameplay and the Blender master.
// A flying escort owns the root orientation and altitude. All distances are
// centimetres. Pitch lifts +X and positive roll lowers the right wing.
namespace SkyPetMotion
{
    constexpr float Radians=.017453292519943295f,Period=6.283185307179586f;
    constexpr int Nori=3,Cirrus=4,Fin=8,Lux=10,Capacity=18;
    constexpr float Cap(float V,float A,float B){return V>A?(V<B?V:B):A;}
    constexpr float Limit(float V){return Cap(V,0,1);}
    constexpr float Blend(float X,float Y,float T){return X+(Y-X)*T;}
    constexpr float Ease(float V){const float X=Limit(V);return X*X*(3.f-2.f*X);}
    constexpr float Wave(float V){const float X=Limit(V);return 4.f*X*(1.f-X);}
    constexpr int Count(int Id){return Id==Nori||Id==Lux?18:Id==Cirrus||Id==Fin?17:0;}
    constexpr int Finish(int Bond){return Bond>=12?2:Bond>=6?1:0;}

    struct V
    {
        float X=0,Y=0,Z=0;
        V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
        V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
        V operator*(float A)const{return {X*A,Y*A,Z*A};}
    };
    struct FBone
    {
        const char* Name;
        int Parent;
        V Base;
        int Lamp=-1;
    };
    // Lamp 0 is the eye. A second tint belongs to the gill tips, throat
    // valve or marking lens. The body, feet and tail share the same plating.
    inline constexpr FBone Swimmer[]={
        {"shell",-1,{},1},
        {"head",0,{11.2f,0,2.2f}},
        {"jaw",1,{6.2f,0,-2.75f},1},
        {"eye_l",1,{9.89f,-7.36f,1.55f},0},{"eye_r",1,{9.89f,7.36f,1.55f},0},
        {"plume_l",1,{-2.7f,-10.4f,4.35f},1},{"plume_r",1,{-2.7f,10.4f,4.35f},1},
        {"frill_l",1,{-3.35f,-11.6f,1.1f},1},{"frill_r",1,{-3.35f,11.6f,1.1f},1},
        {"silk_l",1,{-3.7f,-10.9f,-2.5f},1},{"silk_r",1,{-3.7f,10.9f,-2.5f},1},
        {"palm_l",0,{3.6f,-6.8f,-1.76f}},{"palm_r",0,{3.6f,6.8f,-1.76f}},
        {"foot_l",0,{-9.f,-5.7f,-2.1f}},{"foot_r",0,{-9.f,5.7f,-2.1f}},
        {"caudal",0,{-13.4f,0,0}},{"fin",15,{-11.8f,0,.13f}},{"veil",16,{-10.8f,0,.21f}}
    };
    inline constexpr FBone Hunter[]={
        {"shell",-1,{},1},
        {"head",0,{11.4f,0,6.4f}},
        {"jaw",1,{6.65f,0,-2.26f},1},
        {"eye_l",1,{5.68f,-6.25f,1.19f},0},{"eye_r",1,{5.68f,6.25f,1.19f},0},
        {"crown",1,{-2.1f,0,6.82f}},
        {"arm_l",0,{3.2f,-7.1f,2.62f}},{"arm_r",0,{3.2f,7.1f,2.62f}},
        {"wrist_l",6,{-.8f,-17.f,.58f}},{"wrist_r",7,{-.8f,17.f,.58f}},
        {"flight_l",8,{2.1f,-13.f,.32f},1},{"flight_r",9,{2.1f,13.f,.32f},1},
        {"talon_l",0,{-4.4f,-4.1f,-5.3f}},{"talon_r",0,{-4.4f,4.1f,-5.3f}},
        {"tail",0,{-13.2f,0,0}},
        {"fan_l",14,{-2.f,-2.8f,.2f}},{"fan_r",14,{-2.f,2.8f,.2f}}
    };
    static_assert(sizeof(Swimmer)/sizeof(*Swimmer)==Count(Nori));
    static_assert(sizeof(Hunter)/sizeof(*Hunter)==Count(Cirrus));
    #include "PartnerWings.inl"
    constexpr const FBone& Bone(int Id,int I){return Id==Fin?FinBones[I]:Id==Lux?LuxBones[I]:Id==Nori?Swimmer[I]:Hunter[I];}
    constexpr V Port(int Id){return Id==Fin?V{11.5f,0,-1.24f}:Id==Lux?V{10.3f,0,-1.79f}:
        Id==Nori?V{13.26f,0,-2.66f}:V{14.5f,0,-2.34f};}

    struct FJoint
    {
        V At;
        float Pitch=0,Yaw=0,Roll=0,SX=1,SY=1,SZ=1;
        V Apply(V P)const
        {
            const float S=Pitch*Radians,H=Yaw*Radians,B=Roll*Radians;
            const float Y=P.Y*SY*std::cos(B)+P.Z*SZ*std::sin(B);
            const float Z=P.Z*SZ*std::cos(B)-P.Y*SY*std::sin(B);
            const float X=P.X*SX*std::cos(S)-Z*std::sin(S);
            return At+V{X*std::cos(H)-Y*std::sin(H),Y*std::cos(H)+X*std::sin(H),P.X*SX*std::sin(S)+Z*std::cos(S)};
        }
    };
    struct FFrame
    {
        FJoint J[Capacity];
        float Eyes=0,Signal=0;
        V Place(int Id,int I,V P={})const
        {
            for(;I>=0;I=Bone(Id,I).Parent)P=J[I].Apply(P);
            return P;
        }
    };

    #include "PartnerFlight.inl"

    template<class Pose>
    inline FFrame Solve(int Id,const Pose& P,float RootPitch,float RootRoll)
    {
        FFrame Out{};
        for(int I=0;I<Count(Id);++I)Out.J[I].At=Bone(Id,I).Base;
        if(!Count(Id))return Out;
        if(Id==Fin||Id==Lux){Glide(Out,Id,P,RootPitch,RootRoll);return Out;}
        const float M=P.Reduced?0.f:1.f;
        const float T=Cap(P.Time,0.f,1.e7f);
        const float Pace=Limit(P.Move);
        const float Wind=Limit(P.Wind),Hit=Limit(P.Strike);
        const float Speak=Limit(P.Call),Joy=Limit(P.Joy);
        const float Cry=Wave(Speak),Happy=Wave(Joy);
        const float Effort=Limit(Wind+Hit);
        const float Rest=Ease(P.Settle)*(1.f-Effort)*(1.f-.88f*Happy)*(1.f-.65f*Cry);
        const float Look=Cap(P.Yaw,-36,36),Lift=Cap(P.Pitch,-26,26);
        const float BlinkPhase=std::fmod(T+(Id==Nori?.33f:1.84f),3.67f);
        const float Blink=1.f-Ease(std::abs(BlinkPhase-.13f)/.104f);
        const float Calm=std::sin(2.21f*T);
        const float Shine=Limit(P.Flash);
        const float Accent=Shine*(.55f*Wind+.41f*Hit+.24f*Happy);
        Out.Eyes=(Id==Nori?.48f:.57f)+Shine*.19f+.29f*Accent;
        Out.Signal=(Id==Nori?.42f:.39f)+Shine*.22f+Accent;
        auto& Body=Out.J[0];auto& Head=Out.J[1];auto& Jaw=Out.J[2];
        const float Focus=Id==Nori?.69f:.88f;
        Head.Yaw=Look*Focus+M*(1.f-Effort)*(2.4f*std::sin(1.03f*T)+7.8f*Cry);
        Head.Pitch=Lift*Focus+M*(4.2f*Happy+2.8f*Cry+Calm*1.6f)-Wind*3.2f;
        Head.Roll=M*(1.f-Effort)*(2.9f*std::sin(1.65f*T)+8.f*Cry-7.3f*Happy);
        Jaw.Pitch=-(Id==Nori?9.f:18.f)*Limit(.18f*Wind+.89f*Hit+M*(.7f*Cry+.91f*Happy));
        for(int I=3;I<=4;++I)
        {
            auto& Eye=Out.J[I];
            Eye.SZ=1.f-M*(1.f-Effort)*Limit(.92f*Blink+.41f*Happy);
            if(Eye.SZ<.13f)Eye.SZ=.13f;
            Eye.At.Z+=M*(.24f*Happy-.16f*Wind);
            Eye.Yaw=(I==3?-1.f:1.f)*(Id==Nori?10.5f:15.5f);
            Eye.SX=Id==Nori?1.f:.84f;
            Eye.At.Y+=.008f*Look;
        }
        if(Id==Nori)
        {
            // Axolotl swimming propagates from the abdomen toward the
            // caudal veil. The paired gill stalks ripple from top to bottom.
            const float Beat=T*4.36f+.18f*std::sin(T*2.27f);
            const float Swim=.49f+.51f*Pace-.21f*Rest;
            Body.Pitch=M*(1.6f*Calm+Wind*5.8f-Hit*6.4f);
            Body.Roll=M*(Swim*3.4f*std::sin(Beat)+5.8f*Happy*std::cos(12.f*T));
            Body.Yaw=M*Swim*2.4f*std::sin(Beat+.62f);
            Head.At.X+=M*(.91f*Hit-.54f*Wind);
            Head.At.Z+=M*(.55f*Happy+.15f*Calm);
            Jaw.At.X+=-.65f+1.53f*Limit(Hit+M*(.77f*Cry+.82f*Happy));
            for(int Side=0;Side<2;++Side)
            {
                const float S=Side?1.f:-1.f;
                const float Phase=Beat+S*1.57f;
                for(int G=0;G<3;++G)
                {
                    auto& R=Out.J[5+Side+2*G];
                    const float Ripple=std::sin(Beat-float(G)*.72f+.31f*S);
                    R.Yaw=S*(M*(4.3f*Ripple+8.f*Pace+12.f*Rest-6.f*Happy)+4.8f*Wind-6.f*Hit);
                    R.Roll=S*(M*(4.1f*Ripple-8.4f*Cry+3.7f*Rest)+float(G-1)*(5.f*Wind+8.f*Hit+M*6.5f*Happy));
                    R.Pitch=M*(-3.3f*Ripple-4.2f*Rest+2.6f*Cry);
                }
                auto& Palm=Out.J[11+Side];
                Palm.Pitch=M*(19.f*Swim*std::cos(Phase)-13.f*Pace+23.f*Cry+19.f*Happy)+14.f*Wind-13.f*Hit;
                Palm.Roll=S*(M*(11.f*Swim*std::sin(Phase)+9.f*Rest-24.f*Cry)-11.f*Wind);
                Palm.Yaw=S*M*(18.f*Swim*std::sin(Phase)-18.f*Happy);
                auto& Foot=Out.J[13+Side];
                Foot.Pitch=M*(16.f*Swim*std::sin(Phase-1.f)-18.f*Pace-11.f*Happy);
                Foot.Roll=S*M*(5.2f*std::cos(Beat)+6.7f*Rest);
            }
            for(int I=0;I<3;++I)
            {
                auto& Tail=Out.J[15+I];
                const float U=float(I);
                Tail.Yaw=M*((9.f+U*5.3f)*Swim*std::sin(Beat-.95f*U)+Rest*14.f+8.f*Happy);
                Tail.Pitch=M*((3.7f+U)*std::sin(T*2.86f-.73f*U)-8.f*Rest-8.f*Happy+5.7f*Wind);
                Tail.Roll=M*(6.f+1.f*U)*std::sin(Beat-.66f*U+1.23f);
            }
        }
        else
        {
            // A downstroke starts at the shoulder. The secondaries and
            // broad fingered primaries follow with progressively more lag.
            const float Beat=Period*2.12f*T+.32f*std::sin(T*1.83f);
            const float Brake=Limit((std::abs(RootRoll)-8.f)/15.f);
            const float Incline=Limit(std::abs(RootPitch)/20.f);
            const float Clearance=1.f-.48f*Brake-.12f*Incline;
            const float Fold=P.Reduced?.14f:Rest;
            const float Span=Blend(1.f,.052f,Fold);
            const float Pump=Span*(1.f-.61f*Wind)*(1.f-.38f*Pace);
            Body.Pitch=M*(1.7f*std::sin(Beat-.69f)*Pump+2.3f*Happy+3.4f*Wind-4.f*Hit+11.5f*Fold);
            Head.Pitch-=Body.Pitch*.66f;
            Head.At.X+=M*(.82f*Hit-.54f*Wind);
            Head.At.Z+=M*(.31f*Calm-.82f*Wind);
            auto& Crown=Out.J[5];
            Crown.Pitch=M*(-7.f*Calm-24.f*Happy-14.f*Cry)+7.f*Wind-6.f*Hit;
            for(int Side=0;Side<2;++Side)
            {
                const float S=Side?1.f:-1.f;
                const float Cycle=Beat+.056f*S;
                auto& Upper=Out.J[6+Side];
                auto& Wrist=Out.J[8+Side];
                auto& Quills=Out.J[10+Side];
                const float Flap=std::sin(Cycle);
                const float High=Ease((Flap+.3f)*.82f);
                const float Stroke=M*(17.2f*Pump*Flap+7.f*Happy+6.1f*Cry)+8.4f*Wind-12.2f*Hit;
                // Fold around the leading edge before sweeping the distal
                // fan back. The elbow keeps the inner primaries clear of
                // the opposite wing as the flight surfaces stack.
                Upper.Roll=-S*(Clearance*Stroke+9.31f*Fold+2.3f);
                Upper.Yaw=S*(4.f+Fold*45.21f+M*High*Pump*5.f+5.2f*Hit);
                Upper.Pitch=3.7f+M*Pump*5.f*std::sin(Cycle+.6f)-2.f*Wind+45.4f*Fold;
                Wrist.Roll=-S*(Clearance*(M*10.f*Pump*std::sin(Cycle-.69f)+4.f*Wind-7.f*Hit)+10.33f*Fold);
                Wrist.Yaw=S*(Fold*26.06f+M*Pump*8.f*High);
                Wrist.Pitch=M*Pump*4.4f*std::sin(Cycle+.83f)+2.44f*Fold;
                Quills.Roll=-S*(Clearance*(M*11.5f*Pump*std::sin(Cycle-1.28f)-5.5f*Hit)+2.55f*Fold);
                Quills.Yaw=S*(Fold*5.89f+M*Pump*6.2f*High-3.3f*Wind);
                Quills.Pitch=M*Pump*4.2f*std::cos(Cycle-.75f)-.68f*Fold;
                auto& Talon=Out.J[12+Side];
                Talon.Pitch=-31.f+M*(24.f*Fold+14.f*Happy+3.f*std::cos(Cycle)*Pump)+14.6f*Wind+36.f*Hit;
                Talon.Roll=S*(-5.f-8.f*Hit-7.f*Wind);
                auto& Fan=Out.J[15+Side];
                Fan.Yaw=-S*(3.f+M*(-6.f*Fold+7.f*Happy+3.f*Calm)+13.f*Wind+4.f*Hit);
                Fan.Roll=S*(3.f+M*4.f*std::cos(Cycle-.55f));
            }
            auto& Tail=Out.J[14];
            Tail.Pitch=M*(2.7f*Pump*std::sin(Beat-1.15f)+3.2f*Fold-2.8f*Cry)+5.2f*Wind-4.7f*Hit;
            Tail.Roll=-RootRoll*.31f*M;
            Tail.Yaw=-Look*.14f*M;
        }
        return Out;
    }
}
