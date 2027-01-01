// Included in FOperatorDrive::Build. All contacts go through the same
// bounded work queue, visibility gates, per-boss caps and weak actor keys.
if(Form>=E::DawnFan)
{
    const double T=OperatorRules::Phase(I,Kit.Shots);
    const double U=Shape::Leg(Kit,I);
    const FVector Up=FVector::UpVector;
    if(Form==E::DawnFan)
    {
        // Steer between volleys. Each cut climbs and spreads at the tip.
        const FVector Axis=Up^Facing;
        const auto Pitch=AimDir.RotateAngleAxis(-SignalCrew::FanRise(T),Axis);
        const int Count=Final?5:3;
        for(int J=0;J<Count;++J)
        {
            const double Offset=2.*J/(Count-1)-1.;
            const auto Direction=Pitch.RotateAngleAxis(Offset*SignalCrew::FanWidth(T),Up);
            const auto Tip=Clip(F,A,A+Direction*D);
            Work.Lane(F,Kit,A,Tip,R);
            Wake.Cue(FMath::Lerp(A,Tip,.60),Direction,47.,T,J-Count/2,Elapsed);
            if(J==Count/2||Final)Mark(F,Tip,H,42.f,Direction);
        }
    }
    else if(Form==E::Bell)
    {
        // A broad outward arc. The counterweight swings back on the
        // opposite side, aiming for the player's current position.
        if(Shape::Leg(Kit,I-1)<.5&&U>=.5)
        {
            const FVector Apex=Clip(F,Wheel,Site);
            Work.Lane(F,Kit,Wheel,Apex,R);
            Wheel=Apex;
            Work.Area(F,Kit,Apex,R*1.63);
            Rim(F,Apex,R*1.63,Kit,I+1);
        }
        const auto Goal=FMath::Lerp(U<=.5?Start:Here,Site,SignalCrew::BellLeg(U))+
            Side*(R*.91*SignalCrew::BellSide(U));
        const auto End=Clip(F,Wheel,Goal);
        Work.Lane(F,Kit,Wheel,End,R);
        Wheel=End;
        Wake.Cue(End,Front,69.,T,0,Elapsed);
        Mark(F,End,H,76.f);
    }
    else if(Form==E::Aquifer)
    {
        // Each well has its own footprint. Choose a spring to stand in
        // while the drum directs pressure to the other two.
        for(int J=0;J<3;++J)
        {
            const auto CenterPoint=Clip(F,Site,Site+Side*(SignalCrew::Well(J)*R));
            const bool ActiveWell=I%3==J||Final;
            if(ActiveWell)
            {
                Work.Area(F,Kit,CenterPoint,R*.75);
                Wake.Cue(CenterPoint,Front,123.,T,J,Elapsed);
                Link(F,CenterPoint,Clip(F,CenterPoint,CenterPoint+Up*182.),H,4.f,.26f);
                Mark(F,CenterPoint,H,66.f);
            }
            Rim(F,CenterPoint,R*(ActiveWell?.75:.41),Kit,I+J);
        }
    }
    else if(Form==E::Scissor)
    {
        // The intersection travels downrange. Staying in the crossing
        // earns a core hit even if both rails touch the same target.
        const double Pivot=SignalCrew::RailJoint(T);
        const auto C=FMath::Lerp(Start,Site,Pivot);
        Work.Area(F,Kit,C,R*1.48);
        Wake.Cue(C,Front,R*.64,T,0,Elapsed);
        for(double Sign:{-1.,1.})
        {
            const FVector Spread=Side*(Sign*R*3.3);
            const auto Tail=Clip(F,Start,Start+Spread*Pivot);
            const auto Tip=Clip(F,Site,Site-Spread*(1.-Pivot));
            Work.Lane(F,Kit,Tail,Tip,R);
        }
        Mark(F,C,H,76.f);
    }
    else if(Form==E::Pressure)
    {
        const double Size=R*SignalCrew::Cage(T);
        Work.Area(F,Kit,Site,Size,Final?0.:Size*.38);
        Wake.Cue(Site,Front,Size*.53,T,0,Elapsed);
        Rim(F,Site,Size,Kit,I+1);
        for(int J=0;J<4;++J)
        {
            const auto Axis=Front.RotateAngleAxis(J*90.+T*90.,Up);
            const auto Corner=Clip(F,Site,Site+Axis*Size);
            const auto Roof=Clip(F,Corner,Corner+Up*(199.+127.*T));
            Link(F,Corner,Roof,H,3.4f,.23f);
            if(Detail(F))Link(F,Roof,Clip(F,Site,Site+Up*292.),H,2.f,.18f);
        }
        Mark(F,Site,H,Final?125.f:48.f);
    }
    else if(Form==E::Outriders)
    {
        // Two offset launchers track aim in real time. One pinches the
        // reticle while its partner suppresses an alternating flank.
        const FVector Across=Up^Facing;
        const auto Reticle=Clip(F,A,A+AimDir*D);
        for(int J:{-1,1})
        {
            const auto Pod=Clip(F,A,A+Across*(J*R*.81)+Facing*83.+Up*39.);
            const bool Lead=Final||J==Shape::Sign(I);
            const auto Goal=Lead?Reticle:Clip(F,Reticle,Reticle+Across*(J*R*2.14));
            Wake.Cue(FMath::Lerp(Pod,Goal,.29),Facing,87.,T,J,Elapsed);
            Link(F,A,Pod,H,1.8f,.14f);
            Mark(F,Pod,H,54.f,AimDir);
            Work.Lane(F,Kit,Pod,Goal,R*.83);
        }
    }
    else if(Form==E::Breakwater)
    {
        // Incoming ordinary fire charges the next riposte. Never consume
        // charge on a miss. The direction follows the player's guard.
        const FVector Across=Up^Facing;
        const auto C=Clip(F,Here,Here+Facing*(R*.53));
        const auto L=Clip(F,C,C-Across*(R*.78)),B=Clip(F,C,C+Across*(R*.78));
        Wake.Cue(C,Facing,R*.33,T,Stored,Elapsed);
        Link(F,L,B,H,5.f,.24f);
        if(Stored>0)Work.Fan(F,Kit,I,A,Facing);
        else Work.Lane(F,Kit,A,A+AimDir*D,R*.47);
        Mark(F,C,H,Stored?83.f:46.f,Facing);
    }
    else if(Form==E::WakeDrum)
    {
        // The traveling drum leaves a narrow trail and kicks out a
        // progressively wider annulus at every ground contact.
        const auto End=Clip(F,Wheel,FMath::Lerp(Start,Site,U));
        Work.Lane(F,Kit,Wheel,End,R*.44);
        Wheel=End;
        const double Radius=R*SignalCrew::Drum(T);
        Work.Area(F,Kit,End,Radius,Final?0.:Radius*.32);
        Wake.Cue(End,Front,Radius*.68,T,0,Elapsed);
        Rim(F,End,Radius,Kit,I+1);
        Mark(F,End,H,Final?129.f:77.f);
    }
    else if(Form==E::PinRain)
    {
        // Three pins per release. Clip their fall to the local ceiling.
        for(int J=0;J<3;++J)
        {
            const auto Axis=Front.RotateAngleAxis(J*120.+I*43.,Up);
            const auto C=Clip(F,Site,Site+Axis*(R*SignalCrew::Pin(T)));
            const auto Top=Clip(F,C,C+Up*(327.+83.*J));
            Work.Lane(F,Kit,Top,C,R*(Final?.81:.59));
            Wake.Cue(C,Front,103.,T,J,Elapsed);
            Mark(F,C,H,Final?90.f:49.f,-Up);
        }
    }
    else if(Form==E::MoonPool)
    {
        // The living ring moves with the operator. The outer light and
        // inner light orbit opposite one another at different radii.
        const auto Axis=Facing.RotateAngleAxis(T*360.,Up);
        for(int J:{-1,1})
        {
            const auto C=Clip(F,Here,Here+Axis*(J*D*(J<0?.34:.62)));
            Work.Area(F,Kit,C,R*(J<0?.73:1.));
            Wake.Cue(C,Facing,J<0?65.:96.,T,J,Elapsed);
            Rim(F,C,R*(J<0?.73:1.),Kit,I+1);
            Mark(F,C,H,58.f);
            Link(F,Here,C,H,2.65f);
        }
    }
    else if(Form==E::Convoy)
    {
        // A traveling screen fires sideways across its face. A separate
        // swept check closes gaps between slowed or accelerated beats.
        const auto C=Clip(F,Wheel,FMath::Lerp(Start,Site,SignalCrew::Convoy(U)));
        Work.Lane(F,Kit,Wheel,C,R*.63);
        Wheel=C;
        const auto L=Clip(F,C,C-Side*R),B=Clip(F,C,C+Side*R);
        Work.Lane(F,Kit,L,B,R*.48);
        Wake.Cue(C,Front,R,T,0,Elapsed);
        for(const auto& Corner:{L,B})
            Link(F,Corner,Clip(F,Corner,Corner+Up*112.),H,3.7f,.25f);
        Mark(F,C,H,74.f,Front);
    }
    else if(Form==E::Vortex)
    {
        const auto Axis=Front.RotateAngleAxis(T*513.,Up);
        const auto C=Clip(F,Site,Site+Axis*(R*SignalCrew::Spiral(T)));
        const auto Other=Clip(F,Site,Site-Axis*(R*SignalCrew::Spiral(T)));
        Wake.Cue(Site,Front,R,T,0,Elapsed);
        if(I)Work.Lane(F,Kit,Touch,C,R*.39);
        Touch=C;
        Work.Area(F,Kit,C,R*(Final?.96:.69));
        if(!Final)Work.Area(F,Kit,Other,R*.53);
        Link(F,C,Other,H,2.86f,.19f);
        Rim(F,C,R*(Final?.96:.69),Kit,I+1);
        Mark(F,C,H,Final?112.f:52.f);
    }
    return;
}
