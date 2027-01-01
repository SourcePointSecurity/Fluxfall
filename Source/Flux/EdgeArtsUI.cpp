#include "EdgeArts.h"
#include "EdgeArtsDiagram.h"
#include "EdgeFight.h"
#include "Field.h"
#include "EdgeTabs.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace EdgeArts
{
namespace Desk
{
constexpr int Left=48,Top=157,RowHeight=55,CellH=49,CellW=206,First=188,Step=214;
static FString Key(const AField& F)
{
    const auto& B=F.P->Edges;
    return B.Layout==0&&F.P->QuickEnabled&&!F.Proof.Active?TEXT("LT + R3"):EdgeText::Layout(B.Layout);
}
static const FLinearColor Ink(.003f,.008f,.016f),Panel(.009f,.019f,.032f),Track(.023f,.044f,.067f),
    Rule(.058f,.092f,.129f),Aqua(.24f,1.f,.84f),Teal(.019f,.105f,.121f),
    Paper(.97f,.98f,1.f),Pale(.59f,.72f,.81f),Muted(.34f,.46f,.56f),Gold(1.f,.67f,.27f);
static FString TextOf(const char* Copy){return FString(ANSI_TO_TCHAR(Copy));}
}
}

void FFluxEdgeArts::Open(AField& F,FFluxEdgeFight& Blade)
{
    Page=true;
    Diagram=false;
    Row=0;
    Side=int(EdgeArts::Right(F.P->Edges.ArtChoice(Blade.Family),Row));
    Blade.Notice.Reset();
    if(!Badges.IsValid())
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits/EdgeArts.png");
        if(FPaths::FileExists(Path))Badges.Reset(FImageUtils::ImportFileAsTexture2D(Path));
    }
    FluxSoundAtGain(F.GetWorld(),959,.35f);
}

void FFluxEdgeArts::Input(AField& F,APlayerController& PC,FFluxEdgeFight& Blade,bool Accept,bool Exit)
{
    using namespace EdgeArts;
    using namespace EdgeArts::Desk;
    auto& B=F.P->Edges;
    auto Press=[&](FKey Pad,FKey Board){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Board);};
    auto Hit=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X,Y,W,H);};
    auto Clear=[&](){Blade.Notice.Reset();FluxSoundAtGain(F.GetWorld(),959,.29f);};
    const bool Skills=Press(EKeys::Gamepad_FaceButton_Top,EKeys::Y)||Hit(48,633,225,48);
    if(Exit||Skills)
    {
        if(Skills)Blade.SkillPage=true;
        Page=false;Clear();return;
    }
    if(Press(EKeys::Gamepad_LeftThumbstick,EKeys::T)||Hit(1009,542,222,41))
    {
        Diagram=!Diagram;
        Clear();
        return;
    }
    const int Turn=int(Press(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q));
    const int Flip=int(PC.WasInputKeyJustPressed(EKeys::PageDown))-int(PC.WasInputKeyJustPressed(EKeys::PageUp));
    const int Pick=EdgeTabs::Pick(Blade.Family,Turn,Flip,Hit);
    if(Pick!=Blade.Family)
    {
        Blade.Family=Pick;Blade.Node=0;
        Blade.Choice=EdgeLaw::Family(B.Worn())==Pick?B.Worn():Pick*EdgeLaw::Variants;
        Blade.Picture();
        Row=0;Side=int(Right(B.ArtChoice(Pick),Row));
        Clear();return;
    }
    const int Kind=Blade.Family;
    const int XP=B.Marks(Kind),Route=B.ArtChoice(Kind);
    const int DX=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
    const int DY=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up))+
        int(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))-int(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
    if(DX||DY)
    {
        Row=(Row+DY+Rows)%Rows;
        Side=DX>0?1:DX<0?0:int(Right(Route,Row));
        Clear();return;
    }
    for(int I=0;I<Rows;++I)for(int J=0;J<2;++J)
    {
        if(!Hit(First+Step*J,Top+I*RowHeight,CellW,CellH))continue;
        Row=I;Side=J;Clear();return;
    }
    auto Commit=[&](int Code,const FString& Line)
    {
        if(!B.SetArt(Kind,Code)){Blade.Notice=TEXT("Earn this tier before fitting it.");return;}
        Flow.Cancel();
        F.Store();
        Blade.Notice=F.SaveFail?TEXT("Save failed. Apply again before leaving."):Line;
        FluxSoundAtGain(F.GetWorld(),1125,.42f);
    };
    if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Hit(281,633,294,48))
    {
        Commit(Route^Silent,Enabled(Route)?TEXT("Normal attacks only. Your choices are kept."):
            TEXT("Techniques on. Tap melee to spend full Drive."));
        return;
    }
    if(!(Accept||Hit(873,633,358,48)))return;
    if(!Known(Row,XP))
    {
        Blade.Notice=FString::Printf(TEXT("Earn %d more family XP to open this tier."),Root(Row)-XP);
        return;
    }
    Commit(Select(Route,Row,Side,XP)&Mask,FString::Printf(TEXT("%s fitted for all %s weapons."),
        *TextOf(Node(Kind,Row,Side).Name),EdgeText::Family(Kind)));
}

void FFluxEdgeArts::Draw(AFluxHUD& H,AField& F,UCanvas& C,const FFluxEdgeFight& Blade)const
{
    using namespace EdgeArts;
    using namespace EdgeArts::Desk;
    const auto& B=F.P->Edges;
    const int Kind=Blade.Family,XP=B.Marks(Kind),Code=B.ArtChoice(Kind);
    const int Rank=EdgeLaw::Points(XP),PreviewXP=FMath::Max(XP,Root(Row));
    const bool Unlocked=Known(Row,XP),Chosen=Unlocked&&int(Right(Code,Row))==Side;
    const int Draft=Select(Code,Row,Side,PreviewXP)&Mask;
    const FStroke Preview{EUse::Technique,Blade.Choice,Draft,PreviewXP,false};
    const auto Picked=Node(Kind,Row,Side);
    const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
    const float X0=(C.SizeX-1280*U)*.5f,Y0=(C.SizeY-720*U)*.5f;
    auto Box=[&](float X,float Y,float W,float Height,FLinearColor Color){
        H.DrawRect(Color,X0+X*U,Y0+Y*U,W*U,Height*U);
    };
    auto Text=[&](const FString& S,float X,float Y,float Size,float Width,FLinearColor Color,bool Center=false){
        const float Pixels=FluxTextWidth(S,Size);
        if(Pixels>Width)Size=FMath::Max(12.f,Size*Width/Pixels);
        FluxText(&C,S,X0+X*U,Y0+Y*U,Size*U,Color,Center);
    };
    auto Button=[&](float X,float Y,float W,float Height,const FString& S,FLinearColor Tint,bool Selected=false){
        const bool Hot=Selected||F.Pointer.Over(X,Y,W,Height);
        Box(X,Y,W,Height,Hot?Teal:Track);
        if(Hot)Box(X,Y+Height-3,W,3,Tint);
        Text(S,X+W*.5f,Y+(Height-18)*.46f,16,W-16,Tint,true);
    };
    H.DrawRect(Ink,0,0,C.SizeX,C.SizeY);
    Box(48,29,5,47,Aqua);
    Text(TEXT("MELEE   /   TECHNIQUES"),68,31,31,429,Paper);
    Text(FString::Printf(TEXT("MK %d   /   %d XP"),Rank,XP),508,43,16,140,Gold);
    Button(656,30,187,42,Blade.SkillPage?TEXT("RT / F   Skills"):TEXT("RT / F   Weapons"),Aqua);
    Button(EdgeTabs::FlipX,EdgeTabs::FlipY,EdgeTabs::FlipW,EdgeTabs::FlipH,
        FString::Printf(TEXT("LB / RB    %d/%d    PgDn  >"),1+EdgeTabs::Page(Kind),EdgeTabs::Pages),Pale);
    Button(1070,30,161,42,TEXT("B / Esc   Back"),Paper);
    for(int J=0;J<EdgeTabs::Columns;++J){
        const int I=EdgeTabs::Slot(Kind,J);
        if(!EdgeTabs::Valid(I))continue;
        Button(EdgeTabs::X+EdgeTabs::Pitch*J,EdgeTabs::Top,EdgeTabs::Width,EdgeTabs::Height,
            EdgeText::Tab(I),I==Kind?Aqua:Paper,I==Kind);
    }
    for(int I=0;I<Rows;++I)
    {
        const int Y=Top+I*RowHeight;
        const bool Ready=Known(I,XP);
        Box(Left,Y,130,CellH,Row==I?Track:Panel);
        Text(TextOf(Tier[I]),Left+12,Y+5,16,110,Row==I?Gold:Ready?Pale:Muted);
        Text(FString::Printf(TEXT("MK %d"),Opens[I]),Left+12,Y+27,13,106,Ready?Aqua:Muted);
        for(int J=0;J<2;++J)
        {
            const int X=First+J*Step;
            const bool Fitted=Ready&&int(Right(Code,I))==J;
            const bool Focus=Row==I&&Side==J;
            const bool Over=F.Pointer.Over(X,Y,CellW,CellH);
            Box(X,Y,CellW,CellH,Focus?Teal:Over?Rule:Track);
            if(Focus){Box(X,Y,CellW,2,Gold);Box(X,Y+CellH-2,CellW,2,Gold);}
            if(Fitted)Box(X,Y,4,CellH,Enabled(Code)?Aqua:Muted);
            if(Fitted)
            {
                Box(X+15,Y+20,10,10,Enabled(Code)?Aqua:Muted);
                if(!Enabled(Code))Box(X+17,Y+22,6,6,Track);
            }
            Text(TextOf(Node(Kind,I,J).Name),X+34,Y+14,17,CellW-42,
                Focus?Paper:!Ready?Muted:Fitted?Aqua:Pale);
        }
    }
    Box(628,157,603,379,Panel);
    Box(628,157,4,379,Unlocked?Aqua:Gold);
    if(Badges.IsValid())
    {
        const int Icon=Preview.Mode();
        H.DrawTexture(Badges.Get(),X0+1108*U,Y0+166*U,102*U,102*U,(Icon%4)*.25f,float(Icon/4)/float((Forms+3)/4),.25f,1.f/float((Forms+3)/4));
    }
    Text(FString::Printf(TEXT("%s     /     %s"),EdgeText::Family(Kind),*TextOf(Tier[Row])),656,175,16,425,Pale);
    Text(TextOf(Picked.Name),654,203,30,438,Paper);
    const FString Tag=!Unlocked?FString::Printf(TEXT("MK %d   /   %d XP LEFT"),Opens[Row],Root(Row)-XP):
        !Enabled(Code)?FString(TEXT("TECHNIQUES OFF")):Chosen?FString(TEXT("FITTED")):FString(TEXT("PREVIEW"));
    Text(Tag,656,245,15,430,Unlocked&&Enabled(Code)&&Chosen?Aqua:Gold);
    Box(656,277,545,1,Rule);
    const auto Stats=B.Stats(Blade.Choice,F.P->Level);
    const FString Name=TextOf(Preview.Move().Name);
    const auto Map=FSketch::Make(Preview,Stats);
    if(Diagram)
    {
        constexpr float OX=650.f,OY=294.f;
        const bool Animated=F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>=100;
        const double Sweep=Map.Pulse(F.Clock,Animated);
        const double Wave=Map.Shape.Reach*Map.Scale*Sweep;
        const auto& Shape=Map.Shape;
        const bool Chain=Shape.Pattern==EPattern::Chain,Relay=Shape.Jumps();
        const auto Red=FLinearColor(1.f,.32f,.27f);
        Box(OX,OY,248,220,Ink);
        auto Line=[&](float X,float Y,float X2,float Y2,const FLinearColor& Tint,float W)
        {
            H.DrawLine(X0+(OX+X)*U,Y0+(OY+Y)*U,X0+(OX+X2)*U,Y0+(OY+Y2)*U,Tint,W*U);
        };
        for(int I=0;I<7;++I)Line(34+30*I,10,34+30*I,210,Track,.95f);
        for(int I=0;I<7;++I)Line(15,20+30*I,233,20+30*I,Track,.95f);
        for(int I=1;I<24;++I)for(int J=1;J<20;++J)
        {
            const float X=4.f+10.f*I,Y=10.f+10.f*J;
            const auto Region=Map.Region(X,Y);
            if(Region==FSketch::None)continue;
            const double DX=X-Map.X,DY=Y-Map.Y;
            const bool Moving=Animated&&FMath::Abs(FMath::Sqrt(DX*DX+DY*DY)-Wave)<8.;
            const float R=Moving?2.85f:1.66f;
            const FLinearColor Tint=Region==FSketch::Direct?Aqua:Gold;
            Box(OX+X-R,OY+Y-R,R*2,R*2,Moving?Paper:Tint);
        }
        const float X=float(Map.X),Y=float(Map.Y),AimY=float(Map.Target());
        Line(X,Y,X,AimY,Paper,1.f);
        if(Shape.Pattern==EPattern::Fork)
        {
            const float R=float(Shape.Reach*Map.Scale);
            for(int Sign:{-1,1})Line(X,Y,X+Sign*float(Shape.RightEdge)*R,Y-float(Shape.Left)*R,Paper,1.6f);
        }
        Box(OX+X-9,OY+Y-11,18,21,Ink);
        Line(X-6,Y+6,X,Y-7,Paper,2.5f);Line(X,Y-7,X+6,Y+6,Paper,2.5f);
        Line(X+6,Y+6,X-6,Y+6,Paper,2.5f);
        Box(OX+X-9,OY+AimY-9,18,18,Ink);
        for(int S:{-1,1})
        {
            Line(X-7,AimY,X,AimY+7*S,Red,2.7f);
            Line(X+7,AimY,X,AimY+7*S,Red,2.7f);
        }
        Text(Name,920,291,22,285,Paper);
        Text(FString::Printf(TEXT("%.2f m reach     /     %d max hits"),Shape.Reach*.01,Shape.Maximum),
            920,325,16,286,Aqua);
        const FString Extent=Relay?FString::Printf(TEXT("%.2f m %s from the hit"),Shape.Radius*.01,
            Chain?TEXT("jump"):TEXT("splash")):Shape.Pattern==EPattern::Circle?FString(TEXT("Sweep behind after contact")):
            Shape.Pattern==EPattern::Fork?FString(TEXT("Prongs at 21 degrees each side")):
            Shape.Pattern==EPattern::Line?FString::Printf(TEXT("%.2f m wide lane"),Shape.Radius*.02):
            FString::Printf(TEXT("%d degrees either side"),Preview.Move().Degrees+(Preview.Option(Apex,0)?9:0));
        Text(Extent,920,350,16,286,Gold);
        Text(FString::Printf(TEXT("Contact after %d ms"),
            FMath::RoundToInt(1000.f*Stats.Seconds*1.28f*Preview.Length()*FFluxBladeView::Contact(true))),
            920,376,16,286,Pale);
        Box(920,407,280,1,Rule);
        Text(TEXT("Triangle   /   You"),920,420,15,285,Paper);
        Text(TEXT("Diamond   /   First target"),920,443,15,285,Red);
        Text(TEXT("Teal   /   Direct reach"),920,466,15,285,Aqua);
        Text(Relay||Shape.Pattern==EPattern::Circle?TEXT("Gold   /   After contact"):
            TEXT("Cover blocks contact."),920,489,15,285,Relay||Shape.Pattern==EPattern::Circle?Gold:Pale);
    }
    else
    {
        Text(TextOf(Picked.First),656,293,18,546,Paper);
        Text(TextOf(Picked.Second),656,322,17,546,Aqua);
        Text(TextOf(Guidance(Row)),656,353,16,546,Pale);
        Box(656,388,545,1,Rule);
        Text(FString::Printf(TEXT("%s    /    3 DRIVE"),*Name),656,403,19,395,Gold);
        if(Map.Shape.Jumps())
            Text(FString::Printf(TEXT("%.2f m %s"),Map.Shape.Radius*.01,Map.Shape.Pattern==EPattern::Chain?
                TEXT("jump"):TEXT("splash")),1056,405,15,147,Pale);
        else Text(Unlocked?TEXT("ON HIT"):TEXT("AT UNLOCK"),1098,406,14,107,Pale);
        Text(FString::Printf(TEXT("%.2f m reach      %d max hits      %.1f s cooldown"),
            Map.Shape.Reach*.01,Preview.Cap(),Preview.Lockout()),656,437,17,546,Paper);
        Text(FString::Printf(TEXT("Tap %s or X at full Drive."),*Key(F)),656,471,16,546,Pale);
        Text(B.Repeat?TEXT("Keep holding through combos to save Drive."):
             TEXT("Repeat is off. Tap again for each strike."),656,497,16,546,Pale);
    }
    const FString Next=Rank>=EdgeLaw::LastRank?TEXT("Family mastery complete"):
        FString::Printf(TEXT("Next mastery rank   /   %d of %d XP"),XP,EdgeLaw::Ranks[Rank]);
    const float Fill=Rank>=EdgeLaw::LastRank?1.f:
        float(XP-EdgeLaw::Ranks[Rank-1])/float(EdgeLaw::Ranks[Rank]-EdgeLaw::Ranks[Rank-1]);
    Box(48,554,557,6,Track);Box(48,554,557*Fill,6,Aqua);
    Text(Next,630,549,16,356,Pale);
    Button(1009,542,222,41,Diagram?TEXT("LS / T    Details"):TEXT("LS / T    Diagram"),Aqua,Diagram);
    Text(Blade.Notice.IsEmpty()?TEXT("Choose one option per tier. Switch freely without spending mastery points."):Blade.Notice,
        49,591,17,1178,Blade.Notice.IsEmpty()?Pale:Paper);
    Button(48,633,225,48,TEXT("Y   Skills"),Aqua);
    Button(281,633,294,48,Enabled(Code)?TEXT("X / R    Turn off"):TEXT("X / R    Turn on"),Gold);
    Text(TEXT("D-pad / Arrows   Select"),597,648,16,265,Pale);
    Button(873,633,358,48,!Unlocked?TEXT("Locked"):!Enabled(Code)?TEXT("A / Enter    Enable and fit"):
        Chosen?TEXT("Fitted"):TEXT("A / Enter    Fit technique"),Unlocked?Aqua:Muted,Unlocked&&!Chosen);
}

FString FFluxEdgeArts::Cue(const AField& F)const
{
    if(!Eligible(F))return {};
    const auto& B=F.P->Edges;
    const int Item=B.Worn(),Code=B.ArtChoice(EdgeLaw::Family(Item));
    if(!EdgeArts::Enabled(Code))return {};
    if(Reply.Active())return Reply.Cue();
    if(Rune.Active()||Rune.Note>0.f){
        const FString Note=Rune.Cue();
        if(!Note.IsEmpty())return Note;
    }
    const auto Action=Flow.Prompt(Item,Code,true);
    if(Action==EdgeArts::EUse::Counter)
        return FString::Printf(TEXT("COUNTER   %s / X    %.1f s"),*EdgeArts::Desk::Key(F),Flow.CounterTime);
    if(EventTime>0.f&&Event==6)
        return FString::Printf(TEXT("NO CONTACT    /    %d DRIVE KEPT"),Flow.Drive(Item));
    if(EventTime>0.f&&Event>=3)
        return FString::Printf(TEXT("%s    /    %.1f s recovery"),Event==5?TEXT("FINISHER"):Event==4?
            TEXT("COUNTER HIT"):TEXT("TECHNIQUE"),Flow.Rest(Item));
    if(Action==EdgeArts::EUse::Technique&&EventTime>0.f&&(!Flow.Swing.Live()||Flow.Swing.Paid))
    {
        const int Mode=EdgeArts::Style(EdgeLaw::Family(Item),Code);
        const FString Name=EdgeArts::Desk::TextOf(EdgeArts::Design(Mode).Name);
        return FString::Printf(TEXT("Tap %s / X   %s"),*EdgeArts::Desk::Key(F),*Name);
    }
    return {};
}

void FFluxEdgeArts::Meter(AFluxHUD& H,AField& F,UCanvas& C,const FFluxEdgeFight& Blade)const
{
    if(!Eligible(F)||F.OutputCab.Applied.Compact||(!Blade.Active()&&(F.Aim>.55f||F.SpellNoteTime>0)))return;
    const int Item=F.P->Edges.Worn();
    const int Code=F.P->Edges.ArtChoice(EdgeLaw::Family(Item));
    if(!EdgeArts::Enabled(Code))return;
    const bool Ready=Flow.Prompt(Item,Code,true)!=EdgeArts::EUse::Ordinary;
    if(!Blade.Active()&&!Ready&&Flow.Rest(Item)<=0.f&&EventTime<=0.f&&Blade.ChainTime<=0.f)return;
    const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
    const float X=C.SizeX*.5f,Y=C.SizeY*.5f;
    const int Amount=Flow.Drive(Item);
    const auto Hue=Flow.GuardTime>0.f||Flow.CounterTime>0.f?EdgeArts::Desk::Gold:
        Flow.Rest(Item)>0.f?EdgeArts::Desk::Pale:EdgeArts::Desk::Aqua;
    for(int I=0;I<EdgeArts::Full;++I)
    {
        const float P=X+U*(I*25-36);
        H.DrawRect(EdgeArts::Desk::Ink,P,Y+87*U,22*U,7*U);
        H.DrawRect(I<Amount?Hue:EdgeArts::Desk::Rule,P+U,Y+88*U,20*U,5*U);
    }
    if(Flow.GuardTime>0.f||Flow.CounterTime>0.f)
    {
        const float T=Flow.CounterTime>0.f?Flow.CounterTime/(Flow.Swing.Option(EdgeArts::Guard,0)?1.8f:1.45f):
            Flow.GuardTime/(Flow.Swing.Option(EdgeArts::Guard,0)?.17f:.26f);
        H.DrawRect(Hue,X-36*U,Y+95*U,72*U*FMath::Clamp(T,0.f,1.f),2*U);
    }
    else if(Flow.Rest(Item)>0.f)
    {
        const float Cooling=Flow.Family[EdgeLaw::Family(Item)].Cooling();
        H.DrawRect(EdgeArts::Desk::Ink,X-36*U,Y+95*U,72*U,2*U);
        H.DrawRect(EdgeArts::Desk::Aqua,X-36*U,Y+95*U,72*U*(1.f-Cooling),2*U);
    }
}
