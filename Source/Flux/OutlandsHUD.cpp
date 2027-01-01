#include "Outlands.h"
#include "OutlandsPrivate.h"
#include "OutlandsCoast.h"
#include "OutlandsRadar.h"
#include "OutlandsMarkers.h"
#include "ScopeGoals.h"
#include "Field.h"
#include "Hero.h"
#include "Highcourt.h"
#include "CombatGauges.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"

namespace Outland
{
// The HUD reads this tick's actual objective contact. Scans can lose line
// of sight while the player stays still, so distance alone is insufficient.
FString ReadContact(const FState& S)
{
    if(S.Link==ELink::Off||S.Point<0||S.Point>=3||S.Hold<=0.f)return {};
    const bool Scan=S.Kind==EJob::Scan;
    const TCHAR* Target=Scan?TEXT("Lens"):S.Kind==EJob::Hold?TEXT("Circle"):TEXT("Lamp");
    if(S.Link==ELink::Fading)
    {
        const int32 Left=FMath::Clamp(FMath::CeilToInt(100.f*S.Hold/Channel(S.Kind)),1,99);
        return FString::Printf(TEXT("%s %d    /    %s    /    %d%% left"),Target,S.Point+1,
            Scan?TEXT("Aim again"):TEXT("Step back in"),Left);
    }
    const int32 Tenths=FMath::Max(1,FMath::CeilToInt(10.f*(Channel(S.Kind)-S.Hold)));
    return FString::Printf(TEXT("%s %d    /    %s    /    %d.%d s"),Target,S.Point+1,
        Scan?TEXT("Keep aiming"):S.Kind==EJob::Hold?TEXT("Defend the circle"):TEXT("Stay close"),
        Tenths/10,Tenths%10);
}

FClassGauge ReadClass(const AField& F)
{
    const auto& P=*F.P;
    const int32 Id=P.Calling();
    FClassGauge C;
    C.Rank=P.ClassRank(Id);
    const int32 Left=FluxMastery::Cost(C.Rank);
    const int32 Within=P.Vocation.XP(Id)-FluxMastery::Target(C.Rank);
    C.Fill=Left>0?FMath::Clamp(float(Within)/Left,0.f,1.f):1.f;
    C.Promoted=!P.Bench.Loan&&F.Classes.EarnedId==Id&&F.Classes.EarnedUntil>F.Age;
    if(C.Promoted&&C.Rank>1)
    {
        C.Skill=P.ClassPoints(Id)>FluxMastery::Budget(P.ClassLevel(),C.Rank-1);
        C.Echo=FluxClasses::EchoPoints(C.Rank)>FluxClasses::EchoPoints(C.Rank-1);
    }
    return C;
}

FCapeGauge ReadCape(const AField& F)
{
    FCapeGauge C;
    const auto& Weave=F.Ward.Kit.Weave;
    if(!Weave.Equipped(F))return C;
    const int32 Art=FluxAttire::Cape(Weave.Worn);
    if(Art<0||Art>=FluxAttire::Capes)return C;
    C.Art=Art;
    C.Holding=Weave.Held==Art;
    C.Cooldown=FMath::Max(0.f,Weave.Rest-F.Age);
    C.Ready=!C.Holding&&C.Cooldown<=0.f&&F.DashCD<=0.f;
    return C;
}

FSpellTray ReadSpells(const AField& F)
{
    FSpellTray Row;
    // SpellAim is the actual LT command modifier. F.Aim includes RMB and
    // trails the button release, so it would show the wrong bumper labels.
    if(!F.SpellAim||F.Arts.Grip.Open()||F.PadFeel.BlockLeft||!F.P)return Row;
    const auto& M=F.Magic;
    Row.Visible=true;
    Row.Mana=M.Mana;
    Row.Maximum=FMath::Max(1.f,M.MaxMana);
    for(int32 I=0;I<2;++I)
    {
        const int32 Id=F.P->SpellSlot(I);
        if(Id<0||Id>=UFluxSave::SchoolCount)continue;
        auto& Card=Row.Slot[I];
        const auto& Follow=M.Recasts[I].Offer;
        Card.School=Id;
        Card.Seconds=FMath::Max(0.f,M.Cooldown[Id]);
        Card.Repeat=Card.Seconds>0.f&&Follow.Matches(Id,F.P->Hero);
        Card.Winding=Card.Repeat&&!Follow.Ready();
        Card.Cost=Card.Repeat?float(Follow.Move.Mana()):F.P->Spell(Id).Cost;
        Card.Affordable=Row.Mana>=Card.Cost;
        Card.Fill=Card.Repeat?float(Follow.Remaining/SpellRecast::Window):
            Card.Seconds>0.f?1.f-Card.Seconds/FMath::Max(.001f,M.Duration[Id]):
            Row.Mana/FMath::Max(.01f,Card.Cost);
    }
    return Row;
}
}

namespace Outland::Display
{
static const FLinearColor Dark(.003f,.011f,.021f,.93f),Base(.007f,.025f,.043f,.98f),Panel(.014f,.043f,.068f,.96f),
    Track(.045f,.109f,.142f),Dim(.31f,.49f,.56f),Gray(.56f,.72f,.76f),White(.94f,.98f,1.f),
    Amber(1.f,.57f,.115f),Blue(.17f,.79f,1.f),Jade(.16f,.97f,.69f),Red(1.f,.20f,.12f),Violet(.78f,.54f,1.f);

struct FPage
{
    AFluxHUD& H;
    AField& F;
    UCanvas& Canvas;
    const FState& S;
    const UFluxSave& P;
    float Unit,W,Height,C,M,OX,OY;
    FPage(AFluxHUD& InHUD,AField& InField,UCanvas& InCanvas,const FState& Data)
        :H(InHUD),F(InField),Canvas(InCanvas),S(Data),P(*InField.P)
    {
        Unit=FMath::Max(.01f,FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f));
        W=Canvas.SizeX/Unit;Height=Canvas.SizeY/Unit;C=W*.5f;M=Height*.5f;
        OX=OY=0;
    }
    void Box(float X,float Y,float A,float B,FLinearColor Ink)const
    {
        H.DrawRect(Ink,(X+OX)*Unit,(Y+OY)*Unit,A*Unit,B*Unit);
    }
    void Line(float X,float Y,float A,float B,float Thickness,FLinearColor Ink)const
    {
        H.DrawLine((X+OX)*Unit,(Y+OY)*Unit,(A+OX)*Unit,(B+OY)*Unit,Ink,Thickness*Unit);
    }
    void Text(const FString& Value,float X,float Y,float Size,FLinearColor Ink,bool Center=false,float Max=0)const
    {
        if(Max>0.f)Size*=FMath::Min(1.f,Max/FMath::Max(1.f,FluxTextWidth(Value,Size)));
        FluxText(&Canvas,Value,(X+OX)*Unit,(Y+OY)*Unit,Size*Unit,Ink,Center);
    }
    void Bar(float X,float Y,float A,float B,float Percent,FLinearColor Ink)const
    {
        Box(X,Y,A,B,Track);
        const float Fill=A*FMath::Clamp(Percent,0.f,1.f);
        if(Fill>0.f)Box(X,Y,Fill,B,Ink);
    }
    void Diamond(float X,float Y,float R,FLinearColor Ink,float Weight=2.f)const
    {
        for(int32 SX:{-1,1})for(int32 SY:{-1,1})Line(X+SX*R,Y,X,Y+SY*R,Weight,Ink);
    }
    void Arrow(float X,float Y,double Yaw,float Size,FLinearColor Ink)const
    {
        double Sin,Cos;FMath::SinCos(&Sin,&Cos,FMath::DegreesToRadians(Yaw));
        const FVector2D D(Sin,-Cos),T(Cos,Sin),P0(X,Y);
        const FVector2D Front=P0+D*Size,Rear=P0-D*Size*.7;
        for(int32 Side:{-1,1})
        {
            const auto Tail=Rear+T*(Side*Size*.67);
            Line(float(Front.X),float(Front.Y),float(Tail.X),float(Tail.Y),2.4f,Ink);
            Line(float(P0.X),float(P0.Y),float(Tail.X),float(Tail.Y),2.4f,Ink);
        }
    }
    void Button(float X,float Y,float A,float B,const FString& Value,bool Primary=false,bool Enabled=true)const
    {
        const bool Hover=Enabled&&F.Pointer.Over(X,Y,A,B);
        const FLinearColor Fill=Enabled?(Primary?(Hover?White:Amber):(Hover?Blue:Track)):Panel;
        Box(X,Y,A,B,Fill);
        Text(Value,X+.5f*A,Y+.5f*B-10,18,!Enabled?Dim:Primary||Hover?Dark:White,true,A-18);
    }
    void Stars(float X,float Y,int32 Rank,bool OnDark=true)const
    {
        for(int32 J=0;J<5;++J)
            Box(X+J*10,Y+6-J,7,4+J,J<Rank?(OnDark?(Rank==5?Red:Amber):Dark):OnDark?Track:FLinearColor(.52f,.28f,.045f));
    }
    FString DistanceTo(FVector At)const
    {
        return FString::Printf(TEXT("%d m"),FMath::Max(0,FMath::RoundToInt(float(FVector::Dist2D(At,F.GetActorLocation())*.01))));
    }
    FLinearColor PinTone(int32 I)const
    {
        if(I==Depot&&S.Swarm.Active())return WaveInk();
        if(S.ClaimAt(I))return Red;
        if(I==Cache)return S.Freight.Active()?Amber:Violet;
        if(I>=Gate)return Blue;
        if(I==Depot)return S.BossUp?Red:S.Dispatch.Active()&&!S.Dispatch.Carrying()?Blue:Jade;
        if(S.Paid(P.OutlandsTaken)||(S.Task&Bit(I)))return Jade;
        return S.Kind==EJob::Hunt||S.Kind==EJob::Break?Red:Amber;
    }

    enum class ESign:uint8 { Order,Dock,Crossing,Cache,Rival,Hostile,Done,Freight,Envelope,Valve };
    ESign SignFor(int32 I)const
    {
        if(I==Depot&&S.Swarm.Fighting())return ESign::Hostile;
        if(I==Depot&&S.Swarm.Warning())return ESign::Order;
        if(S.ClaimAt(I))return ESign::Rival;
        if(I==Depot)return S.BossUp?ESign::Hostile:S.Dispatch.Active()&&!S.Dispatch.Carrying()?ESign::Envelope:ESign::Dock;
        if(I>=Gate)return ESign::Crossing;
        if(I==Cache)return S.Freight.Active()?ESign::Freight:ESign::Cache;
        if(I>=0&&(S.Paid(P.OutlandsTaken)||(S.Task&Bit(I))))return ESign::Done;
        return ESign::Order;
    }
    void Glyph(ESign Type,float X,float Y,float Size,FLinearColor Ink,float Stroke=2.f)const
    {
        auto Pen=[&](float A,float B,float D,float E){Line(X+A*Size,Y+B*Size,X+D*Size,Y+E*Size,Stroke,Ink);};
        switch(Type)
        {
        case ESign::Order: Diamond(X,Y,Size,Ink,Stroke);break;
        case ESign::Dock:
            Pen(-.82f,-.8f,.82f,-.8f);Pen(-.82f,-.8f,-.82f,.8f);
            Pen(.82f,-.8f,.82f,.8f);Pen(-.82f,.8f,.82f,.8f);break;
        case ESign::Crossing:
            Pen(-.86f,.9f,-.86f,-.5f);Pen(.86f,.9f,.86f,-.5f);
            Pen(-.86f,-.5f,0,-1.f);Pen(.86f,-.5f,0,-1.f);break;
        case ESign::Cache: Pen(0,-1.f,0,1.f);Pen(-1.f,0,1.f,0);break;
        case ESign::Rival:
            Pen(-1.f,-.75f,1.f,-.75f);Pen(-1.f,-.75f,0,1.f);Pen(1.f,-.75f,0,1.f);break;
        case ESign::Hostile: Pen(-.82f,-.82f,.82f,.82f);Pen(.82f,-.82f,-.82f,.82f);break;
        case ESign::Done: Pen(-1.f,0,-.2f,.7f);Pen(-.2f,.7f,1.f,-.83f);break;
        case ESign::Envelope:
            Pen(-1.f,-.68f,1.f,-.68f);Pen(-1.f,-.68f,-1.f,.68f);Pen(1.f,-.68f,1.f,.68f);
            Pen(-1.f,.68f,1.f,.68f);Pen(-1.f,-.68f,0,.15f);Pen(0,.15f,1.f,-.68f);break;
        case ESign::Freight:
            Pen(-1.f,-.42f,1.f,-.42f);Pen(-1.f,-.42f,-1.f,.82f);Pen(1.f,-.42f,1.f,.82f);
            Pen(-1.f,.82f,1.f,.82f);Pen(-.44f,-.42f,-.44f,-1.f);
            Pen(.44f,-.42f,.44f,-1.f);Pen(-.44f,-1.f,.44f,-1.f);break;
        case ESign::Valve:
            Pen(-.42f,-1,.42f,-1);Pen(.42f,-1,1,-.42f);
            Pen(1,-.42f,1,.42f);Pen(1,.42f,.42f,1);
            Pen(.42f,1,-.42f,1);Pen(-.42f,1,-1,.42f);
            Pen(-1,.42f,-1,-.42f);Pen(-1,-.42f,-.42f,-1);break;
        }
    }
    void FocusBox(float X,float Y,float Size)const
    {
        for(int32 I:{-1,1})for(int32 J:{-1,1})
        {
            Line(X+I*Size,Y+J*Size,X+I*(Size-6),Y+J*Size,2,White);
            Line(X+I*Size,Y+J*Size,X+I*Size,Y+J*(Size-6),2,White);
        }
    }

    #include "OutlandsWaveHUD.inl"

    void Board()const
    {
        using namespace LayoutUI;
        const int32 SideStart=Safe(S.Cursor)/Shore*Shore;
        const FTrip Trip=Itinerary(S.Site,S.Cursor);
        for(int32 Site=SideStart;Site<SideStart+Shore;++Site)
        {
            const float L=TileX(Site),Top=TileY(Site);
            const bool Here=S.Site==Site,Chosen=S.Cursor==Site,Clear=Has(P.OutlandsTaken,Site);
            const bool Hover=F.Pointer.Over(L,Top,CellW,CellH);
            const bool Seen=Has(P.OutlandsSeen,Site);
            const bool Fortress=Has(Corners,Site);
            const bool Final=Site==Home&&Stronghold(P);
            const FLinearColor Color=Final?Red:Clear?Jade:Here?Blue:Fortress?Amber:Gray;
            const bool Leg=Trip.Legs>0&&Has(Trip.Trail,Site);
            const bool East=Leg&&Has(Trip.Trail,Neighbor(Site,1));
            const bool South=Leg&&Has(Trip.Trail,Neighbor(Site,2));
            if(Neighbor(Site,1)>=0)Box(L+CellW,Top+40,DX-CellW,East?4:2,East?White:Track);
            if(Neighbor(Site,2)>=0&&!Ferry(Site,2))Box(L+70,Top+CellH,South?4:2,DY-CellH,South?White:Track);
            if(Ferry(Site,2)||Ferry(Site,0))
            {
                const float Edge=Top+(Ferry(Site,2)?CellH+4:-7);
                const bool FerryLeg=Leg&&Has(Trip.Trail,Neighbor(Site,Ferry(Site,2)?2:0));
                for(int32 D=-1;D<=1;++D)Box(L+63+D*9,Edge,6,FerryLeg?5:3,FerryLeg?White:Blue);
            }
            const FLinearColor Fill=Chosen?Amber:Hover?Track:Clear?FLinearColor(.012f,.088f,.084f):Panel;
            Box(L,Top,CellW,CellH,Fill);
            if(!Chosen)Box(L,Top,CellW,Leg?4:2,Leg?White:Color);
            if(Chosen)
            {
                Box(L-2,Top-2,CellW+4,2,White);Box(L-2,Top+CellH,CellW+4,2,White);
                Box(L-2,Top,2,CellH,White);Box(L+CellW,Top,2,CellH,White);
            }
            else if(Leg)Arrow(L+65,Top+15,90.*Toward(Site,S.Cursor),7,White);
            Text(FString::Printf(TEXT("%c%d"),TCHAR('A'+Site/Width),1+Site%Width),L+10,Top+7,14,Chosen?Dark:Color);
            Stars(L+81,Top+9,Risk(Site),!Chosen);
            Text(AreaName(Site,S.Reach),L+10,Top+29,18,Chosen?Dark:White,false,CellW-17);
            const bool Claim=Intercept(Site,P.OutlandsTaken,P.OutlandsRivals,Stronghold(P));
            const FString State=Here?TEXT("YOU"):Final?TEXT("DEFENSE"):Claim?TEXT("RIVALS"):Clear?TEXT("SECURED"):
                Fortress?TEXT("CITADEL"):Seen?TEXT("VISITED"):TEXT("UNSCOUTED");
            Text(State,L+10,Top+57,13,Chosen?Dark:Claim?Red:Color);
            const int32 Jobs=P.OutlandsJobs.IsValidIndex(Site)?P.OutlandsJobs[Site]:0;
            for(int32 I=0;I<3;++I)
            {
                const bool Done=(Jobs&Bit(I))||Clear;
                Box(L+100+I*10,Top+62,7,6,Chosen?(Done?Dark:FLinearColor(.57f,.29f,.046f)):Done?Jade:Track);
            }
            if(Here)Box(L,Top+CellH-4,CellW,4,Chosen?Dark:Blue);
            if(S.Focus!=S.Site&&S.Focus==Site)Diamond(L+49,Top+15,5,Chosen?Dark:Amber,2);
        }
        const int32 Id=Safe(S.Cursor);
        const bool Clear=Has(P.OutlandsTaken,Id),IsHere=Id==S.Site;
        const bool Final=Id==Home&&Stronghold(P);
        const bool Claim=Intercept(Id,P.OutlandsTaken,P.OutlandsRivals,Stronghold(P));
        const int32 Team=FleetAt(P,Id);
        const EJob Kind=JobAt(P,Id);
        const int32 Done=P.OutlandsJobs.IsValidIndex(Id)?CountPins(P.OutlandsJobs[Id]):0;
        const bool Direct=CanJump(S.Site,Id,P.OutlandsTaken);
        const bool Open=JumpReady(F,S,Id);
        Box(LayoutUI::Info,138,Wide,455,Panel);
        const int32 Coast=WaterAt(P,Id);
        const TCHAR* Terrain=Coast==1?TEXT("BEACH"):Coast==2?TEXT("OPEN OCEAN"):Coast==3?TEXT("TIDAL DELTA"):TEXT("");
        Text(FString::Printf(TEXT("REGION %02d   /   %c%d   %s"),P.OutlandsCycle+1,TCHAR('A'+Id/Width),1+Id%Width,Terrain),844,157,15,Blue,false,302);
        Stars(1156,159,Risk(Id));
        Text(AreaName(Id,S.Reach),844,185,34,White,false,366);
        Text(IsHere?S.Area:Clear?TEXT("Restored harbor"):Risk(Id)==5?TEXT("Citadel   /   extreme threat"):
            Risk(Id)?FString::Printf(TEXT("Threat %d   /   %s"),Risk(Id),Has(P.OutlandsSeen,Id)?TEXT("Visited"):TEXT("Unscouted")):TEXT("Home port"),
            844,229,17,Gray,false,366);
        Box(844,263,368,1,Track);
        const bool Waves=IsHere&&S.Swarm.Active();
        Text(Final?TEXT("LAST DEFENSE"):Waves?TEXT("DOCK DEFENSE"):Claim?TEXT("SECURED   /   OPTIONAL RIVALS"):
            Clear?TEXT("DISTRICT SECURED"):TEXT("DISTRICT ORDER"),844,280,15,Waves?WaveInk():Claim?Red:Clear?Jade:Amber);
        if(Waves)Text(WaveTitle(),844,305,22,White,false,365);
        else Text(Final?FString::Printf(TEXT("Defend %s"),AreaName(Home,S.Reach)):
            Claim?FleetName(Team):Clear?TEXT("Dock open for resupply"):JobName(Kind),
            844,305,22,White,false,365);
        Text(Waves?WaveAdvice():IsHere&&S.BossUp?TEXT("Aim for the guardian's weak points."):
            Final?TEXT("Stand by the dock to start the final waves."):
            Claim?TEXT("Approach the triangle to intercept salvage."):Clear?TEXT("Cargo safe. Adjacent routes get extra shield."):
            Done==3?TEXT("Start the waves at the district dock."):JobHint(Kind,Done,IsHere?S.Race:0.f),844,337,17,Gray,false,368);
        Bar(844,367,368,5,Clear?1.f:Done/3.f,Clear?Jade:Amber);
        Text(FString::Printf(TEXT("%d / 3 complete      %s"),Clear?3:Done,Has(P.OutlandsSalvage,Id)?TEXT("Cache found"):TEXT("Cache unclaimed")),
            844,384,16,White);
        const int32 Way=Toward(S.Site,Id);
        if(!IsHere)
        {
            const FString Travel=Trip.Transfer>=0?
                FString::Printf(TEXT("%d crossing%s    /    Ferry at %c%d"),Trip.Legs,Trip.Legs==1?TEXT(""):TEXT("s"),
                    TCHAR('A'+Trip.Transfer/Width),1+Trip.Transfer%Width):
                FString::Printf(TEXT("%d crossing%s    /    On foot"),Trip.Legs,Trip.Legs==1?TEXT(""):TEXT("s"));
            Text(Travel,844,408,15,Gray,false,364);
        }
        const FString Advice=IsHere&&CanDispatch(F,S)?TEXT("RB / E   Select the dock for Lantern Lines."):
            IsHere?Claim?TEXT("RB / E   Track the rival triangle."):TEXT("Track your next objective here."):
            FString::Printf(TEXT("Next    /    %s %s to %s"),DirectionName(Way),
                Ferry(S.Site,Way)?TEXT("ferry"):TEXT("gate"),AreaName(Neighbor(S.Site,Way),S.Reach));
        Text(Advice,844,428,17,Blue,false,368);
        const bool Change=S.Dispatch.Active()&&(!S.Dispatch.Carrying()||S.Cursor!=Lines::Advance(S.Site));
        Button(844,474,368,47,Change?TEXT("A / ENTER    Pause line and track"):IsHere?TEXT("A / ENTER    Track local order"):TEXT("A / ENTER    Track route"),true);
        Button(844,534,368,42,Open?TEXT("X / R    Fast travel"):IsHere?TEXT("Current district"):Direct?
            TEXT("Leave combat and deliver cargo to travel"):TEXT("Secure this dock for fast travel"),false,Open);
    }

    void Local()const
    {
        using namespace LayoutUI;
        Box(44,138,745,455,Panel);
        const float Scale=LocalSize/(FluxWorldHalf*2.f);
        const auto SX=[&](FVector P0){return LocalX+float(P0.Y)*Scale;};
        const auto SY=[&](FVector P0){return LocalY-float(P0.X)*Scale;};
        Box(LocalX-221,LocalY-221,442,442,Dark);
        for(int32 I=-4;I<=4;++I)
        {
            Box(LocalX+45*I,LocalY-220,1,440,Panel);
            Box(LocalX-220,LocalY+45*I,440,1,Panel);
        }
        for(const auto& B:FluxMap(F.GetWorld()))
        {
            const float A=float(B.Half.Y)*Scale,T=float(B.Half.X)*Scale;
            const float X=SX(B.Center),Y=SY(B.Center);
            if(A<=0||T<=0||FMath::Abs(X-LocalX)+A>223.f||FMath::Abs(Y-LocalY)+T>223.f)continue;
            Box(X-A,Y-T,FMath::Max(1.2f,2*A),FMath::Max(1.2f,2*T),B.Kind==1?FLinearColor(.083f,.16f,.20f):Track);
        }
        const auto Here=F.GetActorLocation();
        const int32 Id=FMath::Clamp(S.MapPin,0,Beacons-1);
        if(S.Preview.Ready())
        {
            const auto& Steps=S.Preview.Steps;
            for(int32 I=1;I<Steps.Num();++I)
            {
                const auto A=Steps[I-1],B=Steps[I];
                Line(SX(A),SY(A),SX(B),SY(B),5.f,Dark);
                Line(SX(A),SY(A),SX(B),SY(B),2.f,White);
                if(I+1<Steps.Num())Box(SX(B)-2,SY(B)-2,4,4,White);
            }
        }
        if(S.Freight.Chasing())
        {
            // Cargo follows a second, dashed street to an exit. Keep it
            // distinct from the solid route to the highlighted destination.
            FVector Previous=S.Freight.Signal;
            for(int32 I=S.Freight.Next;I<S.Freight.Street.Num();++I)
            {
                const FVector Next=S.Freight.Street[I];
                const auto Delta=Next-Previous;
                const int32 Dashes=FMath::Max(1,FMath::CeilToInt(float(Delta.Size2D())*Scale/10.f));
                for(int32 J=0;J<Dashes;++J)
                {
                    const auto A=Previous+Delta*(double(J)/Dashes);
                    const auto B=Previous+Delta*((J+.57)/Dashes);
                    Line(SX(A),SY(A),SX(B),SY(B),2.f,Amber);
                }
                Previous=Next;
            }
        }
        if(ValveVisible())
        {
            const float A=SX(S.Swarm.Valve),B=SY(S.Swarm.Valve);
            Glyph(ESign::Valve,A,B,8,Dark,5);
            Glyph(ESign::Valve,A,B,8,Blue,2.5f);
        }
        for(const auto& Enemy:F.Bots)
            if(Enemy.Actor!=S.Freight.Carrier.Get()&&ScopeGoals::Contact(Enemy))
                Glyph(ESign::Hostile,SX(Enemy.Pos),SY(Enemy.Pos),3.6f,Red,1.8f);
        for(int32 I=0;I<Beacons;++I)
        {
            if(I>=Gate&&!Valid(Neighbor(S.Site,I-Gate)))continue;
            if(I==Cache&&S.Paid(P.OutlandsSalvage))continue;
            const auto Kind=SignFor(I);
            const FVector P0=ChartPosition(F,S,I);
            const bool Done=Kind==ESign::Done;
            const float X=SX(P0),Y=SY(P0);
            const auto Ink=PinTone(I);
            const float Size=Done?5.5f:Kind==ESign::Cache||Kind==ESign::Hostile?8.f:11.f;
            if(!Done)Box(X-9,Y-9,18,18,Dark);
            Glyph(Kind,X,Y,Size,Dark,5.f);
            Glyph(Kind,X,Y,Size,Ink,2.4f);
            if(!Done&&!(I==Depot&&S.Swarm.Warning())&&Kind!=ESign::Cache&&Kind!=ESign::Hostile&&
                Kind!=ESign::Rival&&Kind!=ESign::Freight&&Kind!=ESign::Envelope)
            {
                const FString Tag=I<3?FString::FromInt(I+1):I==Depot?TEXT("D"):FString(DirectionName(I-Gate)).Left(1);
                Text(Tag,X,Y-7,13,White,true);
            }
        }
        const auto Selected=ChartPosition(F,S,Id);
        FocusBox(SX(Selected),SY(Selected),15);
        if(S.Drone.IsValid())Diamond(SX(S.DronePos),SY(S.DronePos),6,Jade);
        Arrow(SX(Here),SY(Here),F.GetControlRotation().Yaw,9,White);
        Text(TEXT("NORTH"),LocalX,147,13,Dim,true);
        Text(TEXT("FIELD KEY"),62,164,14,Blue);
        static const TCHAR* Legend[]={TEXT("Order"),TEXT("Dock"),TEXT("Crossing"),TEXT("Cache"),
            TEXT("Rival"),TEXT("Hostile"),TEXT("Completed"),TEXT("Carrier")};
        const FLinearColor Tones[]={Amber,Jade,Blue,Violet,Red,Red,Jade,Amber};
        static_assert(UE_ARRAY_COUNT(Legend)==UE_ARRAY_COUNT(Tones));
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Legend));++I)
        {
            Glyph(ESign(I),70,216+I*36,6,Tones[I]);
            Text(Legend[I],87,206+I*36,16,White);
        }
        if(ValveVisible())
        {
            Glyph(ESign::Valve,70,504,6,Blue);
            Text(TEXT("Valve"),87,494,16,White);
        }
        Box(63,545,50.f*100.f*Scale,2,Gray);
        Text(TEXT("50 m"),63,554,15,Gray);
        Text(TEXT("ORDER"),665,164,14,Amber);
        for(int32 I=0;I<3;++I)
        {
            const bool Done=!S.ClaimAt(I)&&(S.Paid(P.OutlandsTaken)||(S.Task&Bit(I)));
            const bool Next=Available(S.Kind,S.Task,I);
            Text(FString::Printf(TEXT("%d   %s"),I+1,S.ClaimAt(I)?TEXT("Rival"):Done?TEXT("Done"):Next?TEXT("Open"):TEXT("Later")),
                664,204+I*38,16,S.ClaimAt(I)?Red:Done?Jade:Next?White:Dim);
        }
        Box(LayoutUI::Info,138,Wide,455,Panel);
        Text(TEXT("LOCAL MAP    /    NORTH UP"),844,157,15,Blue);
        Text(AreaName(S.Site,S.Reach),844,185,32,White,false,365);
        Text(Headline(F,S),844,229,18,Amber,false,365);
        Box(844,263,368,1,Track);
        Text(TEXT("SELECTED DESTINATION"),844,280,15,PinTone(Id));
        Text(TargetName(F,S,Id),844,305,25,White,false,366);
        Text(S.Preview.Ready()?FString::Printf(TEXT("About %d m    /    Walking route"),FMath::RoundToInt(S.Preview.Metres)):
            DistanceTo(Selected)+TEXT("    /    Straight-line distance"),844,344,17,Gray);
        const bool LineOffer=Id==Depot&&CanDispatch(F,S);
        const bool OnLine=S.Dispatch.Active()&&Id==S.Dispatch.Pin(S.Site);
        Text(OnLine?DispatchHint(S):LineOffer?LineAdvice(F,S.Site):
            Id>=Gate?Ferry(S.Site,Id-Gate)?TEXT("Press A under the ship to board the ferry."):TEXT("Stand under the arch and press A / SPACE."):
            S.ClaimAt(Id)?S.Rival.Running?TEXT("Beat the captain before the cargo lifts."):TEXT("Stay within 5 m to begin. Tuck in to jam scans."):
            Id==Cache?S.Freight.Active()?TEXT("Stop the carrier. Y gives up the bonus."):
                S.Freight.Sealed()?TEXT("Return to the cache for your cargo."):
                S.Freight.Offered()?TEXT("Track to hunt cargo. Walk in for gear only."):TEXT("Walk to the cache to receive your gear."):
            Id==Depot?S.BossUp?TEXT("Aim for the guardian's weak points."):S.Swarm.Active()?WaveAdvice():
                S.Site==Home&&Stronghold(P)?TEXT("Stand by the dock to start the final waves."):
                S.Paid(P.OutlandsTaken)?TEXT("Stand by the mast to replenish supplies."):
                S.Task==7?TEXT("Stay by the dock for 1.35 s to start the waves."):
                TEXT("Return to the dock after all three jobs."):JobHint(S.Kind,CountPins(S.Task),S.Race),844,382,16,White,false,367);
        if(LineOffer)Button(844,412,368,43,Has(P.OutlandsLines,S.Site)?TEXT("X / R    Resume Lantern Line"):TEXT("X / R    Start Lantern Line"));
        else Text(CanDispatch(F,S)?TEXT("D-pad / Arrows    Select D for Lantern Lines"):TEXT("D-pad / Arrows    Select another marker"),844,428,16,Blue,false,364);
        Button(844,474,368,47,OnLine?TEXT("A / ENTER    Continue line"):S.Dispatch.Active()?TEXT("A / ENTER    Pause line and track"):
            Id==Cache&&S.Freight.Offered()?TEXT("A / ENTER    Hunt cargo"):TEXT("A / ENTER    Track marker"),true);
        Button(844,534,368,42,S.Dispatch.Active()?TEXT("Y / T    Pause Lantern Line"):TEXT("Y / T    Restore automatic tracking"));
    }

    void Passage()const
    {
        // Switching reaches is a separate, confirmed journey. Paging through
        // shores changes only the selection within this reach.
        const int32 Other=1-S.Reach;
        const bool Open=ReachOpen(P),Ready=!S.Panel&&Open&&ReachReady(F,S);
        const bool Hover=Ready&&F.Pointer.Over(824,79,408,38);
        const auto Accent=Ready?Blue:Gray;
        Box(824,79,408,38,Hover?Blue:Ready?Track:Panel);
        Box(824,79,4,38,Ready?Blue:Dim);
        Text(FString::Printf(TEXT("%s    %d / 50"),ReachName(Other),Pop(P.OutlandsOtherTaken)),
            841,88,17,Hover?Dark:White,false,188);
        Box(1037,87,1,22,Hover?Dark:Dim);
        const TCHAR* Prompt=S.Panel?TEXT("LB / Q    Region map"):!Open?TEXT("Secure a dock first"):
            Ready?TEXT("L3 / G    Travel"):S.Dispatch.Active()?TEXT("Pause or finish line"):
            S.Loaded?TEXT("Deliver cargo first"):S.Roll.Active()||S.Vault.Active()?TEXT("Finish moving"):
            S.Rival.Running||S.Freight.Active()?TEXT("Finish encounter"):TEXT("Leave combat first");
        Text(Prompt,1134,88,17,Hover?Dark:Accent,true,178);
    }
    void Atlas(bool FPS)
    {
        using namespace LayoutUI;
        Box(0,0,W,Height,FLinearColor(.001f,.006f,.013f,.96f));
        OX=C-640;OY=M-360;
        Text(TEXT("OUTLANDS"),44,21,38,White,false,220);
        const int32 Caches=Pop(P.OutlandsSalvage),Crews=Pop(P.OutlandsRivals);
        const int32 LocalCount=Pop(P.OutlandsTaken);
        Text(FString::Printf(TEXT("%s    %d / 50 secured"),ReachName(S.Reach),LocalCount),
            270,18,22,Jade,false,324);
        Text(FString::Printf(TEXT("%d/100 total   %d/8 citadels   %d cache%s   %d crew%s"),
            LocalCount+Pop(P.OutlandsOtherTaken),Pop(P.OutlandsTaken&Corners),
            Caches,Caches==1?TEXT(""):TEXT("s"),Crews,Crews==1?TEXT(""):TEXT("s")),
            270,47,16,Gray,false,324);
        Button(608,28,181,38,TEXT("View / H    Dockcraft"));
        Text(FString::Printf(TEXT("LV %d    %s"),P.Level,Crew::Name(P.Hero)),838,20,18,White,false,222);
        Text(FPS?TEXT("R3 / F6   First person"):TEXT("R3 / F6   Third person"),838,46,16,Blue,false,222);
        Button(1082,32,150,42,TEXT("B / ESC    Back"));
        Button(44,79,194,38,TEXT("Q / LB    Region"),!S.Panel);
        Button(248,79,194,38,TEXT("E / RB    District"),S.Panel!=0);
        if(!S.Panel)Button(455,79,334,38,FString::Printf(TEXT("LT / RT    %s    %d / 2"),
            ShoreName(S.Reach,S.Cursor),S.Cursor>=Shore?2:1));
        else Text(FString::Printf(TEXT("%s    /    %c%d"),ShoreName(S.Reach,S.Site),TCHAR('A'+S.Site/Width),1+S.Site%Width),
            622,87,17,Gray,true,310);
        Passage();
        if(S.Panel)Local();else Board();
        Box(44,618,1188,66,Panel);
        Text(S.Panel?(ValveVisible()?TEXT("Enter the cyan ring once per wave to gain shield, ready your dodge and stagger nearby enemies."):
                S.Dispatch.Active()?TEXT("Cross on foot. A detour or fast travel pauses the delivery. Completed stamps stay on the map."):
                S.Freight.Chasing()?TEXT("Dashes lead to the cargo exit. The solid line shows your selected route."):
                S.Preview.Ready()?TEXT("The line follows streets and ramps. On foot, watch for an arrow at turns."):
                TEXT("Bearing only. Step into an open lane to plan a route.")):
            Stronghold(P)?FString::Printf(TEXT("Return to %s. Defeat the final waves and guardian."),AreaName(Home,S.Reach)):
            Crowned(P)?(P.OutlandsCycle<LastCycle?TEXT("Region secured. Starting another region keeps your level, gear and talents."):
                TEXT("Final region secured. Revisit a district to finish deliveries or take on rival fleets.")):
            TEXT("Move with the stick. LT / RT or Page Up / Down changes shores. Three bars mark ferries."),
            63,S.Panel?640:627,17,White,false,S.Panel?1111:757);
        if(!S.Panel)
        {
            const int32 Group=Lines::Route(S.Cursor),N=Lines::Recorded(Group,P.OutlandsLines);
            for(int32 I=0;I<5;++I)Box(63+I*17,658,13,6,I<N?Jade:Track);
            Text(FString::Printf(TEXT("Lantern Lines   %d / 10     %s"),Lines::Finished(P.OutlandsLines),
                *LineAdvice(F,S.Cursor)),158,650,16,Blue,false,656);
        }
        if(!S.Panel)Button(843,626,367,47,Crowned(P)&&P.OutlandsCycle<LastCycle?
            TEXT("Y / T    Chart another region"):TEXT("Y / T    Center on player"));
        if(S.Training)
        {
            #include "OutlandsDockHUD.inl"
            return;
        }
        if(S.Confirmed==INDEX_NONE)return;
        Box(-OX,-OY,W,Height,FLinearColor(.001f,.003f,.01f,.84f));
        Box(342,242,596,243,Base);
        Box(342,242,596,4,Amber);
        const bool New=S.Confirmed==Sites,Across=S.Confirmed==Sites+1;
        const int32 Other=1-S.Reach;
        Text(Across?FString::Printf(TEXT("Travel to %s?"),ReachName(Other)):
            New?FString::Printf(TEXT("Restart %s?"),ReachName(S.Reach)):
            FString::Printf(TEXT("Travel to %s?"),AreaName(S.Confirmed,S.Reach)),
            640,274,29,White,true,551);
        Text(Across?FString::Printf(TEXT("Arrive at %s    /    Region %02d    /    %d of 50 secured"),
            AreaName(P.OutlandsOtherSite,Other),P.OutlandsOtherCycle+1,Pop(P.OutlandsOtherTaken)):
            New?FString::Printf(TEXT("Start 50 new orders. %s stays unchanged."),ReachName(Other)):
            TEXT("Current enemies, loose items and unfinished defenses reset."),640,324,18,Gray,true,550);
        const bool Shipping=S.Dispatch.Carrying()&&S.Extract&&S.Confirmed==Lines::Advance(S.Site);
        Text(Across?TEXT("Both maps keep progress. Enemies and loose loot reset."):
            New?TEXT("Your operator, equipment and level carry forward."):
            Shipping?TEXT("The case travels with you to the marked dock."):
            S.Dispatch.Active()?TEXT("This pauses the delivery. Completed stamps are saved."):
            TEXT("Completed objectives, equipment and XP are saved."),640,351,18,Jade,true,550);
        Button(388,400,221,49,TEXT("B / ESC    Stay"));
        Button(667,400,221,49,New?TEXT("A / ENTER    Start"):TEXT("A / ENTER    Travel"),true);
    }

    void Radar()const
    {
        const float X=W-114.f,Y=117.f;
        const bool Strong=F.OutputCab.Applied.BoldMap==1;
        Box(X-85,Y-95,170,194,Strong?Base:Dark);
        Box(X-85,Y-95,170,23,Panel);
        const auto View=MapStreets(F,S,&Canvas,X,Y,Unit);
        const TCHAR* const Points[]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
        Text(FString::Printf(TEXT("%s   %03d"),Points[((View.Heading+22)/45)%8],View.Heading),
            X-75,Y-92,15,Jade,false,65);
        Text(View.Fixed?TEXT("NORTH UP"):TEXT("FOLLOW"),X+38,Y-92,14,Gray,true,78);

        // N stays on the moving edge. Keep it secondary to the destination.
        const auto North=View.North/FMath::Max(FMath::Abs(View.North.X)/(View.Width-10.),
                                               FMath::Abs(View.North.Y)/(View.Height-10.));
        FVector2D Primary=FVector2D::ZeroVector;
        const bool Tracking=S.Current>=0&&S.Current<Beacons;
        if(Tracking)View.Place(Destination(F,S,S.Current),true,false,Primary);
        if(!View.Compact&&(!Tracking||(North-Primary).SizeSquared()>22.*22.))
        {
            Box(X+float(North.X)-6,Y+float(North.Y)-8,12,15,Dark);
            Text(TEXT("N"),X+float(North.X),Y+float(North.Y)-8,13,Jade,true);
        }
        const auto Chart=[&](const FVector& World,FLinearColor Ink,ESign Type,bool Focus)
        {
            const bool Enemy=Type==ESign::Hostile;
            FVector2D Dot;
            if(!View.Place(World,Focus,Enemy,Dot))return;
            if(!Focus&&Tracking&&!Enemy&&(Dot-Primary).SizeSquared()<14.*14.)return;
            const float A=X+float(Dot.X),B=Y+float(Dot.Y);
            const float Radius=Focus?6.f:Enemy?3.3f:4.2f;
            const float Stroke=(Focus?2.35f:1.65f)+(View.Bold?.55f:0.f);
            if(Focus||View.Bold||Enemy)Glyph(Type,A,B,Radius,Dark,Stroke+2.5f);
            Glyph(Type,A,B,Radius,Ink,Stroke);
        };
        for(int32 I=0;I<Beacons;++I)
        {
            if(I==S.Current)continue;
            if(I>=Gate&&!Valid(Neighbor(S.Site,I-Gate)))continue;
            if(I==Cache&&S.Paid(P.OutlandsSalvage))continue;
            if(I<3&&!S.ClaimAt(I)&&(S.Paid(P.OutlandsTaken)||(S.Task&Bit(I))))continue;
            if(View.Compact&&I!=Depot&&!S.ClaimAt(I))continue;
            Chart(Destination(F,S,I),PinTone(I),SignFor(I),false);
        }
        if(ValveVisible())Chart(S.Swarm.Valve,Blue,ESign::Valve,true);
        for(const auto& B:F.Bots)
        {
            if(B.Actor==S.Freight.Carrier.Get()||!ScopeGoals::Contact(B))continue;
            const bool Caller=S.Call.Live()&&B.Actor&&S.Sentries[0].Get()==B.Actor;
            Chart(B.Pos,Caller?White:View.Bold?Amber:Red,ESign::Hostile,Caller);
        }
        if(S.Front>=0)Chart(S.StormAnchor,Blue,ESign::Order,true);
        if(Tracking)Chart(Destination(F,S,S.Current),PinTone(S.Current),SignFor(S.Current),true);
        Box(X-85,Y+75,170,24,Panel);
        Text(TEXT("M / D-PAD RIGHT    Map"),X,Y+79,14,Blue,true,155);
    }

    void Guide(Markers::FBoard& Seats)const
    {
        const int32 I=S.Current;
        if(I<0||I>=Beacons||S.BossUp||(I==Depot&&S.Swarm.Clear()))return;
        const FVector Here=F.GetActorLocation(),At=Destination(F,S,I);
        const FVector Direction=At-Here;
        if(Direction.Size2D()<275.)return;
        const bool Lens=S.Dispatch.Phase==EDispatch::Storm&&S.Dispatch.Started;
        const FVector Q=H.Project(At+FVector(0,0,Lens?155.:205.));
        const FLinearColor Tone=PinTone(I);
        float X=float(Q.X/Unit),Y=float(Q.Y/Unit);
        const Markers::FRect Stack{25.f,20.f,369.f,F.SaveFail?221.f:S.Swarm.Active()?WatchBounds().B:154.f};
        const Markers::FRect Tag{X-103,Y-41,X+103,Y+14};
        const bool Visible=Q.Z>0&&X>135&&X<W-135&&Y>185&&Y<Height-166&&
           !Stack.Blocks(Tag)&&(!Tucked()||!RollBounds().Blocks(Tag))&&
           (FMath::Abs(X-C)>107||FMath::Abs(Y-M)>97||F.Aim<.13f);
        if(Lens&&Q.Z>0&&X>135&&X<W-135&&Y>175&&Y<Height-162)
        {
            // Keep a steady aim point even with low flashes. Four corners
            // surround the actual 3D target without covering the reticle.
            FocusBox(X,Y,17.f);
            if(F.Aim>.18f)return;
        }
        if(Visible)
        {
            if(FMath::Abs(X-C)<98&&FMath::Abs(Y-M)<95)Y=M-106;
            Glyph(SignFor(I),X,Y,11,Dark,6);Glyph(SignFor(I),X,Y,11,Tone,2.5f);
            const FString Mark=I==Depot&&S.Swarm.Fighting()?TargetName(F,S,I):
                TargetName(F,S,I)+TEXT("   ")+DistanceTo(At);
            const float Length=FMath::Clamp(FluxTextWidth(Mark,15)+20.f,86.f,205.f);
            Box(X-Length*.5f,Y-41,Length,24,Dark);
            Text(Mark,X,Y-38,15,Tone,true,Length-10);
            Seats.Mark({X-Length*.5f,Y-41,X+Length*.5f,Y+14});
        }
        FVector Along=S.Street.Bearing(I,Here);
        if(Along.IsNearlyZero()&&S.Guide&&S.LastGoal==I&&!(S.Kind==EJob::Courier&&I<3))
            Along=S.Guide->Direction(Here);
        if(Along.IsNearlyZero())Along=Direction.GetSafeNormal2D();
        const double Bearing=FRotator::NormalizeAxis(Along.Rotation().Yaw-F.GetControlRotation().Yaw);
        const float BearingX=C+float(FMath::Clamp(Bearing*1.36,-222.,222.));
        // A label marks the straight-line destination. Show a separate turn
        // only if the walkable route veers away from it around an obstacle.
        if(Visible&&(Along|Direction.GetSafeNormal2D())>.91)return;
        Box(BearingX-29,25,58,Visible?23:42,Dark);
        Arrow(BearingX,36,Bearing,7,Amber);
        if(!Visible)Text(DistanceTo(At),BearingX,47,14,White,true);
    }
    void RailCue()const
    {
        if(S.RailHint<=0.f||F.OutputCab.Applied.Compact||S.InCover||S.Candidate.Good()||
            S.Vault.Active()||S.BossUp||S.Swarm.Active()||F.Aim>.12f||F.Firing||!S.RailPatrol.IsValid())return;
        const auto Here=F.GetActorLocation();
        const auto Near=S.RailSeat+S.RailFacing*80.+FVector(0,0,149);
        if(FVector::DistSquared2D(Here,S.RailSeat)<245.*245.)return;
        const auto Q=H.Project(Near);
        const float X=float(Q.X/Unit);
        float Y=float(Q.Y/Unit);
        if(Q.Z<=0||X<145||X>W-145||Y<212||Y>Height-179)return;
        if(FMath::Abs(X-C)<93&&FMath::Abs(Y-M)<101)Y=M+98;
        if(S.Current>=0&&S.Current<Beacons)
        {
            const auto Order=H.Project(Destination(F,S,S.Current)+FVector(0,0,205));
            if(Order.Z>0&&FMath::Abs(Order.X/Unit-X)<140.&&FMath::Abs(Order.Y/Unit-Y)<81.)return;
        }
        if(F.GetWorld()->LineTraceTestByChannel(F.Eye->GetComponentLocation(),Near,ECC_Visibility,
            FCollisionQueryParams(NAME_None,false,&F)))return;
        const auto Label=FString(TEXT("Cover   "))+DistanceTo(S.RailSeat);
        const float Span=FMath::Clamp(FluxTextWidth(Label,14)+20.f,85.f,136.f);
        Box(X-Span*.5f,Y-25,Span,22,Dark);
        Text(Label,X,Y-23,14,White,true,Span-8);
        // The same white rail and short perpendicular tick as the inset.
        Line(X-13,Y+7,X+13,Y+7,7.f,Dark);
        Line(X,Y,X,Y+7,7.f,Dark);
        Line(X-13,Y+7,X+13,Y+7,3.f,White);
        Line(X,Y,X,Y+7,3.f,White);
    }
    void Hostiles(Markers::FBoard& Seats)const
    {
        const FVector Eye=F.Eye->GetComponentLocation();
        const FCollisionQueryParams Query(NAME_None,false,&F);
        struct FBadge
        {
            const FHostile* Bot;
            float X,Y,Span;
            int32 Rank;
            bool Caller,Lead,Side,Moving;
        };
        TArray<FBadge,TInlineAllocator<16>> Tags;
        for(const auto& B:F.Bots)
        {
            const bool Lead=B.Actor&&(S.Leader.Get()==B.Actor||B.Actor==S.Dispatch.Warden.Get());
            if(B.Boss()&&Lead)
            {
                Box(C-194,25,388,76,Dark);
                Text(Highcourt::Name(B),C,30,19,White,true,354);
                Bar(C-179,56,358,6,B.HP/FMath::Max(1.f,B.Max),Red);
                const auto Instruction=B.Diadem?Highcourt::Coach(B,F):FString();
                Text(Instruction.IsEmpty()?FString::Printf(TEXT("PHASE %d    /    %d%%"),S.Phase+1,
                    FMath::CeilToInt(100.f*B.HP/FMath::Max(1.f,B.Max))):Instruction,C,70,15,Amber,true,352);
            }
            const auto Q=H.Project(B.At(211));
            const float X=float(Q.X/Unit),Y=float(Q.Y/Unit);
            if(Q.Z<=0||X<55||X>W-55||Y<100||Y>Height-137||FVector::DistSquared2D(B.Pos,Eye)>5200.*5200.)continue;
            if(F.GetWorld()->LineTraceTestByChannel(Eye,B.At(115),ECC_Visibility,Query))continue;
            const bool Side=B.Actor&&S.SideMove.Runner.Get()==B.Actor;
            const bool Moving=B.Actor&&S.Freight.Carrier.Get()==B.Actor;
            const bool Caller=S.Call.Live()&&B.Actor&&S.Sentries[0].Get()==B.Actor;
            const float Span=Lead||Moving||Caller?91.f:52.f;
            const int32 Priority=Caller?0:(Side||Moving||Lead)?1:B.Wind>0.f?2:3;
            Tags.Add(FBadge{&B,X,Y,Span,Priority,Caller,Lead,Side,Moving});
        }
        // A nearby drone cannot draw its health bar over the signal timer.
        // Keep the stable enemy order within each priority and project once.
        for(int Rank=0;Rank<4;++Rank)for(const auto& Tag:Tags)
        {
            if(Tag.Rank!=Rank)continue;
            const auto& B=*Tag.Bot;
            const bool Caller=Tag.Caller,Lead=Tag.Lead,Side=Tag.Side,Moving=Tag.Moving;
            const float Span=Tag.Span;
            const bool Named=Side||(Moving&&S.Current!=Cache);
            const float Half=FMath::Max(Span*.5f+2.f,Named?36.f:0.f);
            const auto Seat=Seats.Label(Tag.X,Tag.Y,Half,Caller?27.f:Named?22.f:2.f,B.Wind>0.f?12.f:7.f,Rank<2);
            if(!Seat.Shown)continue;
            const float X=Seat.X,Y=Seat.Y;
            if(Caller)
            {
                Box(X-46,Y-27,92,25,Dark);
                Text(TEXT("SIGNAL"),X,Y-26,13,White,true);
                Bar(X-44,Y-9,88,4,S.Call.Fraction(),S.Call.Time>2.f?Amber:Red);
            }
            else if(Side||(Moving&&S.Current!=Cache))
            {
                Box(X-36,Y-22,72,18,Dark);
                Text(Side?TEXT("FLANK"):TEXT("CARGO"),X,Y-21,13,Amber,true);
            }
            Box(X-Span*.5f-2,Y-2,Span+4,9,Dark);
            Bar(X-Span*.5f,Y,Span,5,B.HP/FMath::Max(1.f,B.Max),(Lead||Moving||Side)?Amber:Red);
            if(B.Wind>0.f)Bar(X-Span*.5f,Y+8,Span,4,1.f-B.Wind/FMath::Max(.01f,B.WindMax),Amber);
            if(FMath::Abs(X-Tag.X)>9.f||FMath::Abs(Y-Tag.Y)>9.f)
            {
                // Put the small pointer inside the badge. Never draw a
                // leader through other text or across the player's reticle.
                const float Edge=FMath::Clamp(Tag.X-X,-Half+4.f,Half-4.f);
                Box(X+Edge-2,Y+(Tag.Y>=Y?5.f:-2.f),4,2,White);
            }
        }
        for(const auto& Number:F.Numbers)
        {
            const auto Q=H.Project(Number.Pos);
            if(Q.Z<=0)continue;
            const FString Value=FString::FromInt(FMath::RoundToInt(Number.Amount));
            const float Half=FluxTextWidth(Value,19)*.5f+2.f;
            const auto Seat=Seats.Hit(float(Q.X/Unit),float(Q.Y/Unit),Half);
            if(!Seat.Shown)continue;
            const float X=Seat.X,Y=Seat.Y;
            Text(Value,X+1,Y+1,19,Dark,true);
            Text(Value,X,Y,19,Number.Crit?Amber:White,true);
        }
    }
    void Reticle(float& X,float& Y)const
    {
        X=C;Y=M;
        if(S.Third&&!S.AimAt.IsNearlyZero())
        {
            const auto Q=H.Project(S.AimAt);
            if(Q.Z>0)
            {
                X=FMath::Clamp(float(Q.X/Unit),22.f,W-22.f);
                Y=FMath::Clamp(float(Q.Y/Unit),22.f,Height-22.f);
            }
        }
    }
    void Aim(float X,float Y)const
    {
        const float Gap=FMath::Clamp(5.f+P.SpreadFor(P.Equipped)*2.8f,6.f,19.f)*(1-.52f*F.Aim)+F.Kick*8;
        for(int32 Sign:{-1,1})
        {
            const float D=Sign*Gap-(Sign<0?8:0);
            Box(X+D-1,Y-2,10,4,Dark);Box(X-2,Y+D-1,4,10,Dark);
            Box(X+D,Y-1,8,2,White);Box(X-1,Y+D,2,8,White);
            if(F.Hit>0||F.ConfirmKill>0||S.ShotBlocked)
            {
                const auto Tint=F.ConfirmKill>0||S.ShotBlocked?Red:F.ConfirmCrit>0?Amber:Jade;
                for(int32 J:{-1,1})Line(X+Sign*8,Y+J*8,X+Sign*15,Y+J*15,2.4f,Tint);
            }
        }
        Box(X-2,Y-2,4,4,Dark);Box(X-1,Y-1,2,2,S.ShotBlocked?Red:Amber);
        ImpactCue::Draw(F.LastImpact,F.SinceHit,F.GetControlRotation().Yaw,
            F.OutputCab.Applied.Flash<100||F.Tune[6]<=.5f,
            [&](FVector2D A,FVector2D B,FLinearColor Ink,float Thickness)
            {Line(C+float(A.X),M+float(A.Y),C+float(B.X),M+float(B.Y),Thickness,Ink);});
    }
    void Info()const
    {
        const bool Done=S.Paid(P.OutlandsTaken);
        const bool Waves=S.Swarm.Active();
        const auto Tone=Waves?WaveInk():S.Dispatch.Active()?Blue:S.Freight.Active()?S.Freight.Urgent()?Red:Amber:
            S.Rival.Running?S.Rival.Jammed>0.f?Jade:Red:Done&&!S.BossUp?Jade:Amber;
        Box(27,22,340,130,Dark);Box(27,22,4,130,Tone);
        if(Waves)Text(S.Site==Home&&Stronghold(P)?TEXT("OUTLANDS    /    FINAL DEFENSE"):
            TEXT("OUTLANDS    /    DOCK DEFENSE"),44,32,14,Tone,false,247);
        else if(S.Dispatch.Active())Text(TEXT("LANTERN LINES     /     FREIGHT"),44,32,14,Tone);
        else Text(FString::Printf(TEXT("%s    /    %02d OF 50 SECURED"),*FString(ReachName(S.Reach)).ToUpper(),
            Pop(P.OutlandsTaken)),44,32,14,Tone,false,247);
        Stars(301,33,Risk(S.Site));
        Text(AreaName(S.Site,S.Reach),44,52,25,White,false,309);
        Text(Waves?WaveTitle():Headline(F,S),44,85,17,Tone,false,Waves?306.f:271.f);
        if(!Waves&&!S.Dispatch.Active()&&!Done&&!S.BossUp&&!S.Freight.Active())Text(FString::Printf(TEXT("%d/3"),CountPins(S.Task)),319,85,16,White);
        const FString Instruction=Waves?WaveAdvice():S.BossUp?TEXT("Dodge red ground strikes. Aim for weak points."):
            S.Dispatch.Active()?DispatchHint(S):
            S.Freight.Chasing()?FString::Printf(TEXT("%d m to the %s exit"),
                S.Freight.MetresToExit(),DirectionName(S.Freight.Exit)):
            S.Freight.Active()?TEXT("Approach the carrier or open fire."):
            S.Call.Live()?TEXT("Stop SIGNAL or block a shot in cover."):
            S.Current==Cache&&S.Freight.Sealed()?TEXT("Claim the cache for extra XP and Alloy."):
            S.Current==Cache&&S.Freight.Offered()?S.Marked==Cache?TEXT("Move 17 m away to draw out the guards."):
                TEXT("Track the cache for an optional chase."):
            S.Current==Cache?TEXT("Walk to the cache to receive your gear."):
            S.Rival.Running?S.Rival.Jammed>0.f?TEXT("Jammed. Hit the stunned captain now."):
                S.Rival.Blocks>=3?TEXT("Eliminate the captain before cargo lifts."):
                S.Rival.Warning?TEXT("Scan incoming. Tuck in facing the captain."):
                TEXT("Block in cover or kill the captain."):
            S.ClaimAt(S.Current)||(S.Claim>=0&&S.Hold>0.f)?
                S.Rival.Cool>0.f?TEXT("Step away from the site, then return."):
                TEXT("Stay within 5 m of the triangle to start."):
            S.Loaded?TEXT("Bring the lifepod to the district dock."):
            S.Focus!=S.Site?FString(TEXT("Route to "))+AreaName(S.Focus,S.Reach):
            S.Site==Home&&Stronghold(P)?TEXT("Stay by the dock to start the final waves."):
            CanDispatch(F,S)?TEXT("Lantern Line ready. Map, District, then D."):
            Done?Crowned(P)?(P.OutlandsCycle<LastCycle?TEXT("Chart a new region from the map."):
                TEXT("All regions secured. Revisit any dock.")):TEXT("Find a crossing or choose a route on the map."):
            S.Task==7?TEXT("Stand by the dock to start the waves."):
            S.Kind==EJob::Courier&&S.Drone.IsValid()&&!S.DroneMoving?TEXT("Get within 12 m to start the courier."):
            JobHint(S.Kind,CountPins(S.Task),S.Race);
        Text(Instruction,44,111,16,ValveVisible()?Blue:White,false,306);
        if(Waves)WaveWatch();
        else if(S.Dispatch.Active())Bar(44,139,302,4,DispatchFill(S),Blue);
        else if(S.Freight.Chasing())Bar(44,139,302,4,S.Freight.Clock/S.Freight.Total,Amber);
        else if(S.Rival.Running)Bar(44,139,302,4,S.Rival.Remaining/S.Rival.Total,Tone);
        else if(S.Call.Live())Bar(44,139,302,4,S.Call.Fraction(),S.Call.Time>2.f?Amber:Red);
        else if(S.Hold>0)Bar(44,139,302,4,S.Hold/(S.Task==7||Done?1.35f:Channel(S.Kind)),S.Link==ELink::Fading?Amber:Jade);
        else if(!Done)for(int32 I=0;I<3;++I)Box(44+I*102,139,98,4,(S.Task&Bit(I))?Jade:Track);
        if(!Waves&&!S.Dispatch.Active()&&S.Kind==EJob::Race&&S.Race>0.f&&S.Task!=7)
        {
            Box(27,155,164,28,Dark);
            Text(FString::Printf(TEXT("Flood bonus    %.1fs"),S.Race),43,160,16,Amber);
        }
        if(F.SaveFail)
        {
            Box(28,193,Waves?269:321,Waves?22:26,Dark);
            Text(Waves?TEXT("Save failed. Check storage."):TEXT("Save failed. Check storage before quitting."),
                42,Waves?195:198,16,Red,false,Waves?241:293);
        }
    }
    void SpellTiles(const FSpellTray& Row,float Start)const
    {
        Box(Start,Height-99,191,20,Dark);
        Text(FString::Printf(TEXT("Mana    %d / %d"),FMath::FloorToInt(Row.Mana),FMath::RoundToInt(Row.Maximum)),
            Start+95.5f,Height-97,14,Blue,true,178);
        Bar(Start,Height-81,191,2,Row.Mana/Row.Maximum,Blue);
        for(int32 I=0;I<2;++I)
        {
            const auto& Card=Row.Slot[I];
            const float X=Start+I*98;
            Box(X,Height-78,93,55,Dark);
            Text(I?TEXT("LT + RB / 2"):TEXT("LT + LB / 1"),X+46.5f,Height-75,13,Gray,true,85);
            if(Card.School<0)
            {
                Text(TEXT("Unbound"),X+46.5f,Height-56,15,Gray,true,85);
                continue;
            }
            const bool Waiting=(!Card.Repeat&&Card.Seconds>0.f)||Card.Winding;
            const auto Tone=Waiting?Gray:!Card.Affordable?Amber:Card.Repeat?Jade:Blue;
            const FString Name=Card.Repeat?FString(ANSI_TO_TCHAR(SpellRecast::Cards[Card.School].Name)):
                FluxVerses::Label(P,Card.School);
            const FString Detail=Card.Winding?FString(TEXT("Preparing")):
                Waiting?FString::Printf(TEXT("%.1f s"),FMath::Max(.1f,Card.Seconds)):
                Card.Repeat?FString::Printf(TEXT("Again   %.0f MP"),Card.Cost):FString::Printf(TEXT("%.1f MP"),Card.Cost);
            Bar(X,Height-78,93,2,Card.Fill,Tone);
            Text(Name,X+46.5f,Height-60,15,Waiting?Gray:White,true,87);
            Text(Detail,X+46.5f,Height-42,14,Tone,true,85);
        }
    }
    bool Tucked()const
    {
        return S.InCover&&S.Seam<=0.f&&S.Peek<=0.f&&F.Aim<.06f&&!F.Firing&&
            !F.SpellAim&&F.DashCD<=0.f&&S.BlockedVault<=0.f&&!S.Roll.Active();
    }
    Markers::FRect RollBounds()const
    {
        return {W-323.f,Height-(F.OutputCab.Applied.Compact?151.f:167.f),W-27.f,Height-120.f};
    }
    void Readout()const
    {
        const float Y=Height-116;
        const auto V=CombatGauges::Vitals(F.HP,P.MaxHP(),F.Shield,F.LastImpact.PriorHP,F.LastImpact.PriorShield,
            F.SinceHit,F.Tune[6]<=.5f||F.OutputCab.Applied.Flash<100);
        const auto Clip=CombatGauges::Weapon(F.Ammo,P.Magazine(),F.Reload,P.ReloadTime());
        using EReserve=CombatGauges::EReserve;
        Box(27,Y,323,93,Dark);
        Text(FString::Printf(TEXT("%s     LV %d"),Crew::Name(P.Hero),P.Level),42,Y+8,19,White,false,V.Critical?156:176);
        Text(FString::Printf(TEXT("%d / %d HP"),FMath::CeilToInt(F.HP),FMath::CeilToInt(P.MaxHP())),224,Y+10,16,
            V.Critical?Red:White,false,113);
        if(V.Critical)
        {
            Box(27,Y,4,93,Red);
            Box(211,Y+11,4,9,Red);Box(211,Y+22,4,3,Red);
        }
        Bar(42,Y+36,291,10,V.Health,V.Critical?Red:Jade);
        if(V.Barrier>0.f||V.Absorbed>0.f)Bar(42,Y+30,291,4,V.Barrier,Blue);
        if(V.Damage>0.f)
            Box(42+291*V.Health,Y+36,291*V.Damage,10,FLinearColor(1.f,.55f,.12f,V.Opacity));
        if(V.Absorbed>0.f)
            Box(42+291*V.Barrier,Y+30,291*V.Absorbed,4,FLinearColor(.69f,.92f,1.f,V.Opacity));
        const auto Grade=ReadClass(F);
        const FString LevelText=FString::Printf(TEXT("XP    %d / %d"),P.XP,P.NextXP());
        const float LevelFill=float(P.XP)/FMath::Max(1,P.NextXP());
        if(Grade.Promoted)
        {
            const TCHAR* Reward=Grade.Skill&&Grade.Echo?TEXT("+1 skill   +1 echo"):
                Grade.Skill?TEXT("+1 skill point"):Grade.Echo?TEXT("+1 echo point"):TEXT("Rank gained");
            Text(FString::Printf(TEXT("%s   RANK %d"),*P.CallingName(),Grade.Rank),42,Y+54,15,Jade,false,159);
            Text(Reward,212,Y+54,15,White,false,121);
            Bar(42,Y+77,291,4,Grade.Fill,Jade);
        }
        else if(F.OutputCab.Applied.Compact)
        {
            Text(LevelText,42,Y+54,15,Gray,false,291);
            Bar(42,Y+77,291,4,LevelFill,Amber);
        }
        else
        {
            Text(LevelText,42,Y+54,15,Gray,false,128);
            Text(FString::Printf(TEXT("%s   R%d"),*P.CallingName(),Grade.Rank),181,Y+54,15,Blue,false,152);
            Bar(42,Y+77,128,4,LevelFill,Amber);
            Bar(181,Y+77,152,4,Grade.Fill,Blue);
        }
        // Keep peek, vault and incoming-shot advice in the central row.
        // A transfer is conditional on finding another wall on the evade.
        if(Tucked())
        {
            const auto R=RollBounds();
            Box(R.L,R.T,R.R-R.L,R.B-R.T,Dark);
            Box(R.L,R.T,3,R.B-R.T,Blue);
            if(F.OutputCab.Applied.Compact)
                Text(TEXT("B + LS / Ctrl + move    Roll or evade"),R.L+14,R.T+6,16,White,false,270);
            else
            {
                Text(TEXT("B + LS / Ctrl + move"),R.L+14,R.T+4,15,Blue,false,270);
                Text(TEXT("Roll to nearby cover or evade"),R.L+14,R.T+23,17,White,false,270);
            }
        }
        Box(W-323,Y,296,93,Dark);
        Text(P.Gun(P.Equipped).Name,W-308,Y+9,19,White,false,262);
        const bool Reload=Clip.State==EReserve::Cycling;
        const auto AmmoInk=Reload?Blue:Clip.State==EReserve::Empty?Red:Clip.State==EReserve::Low?Amber:White;
        Text(FString::Printf(TEXT("%02d"),F.Ammo),W-308,Y+33,36,AmmoInk,false,73);
        Text(FString::Printf(TEXT("/ %d"),P.Magazine()),W-229,Y+45,19,Gray,false,66);
        const FString Caption=Reload?FString::Printf(TEXT("RELOAD  %d.%ds"),Clip.Tenths/10,Clip.Tenths%10):
            Clip.State==EReserve::Empty?TEXT("EMPTY"):Clip.State==EReserve::Low?TEXT("LOW AMMO"):
            S.Third?TEXT("SHOULDER"):TEXT("FIRST PERSON");
        Text(Caption,W-100,Y+46,14,AmmoInk,true,111);
        Bar(W-308,Y+77,266,4,Clip.Fill,AmmoInk);
        if(Clip.Notch>0.f)
        {
            const float Threshold=W-308+266*Clip.Notch;
            Box(Threshold-2,Y+74,5,10,Dark);
            Box(Threshold,Y+74,2,10,Amber);
        }
        const auto& Bank=F.Arts;
        const auto Spells=ReadSpells(F);
        const auto Showing=[](const FPathCast& Slot){
            return Slot.Plan.Valid()&&(Slot.FollowOffer().Pending()||Slot.CanReturn()||Slot.Armed());
        };
        if(!Spells.Visible&&(Bank.Grip.Open()||Showing(Bank.Slots[0])||Showing(Bank.Slots[1])||Showing(Bank.Slots[2])))
        {
            for(int32 I=0;I<3;++I)
            {
                const auto& Slot=Bank.Slots[I];
                if(!Slot.Plan.Valid())continue;
                const auto Offer=Slot.FollowOffer();
                const bool Learned=Slot.Plan.CanCast(Bank.Loan),Next=Offer.Pending();
                const float X=C-224+I*152;
                const TCHAR* Key=I==0?TEXT("Y + LB / 4"):I==1?TEXT("Y + X / 5"):TEXT("Y + RB / 6");
                FString Stage;
                if(Next)Stage=TEXT("   ")+Slot.FollowTag(true);
                else if(Slot.CanReturn()||Slot.Armed())
                {
                    const int32 Left=FluxSeas::Remaining(Slot.Art().Span-Slot.Elapsed);
                    Stage=FString::Printf(TEXT("   %d.%ds"),Left/10,Left%10);
                }
                const FString Value=!Learned?FString(TEXT("Learn root")):Next?FString(ANSI_TO_TCHAR(Slot.FollowName())):
                    Slot.CanReturn()?FString(TEXT("Recall")):Slot.Armed()?FString(TEXT("Cast again")):
                    !Slot.Up&&Slot.CD>0?FString::Printf(TEXT("%.1f s"),Slot.CD):FString(ANSI_TO_TCHAR(Slot.Art().Label));
                const auto Ink=Offer.Ready()?Amber:!Learned?Dim:Slot.Color;
                Box(X,Height-78,146,55,Dark);
                if(Learned)Bar(X,Height-78,146,3,Slot.Up?1.f-Slot.Progress():1.f-Slot.CD/FMath::Max(1.f,Slot.Period),Ink);
                Text(FString(Key)+Stage,X+73,Height-70,13,Offer.Ready()?Amber:Gray,true,138);
                Text(Value,X+73,Height-50,17,Learned?White:Dim,true,137);
            }
            return;
        }
        // Keep the class signature separate from the operator power. All
        // five controls stay in the clear space between health and ammo.
        const bool Marks=FluxWaymark::Rank(P.Level)>0;
        const auto& Meter=F.Waymarks.Meter;
        const bool Ready=Marks&&Meter.Full(P.Level);
        const float Start=C-276;
        if(Spells.Visible)SpellTiles(Spells,Start);
        else if(Marks)
        {
            const bool Spent=F.Waymarks.Used&&F.Age<F.Waymarks.ReceiptUntil;
            const auto Accent=Ready?Amber:Spent?Jade:Blue;
            const FString Status=Ready?FString(TEXT("WAYMARK    Choose one")):
                Spent?F.Waymarks.Used==1?FString(TEXT("Shelter    Evade ready")):FString(TEXT("Surge    Spell recovery")):
                FString::Printf(TEXT("WAYMARK %d     %d / %d"),FluxWaymark::Rank(P.Level),Meter.Progress,FluxWaymark::Target(P.Level));
            Box(Start,Height-99,191,20,Dark);
            Text(Status,Start+95.5f,Height-97,14,Accent,true,178);
            Bar(Start,Height-81,191,2,float(Meter.Progress)/FluxWaymark::Target(P.Level),Accent);
        }
        // This is the same gesture as a dash. Show its extension only for
        // a worn cape art and leave the ordinary evade timer visible below.
        const auto Cloth=ReadCape(F);
        if(Cloth.Art>=0)
        {
            const auto Accent=Cloth.Holding?Amber:Cloth.Ready?Jade:Blue;
            const FString Name=ANSI_TO_TCHAR(FluxAttire::Arts[Cloth.Art]);
            const FString Prompt=Cloth.Holding?FString(TEXT("Keep holding    ")) + Name:
                Cloth.Ready?FString(TEXT("Hold B / CTRL    ")) + Name:
                Cloth.Cooldown>0.f?FString::Printf(TEXT("%s    %.1f s"),*Name,Cloth.Cooldown):
                FString::Printf(TEXT("%s    Wait for evade"),*Name);
            Box(Start+196,Height-99,222,20,Dark);
            Text(Prompt,Start+307,Height-97,14,Accent,true,212);
            Box(Start+196,Height-81,222,2,Accent);
        }
        const float Values[]={F.Heal,F.Pulse,F.DashCD,F.HeroCD};
        const TCHAR* NovaKey=P.Edges.Layout==2?(P.QuickEnabled?TEXT("LT + R3 / F"):TEXT("R3 / F")):TEXT("RB / F");
        const TCHAR* Keys[]={TEXT("LB / E"),NovaKey,TEXT("B / CTRL"),TEXT("DOWN / Z")};
        const TCHAR* Labels[]={Ready?TEXT("Heal + shield"):TEXT("Heal"),Ready?TEXT("Nova + mana"):TEXT("Nova"),
            TEXT("Evade"),Crew::Power(P.Hero)};
        for(int32 I=Spells.Visible?2:0;I<4;++I)
        {
            const float X=Start+I*98,Span=I==3?124.f:93.f;
            const auto Accent=Ready&&I<2?Amber:Blue;
            Box(X,Height-78,Span,55,Dark);
            Box(X,Height-78,Span,2,Values[I]>0?Track:Accent);
            Text(Keys[I],X+Span*.5f,Height-70,13,Gray,true);
            Text(Values[I]>0?FString::Printf(TEXT("%.1f s"),Values[I]):FString(Labels[I]),X+Span*.5f,Height-50,17,
                Values[I]>0?Dim:Ready&&I<2?Amber:White,true,Span-8);
        }
        const auto& Call=F.Calling;
        const int32 Id=P.Calling();
        if(!FluxClasses::Valid(Id))return;
        const bool Bound=Call.Id()==Id,Active=Bound&&Call.Active(),Cooling=Bound&&!Active&&Call.CD>0.f;
        const float Ratio=Active?Call.Ratio():Cooling?1.f-Call.CD/FMath::Max(1.f,Call.Period):1.f;
        const FString Key=Active?FString::Printf(TEXT("ACTIVE    %.1f s"),Call.Time):
            Cooling?FString::Printf(TEXT("LT + Y / 3    %.1f s"),Call.CD):FString(TEXT("LT + Y / 3"));
        const float SigX=Start+423;
        // One status strip above the signature. Shared recovery remains
        // visible even when the player switches paths while cooling down.
        if(P.DockXP.IsValidIndex(P.DockPath))
        {
            const int32 Path=P.DockPath,Tier=Dockcraft::Rank(P.DockXP[Path]);
            const bool Waiting=S.SkillWait>0.f;
            const FLinearColor DockColor=Path==0?Jade:Path==1?Amber:FLinearColor(.62f,.67f,1.f);
            const int32 WaitTenths=FMath::Max(1,FMath::CeilToInt(10.f*S.SkillWait));
            const FString Readiness=Waiting?FString::Printf(TEXT("%s   %d.%ds"),DockName(Path),WaitTenths/10,WaitTenths%10):
                FString::Printf(TEXT("%s  R%d"),DockName(Path),Tier);
            Box(SigX,Height-99,141,20,Dark);
            Text(Readiness,SigX+70.5f,Height-97,14,S.SkillFlash>.0f?White:Waiting?Gray:DockColor,true,132);
            Bar(SigX,Height-81,141,2,1.f-S.SkillWait/Dockcraft::Cooldown(Path,Tier),DockColor);
        }
        Box(SigX,Height-78,141,55,Dark);
        Bar(SigX,Height-78,141,3,Ratio,Active?Amber:Blue);
        Text(Key,SigX+70.5f,Height-70,13,Active?Amber:Gray,true,129);
        Text(ANSI_TO_TCHAR(FluxClasses::Roster[Id].Power),SigX+70.5f,Height-50,17,
            Cooling?Dim:White,true,132);
    }
    void Feedback()const
    {
        const int32 Way=GateHere(F,S);
        const bool Danger=F.Zones.ContainsByPredicate([&](const FZone& Z)
        {
            return !Z.Spent&&Z.Life>0.f&&FVector::DistSquared2D(Z.Pos,F.GetActorLocation())<FMath::Square(double(Z.Radius));
        });
        const bool Incoming=S.InCover&&S.Wall.Low()&&S.Seam<=0.f&&(
            F.Bolts.ContainsByPredicate([&](const FVolley& Bolt)
            {
                const auto Gap=F.GetActorLocation()-Bolt.Pos;
                const auto Travel=Bolt.Velocity.GetSafeNormal2D();
                return Gap.SizeSquared()<2700.*2700.&&(Gap.GetSafeNormal2D()|Travel)>.92&&
                    FrontCover(Travel|S.Wall.Normal,true,true);
            })||F.Bots.ContainsByPredicate([&](const FHostile& Bot)
            {
                return (Bot.Type==1||Bot.Type==3)&&Bot.Wind>0.f&&Bot.HP>0.f&&
                    FVector::DistSquared2D(Bot.Lock,F.GetActorLocation())<280.*280.&&
                    FrontCover((Bot.Lock-Bot.Pos).GetSafeNormal2D()|S.Wall.Normal,true,true);
            }));
        const FString Tip=Danger?TEXT("MOVE OUT     /     B or CTRL to evade"):S.Front>=0?
            FString::Printf(TEXT("Squall from %s    %.1fs    /    Take cover or dodge"),DirectionName(S.Front),S.Squall):
            Way>=0?FString::Printf(TEXT("A / SPACE    %s to %s"),Ferry(S.Site,Way)?TEXT("Ferry"):TEXT("Cross"),AreaName(Neighbor(S.Site,Way),S.Reach)):
            S.BlockedVault>0.f&&S.InCover?TEXT("Vault blocked     /     Release forward and tap A to leave"):
            S.Roll.Active()?TEXT("COVER ROLL"):S.Vault.Active()?TEXT("VAULT"):S.InCover?S.Guard>0?
                (S.Wall.Low()?TEXT("SHOT BLOCKED     /     LT or RMB to return fire"):TEXT("SHOT BLOCKED")):
            Incoming?(S.Peek>0.f?TEXT("INCOMING    /    Release both triggers or mouse buttons"):
                TEXT("INCOMING    /    Stay low until the shot passes")):
            S.Wall.Low()?(F.Aim>.4f?TEXT("Release aim to tuck   /   Pull back to leave   /   B or CTRL to evade"):
                TEXT("LT / RMB   Peek      A / SPACE   Leave      Forward + A   Vault")):
            TEXT("Tall cover     /     Slide to the edge or pull back to leave"):
            S.Candidate.Good()?TEXT("A / SPACE    Take cover"):
            S.RailHint>0.f&&!F.OutputCab.Applied.Compact?TEXT("White bar marks cover   /   Face the wall and press A or SPACE"):
            F.Calling.Active()&&FluxClasses::Extended(F.Calling.Id())&&!F.Calling.Sequence.Released()?
            FString::Printf(TEXT("%s     /     %s     %.1fs"),F.Calling.Sequence.Stage?TEXT("Finish"):TEXT("Signature"),
                ANSI_TO_TCHAR(FluxAspects::Rule(F.Calling.Id()).Prompt),F.Calling.Time):
            F.Arts.Grip.Open()?TEXT("HOLD Y    /    Press a path button to cast or repeat"):
            S.Tempt>.06f&&S.Tempt<.55f?TEXT("Release X to swap shoulders   /   Hold to switch view"):
            S.Dispatch.Phase==EDispatch::Storm&&S.Dispatch.Started?TEXT("LT / RMB    Aim inside the brackets"):
            S.Dispatch.Active()?TEXT(""):
            S.Link==ELink::Off&&S.TravelAge<8.f&&S.Site==Home&&S.Task==0&&!S.Paid(P.OutlandsTaken)&&!S.Freight.Active()&&
                !F.OutputCab.Applied.Compact?TEXT("ALT or LT + X   Swap shoulder     /     A or SPACE near a wall   Cover"):TEXT("");
        if(!Tip.IsEmpty())
        {
            const float L=FMath::Clamp(FluxTextWidth(Tip,16)+28.f,118.f,554.f);
            Box(C-L*.5f,Height-131,L,30,Dark);
            Text(Tip,C,Height-126,16,Danger?Red:S.Front>=0?Blue:S.Guard>0?Jade:Incoming?Amber:White,true,L-17);
        }
        const bool Casting=F.SpellNoteTime>0.f&&!F.SpellNote.IsEmpty();
        const bool Loot=!Casting&&F.ToastTime>0&&!F.Toast.IsEmpty();
        const FString Notice=Casting?F.SpellNote:Loot?F.Toast:S.Link!=ELink::Off?ReadContact(S):S.Notice>0?S.Receipt:FString();
        if(!Notice.IsEmpty())
        {
            const float Span=FMath::Clamp(FluxTextWidth(Notice,16)+28.f,197.f,513.f);
            Box(C-.5f*Span,110,Span,30,Dark);
            Text(Notice,C,115,16,Loot?F.NoticeColor:!Casting&&S.Link==ELink::Steady?Jade:Amber,true,Span-19);
        }
    }
};
}

bool FOutlands::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)
{
    if(!State||!State->Active||!Outland::Journey(F)||!F.Ready||F.Quick.Active||F.Technique.Board||
        F.Blades.Open||F.KitBag.Active||F.BenchDesk.Active||F.Settings||F.Dossier.Active||F.ConfirmQuit||
        F.GearStudio.Active||F.Classes.Active||F.Reel.Active||F.Deck.Visible||F.PadLink.Protection.Visible())return false;
    Outland::Display::FPage Page(HUD,F,Canvas,*State);
    if(F.Chart&&F.Menu)
    {
        if(State->Panel)Outland::Survey(F,*State);
        Page.Atlas(FirstPerson);
        return true;
    }
    if(F.Menu||F.Dead||F.Clear||F.Wait>0.f)return false;
    Page.RailCue();
    float AimX=0,AimY=0;
    Page.Reticle(AimX,AimY);
    Outland::Markers::FBoard Labels(Page.W,Page.Height,AimX,AimY,
        F.SpellNoteTime>0.f||F.ToastTime>0.f||Page.S.Notice>0.f||Page.S.Link!=Outland::ELink::Off,
        Page.S.Kind==Outland::EJob::Race&&Page.S.Race>0.f,F.SaveFail);
    if(Page.S.Swarm.Active())Labels.Mark(Page.WatchBounds());
    if(Page.Tucked())Labels.Mark(Page.RollBounds());
    Page.Guide(Labels);
    Page.Hostiles(Labels);
    Page.Aim(AimX,AimY);
    Page.Info();
    Page.Radar();
    Page.Readout();
    F.Pets.Draw(HUD,F,Canvas);
    Page.Feedback();
    return true;
}
