#pragma once
#include "EscortRig.h"
#include "ShoreKinematics.h"

// Feet and waypoints are world floor coordinates, including for flying species.
// The field adapter alone knows about actors, traces, nav sheets and damage.
namespace Escort
{
inline double Bound(double X,double A,double B){return X<A?A:X>B?B:X;}
inline double Lerp(double A,double B,double T){return A+(B-A)*T;}
inline double Weight(double K,double Dt){return 1.-FMath::Exp(-K*Dt);}
inline double Wrap(double A)
{
    A=FMath::Fmod(A,360.);
    return A>180?A-360:A< -180?A+360:A;
}
inline double Approach(double A,double B,double Amount){return A+Bound(B-A,-Amount,Amount);}
inline double Turn(double A,double B,double Dt,double Rate)
{
    const double Step=Wrap(B-A)*Weight(11.,Dt);
    return Wrap(A+Bound(Step,-Dt*Rate,Dt*Rate));
}
inline double Bearing(FVector V){return FMath::RadiansToDegrees(FMath::Atan2(V.Y,V.X));}
inline double Dot(FVector A,FVector B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
inline FVector Face(double Yaw)
{
    const double R=Yaw*.017453292519943295;
    return {FMath::Cos(R),FMath::Sin(R),0};
}
inline FVector Right(FVector V){return {-V.Y,V.X,0};}
inline FVector Flat(FVector V){V.Z=0;return V;}
inline FVector Lift(double Z){return {0,0,Z};}
inline FVector Limit(FVector V,double N)
{
    const double Size=V.Size2D();
    return Size>N?V*(N/Size):V;
}
inline bool Sky(int Id){return Id==3||Id==4||Id==8||Id==10||(ShoreRig::Known(Id)&&ShoreRig::Shape(Id).Legs==0);}
inline double Height(int Id){return Id==12?135.:Id==14?151.:Id==16?161.:Id==18?138.:Id==20?127.:Id==8?121.:Id==10?151.:Id==4?163.:Id==3?117.:0.;}
inline double Clearance(int Id){return ShoreRig::Known(Id)?(Id==20?78.:Id==16?63.:Id==12||Id==18?56.:69.):Id==6?73.:Id==7?75.:Id==8?69.:Id==9?68.:Id==10?65.:Id==4?70.:Id==3?53.:Id==1?80.:Id==2?64.:66.;}
inline double EyeHeight(int Id){return Sky(Id)?Height(Id):ShoreRig::Known(Id)?ShoreRig::Shape(Id).Height+7.:Id==6?49.:Id==7?21.:Id==9?30.:Id==2?30.:Id==5?47.:52.;}
inline double Pace(int Id,double Speed){return Bound(Speed/(Sky(Id)?175.:75.),0.,1.);}
inline double Gait(int Id){return ShoreRig::Known(Id)&&!Sky(Id)?ShoreRig::Gait(Id):Id==6?67.:Id==7?38.:Id==9?46.:Id==1?63.:Id==2?41.:70.;}
inline double PivotRadius(int Id){return Id==6?22.:Id==7?24.4:Id==9?19.7:Id==1?30.:Id==2?36.:24.;}
inline int Legs(int Id){return ShoreRig::Known(Id)?ShoreRig::Shape(Id).Legs:Sky(Id)?0:Id==2?6:4;}
inline FVector Sole(int Id,int I)
{
    if(ShoreRig::Known(Id))
    {
        const auto P=ShoreRig::Foot(Id,I);
        return {P.X,P.Y,0.};
    }
    const int Pair=I/2;
    if(Id==6||Id==7||Id==9)return {(Pair?-1.:1.)*(Id==6?18.:Id==7?13.6:14.),
        (I%2?1.:-1.)*(Id==6?12.75:Id==7?20.25:13.8),0};
    const double X=Id==2?24.-24.*Pair:Id==1?(Pair?-24.:24.):Pair?-16.:17.;
    const double Y=(I%2?1.:-1.)*(Id==2?34.:Id==1?14.:11.);
    return {X,Y,0};
}
// Keep the eye and the player's actual aiming lane clear even if a sprint,
// backward dash or mouse flick crossed a settled partner in a single frame.
inline bool InSightline(FVector Point,FVector Eye,FVector Look,double BoundRadius)
{
    const FVector Delta=Point-Eye;
    const double Along=Dot(Delta,Look);
    return Along>0&&(Delta-Look*Along).Size()<=BoundRadius+Along*.08;
}

struct FSense
{
    FVector Floor=FVector::ZeroVector,Look=FVector::ZeroVector,Eye=FVector::ZeroVector;
    FVector Target=FVector::ZeroVector,Travel=FVector::ZeroVector;
    bool Focusing=false,Armed=false,Reduced=false;
    // Zero preserves the first-person lanes. In shoulder view the visible
    // street is on the camera side, opposite the operator's silhouette.
    int CameraSide=0;
    float Wind=0,Strike=0,Joy=0;
    double Yaw=0,Dt=0;
};

struct FRoute
{
    // Short trail remembers the operator's latest safe footsteps around
    // corners. Never updates the enemies' flood target or modifies collision.
    static constexpr int MaxSteps=18;
    FVector Trail[MaxSteps]={};
    int Head=0,Count=0,Choice=0,Side=-1,CameraSide=0;
    FVector Destination=FVector::ZeroVector,Relative=FVector::ZeroVector;
    double Check=0,Parked=0,SideLock=0;
    void Leave(FVector Base)
    {
        if(Count&&FVector::DistSquared2D(Base,Trail[Head])<92.*92.&&FMath::Abs(Base.Z-Trail[Head].Z)<60.)return;
        Head=(Head+1)%MaxSteps;
        Trail[Head]=Base;
        if(Count<MaxSteps)++Count;
    }
    template<class TWorld>
    bool Choose(TWorld& W,const FSense& X,int Id,FVector From,bool Placed)
    {
        const bool Bird=Sky(Id);
        const auto Forward=Face(X.Yaw);
        const auto Across=Right(Forward);
        const int Preferred=SideLock>0?Side:X.CameraSide!=0?X.CameraSide:-1;
        // Preserve the left sight margin without placing short pets behind
        // the health panel. Retain the tight-gap and rear alternatives.
        const double D=Bird?336.:468.;
        const double Y=X.CameraSide?(Bird?214.:226.):(Bird?179.:164.);
        const bool Rushing=X.Travel.Size2D()>840.;
        const double Lead=Rushing?24.:0.;
        // Wide lane, shoulder, narrow doorway, and trail. Alternate sides
        // only after the preferred side becomes obstructed.
        struct FLane{double X,Y;int S;};
        const FLane Options[]={{D+Lead,Y,Preferred},{D+Lead,Y,-Preferred},
            {D*.72,Y*.77,Preferred},{D*.72,Y*.77,-Preferred},
            {D*.86,103.,Preferred},{-166.,146.,Preferred},
            {-251.,72.,Preferred},{-260.,0.,Preferred}};
        for(int I=0;I<8;++I)
        {
            const auto& L=Options[I];
            const FVector Offset=Forward*L.X+Across*(L.Y*L.S);
            FVector Q;
            if(!W.Fit(X.Floor,X.Floor+Offset,Q))continue;
            if(W.Crowded(Q))continue;
            if(Placed&&!W.Path(From,Q))continue;
            if(!W.Path(X.Floor,Q)||!W.Pocket(Q))continue;
            if(Preferred!=L.S)SideLock=1.65;
            Side=L.S;
            Choice=I;
            Destination=Q;
            Relative=Offset;
            return true;
        }
        if(!Placed)return false;
        // Skip stale breadcrumbs near the pet. Take the furthest reachable
        // one toward the player and let the next planning step cut the corner.
        for(int I=0;I<Count;I++)
        {
            const FVector P=Trail[(Head+MaxSteps-I)%MaxSteps];
            if(FVector::DistSquared2D(P,From)<70.*70.||FVector::DistSquared2D(P,X.Floor)<146.*146.)continue;
            if(Dot(P-From,X.Floor-From)<0||!W.Path(From,P)||!W.Pocket(P))continue;
            Choice=8;
            Destination=P;
            return true;
        }
        // Recovery for a large companion arriving a little wide at a
        // doorway. Walk around the corner on the same sheet. Never walk
        // through a thin wall because it fell between navigation cells.
        const auto Pull=X.Floor-From;
        if(Pull.Size2D()>240.)
        {
            const double Aim=Bearing(Pull);
            for(double Angle:{0.,43.,-43.,77.,-77.,102.,-102.})
            {
                FVector P;
                if(!W.Fit(From,From+Face(Aim+Angle*Side)*171.,P))continue;
                if(!W.Path(From,P))continue;
                Choice=10;
                Destination=P;
                return true;
            }
        }
        return false;
    }
};

struct FCourse
{
    FRoute Route;
    FVector Feet=FVector::ZeroVector,Velocity=FVector::ZeroVector;
    FVector Root=FVector::ZeroVector,Previous=FVector::ZeroVector;
    double Yaw=0,Pitch=0,Roll=0,Offset=0,Rate=0,Speed=0;
    double Stride=0,Time=0,Jam=0,Stow=0,Calm=0,Call=0,Cover=0;
    double FaceYaw=0,FacePitch=0,Settle=0;
    bool Placed=false,Reached=false,Shown=false,Low=false;
    int Recoveries=0;
    FEscortPose Pose;
    void Depart(double Delay)
    {
        if(Placed)++Recoveries;
        Placed=Reached=Shown=false;
        Route={};Stow=Delay;Velocity={};Speed=Jam=Calm=Settle=0;
    }
    template<class TWorld>
    bool Travel(TWorld& W,const FSense& X,int Id)
    {
        const double Dt=X.Dt;
        if(Placed&&((X.Floor-Previous).Size()>780.||FVector::DistSquared2D(Feet,X.Floor)>1650.*1650.))
            Depart(.16);
        Previous=X.Floor;
        if(Route.CameraSide!=X.CameraSide)
        {
            Route.CameraSide=X.CameraSide;
            Reached=false;
            Route.Parked=Route.Check=Route.SideLock=0.;
        }
        if(!Placed)
        {
            Stow-=Dt;
            if(Stow>0)return false;
            if(!W.Supported(X.Floor)||!Route.Choose(W,X,Id,X.Floor,false))
            {
                Stow=.22;
                return false;
            }
            Placed=true;
            Feet=Route.Destination;
            if(Recoveries>0&&Route.Choice<5)
            {
                // Re-enter from off camera after a fast travel or gate:
                // pick a safe shoulder on this side with a clear approach.
                const auto Fwd=Face(X.Yaw);
                const auto Pocket=X.Floor-Fwd*78.+Right(Fwd)*(Route.Side*206.);
                FVector Entry;
                if(W.Fit(X.Floor,Pocket,Entry)&&W.Path(X.Floor,Entry)&&
                    W.Path(Entry,Route.Destination)&&W.Pocket(Entry)&&!W.Crowded(Entry))
                    Feet=Entry;
            }
            Yaw=X.Yaw;Roll=Pitch=Rate=0;
            Stride=0;Offset=Height(Id);
            Call=1;FaceYaw=FacePitch=Cover=0;
            Route.Check=.13;
            W.Refresh();
        }
        if(W.Supported(X.Floor))Route.Leave(X.Floor);
        Route.SideLock-=Dt;
        Route.Check-=Dt;
        const double Walk=X.Travel.Size2D();
        const bool Stationary=Walk<38.;
        Route.Parked=Stationary?Route.Parked+Dt:0.;
        const double Separation=FVector::Dist2D(X.Floor,Feet);
        // The player can turn and look at a resting companion. The choice
        // holds until movement resumes or a threat needs the shooting lane.
        const bool Studying=Stationary&&Route.Parked>.22&&Separation>170.&&Separation<610.&&
            !X.Armed&&!X.Focusing&&Route.Choice<6&&Jam<.05;
        if(Route.Check<=0)
        {
            Route.Check=Stationary?.25:.113;
            if(!W.Pocket(Feet))
            {
                // Moving shutters can close around a stationary actor.
                // Stow once, then re-enter on the same legal floor.
                Depart(.18);
                return false;
            }
            if(!Studying||W.Crowded(Route.Destination)||!W.Pocket(Route.Destination))
            {
                if(!Route.Choose(W,X,Id,Feet,true))
                {
                    Route.Choice=9;
                    Route.Destination=Feet;
                }
            }
        }
        if(!Studying&&Route.Choice<8&&!Stationary)
        {
            FVector Next;
            auto Pocket=Route.Relative;
            if(Sky(Id)&&!X.Reduced&&!X.Armed&&!X.Focusing&&Route.Choice<2)
            {
                // Nori swims in a shallow S, while Cirrus leans into a
                // slower outward bank. No drift during windups or indoors.
                const double Amount=Bound((Walk-120.)/310.,0.,1.);
                const double Sweep=Id==8?24.*FMath::Sin(Time*2.16):Id==10?28.*FMath::Sin(Time*2.91):
                    Id==3?18.*FMath::Sin(Time*3.3):39.*FMath::Sin(Time*1.74);
                Pocket+=Right(Face(X.Yaw))*(Amount*Sweep);
            }
            if(W.Fit(X.Floor,X.Floor+Pocket,Next))Route.Destination=Next;
        }
        const FVector To=Flat(Route.Destination-Feet);
        const double Dist=To.Size2D();
        const bool Trail=Route.Choice>=8;
        if(Dist>30||!Stationary)Reached=false;
        else if(Dist<7&&Speed<94)Reached=true;
        FVector Wanted=FVector::ZeroVector;
        if(!Reached)
        {
            if(!Stationary&&!Trail)Wanted=Limit(Flat(X.Travel),1280.);
            Wanted+=Limit(To*(Sky(Id)?5.75:7.9),Trail?865.:970.);
        }
        // When the player cuts behind the partner, take a tangent instead
        // of darting through their capsule or the centre of the camera.
        const FVector Out=Flat(Feet-X.Floor);
        if(Separation>1&&Separation<245.)
        {
            const FVector Away=Out/Separation;
            const double Into=Dot(Wanted,Away);
            if(Into<0)Wanted=Wanted-Away*Into;
            const double Tangent=Dot(Wanted,Right(Away));
            if(Dist>140&&FMath::Abs(Tangent)<180)
                Wanted+=Right(Away)*(Route.Side*310.);
            if(Separation<166)Wanted+=Away*((166.-Separation)*7.);
        }
        Wanted+=W.Avoid(Feet,Wanted);
        Wanted=Limit(Wanted,1510.);
        const double K=Sky(Id)?7.8:12.;
        const double Blend=Weight(K,Dt);
        const FVector Delta=Wanted*Dt+(Velocity-Wanted)*(Blend/K);
        Velocity+=(Wanted-Velocity)*Blend;
        const FVector From=Feet;
        bool Blocked=false;
        if(Delta.Size2D()>.06)
        {
            FVector Q;
            if(W.Move(Feet,Feet+Delta,Q))Feet=Q;
            else
            {
                Blocked=true;
                const FVector Width=Right(Delta.GetSafeNormal2D())*(Delta.Size2D()*.66*Route.Side);
                const bool XFirst=FMath::Abs(Delta.X)>FMath::Abs(Delta.Y);
                const auto Long=XFirst?FVector(Delta.X,0,0):FVector(0,Delta.Y,0);
                const auto Short=Delta-Long;
                if((Long.Size2D()>.1&&W.Move(Feet,Feet+Long,Q))||
                    (Short.Size2D()>.1&&W.Move(Feet,Feet+Short,Q))||
                    W.Move(Feet,Feet+Delta*.28+Width,Q)||W.Move(Feet,Feet+Delta*.28-Width,Q))
                {
                    Feet=Q;
                    Blocked=FVector::Dist2D(From,Feet)<Delta.Size2D()*.24;
                }
                Velocity=Flat(Feet-From)/Dt;
                Route.Check=Route.Check>.065?.065:Route.Check;
            }
        }
        const double Distance=FVector::Dist2D(Feet,From);
        Speed=Distance/Dt;
        if(Blocked||Route.Choice==9||(Trail&&Reached&&Separation>515.))
            Jam+=Dt;
        else Jam=Bound(Jam-3.*Dt,0.,2.);
        if(Jam>1.55){Depart(.12);return false;}
        if(Speed<23&&Stationary&&!X.Focusing)Calm+=Dt;else Calm=0;
        Settle=Lerp(Settle,Calm>.42?1.:0.,Weight(5.,Dt));
        return true;
    }


    template<class TWorld>
    void LegsOnGround(TWorld& W,const FSense& X,int Id)
    {
        const int N=Legs(Id);
        const auto Fwd=Face(Yaw),Across=Right(Fwd);
        // Fit a plane through measured footholds. Any slope the torso cannot
        // take is passed along to the individual ankle targets in the rig.
        double Z[6]={},Front=0,Rear=0,Sides=0,Sum=0;
        W.Probe(Feet,Yaw,Speed,X.Dt);
        for(int I=0;I<N;++I)
        {
            const FVector P=Sole(Id,I);
            Z[I]=Bound(W.Toe(I,Feet+Fwd*P.X+Across*P.Y)-Feet.Z,-17.,17.);
            if(I<2)Front+=Z[I];
            if(I>=N-2)Rear+=Z[I];
            Sides+=Z[I]*(I%2?-1.:1.);
            Sum+=Z[I];
        }
        const double GX=(Front-Rear)/((Sole(Id,0).X-Sole(Id,N-1).X)*2.);
        const double GY=Sides/(N*Sole(Id,1).Y);
        const double Blend=Weight(22.+Speed*.041,X.Dt);
        Pitch=Lerp(Pitch,Bound(FMath::RadiansToDegrees(FMath::Atan2(GX,1.)),-8.,8.),Blend);
        Roll=Lerp(Roll,Bound(FMath::RadiansToDegrees(FMath::Atan2(GY,1.)),-8.,8.),Blend);
        Offset=Bound(Sum/N,-5.,5.);
        const double Up=FMath::Sin(.017453292519943295*Pitch);
        const double Cant=FMath::Sin(.017453292519943295*Roll);
        for(int I=0;I<N;++I)
        {
            const auto P=Sole(Id,I);
            Pose.FootZ[I]=float(Bound(Z[I]-Offset-Up*P.X+Cant*P.Y,-9.,9.));
        }
        Root=Feet+Lift(Offset);
    }
    void Soar(const FSense& X,int Id,double DeltaYaw,double Vertical)
    {
        // Critically damped vertical response, independent of the planar
        // pursuit. Bank from yaw velocity and pitch from true climb rate.
        const double Gain=X.Reduced?.26:1.;
        const double Sway=Id==8?FMath::Sin(Time*2.16)*6.1+FMath::Sin(Time*4.32)*1.6:
            Id==10?FMath::Sin(Time*3.25)*4.7+FMath::Sin(Time*6.75)*2.3:
            Id==3?FMath::Sin(Time*2.5)*5.4+FMath::Sin(Time*3.7)*1.5:
            FMath::Sin(Time*1.74)*3.7+FMath::Sin(Time*5.3)*1.8;
        const double Rest=Id==4?11.:6.;
        const double Wanted=Height(Id)-Settle*Rest+Gain*(Sway+X.Joy*14-X.Wind*7.+X.Strike*9.);
        const double Spring=10.;
        const double Displacement=Offset-Wanted,Impulse=Rate+Displacement*Spring;
        const double Decay=FMath::Exp(-Spring*X.Dt);
        Offset=Wanted+(Displacement+Impulse*X.Dt)*Decay;
        Rate=(Rate-Impulse*Spring*X.Dt)*Decay;
        Offset=Bound(Offset,Height(Id)-20.,Height(Id)+17.);
        const double Angle=FMath::RadiansToDegrees(FMath::Atan2(Rate+Vertical,Speed+175.));
        const double Lean=DeltaYaw/X.Dt*.085*Bound(Speed/235.,0.,1.);
        const double Bank=Id==8?16.:Id==10?18.:Id==3?11.:23.;
        Roll=Lerp(Roll,Gain*Bound(Lean,-Bank,Bank),Weight(7.5,X.Dt));
        Pitch=Lerp(Pitch,Gain*Bound(Angle+X.Wind*7.-X.Strike*5.,-20.,20.),Weight(10.,X.Dt));
        Root=Feet+Lift(Offset);
    }

    template<class TWorld>
    bool Tick(TWorld& W,const FSense& X,int Id)
    {
        if(X.Dt<=0)return Shown;
        Time+=X.Dt;
        const double PriorZ=Feet.Z;
        const bool Previously=Placed;
        if(!Travel(W,X,Id))return false;
        const double TurnRate=Sky(Id)?328.:424.;
        const FVector Pivot=Feet+Lift(EyeHeight(Id));
        const auto Gaze=X.Focusing?X.Target-Pivot:X.Eye-Pivot;
        const double ActionHeading=Bearing(Gaze);
        const bool Alert=X.Focusing||X.Armed;
        const bool Glance=!Alert&&Calm>.69;
        const double Look=Speed>48?Bearing(Velocity):X.Yaw;
        // Settle in a three-quarter pose, returning just the head for
        // a glance instead of repeatedly swivelling the entire body.
        const double Quiet=ActionHeading+Route.Side*(X.Reduced?12.:21.+4.*FMath::Sin(Time*1.13));
        const double Goal=X.Focusing?ActionHeading:Glance?Quiet:Look;
        const double Old=Yaw;
        Yaw=Turn(Old,Goal,X.Dt,X.Focusing?650.:Glance?296.:TurnRate);
        const double Spin=Sky(Id)?0.:.017453292519943295*Wrap(Yaw-Old)*PivotRadius(Id)/X.Dt;
        const double PivotSpeed=Spin*Bound(1.-Speed/118.,0.,1.);
        Pose.Pivot=float(Bound(PivotSpeed/(Gait(Id)*4.1),-1.,1.));
        // At zero translation, a planted paw still travels around the pivot.
        // Avoid a double-speed cadence while blending into a straight run.
        const double Cycle=Bound((Speed+FMath::Abs(PivotSpeed))/Gait(Id),0.,4.1);
        Stride=FMath::Fmod(Stride+Cycle*X.Dt,1.);
        const bool Watching=X.Focusing||Glance||(!Alert&&Calm>.42);
        FaceYaw=Lerp(FaceYaw,Watching?Bound(Wrap(ActionHeading-Yaw),-36.,36.):0.,Weight(13.,X.Dt));
        FacePitch=Lerp(FacePitch,Watching?Bound(FMath::RadiansToDegrees(FMath::Atan2(Gaze.Z,Gaze.Size2D())),-25.,30.):0.,Weight(12.,X.Dt));
        if(Sky(Id))Soar(X,Id,Wrap(Yaw-Old),Previously?(Feet.Z-PriorZ)/X.Dt:0.);
        else LegsOnGround(W,X,Id);
        Pose.Id=Id;Pose.Time=float(Time);Pose.Dt=float(X.Dt);
        Pose.Speed=float(Speed);
        Pose.Stride=float(Stride);
        Pose.Move=float(Lerp(Pose.Move,Pace(Id,Speed),Weight(18.,X.Dt)));
        Pose.Settle=float(Settle);
        Pose.Distance=float((X.Eye-Root).Size());
        Pose.Yaw=float(FaceYaw);Pose.Pitch=float(FacePitch);
        Pose.Wind=X.Wind;Pose.Strike=X.Strike;
        Pose.Joy=X.Joy;Pose.Call=float(Call);
        Pose.Reduced=X.Reduced;
        Call=Bound(Call-X.Dt/.75,0.,1.);
        Low=Pose.Distance>(Low?645.f:790.f);
        Pose.Low=Low;
        const FVector Lens=Sky(Id)?Root:Pivot;
        const double Radius=Clearance(Id)+12.;
        const bool Masked=(Lens-X.Eye).Size()<Radius+68.||
            ((Alert||(X.CameraSide&&Sky(Id)))&&InSightline(Lens,X.Eye,X.Look,Radius))||W.Obscures(Lens,Radius);
        Cover=Masked?.115:Bound(Cover-X.Dt,0.,1.);
        Shown=Cover<=0;
        return Shown;
    }
};
}
