#include "Airware.h"
#include "Field.h"
#include "FluxRibbons.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Airware
{
namespace Filament
{
    constexpr int Jet=0,Brake=1,Lift=2;
    constexpr int Copper=0,Ice=1,Orchid=3,Jade=4;
    constexpr double Circle=6.283185307179586;
    static double Unit(double X){return FMath::Clamp(X,0.,1.);}
    static double Ease(double X){const double V=Unit(X);return V*V*(3.-2.*V);}
    static bool Enabled(AField& F,int Spec)
    {
        static const bool Off=FParse::Param(FCommandLine::Get(),TEXT("ClassicAirware"))||
                              FParse::Param(FCommandLine::Get(),TEXT("nullrhi"));
        return !Off&&Spec>=Jet&&Spec<=Lift&&F.Eye&&F.Ready&&!F.Menu&&!F.Chart&&!F.Dead&&!F.Clear&&F.Wait<=0&&
               F.OutputCab.Applied.Flash>25&&F.GetWorld()&&F.Paints.Num()>=FFluxPen::Tones;
    }
    static bool Quiet(AField& F){return F.Tune[6]<.5f||F.OutputCab.Applied.Flash<100;}
    static bool Room(const FFluxPen& Pen)
    {
        // Never fill the pen ahead of a combat cue. Forecasts draw in pass zero.
        return Pen.Count<=FFluxPen::Limit-192;
    }
    static bool Room(const FFluxRibbons& Batch)
    {
        return Batch.Pulses.Num()<FFluxRibbons::MaxPulses-6;
    }

    // These streaks occupy the outside edges of the *actual* lens. They are
    // triangles in the world, so close walls, railings and the weapon occlude
    // them. No post-process, unbounded trails or camera shake.
    static void Air(FFluxPen& Pen,const FFluxPulse& P,double)
    {
        if(!Room(Pen))return;
        const double T=P.Phase;
        const double Wake=Ease((T+.018)/.15)*(1.-Ease((T-.42)/.56));
        if(Wake<=.025)return;
        const double Height=P.Width;
        const FVector Up=(P.A^P.B).GetSafeNormal();
        auto Place=[&](double X,double Y,double Depth)
        {
            return Pen.Eye+Depth*(P.A+P.B*X+Up*(Y*Height));
        };
        const double W=Height*Wake;
        const int Primary=P.Family==Jet?Copper:P.Family==Brake?Jade:Orchid;
        const double Bias=P.Event*.01;
        for(int Side:{-1,1})
        {
            const double Weight=P.Family==Jet?1.-.35*Unit(Bias*Side):1.;
            const double Travel=1.-(1.-T)*(1.-T);
            const double R=Side;
            if(P.Family==Jet)
            {
                // A pair of scoops and a shorter hot jet, strongest on the exhaust side.
                for(int J=0;J<3;++J)
                {
                    const double Y=.40-J*.372+.084*R;
                    auto Trail=[&](double V)
                    {
                        const double X=.702+.055*J+.101*Travel+.212*V;
                        return Place(R*X,Y+(.16-J*.17)*V+.06*V*V-.37*Travel,67.+V*9.);
                    };
                    FVector Last=Trail(0);
                    for(int K=1;K<=4;++K)
                    {
                        const FVector Next=Trail(K*.25);
                        Pen.Line(J==1?Ice:Primary,Last,Next,W*Weight*(J==1?.249:.424)*(1.24-.211*K),K==4?.06:.83);
                        Last=Next;
                    }
                }
                // Two machined shock diamonds split into chevrons in the wake.
                const double Middle=.028+.084*R-.37*Travel;
                for(int K=0;K<2;++K)
                {
                    const double X=R*(.694+.054*K+.071*Travel);
                    const FVector Tip=Place(X,Middle,68.);
                    const double Thick=W*Weight*(K==0?.399:.251);
                    Pen.Line(Copper,Tip,Place(X+R*.039,Middle+.086,68.),Thick,.34);
                    Pen.Line(Copper,Tip,Place(X+R*.039,Middle-.086,68.),Thick,.34);
                }
                for(int N=0;N<4;++N)
                {
                    const double U=Unit(1.4*T-.103*N);
                    const double X=R*(.804+.046*N+.11*U);
                    const double Y=.23-.218*N-.16*U*U;
                    Pen.Line(Primary,Place(X,Y,74),Place(X+.028*R,Y-.023,74),W*.33*Weight,.13);
                }
            }
            else if(P.Family==Brake)
            {
                // Two scalloped fins flex upward as the brakes take load.
                for(int J=0;J<2;++J)
                {
                    auto Fin=[&](double V)
                    {
                        const double Crest=FMath::Sin(V*3.14159265359);
                        return Place(R*(.699+.32*V+.042*J+.086*Travel),
                                     -.76+.712*Travel+.29*V+.174*Crest-.163*J,74.-8.*Crest);
                    };
                    FVector Last=Fin(0.);
                    for(int K=1;K<=7;++K)
                    {
                        const FVector Next=Fin(K/7.);
                        const double Width=W*(J?.24:.34)*(.5+.52*FMath::Sin((K-.5)*Circle/14.));
                        Pen.Line(J?Ice:Primary,Last,Next,Width,K==7?.1:1.);
                        Last=Next;
                    }
                }
                const double X=R*(.805+.092*Travel),Y=-.318+.708*Travel;
                const FVector H=Place(X,Y,72);
                const FVector A=Place(X+.023,Y,72)-H,B=Place(X,Y+.064,72)-H;
                Pen.Line(Jade,H-A,H+A,W*.356,1.);
                Pen.Line(Jade,H-B,H+B,W*.356,1.);
                for(int N=0;N<3;++N)
                {
                    const double V=.21*N+.31*Travel;
                    const double Y0=-.52+.47*Travel+V;
                    const double X0=R*(.868+.04*N);
                    Pen.Line(Ice,Place(X0,Y0,70),Place(X0+.016*R,Y0+.067,70),W*.24,.12);
                }
            }
            else
            {
                // Crossing helices run against the climb, then release the two hollow gems.
                const double Center=.68-1.35*Travel;
                for(int J=0;J<2;++J)
                {
                    auto Helix=[&](double V)
                    {
                        const double A=V*4.8+J*3.14159265359+T*2.4+.57*Side;
                        return Place(R*(.867+.105*FMath::Cos(A)),Center+.65*(V-.5),73.+8.*FMath::Sin(A));
                    };
                    FVector Last=Helix(0.);
                    for(int K=1;K<=8;++K)
                    {
                        const FVector Next=Helix(.125*K);
                        Pen.Line(J?Ice:Primary,Last,Next,W*(J?.19:.297)*(1.14-.088*K),K==8?.09:.91);
                        Last=Next;
                    }
                }
                const double X=R*(.692+.019*T),Y=Center+.07;
                const FVector Gem=Place(X,Y,70),A=Place(X+.027,Y,70)-Gem,B=Place(X,Y+.094,70)-Gem;
                Pen.Line(Orchid,Gem-A,Gem+B,.225*W,.64);
                Pen.Line(Ice,Gem+B,Gem+A,.167*W,.74);
                Pen.Line(Ice,Gem+A,Gem-B,.146*W,.4);
                Pen.Line(Orchid,Gem-B,Gem-A,.198*W,1.3);
            }
        }
    }

    // The secondary wake stays at the point of impulse, in centimetres. It
    // cannot follow the player through a jump pad or teleport. Ground axes
    // use the measured surface normal, not the camera pitch.
    static void Wake(FFluxPen& Pen,const FFluxPulse& P,double T)
    {
        if(!Room(Pen))return;
        const bool Floor=P.Event!=0;
        const bool Soft=P.Width<.5;
        const FVector N=Floor?P.B:FVector::UpVector;
        const FVector Dir=Floor?FFluxPen::Radial(P.Phase):P.B;
        const FVector R=(N^Dir).GetSafeNormal(),D=R^N;
        const double Scale=P.Width*(1.-Ease((T-.35)/.64));
        const double Lifted=4.*T*(1.-T);
        const double V=T*(2.-T);
        const FVector O=P.A;
        auto Spur=[&](double A){return D*FMath::Cos(A)+R*FMath::Sin(A);};
        const int Main=P.Family==Jet?Copper:P.Family==Brake?Jade:Orchid;
        if(Soft)
        {
            // No moving field or travelling particles for reduced flash or motion.
            for(int S:{-1,1})
            {
                const FVector Anchor=O+R*(43.*S);
                Pen.Line(Main,Anchor-D*12.,Anchor+D*8.,Scale*1.22,.45);
                Pen.Line(Main,Anchor+D*8.,Anchor+R*(5.*S)+D*14.,Scale*.74,.23);
            }
            return;
        }
        if(P.Family==Jet)
        {
            for(int S:{-1,1})
            {
                if(Floor)
                {
                    for(int J=0;J<2;++J)
                    {
                        const double Radius=29.+V*(86.-22.*J);
                        const double Angle=S*(.29+.53*V+J*.23);
                        Pen.Arc(J?Ice:Copper,O,D*Radius,R*Radius,Angle,S*1.48,7,Scale*(J?.44:.82));
                    }
                }
                else
                {
                    for(int J=0;J<3;++J)
                    {
                        const FVector Port=O+R*(S*(19.+J*5.));
                        auto Vent=[&](double U)
                        {
                            const double Q=.08+.58*V+U*.61;
                            return Port-D*((119.-17.*J)*Q)+R*(S*(J+1)*13.*Q*Q)-N*((52.+12.*J)*Q);
                        };
                        FVector Last=Vent(0);
                        for(int K=1;K<=4;++K)
                        {
                            const FVector Next=Vent(.25*K);
                            Pen.Line(J==1?Ice:Copper,Last,Next,Scale*(1.18-.21*K),K==4?.12:.72);
                            Last=Next;
                        }
                    }
                }
            }
        }
        else if(P.Family==Brake)
        {
            for(int J=0;J<4;++J)
            {
                const double A=(J+.5)*Circle*.25+.21*V;
                auto Petal=[&](double U)
                {
                    const double Bend=FMath::Sin(3.14159265359*U);
                    const double Radius=Floor?29.+(61.+29.*Bend)*V:47.+18.*V+39.*Bend;
                    const double Z=Floor?Lifted*(4.+Bend*11.):14.-17.*V-63.*Bend;
                    return O+Spur(A+1.27*(U-.5))*Radius+N*Z;
                };
                FVector Last=Petal(0.);
                for(int K=1;K<=7;++K)
                {
                    const FVector Next=Petal(K/7.);
                    Pen.Line(K==4?Ice:Jade,Last,Next,Scale*(K==4?.95:.58),K==7?.17:1.);
                    Last=Next;
                }
                const FVector Cap=Petal(.5);
                Pen.Line(Jade,Cap,Cap+Spur(A)*(7.+11.*V)+N*Lifted*9.,Scale*.62,.08);
            }
        }
        else
        {
            for(int J=0;J<3;++J)
            {
                const double A=J*Circle/3.+1.6*V;
                auto Spiral=[&](double U)
                {
                    const double Radius=Floor?25.+V*(104.-57.*U):42.+(58.-32.*U)*V;
                    const double Z=Floor?Lifted*(3.+18.*U):-68.*V+62.*U-19.;
                    return O+Spur(A+1.91*U)*Radius+N*Z;
                };
                FVector Last=Spiral(0);
                for(int K=1;K<=9;++K)
                {
                    const FVector Next=Spiral(K/9.);
                    Pen.Line(K>=8?Ice:Orchid,Last,Next,Scale*(1.05-.057*K),K==9?.14:.93);
                    Last=Next;
                }
                Pen.Line(Ice,Last+N*4.,Last+N*(9.+15.*Lifted),Scale*.88,.12);
            }
        }
        // Eight independent chips ride the wave. Deterministic angular spacing
        // and ballistic lift avoid consuming the shot/reward random streams.
        for(int J=0;J<8;++J)
        {
            const double A=J*2.39996323+P.Family+.4*V;
            const double Stagger=J*.028;
            if(T<Stagger)continue;
            const double U=Unit((T-Stagger)/(1.-Stagger));
            const double Z=Floor?(61.+J*8.)*U*(1.-U):(-23.-U*(37.+J*3.));
            const FVector Axis=Spur(A);
            const FVector Point=O+Axis*(40.+(43.+(J%4)*15.)*U)+N*Z;
            const FVector Tail=Axis*(3.+(J%3))+N*(Floor?3.-5.*U:-5.);
            Pen.Line(J%3?Main:Ice,Point,Point+Tail,Scale*(.81+.06*(J%3)),.09);
        }
    }

    static void Discard(FFluxRibbons& Batch)
    {
        Batch.Pulses.RemoveAll([](const FFluxPulse& P){return P.Shape==Air||P.Shape==Wake;});
    }
    static FVector Foot(AField& F)
    {
        return F.GetActorLocation()-FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    }
    static FVector Direction(AField& F,FVector Velocity)
    {
        FVector Heading=Velocity.GetSafeNormal2D();
        if(Heading.IsNearlyZero())Heading=FFluxPen::Radial(FMath::DegreesToRadians(F.GetControlRotation().Yaw));
        return Heading;
    }
}

void Launch(AField& F,int Spec,FVector Velocity)
{
    using namespace Filament;
    Discard(F.Ribbons);
    if(!Enabled(F,Spec)||!Room(F.Ribbons)||Velocity.ContainsNaN())return;
    const FVector Origin=Foot(F)+FVector(0,0,12);
    const FVector H=Direction(F,Velocity);
    const bool Soft=Quiet(F);
    F.Ribbons.Queue(Wake,0,Spec,Origin,H,Soft?.135:.43,0.,0,Soft?.39:1.);
    if(Soft||F.Aim>.2f||F.Motes.Busy()>=5)return;
    // A single non-priority accent, behind the movement and below the boots.
    // Keep it out of the player's line of fire when looking down.
    const FVector Point=Origin-H*72.-FVector::UpVector*64.;
    const FVector Ray=Point-F.Eye->GetComponentLocation();
    const FVector View=F.GetControlRotation().Vector();
    const double Dot=Ray|View;
    if(Dot<=0.||Dot*Dot>.60*Ray.SizeSquared()||Ray.SizeSquared()<180.*180.)return;
    if(F.GetWorld()->LineTraceTestByChannel(Origin,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return;
    const auto Cue=Spec==Jet?AetherFX::ECue::Skip:Spec==Brake?AetherFX::ECue::Thorn:AetherFX::ECue::Mote;
    F.Motes.Emit(F,Cue,Point,(-H-FVector::UpVector).GetSafeNormal());
}

void Land(AField& F,int Spec)
{
    using namespace Filament;
    Discard(F.Ribbons);
    if(!Enabled(F,Spec)||!Room(F.Ribbons))return;
    const FVector Sole=Foot(F);
    FHitResult Surface;
    if(!F.GetWorld()->LineTraceSingleByChannel(Surface,Sole+FVector(0,0,26),Sole-FVector(0,0,43),
        ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))||Surface.ImpactNormal.Z<.6)return;
    const FVector N=Surface.ImpactNormal.GetSafeNormal();
    const FVector D=Direction(F,F.GetVelocity());
    const bool Soft=Quiet(F);
    F.Ribbons.Queue(Wake,1,Spec,Surface.ImpactPoint+N*3.2,N,Soft?.15:Spec==Brake?.42:.34,
                    FMath::Atan2(D.Y,D.X),0,Soft?.42:.96);
}

void Step(AField& F,int Spec,float Since,float Dt)
{
    using namespace Filament;
    if(!Enabled(F,Spec)||Quiet(F)||F.Aim>.20f||Since<0||Since>=.42f||
       !FMath::IsFinite(Since)||!FMath::IsFinite(Dt)||Dt<=0.f)return;
    if(!Room(F.Ribbons))return;
    auto* Start=F.Ribbons.Pulses.FindByPredicate([](const FFluxPulse& P){return P.Shape==Wake;});
    if(!Start||Start->Family!=Spec||Start->Event||Start->Width<.5)return;
    const double Fov=F.Eye->FieldOfView;
    if(!FMath::IsFinite(Fov)||Fov<72.||Fov>119.)return;
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!PC)return;
    int32 W=0,H=0;
    PC->GetViewportSize(W,H);
    if(W<=0||H<=0)return;
    const double Screen=double(W)/H;
    const double Aspect=F.Eye->AspectRatio;
    if(!(Aspect>.5&&Aspect<4.)||Screen<.94||Screen>3.35)return;
    const auto* Player=PC->GetLocalPlayer();
    const auto Axis=F.Eye->bOverrideAspectRatioAxisConstraint?F.Eye->AspectRatioAxisConstraint.GetValue():
        Player?Player->AspectRatioAxisConstraint.GetValue():AspectRatio_MaintainYFOV;
    const bool Fixed=F.Eye->bConstrainAspectRatio;
    const bool X=Fixed||Axis==AspectRatio_MaintainXFOV||(Axis==AspectRatio_MajorAxisFOV&&W>H);
    const double Lens=FMath::Tan(FMath::DegreesToRadians(Fov*.5));
    const double Vertical=Lens/(X&&!Fixed?Screen:Aspect);
    const double Horizontal=Vertical*(Fixed?Aspect:Screen);
    const auto Look=F.GetControlRotation();
    const FVector Forward=Look.Vector();
    const FVector Right=Look.RotateVector(FVector::RightVector);
    const int32 Bias=FMath::RoundToInt(float(100.*(Start->B|Right)));
    // One disposable record, below forecast priority. The life is shorter
    // than the tick so a missed frame never leaves a frozen camera streak.
    const double Duration=FMath::Min(.022,.61*double(Dt));
    const double Phase=Since/.42;
    if(auto* Existing=F.Ribbons.Pulses.FindByPredicate([](const FFluxPulse& P){return P.Shape==Air;}))
    {
        *Existing={Air,Forward,Right*Horizontal,0.,Duration,Phase,Bias,Spec,0,Vertical};
    }
    else F.Ribbons.Queue(Air,Bias,Spec,Forward,Right*Horizontal,Duration,Phase,0,Vertical);
}
}
