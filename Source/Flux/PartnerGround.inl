// Included in GroundKinetics. Paws ride the actual distance phase and ground
// residuals supplied by EscortCourse. Every output is local to the actor root.
inline V PartnerTip(int Id)
{
    return Id==Rime?V{17.55f,0,-3.78f}:Id==Brim?V{16.4f,0,-2.34f}:V{19.45f,0,-2.78f};
}

// Pitch the entire curled assembly about a common axle, retaining knee lengths
// and the camera-facing handedness. The transformed right axis disambiguates
// roll when the shoulder passes through vertical.
inline void RollAssembly(Frame& F,int Id,V Hub,float Angle)
{
    const float C=Cos(Angle),S=Sin(Angle);
    auto Rotate=[&](V A)->V{return {A.X*C-A.Z*S,A.Y,A.X*S+A.Z*C};};
    for(int I=0;I<Count(Id);++I)
    {
        auto& Part=F.Parts[I];
        const auto U=Rotate(Part.Place(1)-Part.At).Unit();
        const auto W=Rotate(Part.Place(0,1)-Part.At).Unit();
        const float H=std::atan2(U.Y,U.X),P=std::atan2(U.Z,std::sqrt(U.X*U.X+U.Y*U.Y));
        const V Side={-Sin(H),Cos(H),0},Up={-Sin(P)*Cos(H),-Sin(P)*Sin(H),Cos(P)};
        Part.At=Hub+Rotate(Part.At-Hub);
        Part.Pitch=P/Rad;Part.Yaw=H/Rad;
        Part.Roll=std::atan2(-W.Dot(Up),W.Dot(Side))/Rad;
    }
}

template<typename Pose>
inline void SolvePartner(Frame& F,const Pose& P)
{
    const int Id=P.Id;
    const bool Cat=Id==Rime,Newt=Id==Brim,Burrow=Id==Mica;
    auto* J=F.Parts;
    const float M=P.Reduced?0.f:1.f;
    const float T=P.Time,Air=Sat(P.Air),Move=Sat(P.Move)*(1-Air);
    const float Idle=Sat(P.Settle)*(1-Move)*(1-Air);
    const float Phase=Loop(P.Stride),Step=Phase*Tau;
    const float Pivot=Limit(P.Pivot,1)*Stride(Id)*4.1f;
    const float Turn=Ease(2,43,std::abs(Pivot))*(1-Air);
    const float Speed=P.Speed+std::abs(Pivot);
    const float Straight=Speed>.001f?P.Speed/Speed:1.f;
    const float Spin=Speed>.001f?Pivot/Speed:0.f;
    const float Radius=Cat?22.f:Newt?24.4f:19.7f;
    const float Hit=Sat(P.Strike),Since=1-Hit;
    const float Load=Sat(Ease(.04f,.92f,P.Wind)+1-Ease(.01f,.27f,Since));
    const float Fire=Ease(0,.22f,Since)*(1-Ease(.32f,.94f,Since));
    const float Alert=Sat(Load+Fire);
    const float Calmed=M*(1-Alert);
    const float Query=1-Sat(P.Call),Won=1-Sat(P.Joy);
    const float Call=Ease(0,.19f,Query)*(1-Ease(.51f,1,Query));
    const float Joy=Ease(0,.16f,Won)*(1-Ease(.49f,1,Won));
    const float Cheer=Joy*(.5f-.5f*Cos(Won*2*Tau));
    const float Breath=Calmed*Sin(T*(Cat?2.44f:Newt?3.37f:2.86f));
    const float Curiosity=Calmed*Idle*Ease(.46f,.92f,Sin(T*2.08f))*Sin(T*1.27f);
    const float Crouch=Cat?Load*(1-Air):0;
    const float Pounce=Cat?M*Ease(.01f,.32f,Since)*(1-Ease(.41f,.92f,Since)):0;
    // The charge closes the shell before the roll. Unfurl only once the
    // dorsal scales have come back up. Reduced motion uses a planted brace.
    const float Curl=Burrow?M*Sat(Ease(.09f,.90f,P.Wind)+1-Ease(.68f,.99f,Since)):0;
    const float Revolve=Burrow?M*Ease(0,.71f,Since):0;
    const float Wave=Newt?Sin(Step)*Move:0;
    const float Height=Cat?36.8f:Newt?16.7f:26.4f;
    const float Float=Move*(1-Cos(2*Step))*(Cat?1.7f:Newt?.54f:.86f);
    const float Center=Height+Float+.64f*Breath*(1-Move)+M*(Cheer*(Cat?3.5f:1.9f)+Call)+
        Air*1.3f-Crouch*5.1f+Pounce*13.f+Curl*13.6f+(Newt?Fire*1.9f-Load*1.85f:0);
    const float PivotX=Cat?-4*Crouch+14*Pounce:Newt?2.7f*Load-4*Fire:11*Curl*Sin(Pi*Revolve);
    const float Tilt=(Cat?4:Newt?1:2)*Move*Sin(2*Step)+Breath*.92f+M*(Call*3+Cheer*4)-Air*3
        -(Cat?7.f:Newt?3.f:5.f)*Load+(Cat?Pounce*(9-14*Since):Newt?6*Fire:0.f);
    const float Bank=Move*Sin(Step)*(Cat?2.4f:Newt?5.1f:4.6f)+Calmed*(2*Call+Joy*Sin(T*18)*4);
    const float Spine=Newt?Wave*7.8f+Calmed*Idle*Sin(T*1.48f)*2.9f:0;
    J[0]={{PivotX,0,Center},Tilt*(1-Curl),Spine,Bank*(1-Curl)};

    const auto Snout=J[0].Place(Cat?24.f:Newt?24.f:21.f-3.2f*Curl,0,
        Cat?12.f-Crouch*2:Newt?3.8f:3.f-Curl*8.5f);
    const float Gaze=(1-Curl)*(Limit(P.Yaw,50.f)*(Newt?.5f:.73f)+Calmed*(3.6f*Sin(T*1.39f)+Call*8)+Curiosity*6);
    const float Look=(1-Curl)*Limit(P.Pitch*.65f+.37f*Tilt+Breath*2+M*(Call*5+Cheer*4)+
        (Newt?Load*8-3*Fire:Cat?-4*Load+8*Fire:-7*Load),28)-Curl*59.f;
    const float Cock=(1-Curl)*(Curiosity*12+Calmed*(Call*8-Joy*4*Sin(12*T))-.31f*Bank);
    J[1]={Snout,Look,Gaze,Cock};
    J[7]=Span(J[0].Place(Cat?12.f:Newt?13.f:12.f,0,Cat?4.f:2.f),Snout,Cat?14.f:11.f);
    const float Blink=Loop(T*.298f+Id*.13f);
    const float Lid=1-Calmed*Ease(.909f,.933f,Blink)*(1-Ease(.941f,.976f,Blink))*.88f;
    const float Power=Sat(P.Flash);
    F.Face=.97f+Power*(.08f*Breath+.24f*Call+.16f*Joy+.25f*Load);
    F.Lamp=.59f+Power*(.12f*Breath+.39f*Call+.51f*Joy+1.14f*Load+1.49f*Fire);
    for(int I=0;I<2;++I)
    {
        const float S=I?1.f:-1.f;
        const float Flick=Calmed*(Sin(T*(I?6.9f:5.2f)+S)+.4f*Sin(T*13.1f));
        const float EyeX=Cat?12.36f:Newt?10.64f:10.4f;
        const float EyeY=Cat?8.1f:Newt?10.14f:7.32f;
        const float EyeZ=Cat?1.6f:Newt?3.5f:1.56f;
        J[2+I]={J[1].Place(EyeX,EyeY*S,EyeZ),Look,Gaze+(Cat?18:Newt?22:29)*S,
            Cock+S*(M*Joy*11-Load*9+Fire*3),1.f,1.f+.085f*Joy,Lid*(1-.16f*Load-.55f*Curl)};
        if(Cat)
        {
            J[4+I]={J[1].Place(-3.8f,S*8.9f,10.4f),Look+5+9*Move+23*Crouch-12*Fire+4*Flick,
                Gaze+11*S+Flick*5,Cock+S*(10+4*Flick+21*Crouch-7*Call+11*Cheer)};
            J[20+I]={J[1].Place(1.8f,12.15f*S,-2.9f),Look+Flick*3,Gaze+S*(2+10*Load-11*Fire),
                Cock+S*(-4-13*Load+19*Fire+8*Joy)};
        }
        else if(Newt)
        {
            const float Flex=6*Flick+5*Wave*S+16*Call-12*Move;
            J[4+I]={J[1].Place(-3.6f,S*12.1f,2.7f),Look-8+Flex*.62f,Gaze+S*(7+Flex-9*Load+19*Fire),
                Cock+S*(-12-Flex+12*Load-19*Fire)};
            J[20+I]={J[1].Place(-4.3f,S*11.6f,-1.2f),Look+3+Flex*.35f,Gaze+S*(6+Flex*.57f-9*Load+16*Fire),
                Cock+S*(13-Flex*.4f+12*Load-4*Fire)};
        }
        else
        {
            J[4+I]={J[0].Place(9,S*10.6f,7),J[0].Pitch+4*Flick-13*Curl,3*S,
                J[0].Roll+S*(14+7*Flick+8*Move-17*Curl+6*Joy)};
            J[20+I]={J[0].Place(-9,S*10.7f,6),J[0].Pitch+3*Flick+18*Curl,-8*S,
                J[0].Roll+S*(18+3*Flick+7*Move-17*Curl)};
        }
    }

    if(!Burrow)
    {
        const float Open=Limit(.87f*Fire+.25f*Load+M*(.64f*Call+.67f*Cheer),1.f);
        J[22]={J[1].Place(Cat?4.f:4.8f,0,Cat?-5.8f:-3.12f),Look-Open*(Cat?17.f:21.f),Gaze,Cock};
    }
    else J[22]={J[0].Place(1,0,12),J[0].Pitch-11*Curl+12*Fire,0,J[0].Roll};
    // Chained hinges, no independently bobbing tail tips.
    const int Segments=Cat?2:4;
    const float Start=Cat?-21.f:Newt?-21.f:-19.f;
    V Tail=J[0].Place(Start,0,Cat?3.f:2.f);
    for(int I=0;I<Segments;++I)
    {
        const float U=float(I);
        const float Lag=Step-1.08f*U;
        const float Follow=Calmed*(Sin(T*4.17f-.54f*U)+Joy*Sin(T*17-.69f*U)*1.46f)+Move*Sin(Lag);
        float Yaw=0,Pitch=0;
        if(Cat)
        {
            Yaw=(14+U*4)*Follow;
            Pitch=-19-U*22+6*Follow+Move*13+Pounce*28-Call*13;
        }
        if(Newt)
        {
            Yaw=Follow*(10+7*U)-Wave*7+Calmed*Idle*(8*U+2)-Fire*14;
            Pitch=10-4*U+Follow*2.9f-7*Fire-Load*(2+5*U);
        }
        if(Burrow)
        {
            Yaw=(1-Curl)*(Follow*(6+4*U)-P.Pivot*11);
            Pitch=Mix(13+5*U+Follow*3,39+66*U,Curl);
            // Avoid a floor strike when the tail unfolds after a roll.
            if(Curl<.42f&&I>=2)
            {
                const float SpanNow=I==2?8.f:14.f;
                const float Down=Limit((Tail.Z-(I==2?8.3f:4.8f))/SpanNow,1.f);
                if(Sin(Pitch*Rad)>Down)Pitch=std::asin(Down)/Rad;
            }
        }
        const int Index=I==0?6:I+22;
        J[Index]={Tail,Pitch,Yaw,-Bank*.57f};
        Tail=J[Index].Place(Cat?-10.f:Newt?-9.5f:I==0?-11.f:I==1?-10.f:-8.f);
    }

    const float Unit=Stride(Id)>Speed/4.1f?Stride(Id):Speed/4.1f;
    const float Duty=Cat?.48f:Newt?.57f:.54f;
    const float Reach=Cat?26.f:Newt?14.4f:17.5f;
    const float TurnReach=Turn*std::abs(Spin)>.001f?.47f*Radius/(Turn*std::abs(Spin)):Unit;
    const float Max=Reach<TurnReach?Reach:TurnReach;
    const float Contact=Duty*Unit>Max?Max/Unit:Duty;
    const float Ratio=(1-Contact)/Contact;
    for(int I=0;I<4;++I)
    {
        const bool Front=I<2;
        const float S=I%2?1.f:-1.f;
        const V Sole=Foot(Id,I);
        // Diagonal pairs take turns on the ground. The return curve has
        // matching endpoint velocity, even when run cadence has hit its cap.
        const float U=Loop(Phase+((I%2)^(I/2))*.5f+(Newt&&!Front?.076f:0));
        const float Q=Sat((U-Contact)/(1-Contact)),Shape=Q*(1-Q);
        const float Arc=Sin(Q*Pi)*Sin(Q*Pi);
        const float Back=Ease(0,1,Q)-.5f-Ratio*Shape*(1-2*Q)/(1+13*Ratio*Shape);
        const float Trail=Unit*(U<=Contact?.5f*Contact-U:Contact*Back);
        const float Yaw=Limit(Trail*Turn*Spin/Radius,.29f);
        const float Raise=(Cat?7.1f:Newt?4.9f:5.2f)*Sat(Move+Turn)*Arc;
        const float StepZ=Limit(P.FootZ[I],10.f)*(1-Air);
        const float Leap=Air*(Cat?9.f:Newt?4.f:6.f)+Pounce*(Front?25.f:18.f)+M*Cheer*(Front?4:1);
        const float X=Sole.X*Cos(Yaw)-Sole.Y*Sin(Yaw)+Trail*Straight*Move+(Front?1:-1)*Move*1.4f+
            (Front?28.f:4.5f)*Pounce+(Front?-3.f:1.f)*Air;
        const float Y=Sole.X*Sin(Yaw)+Sole.Y*Cos(Yaw)+S*(Newt?2.2f:1.7f)*Arc*Move;
        const float Z=Sole.Z+StepZ+Raise+Leap;
        const V Hip=J[0].Place((Front?1.f:-1.f)*(Cat?14.35f:Newt?12.6f:12.f),
            S*(Cat?11.6f:Newt?8.4f:10.2f),Cat?-2.f:Newt?-1.6f:-2.9f);
        const V Tuck=J[0].Place(Front?7.f:-6.5f,S*9.1f,-14.9f);
        const V Stop={Mix(X,Tuck.X,Curl),Mix(Y,Tuck.Y,Curl),Mix(Z,Tuck.Z,Curl)};
        const V D=Stop-Hip,A=D.Unit();
        const V Axis=Newt?V{Front?.56f:-.63f,S*.63f,.92f}:
            V{Front?(Cat?-.96f:1.f):(Cat?1.f:-1.f),S*(Burrow?.39f:.14f),.04f};
        const V Pole=(Axis-A*A.Dot(Axis)).Unit();
        const float L=Length(Id,Front);
        const float H=L*L-D.Dot(D)*.25f;
        const float Min=Newt?2.9f:3.4f;
        const float Flex=std::sqrt(H>Min*Min?H:Min*Min);
        const V Knee=(Stop+Hip)*.5f+Pole*Flex;
        const int Slot=8+3*I;
        const V Width=Newt?V{1,0,0}:V{0,1,0};
        J[Slot]=Span(Hip,Knee,L,Width);
        J[Slot+1]=Span(Knee,Stop,L,Width);
        J[Slot+2]={Stop,Arc*Move*(Q-.5f)*19-Air*7+(Front?9.f:-20.f)*Pounce-14*Curl,
            Yaw/Rad+S*(Newt?Front?35.f:57.f:Front?6.f:10.f)+S*Curl*37,0};
        F.Planted[I]=(U<=Contact||(Move<.001f&&Turn<.001f))&&Raise+Leap+Curl<.001f;
    }
    if(Curl>0&&Revolve>0&&Revolve<1)RollAssembly(F,Id,J[0].At,-Revolve*Tau);
    const V Nozzle=PartnerTip(Id);
    F.Tip=J[1].Place(Nozzle.X,0,Nozzle.Z);
}
