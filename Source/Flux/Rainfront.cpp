#include "Rainfront.h"
#include "Field.h"
#include "AudioFX.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "RailArt.h"
#include "Wildhunt.h"

namespace Rainfront
{
static FLinearColor Band(EFlow Mode)
{
    switch(Mode){
     case Ember:return {2.15f,.382f,.047f};
     case Cold:return {.54f,1.27f,2.25f};
     case Gale:return {.785f,1.97f,.411f};
     default:return {.062f,1.687f,2.1f};
    }
}
static FLinearColor FieldTint(EFlow Mode)
{
    switch(Mode){
     case Ember:return {.946f,.132f,.029f};
     case Cold:return {.124f,.536f,.831f};
     case Gale:return {.255f,.665f,.146f};
     default:return {.05f,.445f,.611f};
    }
}
static bool Muted(const AField& F)
{
    return !F.P||F.Dead||F.Clear||F.HP<=0||!F.Ready||F.Menu||F.Chart||F.Automation||
        F.Wait>0||F.Trek.Choosing(F)||F.ConfirmQuit||F.Swarm.Resting(F);
}
static bool Ready(const FHostile& B)
{
    return B.HP>0&&B.Max>0&&IsValid(B.Actor)&&!B.Cloaked&&B.Pos.Z> -1400&&
        !B.Moon.Active&&!B.Caravan.Kind&&!B.StitchProtected;
}
static bool Immovable(const FHostile& B)
{
    return B.Boss()||B.Giant||B.Pursuit.Kind||B.Patrol.Kind||B.Court.Kind;
}
static UProceduralMeshComponent* Part(AActor* Owner,bool Shadow=false)
{
    auto* M=NewObject<UProceduralMeshComponent>(Owner);
    M->SetupAttachment(Owner->GetRootComponent());
    M->SetMobility(EComponentMobility::Movable);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCanEverAffectNavigation(false);
    M->SetCastShadow(Shadow);
    return M;
}
static void Basin(UProceduralMeshComponent& M)
{
    TArray<FVector> V,N;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Tri;
    TArray<FProcMeshTangent> Tangent;
    const int Sides=72;
    auto Put=[&](double X,double Y){
        V.Emplace(X,Y,0.);N.Add(FVector::UpVector);Tangent.Emplace(1.,0.,0.);
        UV.Emplace(.5+X/(2.*Radius),.5+Y/(2.*Radius));Colors.Add(FColor::White);
    };
    Put(0.,0.);
    for(int J=0;J<Sides;++J){
        double T=J*2.*UE_DOUBLE_PI/Sides;
        Put(Radius*FMath::Cos(T),Radius*FMath::Sin(T));
        Tri.Add(0);Tri.Add(1+(J+1)%Sides);Tri.Add(1+J);
    }
    M.CreateMeshSection(0,V,Tri,N,UV,Colors,Tangent,false);
    M.SetCullDistance(11500.);
}
static FVector Hub(const FSite& S,int I,double T)
{
    const int R=S.Belt();
    const double Top=R==5?1420.:R==6?1720.:R==3?1220.:1090.;
    return S.Plinth[I]+FVector(0,0,Top+332.+29.*FMath::Sin(T*UE_DOUBLE_PI/3.+R));
}
void FStage::Start(AActor* Owner,const FSite& Plan)
{
    if(!IsValid(Owner)||!Plan.Ready())return;
    Sites=Plan;
    const auto Tube=Band(Plan.Flow());
    const int R=Plan.Belt();
    const bool Quiet=FParse::Param(FCommandLine::Get(),TEXT("PlainRainfront"));
    const FString Prefix=FString::Printf(TEXT("rain_%02d_"),R);
    // Volumetric water is confined to the wet quadrants. Other basins
    // have a glazed lit surface. Geometry and contact stay identical.
    auto* Glaze=Quiet?nullptr:LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_RainGlass.M_RainGlass"),nullptr,LOAD_NoWarn);
    auto* WaterSheet=Quiet||Plan.Flow()!=Water?nullptr:
        LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Whitewater.M_Whitewater"),nullptr,LOAD_NoWarn);
    auto* Surface=WaterSheet?WaterSheet:Glaze;
    Special=Surface!=nullptr;
    if(!Surface)Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
    TArray<FTransform> Posts,Fixtures;
    for(int I=0;I<Pools;++I){
        Posts.Emplace(FRotator(0,Plan.Heading[I],0),Hub(Plan,I,0)-FVector(0,0,332.+29.*FMath::Sin(double(R))));
        Fixtures.Emplace(FRotator::ZeroRotator,Plan.Lake[I]);
        for(int J=0;J<2;++J){
            auto* M=Part(Owner,J!=0);
            M->SetRelativeLocation(J?Hub(Plan,I,0):Plan.Lake[I]);
            RailArt::Load(M,Prefix+(J?TEXT("turn"):TEXT("needle")),Tube,J?24400.f:10300.f,true);
            if(!M->GetNumSections()){M->DestroyComponent();continue;}
            M->RegisterComponent();++Art;
            if(J)Rotor[I]=M;else Hand[I]=M;
        }
        if(!Surface)continue;
        auto* Pan=Part(Owner);
        Basin(*Pan);
        Pan->SetRelativeLocation(Plan.Lake[I]+FVector(0,0,7));
        auto* Instance=UMaterialInstanceDynamic::Create(Surface,Owner);
        if(!Instance){Pan->DestroyComponent();continue;}
        Instance->SetVectorParameterValue(Special?TEXT("Tint"):TEXT("Color"),Special?FieldTint(Plan.Flow()):Tube*.26f);
        Pan->SetMaterial(0,Instance);
        Pan->RegisterComponent();Face[I]=Pan;Lens[I]=Instance;++Art;
    }
    for(int J=0;J<2;++J){
        auto* M=Part(Owner,J!=0);
        if(RailArt::Batch(M,Prefix+(J?TEXT("collar"):TEXT("pan")),Tube,J?24400.f:13400.f,J?Posts:Fixtures)){
            M->RegisterComponent();++Art;
        }else M->DestroyComponent();
    }
    Advance(Owner->GetWorld(),0.f);
}
void FStage::Advance(UWorld* World,float Dt)
{
    if(!Sites.Ready()||!World||!(Dt>=0&&Dt<4.f))return;
    Time+=Dt;
    if(Time<Next)return;
    Next=Time+1./45.;
    const int R=Sites.Belt();
    for(int I=0;I<Pools;++I){
        const auto A=Tide(Sites.Id,I,Time);
        if(auto* Move=Rotor[I].Get()){
            Move->SetRelativeLocationAndRotation(Hub(Sites,I,Time),
                FRotator(0,Sites.Heading[I]+Time*(R%2?30.:-30.),6.*FMath::Sin(Time*UE_DOUBLE_PI/3.+R)));
        }
        if(auto* Arrow=Hand[I].Get())
            Arrow->SetRelativeLocationAndRotation(Sites.Lake[I]+FVector(0,0,4.3+6.6*A.Rise),
                FRotator(0,-60.*Time+I*34.,0));
        if(auto* Wave=Face[I].Get())Wave->SetRelativeLocation(Sites.Lake[I]+FVector(0,0,6.5+7.*A.Rise));
        if(auto* Pool=Lens[I].Get()){
            if(Special)Pool->SetScalarParameterValue(TEXT("Crest"),float(A.Rise));
            else Pool->SetVectorParameterValue(TEXT("Color"),Band(Sites.Flow())*(.179f+.32f*float(A.Rise)));
        }
    }
}
void FStage::Splash(AField& F,FVector Point,bool Shot)
{
    if(!Sites.Ready()||Muted(F)||F.Practice||F.Proof.Active||Point.ContainsNaN())return;
    auto& Due=Shot?NextShot:NextFoot;
    if(Time<Due||Sites.At(Point)<0)return;
    Due=Time+(Shot?.09:.21);
    const auto Mode=Sites.Flow();
    Point.Z=16.;
    const bool Cool=Mode==Water||Mode==Cold;
    F.Flare(Point,Band(Mode),Shot?87.f:55.f,Shot?.48f:.36f,1,Shot?3.4f:2.7f,true);
    const int Spray=Shot?10:5;
    const FVector Trail=Shot?FVector::ZeroVector:F.GetVelocity()*.17;
    for(int I=0;I<Spray;++I){
        const double A=I*2.4+Time*4.,R=76.+23.*(I%4);
        const FVector V(R*FMath::Cos(A),R*FMath::Sin(A),Shot?190.+I%3*70.:117.+I%3*33.);
        F.Particle(Point,V+Trail,{.92,.92,Shot?4.1:3.3},Shot?.34f:.24f,Cool);
    }
    if((Shot||Last>=0)&&Time>=NextWind){
        FluxWorldSound(F.GetWorld(),2412+int(Mode),Point,Shot?.39f:.25f,1960);
        NextWind=Time+.28;
    }
}
const TCHAR* FStage::Lesson()const
{
    switch(Sites.Flow()){
     case Ember:return TEXT("Cross a bright vent to cool your power. Foes burn.");
     case Gale:return TEXT("Enter on green for a fresh dodge. Foes stagger.");
     case Cold:return TEXT("Enter on blue for a shield. Foes chill.");
     default:return TEXT("Cross on teal for mana. Shock a wet foe to chain.");
    }
}
FString FStage::Status()const
{
    auto Beat=Tide(Sites.Id,0,Time);
    int Best=0;
    double Soon=90.;
    for(int I=0;I<Pools;++I){
        const auto A=Tide(Sites.Id,I,Time);
        const double Left=8.5+.5*((Sites.Id+I)%4)-A.Time;
        if(PlayerStep[I]!=A.Step&&A.Crest){Best=I;Beat=A;Soon=0;break;}
        if(Left<Soon){Best=I;Soon=Left;Beat=A;}
    }
    return Soon>0?FString::Printf(TEXT("FLOW %d    /    in %.1fs"),Best+1,Soon):
        FString::Printf(TEXT("FLOW %d    /    open %.1fs"),Best+1,1.8-Beat.Time);
}
void FStage::Touch(AField& F)
{
    if(!Sites.Ready()||Muted(F)||F.Practice||F.Proof.Active)return;
    const EFlow Mode=Sites.Flow();
    const FVector Spot=F.GetActorLocation();
    const int I=F.GetCharacterMovement()->IsMovingOnGround()?Sites.At(Spot):-1;
    if(I>=0){
        if(I!=Last||F.GetVelocity().SizeSquared2D()>180.*180.)Splash(F,Spot,false);
        const auto Beat=Tide(Sites.Id,I,Time);
        if(Beat.Crest&&PlayerStep[I]!=Beat.Step){
            PlayerStep[I]=Beat.Step;
            ++Entered;
            const float Cap=F.P->MaxHP();
            if(Mode==Ember)F.HeroCD=FMath::Max(0.f,F.HeroCD-1.55f);
            if(Mode==Gale)F.DashCD=0;
            if(Mode==Cold)F.Shield=FMath::Max(F.Shield,.155f*Cap);
            if(Mode==Water)F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+18.f);
            F.Flare(Spot-FVector(0,0,69.),Band(Mode),312.f,.52f,1,2.2f,true);
            FluxWorldSound(F.GetWorld(),2416+int(Mode),Spot,.76f,2700);
        }
    }
    Last=I;
    for(auto& B:F.Bots){
        if(!Ready(B)||B.Flying()||B.Lift>85||B.WellUntil>F.Age)continue;
        const int J=Sites.At(B.Pos);
        if(J<0)continue;
        const auto A=Tide(Sites.Id,J,Time);
        if(Mode==Water)B.SoakedUntil=FMath::Max(B.SoakedUntil,F.Age+3.6f);
        if(!A.Crest)continue;
        B.WellUntil=F.Age+2.f;
        ++Primes;
        if(Mode==Ember&&!Immovable(B)){
            const float Heat=FMath::Min(.021f*B.Max,.068f*F.P->MaxHP());
            if(B.Burn<=0||B.HeatDamage<Heat){B.Burn=1.5f;B.HeatDamage=Heat;B.HeatSource=INDEX_NONE;}
        }
        if(Mode==Cold)B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+2.7f);
        if(Mode==Gale&&!Immovable(B)&&B.Wind<=0&&B.Dash<=0)B.Stun=FMath::Max(B.Stun,.64f);
        F.Flare(B.Pos+FVector(0,0,19),Band(Mode),155.f,.32f,1,1.7f,true);
    }
}

void FLinks::Step(AField& F)
{
    if(Muted(F)||F.Age<Time||F.Practice||F.Proof.Active)return;
    // At most four new reactions per pulse even in a flooded swarm. Delay
    // excess contacts without granting arbitrary off-screen area damage.
    Time=F.Age+.081f;
    int Replied=0;
    auto From=[&](AActor* Actor){
        return F.Bots.IndexOfByPredicate([&](const FHostile& H){return H.Actor==Actor;});
    };
    for(int I=F.Bots.Num()-1;I>=0&&Replied<4;--I){
        if(!F.Bots.IsValidIndex(I)||F.Clear)continue;
        auto& B=F.Bots[I];
        const auto Mode=React(B.SoakedUntil,B.WaterLock,B.ArcUntil,B.ChilledUntil,B.Burn,F.Age);
        if(Mode==Waiting||!Ready(B))continue;
        ++Replied;++Contact[Mode];
        const auto At=Wildhunt::Body(B);
        const bool Heavy=Immovable(B);
        const auto Mark=Mode==Arc?FLinearColor(.22f,1.55f,3.18f):
            Mode==Steam?FLinearColor(2.58f,1.19f,.49f):FLinearColor(.48f,2.16f,2.72f);
        const float Rank=FMath::Min(.38f*F.P->MaxHP(),.173f*B.Max);
        B.SoakedUntil=0;B.WaterLock=F.Age+2.37f;
        B.WaterReply=uint8(Mode);
        if(Mode==Freeze){
            if(!Heavy&&B.Dash<=0&&B.Wind<=0)B.Stun=FMath::Max(B.Stun,.92f);
            B.ChilledUntil=FMath::Max(B.ChilledUntil,F.Age+2.94f);
            B.Marked=FMath::Max(B.Marked,1.05f);
        }else if(Mode==Steam)B.Marked=FMath::Max(B.Marked,1.77f);
        AActor* Primary=B.Actor;
        AActor* Others[3]={};int Adjacent=0;
        const double Reach=Mode==Arc?938.:Mode==Steam?429.:0.;
        if(Reach>0){
            FVector LastPoint=At;
            for(int K=0;K<(Mode==Arc?3:2);++K){
                double Min=Reach*Reach;int Next=-1;
                for(int N=0;N<F.Bots.Num();++N){
                    auto& Live=F.Bots[N];
                    if(N==I||!Ready(Live)||Live.Actor==Others[0]||Live.Actor==Others[1])continue;
                    const auto Aim=Wildhunt::Body(Live);
                    const double Dist=FVector::DistSquared(LastPoint,Aim);
                    if(Dist>=Min||!F.Calling.Visible(F,LastPoint,Aim,Live.Actor))continue;
                    Next=N;Min=Dist;
                }
                if(Next<0)break;
                auto& Target=F.Bots[Next];
                const auto P=Wildhunt::Body(Target);
                if(Mode==Arc){
                    const FVector Elbow=(P+LastPoint)*.5+FVector(0,25.*(K%2?1:-1),34);
                    F.TraceLight(LastPoint,Elbow,1,3.5f,.14f);F.TraceLight(Elbow,P,1,3.9f,.145f);
                    Target.ArcUntil=FMath::Max(Target.ArcUntil,F.Age+1.02f);
                    // Consume a chain once. A chain cannot create another on its own.
                    Target.WaterLock=FMath::Max(Target.WaterLock,F.Age+1.07f);
                    LastPoint=P;
                }
                F.Flare(P,Mark,90.f,.25f,1,1.25f);
                Others[Adjacent++]=Target.Actor;
            }
        }
        if(Mode==Freeze)for(int K=0;K<6;++K){
            const FVector Spoke=FRotator(0,60.*K,0).Vector();
            F.TraceLight(B.Pos+Spoke*66.+FVector(0,0,3),At+Spoke*98.+FVector(0,0,42),1,5.f,.295f);
        }
        F.Flare(At,Mark,Mode==Steam?315.f:183.f,.43f,1,Mode==Steam?2.46f:1.76f);
        if(NextSound<=F.Age){
            FluxWorldSound(F.GetWorld(),2419+int(Mode),At,.69f,3100.f);
            NextSound=F.Age+.17f;
        }
        for(int K=0;K<Adjacent&&!F.Clear;++K){
            int N=From(Others[K]);if(N<0||!Ready(F.Bots[N]))continue;
            F.Damage(N,Rank*(Mode==Arc?.53f-.105f*K:.38f)*(Immovable(F.Bots[N])?.5f:1.f));
        }
        const int N=From(Primary);
        if(F.Clear||N<0||!Ready(F.Bots[N]))continue;
        F.Damage(N,Rank*(Mode==Arc?.83f:Mode==Steam?1.12f:.49f)*(Heavy?.62f:1.f));
    }
}
}
