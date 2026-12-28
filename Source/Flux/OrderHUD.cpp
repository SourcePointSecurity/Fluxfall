#include "FieldOrders.h"
#include "Field.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

void FFieldOrders::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    using namespace FieldOrders;
    if(!Enabled||!State.Assigned()||!HUD||!Canvas||F.Menu||!F.Ready||F.Wait>0||F.Dead||
       F.HP<=0||F.Clear||F.Practice||F.Proof.Active||F.HasBoss)return;
    if(F.Bots.ContainsByPredicate([](const FHostile& B){return B.Boss();}))return;
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if(U<=0)return;
    const float W=Canvas->SizeX/U,H=Canvas->SizeY/U,C=W*.5f;
    const FLinearColor Base(.003f,.012f,.028f,.965f),White(.98f,.99f,1.f),Line(.15f,.22f,.31f),
        Call(1.f,.63f,.12f),Go(1.f,.34f,.18f),Stopped(.17f,.98f,.81f),Quiet(.68f,.79f,.92f);
    const bool End=State.Phase==EPhase::Recover,Won=FieldOrders::Breaks(State.Result);
    const auto Accent=End?(Won?Stopped:Quiet):State.Calling()?Call:Go;
    auto Box=[&](float X,float Y,float Width,float Height,FLinearColor Tint){
        HUD->DrawRect(Tint,X*U,Y*U,Width*U,Height*U);
    };
    auto Text=[&](const FString& Label,float X,float Y,float Size,FLinearColor Tint,bool Center=false){
        FluxText(Canvas,Label,X*U,Y*U,Size*U,Tint,Center);
    };
    auto Segment=[&](float X,float Y,float A,float B,float Width,FLinearColor Tint){
        HUD->DrawLine(X*U,Y*U,A*U,B*U,Tint,Width*U);
    };
    auto Badge=[&](float X,float Y,float R,bool Chief){
        for(int I=0;I<2;++I){
            const auto Tint=I?Accent:Base;
            const float Weight=I?2.8f:6.f;
            for(int K:{-1,1}){
                Segment(X,Y-R,X+K*R,Y,Weight,Tint);
                if(Chief)Segment(X,Y+R,X+K*R,Y,Weight,Tint);
            }
        }
        if(Chief){Box(X-3,Y-3,6,6,Base);Box(X-2,Y-2,4,4,White);}
    };

    // The same top rail as a boss, never concurrent. Leave the title notice,
    // reticle, warning strip and both side panels free at 1280 x 720.
    Box(C-227,26,454,70,Base);
    Box(C-227,26,4,70,Accent);
    const TCHAR* Name=State.Play==EPlay::Crossfire?TEXT("CROSSFIRE"):
        State.Play==EPlay::Screen?TEXT("SCREEN PUSH"):TEXT("COVER RELAY");
    if(End){
        if(Won){
            Segment(C-207,60,C-200,67,3,Stopped);Segment(C-200,67,C-186,49,3,Stopped);
            const TCHAR* Cause=State.Result==EResult::Leader?TEXT("LEADER DOWN"):
                State.Result==EResult::Shock?TEXT("LEADER DISABLED"):
                State.Result==EResult::Hidden?TEXT("SIGHT BROKEN"):TEXT("SQUAD ISOLATED");
            Text(Cause,C-170,34,20,Stopped);
            Text(Award>.01f?FString::Printf(TEXT("Squad retreats    /    +%.1f mana"),Award):
                FString(TEXT("Squad retreats    /    Mana full")),C-170,62,17,White);
        }else{
            Badge(C-197,60,10,false);
            Text(State.Result==EResult::Done?TEXT("MANEUVER OVER"):TEXT("ORDER WITHDRAWN"),C-170,34,20,Quiet);
            Text(TEXT("Squad regrouping"),C-170,62,17,White);
        }
        Box(C-223,92,450*State.Remaining()/Recovery,4,Accent);
        return;
    }
    const bool Concealing=State.Unseen>0;
    const FVector Face=F.GetControlRotation().Vector().GetSafeNormal2D();
    const FVector SideAxis=FVector::CrossProduct(FVector::UpVector,Face);
    const auto Bearing=[&](FVector Point){
        const FVector To=(Point-F.GetActorLocation()).GetSafeNormal2D();
        return (To|Face)<-.64?TEXT("REAR"):(To|SideAxis)>.37?TEXT("RIGHT"):
               (To|SideAxis)<-.37?TEXT("LEFT"):TEXT("AHEAD");
    };
    Badge(C-197,59,11,true);
    const bool First=F.Bots.ContainsByPredicate([this](const FHostile& B){return Slot(B)==1;});
    const bool Second=State.Count==3&&F.Bots.ContainsByPredicate([this](const FHostile& B){return Slot(B)==2;});
    const float WingSide=float((Right|SideAxis)*State.Right*(First?1:-1));
    const TCHAR* Flank=State.Play==EPlay::Screen?TEXT("FRONT"):
        First&&Second?TEXT("BOTH SIDES"):WingSide>.27f?TEXT("RIGHT"):WingSide<-.27f?TEXT("LEFT"):TEXT("SIDE");
    Text(FString::Printf(TEXT("%s   /   %s"),Name,Flank),C-170,34,18,Accent);
    const float Seconds=Concealing?LostSeconds-State.Unseen:State.Remaining();
    const int32 Tenths=FMath::Max(1,FMath::CeilToInt(Seconds*10.f));
    Text(FString::Printf(TEXT("%s    %d.%ds"),Concealing?TEXT("COVER"):State.Calling()?TEXT("FORMING"):TEXT("ACTIVE"),
                         Tenths/10,Tenths%10),C+133,36,16,White,true);
    if(Concealing)Text(TEXT("Stay behind cover to break the order"),C-170,62,17,White);
    else Text(FString::Printf(TEXT("%s    /    Drop or stun leader, or take cover"),Bearing(OfficerAt)),C-170,62,16,White);
    Box(C-223,92,450,4,Line);
    Box(C-223,92,450*(Concealing?State.Unseen/LostSeconds:State.Remaining()/State.Duration()),4,Accent);

    // Mark only visible members. Show an intent arrow only on unobstructed
    // ground during the call, never a destination hidden behind cover.
    for(const auto& B:F.Bots){
        const int32 I=Slot(B);
        if(I<0||B.HP<=0||B.Cloaked||(I==0&&Concealing))continue;
        const FVector Point=B.At(146);
        const FVector Eye=F.Eye->GetComponentLocation();
        if(F.GetWorld()->LineTraceTestByChannel(Eye,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
        const FVector Screen=HUD->Project(Point);
        const float X=float(Screen.X/U),Y=float(Screen.Y/U);
        const bool Visible=Screen.Z>0&&X>58&&X<W-58&&Y>112&&Y<H-135;
        if(Visible){
            const float Pad=(I?30.f:44.f)*(X<C?-1.f:1.f);
            if(!I){
                Segment(X+Pad*.76f,Y-8,X+Pad*.4f,Y-3,5,Base);
                Segment(X+Pad*.76f,Y-8,X+Pad*.4f,Y-3,2,Accent);
            }
            Badge(X+Pad,Y-8,I?7.f:10.f,!I);
            if(I&&State.Calling()&&Team[I].Planned&&!Team[I].Shaded&&
               FVector::DistSquared2D(B.Pos,Team[I].Goal)>105.*105.){
                const FVector AimPoint=Team[I].Goal+FVector(0,0,18);
                const auto Foot=HUD->Project(B.Pos+FVector(0,0,18)),EndPoint=HUD->Project(AimPoint);
                const float X1=float(Foot.X/U),Y1=float(Foot.Y/U);
                const float DX=float((EndPoint.X-Foot.X)/U),DY=float((EndPoint.Y-Foot.Y)/U);
                const float Len=FMath::Sqrt(DX*DX+DY*DY);
                if(Foot.Z>0&&EndPoint.Z>0&&Len>39&&X1>90&&X1<W-90&&Y1>175&&Y1<H-194&&
                   !F.GetWorld()->LineTraceTestByChannel(Eye,B.Pos+FVector(0,0,18),ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))&&
                   !F.GetWorld()->LineTraceTestByChannel(Eye,AimPoint,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F))){
                    const float L=FMath::Min(Len-8,62.f),A=DX/Len,D=DY/Len;
                    const float X2=X1+L*A,Y2=Y1+L*D;
                    for(int K=0;K<2;++K){
                        const float Thick=K?2.4f:5.4f;
                        const auto Tone=K?Call:Base;
                        Segment(X1+10*A,Y1+10*D,X2,Y2,Thick,Tone);
                        Segment(X2,Y2,X2-9*A+6*D,Y2-9*D-6*A,Thick,Tone);
                        Segment(X2,Y2,X2-9*A-6*D,Y2-9*D+6*A,Thick,Tone);
                    }
                }
            }
        }else if(I==1||I==0||!First){
            // Side-by-side tabs below the order rail are reserved only for
            // contacts outside the camera and never obscure the crosshair.
            const float Left=I?C+231:C-321;
            Box(Left,39,90,43,Base);
            Text(I?TEXT("WING"):TEXT("LEAD"),Left+45,42,13,Accent,true);
            Text(Bearing(Point),Left+45,60,15,White,true);
        }
    }
}
