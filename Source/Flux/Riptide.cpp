#include "Riptide.h"
#include "MaelSpray.h"
#include "Field.h"
#include "MaelVisual.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace Maelstrom
{
namespace Tide
{
static bool Free(AField& F,FVector A,FVector B)
{
    return !F.GetWorld()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
}
static FVector Clip(AField& F,FVector A,FVector B)
{
    FHitResult Wall;
    if(!F.GetWorld()->LineTraceSingleByChannel(Wall,A,B,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))return B;
    return Wall.bStartPenetrating?A:FVector(Wall.ImpactPoint);
}
static FVector Direction(const FHostile& B)
{
    const auto D=(B.Lock-B.Pos).GetSafeNormal2D();
    return D.IsNearlyZero()?FRotator(0,B.Turn,0).Vector():D;
}
static FVector Side(const FHostile& B){return FVector::CrossProduct(FVector::UpVector,Direction(B));}
static FVector Floor(AField& F,FVector P,double Height)
{
    return F.Nav.OnFloor(P)+FVector(0,0,Height);
}
static bool Outlet(AField& F,const FHostile& B,int Slot)
{
    // A tentacle on the far side of a column cannot shoot through it.
    return Free(F,B.At(116),MaelVisual::Muzzle(B,Slot));
}
static FVector Lane(const FHostile& B,int Slot)
{
    const float S=Center(B.Type,Slot);
    if(B.Surge.Pattern==ECast::Trident)return B.Lock+Side(B)*S*Gap;
    if(B.Surge.Pattern==ECast::Crossfire)return B.Lock-Side(B)*S*213.;
    return B.Lock;
}
static FVector Arm(AField& F,const FHostile& B,int Slot,double Along)
{
    // The striking tide follows the floor, not the straight line under a ramp.
    const double Offset=CountBits(B.Surge.Want)>1?132.*Center(B.Type,Slot):0.;
    return Floor(F,B.Pos+Direction(B)*Along+Side(B)*Offset,42.);
}
static double Extent(const FHostile& B){return FMath::Min(1940.,FVector::Dist2D(B.Pos,B.Lock)+217.);}
static void Wake(AField& F,const FHostile& B,int Slot,double A,double Z)
{
    if(F.Sparks.Num()>=Spray::Limit)return;
    const double Distance=Extent(B);
    const int Upper=Spray::Count(Z,Distance);
    const auto Eye=F.Eye->GetComponentLocation();
    for(int Row=Spray::Count(A,Distance)+1;Row<=Upper;++Row)
    {
        const auto P=Arm(F,B,Slot,Row*Distance/Spray::Rows);
        const double R=FVector::DistSquared(Eye,P);
        if(R<117.*117.||R>4400.*4400.)continue;
        const auto Left=Side(B),Dir=Direction(B);
        for(int K=0;K<Spray::PerRow&&F.Sparks.Num()<Spray::Limit;++K)
        {
            const auto Q=Spray::Drop(Row,K,Slot);
            const FVector At=Floor(F,P+Left*Q.Side,27.+Q.Height);
            if(!Free(F,P,At))continue;
            const FVector V=Left*Q.Inward-Dir*82.+FVector::UpVector*Q.Up;
            F.Particle(At,V,FVector(Q.Width*3.1,Q.Width,Q.Width),float(Q.Life),true);
        }
    }
}
// Short bubbles curl inward as each target lights. Free only the mist
// outside the sight disk. The painted combat tells use a separate pool.
static void Intake(AField& F,const FHostile& B,int Index)
{
    const FVector P=MaelVisual::Target(B,Index);
    const FVector Eye=F.Eye->GetComponentLocation();
    if(F.Sparks.Num()>=Spray::Limit||FVector::DistSquared(Eye,P)<180.*180.||!Free(F,Eye,P))return;
    const auto Forward=(Eye-P).GetSafeNormal();
    const auto Sideways=(FVector::UpVector^Forward).GetSafeNormal(1.e-8,FVector::RightVector);
    const auto Top=Forward^Sideways;
    for(int I=0;I<6&&F.Sparks.Num()<Spray::Limit;++I)
    {
        const double Phase=I*UE_DOUBLE_PI/3.+Index*.41;
        const auto Offset=Sideways*FMath::Sin(Phase)+Top*FMath::Cos(Phase);
        const auto Start=P+Offset*(52.*B.Scale);
        if(!Free(F,P,Start))continue;
        F.Particle(Start,(Offset^Forward)*109.-Offset*71.+FVector::UpVector*86.,FVector(11,2.8,2.8),.18f,I%3!=1);
    }
}
static void Flash(AField& F,FVector P,int Cue,bool Big)
{
    F.Flare(P,Big?FLinearColor(.45f,2.94f,2.74f):FLinearColor(3.24f,1.51f,.161f),Big?158:94,.20f,1,1.77f);
    FluxWorldSound(F.GetWorld(),Cue,P,Big?.74f:.57f,5500.f);
    for(int I=0;I<(Big?14:7);++I)
    {
        const auto V=FVector(I%2?216.:361.,0,94.+I*23.).RotateAngleAxis(I*137.5,FVector::UpVector);
        F.Particle(P,V,FVector(12,4,4),.23f,true);
    }
}
static void Cancel(FHostile& B,float Reset)
{
    B.Surge.ResetCast();
    B.Wind=B.Readiness=0;
    B.Attack=FMath::Max(B.Attack,Reset);
    ++B.Pattern;
}
static bool Crack(AField& F,FHostile& B,int Slot)
{
    auto& S=B.Surge;
    if(!S.Sever(Slot))return false;
    Flash(F,MaelVisual::Target(B,Slot),B.Type==Kraken?268:276,false);
    if(S.Complete())
    {
        ++S.Interrupts;
        S.Open=Expose;
        B.Stun=FMath::Max(B.Stun,1.06f);
        B.Exposure=Expose;B.Strike=.3f;
        Cancel(B,Expose+.41f);
        F.LineOps.Feedback(F,.37f,.086f,false);
        Flash(F,B.At(148),B.Type==Kraken?269:277,true);
    }
    else
    {
        // Extra transfer time for a deliberate controller flick.
        B.WindMax+=.11f;
        B.Wind+=.11f;
        F.LineOps.Feedback(F,.18f,.053f,false);
    }
    return true;
}
static void Illuminate(AField& F,FHostile& B,float Elapsed)
{
    const int Fresh=B.Surge.Reveal(Elapsed);
    for(int I=0;I<3;++I)if(Fresh&Bit(I))Intake(F,B,I);
    if(B.Type!=Hydra)return;
    for(int I=0;I<3;++I)if(Fresh&Bit(I))
        FluxWorldSound(F.GetWorld(),272+I,MaelVisual::Target(B,I),.57f,4900.f);
}
}
static bool Room(AField& F,const FHostile& B,FVector At,double Scale)
{
    FCollisionQueryParams Q(NAME_None,false,&F);
    Q.AddIgnoredActor(B.Actor);
    const double Radius=(B.Type==Kraken?157.:144.)*Scale+9.;
    const double Top=(B.Type==Kraken?260.:220.)*Scale+9.;
    // The measuring box starts above sloping walk surfaces.
    const double Low=Radius*.31+8.;
    const FVector Half(Radius,Radius,(Top-Low)*.5);
    return !F.GetWorld()->OverlapBlockingTestByChannel(At+FVector(0,0,Low+Half.Z),FQuat::Identity,
        ECC_Pawn,FCollisionShape::MakeBox(Half),Q);
}
bool CanStrafe(AField& F,const FHostile& B,FVector Step)
{
    if(Step.IsNearlyZero()||B.Surge.Full<=0)return true;
    const auto Look=F.Nav.OnFloor(B.Pos+Step+Step.GetSafeNormal2D()*55.);
    // An off-axis boss in a tight room is allowed to leave it. Once in
    // open space, don't let an optional strafe tuck the lit arm in a wall.
    if(B.Surge.Cap<B.Surge.Full*.7f)return true;
    return Room(F,B,Look,B.Surge.Full*.72f);
}
void Fit(AField& F,FHostile& B,float Dt)
{
    auto& S=B.Surge;
    if(!MaelVisual::Bound(B))return;
    if(S.Full<=0)
    {
        S.Full=B.Scale;
        if(F.Practice&&!F.Proof.Active&&F.Vault.TrialType==B.Type)
        {
            // A selected, disposable drill should survive a borrowed opening
            // burst. A campaign or ordinary gauntlet never passes this gate.
            const auto Magic=F.P->Spell(1);
            B.Max=B.HP=FMath::Max(B.Max,8.f*F.P->DPSFor(0)+Magic.Damage*Magic.Count);
        }
    }
    if(FVector::DistSquared(B.Pos,FVector(S.ScanX,S.ScanY,S.ScanZ))>=14.*14.)
    {
        S.ScanX=B.Pos.X;S.ScanY=B.Pos.Y;S.ScanZ=B.Pos.Z;
        S.Cap=.34f;
        for(float Factor:{1.f,.9f,.8f,.72f,.64f,.56f,.48f,.40f,.32f,.26f})
        {
            const double Scale=Factor*S.Full;
            if(Room(F,B,B.Pos,Scale)){S.Cap=float(Scale);break;}
        }
    }
    const float Scale=FMath::Min(S.Cap,B.Scale+Dt*1.75f);
    if(B.Scale!=Scale)B.Actor->SetActorScale3D(FVector(Scale));
    B.Scale=Scale;
}
bool Active(const FHostile& B)
{
    return MaelVisual::Bound(B)&&B.HP>0&&B.Surge.Charging()&&B.Wind>0&&B.Surge.Travel<=0;
}
Wildhunt::FBodySample Sample(const FHostile& B,int Slot)
{
    if(Slot<3)return {B.At(35.f+43.f*Slot),(Slot==2?35.f:40.f)*B.Scale,false};
    const int I=Socket(B.Type,Slot);
    const bool Critical=Slot==3||B.Surge.Open>0||B.Surge.Marked(I);
    return {MaelVisual::Target(B,I),(Slot==3?26.f:24.f)*B.Scale,Critical};
}
bool Cut(AField& F,FHostile& B,int BodySlot)
{
    if(!Active(B))return false;
    return Tide::Crack(F,B,Socket(B.Type,BodySlot));
}
void Spell(AField& F,FHostile& B,int School)
{
    if(!Active(B))return;
    const int SocketId=B.Surge.Weave(School);
    if(SocketId>=0)Tide::Crack(F,B,SocketId);
}
void Wind(AField& F,FHostile& B)
{
    auto& S=B.Surge;
    S.Rage=B.Enraged||B.HP<B.Max*.5f;
    B.WindMax=B.Wind=S.Begin(B.Type,B.Pattern,F.P->Wave,F.HasBoss);
    Tide::Illuminate(F,B,0);
    if(B.Type==Kraken)
        FluxWorldSound(F.GetWorld(),S.Pattern==ECast::Undertow?265:264,B.At(145),.61f,5050.f);
    F.LineOps.Feedback(F,.14f,.046f,false);
}
void Change(AField& F,FHostile& B)
{
    // A phase change cannot add shots to a windup the player has already read.
    // A fresh attack picks the new pattern, with no instant half-health volley.
    if(!B.Surge.Charging())B.Surge.Rage=true;
    Tide::Flash(F,B.At(112),B.Type==Kraken?270:278,true);
}
void Death(AField& F,FHostile& B)
{
    B.Surge.ResetCast();
    B.Surge.Open=0;
    Tide::Flash(F,B.At(111),B.Type==Kraken?271:279,true);
    for(int I=0;I<3;++I)F.Burst(MaelVisual::Target(B,I),6,true);
}
namespace Tide
{
static bool ValidFloor(AField& F,const FHostile& B,FVector Point)
{
    const auto P=Floor(F,Point,82.);
    if(!F.Nav.Walkable(P)||!Free(F,B.At(128),P))return false;
    const auto Pillar=P+FVector(0,0,97.);
    return Free(F,Pillar,P-FVector(0,0,63.));
}
static void Ripple(AField& F,FHostile& B,FVector Target,float Radius,float Power,float Delay)
{
    if(!ValidFloor(F,B,Target)){++B.Surge.Denied;return;}
    F.Zone(Floor(F,Target,68.),Radius,Power,Delay);
    F.Zones.Last().BossStrike=true;
    ++B.Surge.Salvos;
}
static bool Emit(AField& F,FHostile& B,int I,FVector Target,float Speed,float Power)
{
    const auto From=MaelVisual::Muzzle(B,I);
    // If the anatomical tip clips a wall or the locked point is covered,
    // that part of the volley is lost; never respawn bolts beyond cover.
    if(!Outlet(F,B,I)||!Free(F,From,Target)||FVector::DistSquared(From,Target)<225.*225.)
    {++B.Surge.Denied;return false;}
    F.Bolt(From,Target,Speed,Power);F.Bolts.Last().BossStrike=true;++B.Surge.Salvos;return true;
}
static void Blade(AField& F,FHostile& B,float Dt)
{
    auto& S=B.Surge;
    const double Old=Reach(Stroke-S.Travel,Extent(B));
    S.Travel=FMath::Max(S.Travel-Dt,0.f);
    const double X=Reach(Stroke-S.Travel,Extent(B));
    const FVector Player=F.GetActorLocation();
    const auto D=Direction(B),L=Side(B);
    for(int I=0;I<2;++I)if(S.Primed&Bit(I))
    {
        const auto Start=Arm(F,B,I,Old);
        const auto End=Arm(F,B,I,X);
        if(!F.Nav.Walkable(End)||!Free(F,Start,End)||!Free(F,B.At(116),End))
        {
            S.Primed&=~Bit(I);++S.Denied;
            continue;
        }
        Wake(F,B,I,Old,X);
        const auto Delta=Player-Arm(F,B,I,0.);
        if(!S.Spent&&Cross(Old,X,Delta|D,Delta|L,Player.Z-Highline::Floor(F.Nav.Spans,Player))&&
           Free(F,End,Player)&&Free(F,B.At(116),Player))
        {
            S.Spent=1;
            if(F.Evade<=0){F.TakeHit(F.HasBoss?19.f:13.f,true,{ImpactCue::EKind::Pattern,Start-End});++S.Contacts;}
        }
    }
    if(!S.Primed||S.Travel<=0)
    {
        S.ResetCast();
        B.Attack=FMath::Max(.65f,B.Attack);
    }
}
}
void Fire(AField& F,FHostile& B)
{
    auto& S=B.Surge;
    const int Live=S.Want&~S.Broken;
    const bool Strong=S.Deep&&S.Rage;
    const bool Early=!F.HasBoss||F.P->Wave<9;
    B.Readiness=B.Wind=0;
    B.Attack=Early?1.67f:S.Rage?1.18f:1.48f;
    ++B.Pattern;
    S.Raise=1.f;
    S.Charge=0;
    const auto D=Tide::Direction(B),Across=Tide::Side(B);
    const FVector Here=F.GetActorLocation();
    if(S.Pattern==ECast::Lash)
    {
        S.Primed=Live;
        for(int I=0;I<2;++I)if((Live&Bit(I))&&!Tide::Outlet(F,B,I))S.Primed&=~Bit(I);
        if(S.Primed)
        {
            S.Travel=Stroke;S.Lit=0;
            B.Attack+=Stroke;
            FluxWorldSound(F.GetWorld(),266,B.At(86),.61f,5300.f);
            return;
        }
    }
    else if(S.Pattern==ECast::Undertow)
    {
        // Preserve the gravity strike, lock the five cross pools at tell
        // start and make the pull contingent on both coils still working.
        int Open=Live;
        for(int I=0;I<2;++I)if((Live&Bit(I))&&!Tide::Outlet(F,B,I))Open&=~Bit(I);
        if(Open==3)
        {
            const double Range=FVector::Dist2D(Here,B.Lock);
            if(F.Evade<=0&&F.Slide<=0&&!F.Slip.Traveling()&&Range<492.&&
               F.GetCharacterMovement()->IsMovingOnGround()&&Tide::Free(F,B.At(128),Here))
            {
                const auto Pull=(B.Pos-Here).GetSafeNormal2D();
                if(F.Nav.Walkable(Here+Pull*103.)&&Tide::Free(F,Here,Here+Pull*103.))
                    F.LaunchCharacter(Pull*(Strong?491.:386.)+FVector(0,0,63.),false,false);
            }
            Tide::Ripple(F,B,B.Lock,192,Early?14:18,1.14f);
        }
        for(int I=0;I<2;++I)if(Open&Bit(I))
        {
            const double Side=Center(Kraken,I);
            for(int J=1;J<=2;++J)
                Tide::Ripple(F,B,B.Lock+D*(Side*J*372.),183,Early?14:18,1.17f+J*.16f);
        }
        FluxWorldSound(F.GetWorld(),267,B.At(83),.71f,5590.f);
    }
    else if(S.Pattern==ECast::Ripples)
    {
        const int I=Live&1?0:1;
        if(Tide::Outlet(F,B,I))
        {
            Tide::Ripple(F,B,B.Lock,235,Early?16:20,1.02f);
            for(int K=0;K<(Strong?4:2);++K)
            {
                const FVector Point=B.Lock+(K%2?Across:D).RotateAngleAxis(K>=2?180.:0.,FVector::UpVector)*Center(Kraken,I)*515.;
                Tide::Ripple(F,B,Point,189,Early?13:18,1.19f+K*.145f);
            }
            Tide::Emit(F,B,I,B.Lock,817,11);
            FluxWorldSound(F.GetWorld(),266,B.At(87),.54f,4910.f);
        }
    }
    else
    {
        const bool Fan=S.Pattern==ECast::Trident;
        const bool Wall=S.Pattern==ECast::Chorus;
        for(int I=0;I<3;++I)if(Live&Bit(I))
        {
            const auto Target=Tide::Lane(B,I);
            const int Success=B.Surge.Salvos;
            if(Wall)
            {
                for(int K=-1;K<=1;++K)
                {
                    const FVector Point=B.Lock+D*(K*482.)+Across*(Center(Hydra,I)*Gap);
                    if(Tide::Outlet(F,B,I))Tide::Ripple(F,B,Point,177,Early?13:17,1.17f+K*.17f);
                }
            }
            else
            {
                // Trident preserves its three distinct speeds and a safe
                // channel on a severed head. Crossfire aims diagonally, with
                // no retarget after lock and no instant close-range release.
                for(int J=0;J<(Strong?3:2);++J)
                    Tide::Emit(F,B,I,Target,610.f+280.f*J,Early?9.f:12.f);
                if(Fan&&S.Salvos!=Success)
                    Tide::Ripple(F,B,Target,158,Early?14:18,1.18f+.13f*FMath::Abs(I-1));
            }
            if(S.Salvos!=Success)F.Burst(MaelVisual::Muzzle(B,I),4,true);
        }
        FluxWorldSound(F.GetWorld(),275,B.At(135),.72f,5200.f);
    }
    S.ResetCast();
}

void Update(AField& F,FHostile& B,float Dt)
{
    auto& S=B.Surge;
    S.Beat+=Dt;
    S.Open=FMath::Max(0.f,S.Open-Dt);
    S.Struck=FMath::Max(0.f,S.Struck-Dt);
    S.Raise=FMath::Max(0.f,S.Raise-Dt*2.5f);
    if(!S.Charging())return;
    if(B.Stun>.155f||B.Disrupt>0)
    {
        Tide::Cancel(B,B.Stun+.85f);
        return;
    }
    if(S.Travel>0){Tide::Blade(F,B,Dt);return;}
    // Other systems may cancel a windup without calling EnemyAttack.
    if(B.Wind<=0){Tide::Cancel(B,.74f);return;}
    S.Charge=FMath::Clamp(1.f-B.Wind/B.WindMax,0.f,1.f);
    Tide::Illuminate(F,B,B.WindMax-B.Wind);
}
FString Hint(const FHostile& B)
{
    const auto& S=B.Surge;
    if(S.Travel>0)return TEXT("RIPTIDE    /    jump the running crest");
    if(S.Open>0)return FString::Printf(TEXT("EXPOSED    /    +30%% shots   %.1fs"),S.Open);
    if(!S.Charging())
        return B.Type==Kraken?TEXT("Shoot lit coils or pair two spell schools"):TEXT("Shoot lit heads or pair two spell schools");
    if(S.Schools&&!S.SpellUsed&&S.First()>=0)return TEXT("Another spell school breaks one light");
    switch(S.Pattern)
    {
        case ECast::Undertow:return S.Broken?TEXT("PULL BROKEN    /    move off the remaining line"):TEXT("UNDERTOW    /    cut either coil to stop the pull");
        case ECast::Lash:return TEXT("LASH    /    shoot a coil or jump the wave");
        case ECast::Ripples:return TEXT("BREAKERS    /    cut the coil or sidestep");
        case ECast::Trident:return S.Broken?TEXT("TRIDENT    /    cross in the missing lane"):TEXT("TRIDENT    /    shoot a head to clear a lane");
        case ECast::Crossfire:return TEXT("CROSSFIRE    /    break a head or move wide");
        case ECast::Chorus:return TEXT("CHORUS    /    move across the teeth");
        default:return FString();
    }
}
// The shared strip pool keeps gameplay tells available even with a full
// cosmetic particle budget. Paired chevrons converge on each live joint.
void Show(AField& F,const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line)
{
    if(!B.Mael||B.HP<=0||!IsValid(B.Actor)||B.Actor->IsHidden())return;
    const auto& S=B.Surge;
    if(!S.Charging())return;
    const auto Eye=F.Eye->GetComponentLocation(),Across=Tide::Side(B),D=Tide::Direction(B);
    const auto Up=FVector::UpVector;
    for(int I=0;I<3;++I)if(S.Marked(I)&&Active(B))
    {
        const auto P=MaelVisual::Target(B,I),To=(Eye-P).GetSafeNormal();
        if(Tide::Free(F,Eye,P)&&F.Squad.PanelHit(Eye,-To,float(FVector::Dist(P,Eye)))<0)
        {
            const auto X=FVector::CrossProduct(To,Up).GetSafeNormal(),Y=FVector::CrossProduct(X,To);
            const double R=(32.-6.5*S.Charge)*B.Scale;
            for(int K:{-1,1})
            {
                const auto Tip=P+X*(K*R)+To*16.;
                for(int L:{-1,1})
                {
                    const auto Base=Tip+X*(K*R*.27)+Y*(L*R*.29);
                    Line(Tip-To*4.,Base-To*4.,7,6);
                    Line(Tip,Base,0,3.2);
                }
            }
        }
        if(!Tide::Outlet(F,B,I))continue;
        const auto M=MaelVisual::Muzzle(B,I);
        if(B.Type==Hydra&&S.Pattern!=ECast::Chorus)
        {
            const auto End=Tide::Clip(F,M,Tide::Lane(B,I));
            const auto G=End-M;
            Line(M,End,2,1.2+S.Charge*1.2);
            for(int K=0;K<4;++K)
            {
                const double T=(K+FMath::Fmod(S.Beat*2.,1.))*.232;
                Line(M+G*T,M+G*(T+.042),0,3.7);
            }
        }
        else if(S.Pattern!=ECast::Lash)
        {
            const auto From=S.Pattern==ECast::Undertow?B.Lock+D*(Center(B.Type,I)*372.):
                S.Pattern==ECast::Chorus?B.Lock+Across*(Center(B.Type,I)*Gap):B.Lock;
            const auto A=Tide::Floor(F,From,16.);
            if(!Tide::ValidFloor(F,B,A))continue;
            Line(M,Tide::Clip(F,M,A),1,1.44);
            for(int J=0;J<6;++J)
            {
                const auto Offset=FVector(177.-S.Charge*29.,0,0).RotateAngleAxis(60*J+S.Beat*32.,Up);
                Line(A+Offset,A+Offset.RotateAngleAxis(35.,Up),2,5.);
            }
            if(S.Pattern==ECast::Undertow||S.Pattern==ECast::Chorus)
            {
                const double DX=S.Pattern==ECast::Chorus?482.:Center(B.Type,I)*372.;
                const auto End=Tide::Floor(F,A+D*DX,16.);
                Line(A,Tide::Clip(F,A,End),2,4);
                if(S.Pattern==ECast::Chorus||!S.Broken)Line(A,Tide::Clip(F,A,Tide::Floor(F,A-D*DX,16.)),2,4);
            }
        }
    }
    if(S.Pattern!=ECast::Lash)return;
    const double ReachCm=Tide::Extent(B);
    for(int I=0;I<2;++I)if(S.Travel>0?(S.Primed&Bit(I))!=0:S.Marked(I)&&Active(B))
    {
        const auto X=Reach(Stroke-S.Travel,ReachCm);
        const auto Edge=Across*HalfBlade;
        FVector Start=Tide::Arm(F,B,I,0.);
        for(int J=1;J<=7;++J)
        {
            const auto End=Tide::Arm(F,B,I,ReachCm*J/7.);
            const auto Stop=Tide::Clip(F,Start,End);
            for(int K:{-1,1})Line(Start+Edge*K-Up*32.,Stop+Edge*K-Up*32.,S.Travel>0?2:0,3.);
            if(!Stop.Equals(End,.5))break;
            Start=End;
        }
        if(S.Travel<=0)continue;
        const auto Front=Tide::Arm(F,B,I,X);
        Line(Front-Edge,Front+Edge,2,14.);
        for(int K:{-1,1})
        {
            const auto Spur=Front+Edge*K;
            Line(Spur,Spur-D*88.+Up*49.,0,8);
            Line(Spur-D*88.+Up*49.,Front-D*117.+Up*29.,1,5);
        }
    }
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaelSprayCheck,"Flux.Maelstrom.Spray",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FMaelSprayCheck::RunTest(const FString&)
{
    TestTrue(TEXT("Crest density and authored bounds at 20 through 240 Hz"),Maelstrom::Spray::Check());
    return !HasAnyErrors();
}
#endif
