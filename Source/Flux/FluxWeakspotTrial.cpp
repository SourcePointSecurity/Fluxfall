#include "FluxWeakspot.h"

#if !UE_BUILD_SHIPPING
#include "FieldContacts.h"
#include "ShotCredit.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"

namespace FluxWeakspot
{
// Use the same isolated test campaign and species injection as the moving
// windup replay. The sky lane gives the side and rear probes clear space.
// A second lane fires from the real camera into posed enemies at combat height.
struct FReplay
{
    int Shapes=0,Segments=0,Flanks=0,Front=0,Blocks=0,Deflect=0;
    int Input=0,Casts=0,Launches=0,Strikes=0,Checks=0;
    int Kind=0,Frame=0,Slot=0;
    bool Run(AField& F,FHostile& B,int Current)
    {
        auto& P=*F.P;
        auto& U=B.Maneuver;
        Kind=Current;
        TGuardValue<float> ActiveSector(F.Wait,0.f);
        const auto Start=B.Pos;
        const auto Lift=B.Lift;
        const auto Yaw=B.Turn;
        const auto K=U.Kind;
        auto Test=[&](bool OK,const TCHAR* Msg){
            ++Checks;
            if(!OK)UE_LOG(LogTemp,Error,TEXT("Weakspot FAIL %s kind=%d pose=%d slot=%d count=%d"),
                Msg,Kind,Frame,Slot,Checks);
            return OK;
        };
        if(!Test(F.TrialMode&&F.Test&&F.Bots.Num()==1&&U.Custom()&&B.HP>=10000&&!P.SaveRevision(),TEXT("fixture")))return false;
        for(Frame=0;Frame<=12;++Frame){
            U.Fold=FluxLife::Machine(K)?Frame/12.f:0.f;
            U.Elapsed=Frame*.123f;
            B.Pos=Start+FVector(FMath::Sin(Frame*.4)*31.,FMath::Cos(Frame*.9)*86.,1300.);
            B.Lift=Lift+FMath::Sin(Frame*.21f)*79.f;
            B.Strafe=FMath::Cos(Frame*1.2f);
            B.Turn=Yaw+Frame*24.f;
            B.Wind=.61f;B.WindMax=1.f;B.Lock=B.At(102)+FRotator(0,B.Turn,0).Vector()*740.;
            FluxLife::Flight(F,B,0.f,230.f);
            const auto Axis=FRotator(0,B.Turn,0).Vector();
            const auto Across=FVector::CrossProduct(FVector::UpVector,Axis);
            const auto Lens=Wildhunt::Aim(B),Body=Wildhunt::Body(B);
            if(!Test(Center(B,120).Equals(Body,.001)&&ChainOrigin(B,Lens).Equals(Body,.001),TEXT("secondary anchor")))return false;
            for(Slot=0;Slot<Wildhunt::SampleCount(B);++Slot){
                const auto Shape=Wildhunt::Sample(B,Slot);
                ++Shapes;
                const FVector Normal=Slot==3?Axis:Slot==0?-Axis:Slot==1?FVector::UpVector:
                    FVector::DotProduct(Shape.Center-Body,Across)>0?Across:-Across;
                const FVector From=Shape.Center+Normal*360.;
                for(const double Padding:{0.,5.,9.,14.}){
                    const auto Touch=Trace(F,B,From,-Normal,360.,Padding);
                    const auto Other=Nightglass::Projectile::Query(F,From,Shape.Center,Padding);
                    if(!Test(Touch.Slot>=0&&Other.Kind==Nightglass::Projectile::EKind::Enemy&&
                        Other.Index==0&&Other.Slot==Touch.Slot&&Other.Critical==Touch.Critical&&
                        FMath::Abs(Touch.Travel-Other.Travel)<.002,TEXT("cast family agreement")))return false;
                    if(!Test(Touch.Travel>0&&Trace(F,B,From,-Normal,Touch.Travel-.05,Padding).Slot<0,TEXT("clipped segment")))return false;
                    if(!Test(Touch.Critical==(Touch.Slot==3),TEXT("one critical shape")))return false;
                    ++Segments;
                    if(!Padding&&Slot==3&&Touch.Critical)++Front;
                    if(FluxLife::Winged(K)&&(Slot==4||Slot==5)){
                        if(!Test(Touch.Slot==Slot&&!Touch.Critical,TEXT("outer wing interception")))return false;
                        ++Flanks;
                    }
                }
            }
            const auto Rear=Body-Axis*330.;
            if(!Test(!Trace(F,B,Rear,(Lens-Rear).GetSafeNormal(),(Lens-Rear).Size()+1.).Critical&&
               Guide(F,B,Rear).Equals(Body,.005),TEXT("rear body occlusion")))return false;
            ++Blocks;
            auto& Plate=F.Squad.Panel;
            // A prism panel is live only while both the owner and its ward
            // exist. Keep the second identity in the isolated fixture.
            Plate.Owner=&F;Plate.Ward=B.Actor;Plate.Life=Plate.HP=Plate.Max=11;
            const auto Radius=Wildhunt::Sample(B,3).Radius;
            Plate.Center=Lens+Axis*(.5*Radius);Plate.Normal=Axis;Plate.Right=Across;
            const auto PanelStart=Lens+Axis*230.;
            const auto Limit=F.Squad.PanelHit(PanelStart,-Axis,230.f);
            if(!Test(Plate.Active()&&FMath::Abs(Limit-(230.-.5*Radius))<.002,TEXT("live shield")))return false;
            for(const double Padding:{0.,5.,9.,14.}){
                const auto Cast=Nightglass::Projectile::Query(F,PanelStart,Lens,Padding);
                if(!Test(Cast.Kind==Nightglass::Projectile::EKind::Panel&&
                        FMath::Abs(Cast.Travel-Limit)<.002&&
                        !Trace(F,B,PanelStart,-Axis,Limit,Padding).Critical&&
                        !Nightglass::Projectile::Reach(F,PanelStart,Lens),TEXT("panel before lens")))return false;
            }
            ++Deflect;
            F.Squad.Reset();
        }
        B.Turn=Yaw;B.Pos=Start;B.Lift=Lift;B.Wind=0;
        U.Fold=FluxLife::Machine(K)?1.f:0.f;
        FluxLife::Flight(F,B,0,0);
        const auto Eye=F.Eye->GetComponentLocation(),Lens=Wildhunt::Aim(B);
        auto& Pad=F.PadFeel;
        Pad.Config.Focus=true;Pad.Config.V[FluxPad::AssistGain]=1.f;
        Pad.BlockLeft=Pad.BlockMove=Pad.BlockLook=false;
        F.Tune[5]=1;F.Aim=1;
        Pad.LookRaw=Pad.Look={.35,0};
        auto View=(Guide(F,B,Eye)-Eye).Rotation();View.Yaw+=1.5;
        Pad.Assist(F,View,1.f/60.f,true,FVector2D(-.12,0));
        if(!Test(Pad.Assisted&&Pad.Track.Get()==B.Actor,TEXT("deliberate tracking")))return false;
        ++Input;
        Pad.LookRaw=Pad.Look=Pad.MoveRaw=Pad.Move={};
        Pad.Assist(F,View,1.f/60.f,true);
        if(!Test(!Pad.Assisted&&!Pad.Track.IsValid(),TEXT("no idle pull")))return false;
        ++Input;
        const auto Aim=(Lens-Eye).GetSafeNormal();
        auto* PC=CastChecked<APlayerController>(F.GetController());
        PC->SetControlRotation(Aim.Rotation());
        float Before=B.HP;
        F.Shoot();
        if(!Test(B.HP<Before,TEXT("camera hit")))return false;
        ++Strikes;
        Before=B.HP;
        FFluxShotCredit::Chain(F,ChainOrigin(B,Lens),P.Equipped,100.f);
        if(!Test(B.HP==Before,TEXT("no chain back into primary")))return false;
        F.LineOps.Launch(F,Eye,Aim,Eye);
        for(int J=0;J<19;++J)F.LineOps.Tick(F,1.f/60.f);
        if(!Test(B.HP<Before,TEXT("grenade contact")))return false;
        ++Launches;
        F.Magic.Mana=F.Magic.MaxMana=125.f;
        for(int School=0;School<2;++School){
            Before=B.HP;
            F.Magic.Cooldown[School]=0;
            if(!Test(F.Magic.Cast(F,School),TEXT("spell cast")))return false;
            for(int J=0;J<34;++J)F.Magic.Tick(F,1.f/60.f);
            if(!Test(B.HP<Before,TEXT("spell contact")))return false;
            ++Casts;
        }
        if(!Test(!F.TrialFail&&!P.SaveRevision(),TEXT("isolated result")))return false;
        return true;
    }
};
bool Check(AField& F,FHostile& B,int Kind)
{
    static FReplay R;
    if(Kind==1)R={};
    const bool Ok=R.Run(F,B,Kind);
    if(!Ok||Kind==5){
        const bool Pass=Ok&&R.Casts==10&&R.Input==10&&R.Launches==5&&R.Strikes==5&&R.Front>=50&&R.Blocks==65&&R.Deflect==65&&R.Flanks==208;
        if(!Pass){F.TrialFail=true;UE_LOG(LogTemp,Error,TEXT("Weakspot incomplete coverage"));}
        UE_LOG(LogTemp,Display,TEXT("Weakspot complete %s shapes=%d rays=%d wings=%d lenses=%d backs=%d shields=%d assist=%d shots=%d grenades=%d spells=%d checks=%d"),
            Pass?TEXT("PASS"):TEXT("FAIL"),R.Shapes,R.Segments,R.Flanks,R.Front,R.Blocks,R.Deflect,R.Input,R.Strikes,R.Launches,R.Casts,R.Checks);
        FPlatformMisc::RequestExit(false);
    }
    return Ok;
}
}
#endif
