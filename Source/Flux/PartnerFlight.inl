// Included by SkyPetMotion. Rig indices follow PartnerWings.inl. Positive roll
// lowers the animal's right side. No wing membrane is scaled through itself.
template<typename Pose>
inline void Glide(FFrame& Out,int Id,const Pose& P,float RootPitch,float RootRoll)
{
    const bool Ray=Id==Fin;
    const float T=Cap(P.Time,0.f,1.e7f),M=P.Reduced?0.f:1.f;
    const float Speed=Limit(P.Move),Prime=Limit(P.Wind),Strike=Limit(P.Strike);
    const float Launch=Wave(Strike);
    const float Effort=Limit(Prime+Strike);
    const float Raise=Limit(Prime+1-Ease((1-Strike)*4.2f));
    const float Recover=Ease((1-Strike)*5.f)*Ease(Strike*1.8f);
    const float Call=Wave(P.Call),Joy=Wave(P.Joy);
    const float Idle=Ease(P.Settle)*(1-Effort)*(1-Joy)*(1-.8f*Call);
    const float Calm=M*(1-Effort);
    const float Float=M*std::sin(2.61f*T);
    const float Bank=Cap(RootRoll,-26,26);
    const float Facing=Cap(P.Yaw,-39,39),Look=Cap(P.Pitch,-25,25);
    const float Blink=1-Ease(std::abs(std::fmod(T+(Ray?.36f:2.3f),3.86f)-.13f)/.118f);
    const float Light=Limit(P.Flash);
    Out.Eyes=.72f+Light*(.13f+.11f*Call+.084f*Joy+.13f*Effort);
    Out.Signal=.54f+Light*Cap(.21f*Call+.29f*Joy+.72f*Prime+.84f*Strike,0.f,1.38f);
    auto& Body=Out.J[0];auto& Head=Out.J[1];auto& Jaw=Out.J[2];
    Head.Yaw=Facing*(Ray?.43f:.77f)+Calm*(Call*7.8f+std::sin(1.66f*T)*2);
    Head.Pitch=Look*(Ray?.42f:.73f)+Calm*(Joy*4+Call*5)+Float*1.7f;
    Head.Roll=Calm*(Joy*std::sin(14*T)*5-Call*8)+Float*2.4f;
    Head.At.X+=M*(Recover*.98f-Raise*.41f);
    Head.At.Z+=M*(Call*.92f+Joy*.73f-Raise*.3f);
    for(int I=0;I<2;++I)
    {
        auto& Eye=Out.J[3+I];
        Eye.SZ=1-.86f*Calm*Limit(Blink+.39f*Joy);
        Eye.Yaw=(I?1.f:-1.f)*(Ray?19.f:12.f);
        Eye.At.Y+=.008f*Facing;
        Eye.At.Z+=.22f*Joy-.21f*Raise;
    }
    if(Ray)
    {
        // The leading edge starts a slow undulatory wave. The tip trails by
        // 95 degrees. A charge cups both wings to the sides of the mandibles.
        const float Beat=T*4.32f+.17f*std::sin(T*1.35f);
        const float Pump=M*(.65f+.31f*Speed-.33f*Idle)*(1-.55f*Raise);
        const float Budget=1-Limit(std::abs(Bank)/19.f)*.34f;
        Body.Pitch=M*(2.9f*std::sin(Beat-.3f)+5*Raise-7*Recover-.31f*RootPitch);
        Body.Yaw=M*(3.4f*std::sin(Beat*.5f)-Facing*.09f);
        Body.Roll=M*(-.21f*Bank+Joy*std::sin(T*8)*5+2.3f*std::sin(Beat*.5f));
        Head.Pitch-=Body.Pitch*.6f;
        Jaw.Pitch=-2-14*Recover-6*Raise-M*(Joy*8+Call*6);
        Jaw.At.X+=1.6f*Recover;
        for(int I=0;I<2;++I)
        {
            const float S=I?1.f:-1.f;
            auto& Horn=Out.J[5+I];
            Horn.Yaw=S*(4+7*Raise-16*Recover+Calm*(4*std::sin(Beat+.36f*S)+Call*9));
            Horn.Roll=S*(7*Raise-8*Recover)+Body.Roll*.37f;
            Horn.Pitch=Calm*(4*std::sin(Beat+.45f*S)+12*Call)+6*Raise-8*Recover;
            for(int K=0;K<3;++K)
            {
                auto& Wing=Out.J[7+K*2+I];
                const float U=float(K),Flow=Beat-.83f*U+.043f*S;
                const float Crest=Pump*(14+U*2)*std::sin(Flow);
                const float Lift=Budget*(Crest+Raise*(8+2*U)-Recover*(8+U)+Calm*(3*Joy+2*Call));
                Wing.Roll=-S*(Lift+2.3f-M*Idle*(K==2?7.f:1.f));
                Wing.Pitch=Budget*(Pump*std::sin(Flow+.82f)*4.2f+2*Raise-4*Recover);
                Wing.Yaw=S*(3.4f+M*(Speed*5+Idle*4)+Raise*2.6f+Pump*std::cos(Flow)*2.5f);
            }
        }
        for(int I=0;I<4;++I)
        {
            auto& Tail=Out.J[13+I];
            const float U=float(I);
            Tail.Pitch=M*(-4-5*std::sin(Beat*.64f-U*.59f)+Idle*(3.2f*U-4)+5*Raise-2*Recover);
            Tail.Yaw=M*((8+1.6f*U)*std::sin(Beat*.69f-U*.71f)+Joy*8-Facing*.085f);
            Tail.Roll=M*(std::cos(Beat-.44f*U)*4-Bank*.16f);
        }
    }
    else
    {
        // Front and rear wing roots oppose in pitch. The hanging streamers
        // pick up the end of each downstroke, with a second lag at the hips.
        const float Beat=Period*3.68f*T+.29f*std::sin(2.51f*T);
        const float Pump=M*(1-.68f*Idle)*(1-.52f*Raise)*(1-.21f*Speed);
        const float WaveA=Pump*std::sin(Beat),WaveB=Pump*std::sin(Beat-.71f);
        Body.Pitch=M*(7+Float*2+WaveB*2.9f+Idle*7+Raise*8-Launch*11-Speed*9);
        Body.Yaw=M*(Float*3.4f-Facing*.11f);
        Body.Roll=M*(Joy*std::sin(14*T)*5-Bank*.2f);
        Head.Pitch-=Body.Pitch*.59f;
        Jaw.Pitch=4+M*(Call*12+Joy*11+Float*4)-Raise*16+Recover*23;
        Jaw.Yaw=Calm*std::cos(T*4.27f)*5;
        Jaw.At.X+=M*(.93f*Recover-.57f*Raise);
        for(int I=0;I<2;++I)
        {
            const float S=I?1.f:-1.f;
            auto& Fan=Out.J[5+I];
            Fan.Yaw=S*(3+M*(7*Call+Float*5)-Raise*8+Recover*13);
            Fan.Pitch=Calm*(8*Call+12*Joy+6*std::sin(T*5.76f+S))-10*Raise+9*Recover;
            Fan.Roll=S*(3+M*(5*Float+3*WaveB)-9*Raise);
            auto& Fore=Out.J[7+I];auto& Hind=Out.J[9+I];
            auto& Stream=Out.J[11+I];
            const float Fold=Idle*M;
            const float Offset=M*S*Bank*.24f;
            Fore.Roll=-S*(18+WaveA*31+Fold*34+M*(Raise*18-Recover*16+Call*4)+Offset);
            Fore.Pitch=6+Pump*std::cos(Beat)*8+M*(Speed*8-Fold*5);
            Fore.Yaw=S*(4+M*(Speed*12+Fold*5-Raise*4)+3*WaveB);
            Hind.Roll=-S*(11+WaveB*24+Fold*26+M*(Raise*13-Recover*11+Call*6)+Offset);
            Hind.Pitch=3-Pump*std::cos(Beat)*5+M*(6*Speed-3*Fold);
            Hind.Yaw=S*(4+M*(Speed*7+Fold*7+Joy*3));
            Stream.Pitch=M*(3+Float*8+Pump*std::sin(Beat-1.2f)*11-13*Joy+6*Raise);
            Stream.Roll=-S*M*(7*Float+WaveA*9+Recover*11);
            Stream.Yaw=S*M*(9*std::sin(T*3.22f+.24f*S)+4*Joy+7*Raise);
            auto& Hand=Out.J[14+I];auto& Foot=Out.J[16+I];
            Hand.Pitch=M*(8*WaveB-18*Speed+25*Call+19*Joy+7*Raise-16*Recover);
            Hand.Roll=S*(6+M*(7*Float-9*Call+4*Raise));
            Foot.Pitch=M*(-8*WaveB+17*Speed+6*Float-8*Raise+15*Recover);
            Foot.Roll=S*M*(6*Float-7*Joy);
        }
        auto& Abdomen=Out.J[13];
        Abdomen.Pitch=M*(10+5*WaveA+3*Float-Speed*10+7*Raise-9*Recover);
        Abdomen.Yaw=M*(5*Float-Facing*.19f);
        Abdomen.Roll=-Bank*.31f*M;
    }
}
