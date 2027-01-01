#include "ArmorShop.h"
#include "Field.h"
#include "Hero.h"
#include "Type.h"
#include "Engine/Canvas.h"

void FArmorShop::Draw(AFluxHUD& H,const AField& F,UCanvas& C)const
{
 namespace A=FluxAttire;
 namespace D=FluxDressing;
 if(!Active||!F.P)return;
 const auto& P=*F.P;const auto& G=P.Attire;
 const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
 const float MX=(C.SizeX/U-1280.f)*.5f,MY=(C.SizeY/U-720.f)*.5f;
 const FLinearColor Ink(.003f,.008f,.017f),Sheet(.009f,.023f,.043f),Row(.018f,.043f,.071f),
  Line(.053f,.113f,.158f),Text(.948f,.986f,1),Soft(.52f,.704f,.781f),Dim(.286f,.424f,.508f),
  Gold(1.f,.653f,.187f),Mint(.118f,.96f,.776f),Red(1.f,.32f,.281f),Blue(.124f,.628f,1.f);
 const int Item=Id(),Worn=G.At(Slot),Tier=G.Tier(Item),XP=G.Experience(Item),Lv=A::Level(XP);
 const int Set=A::Set(Item),Price=G.Price(Item,P.Level);
 const int Spent=A::Spent(Draft),Budget=A::Limit(XP);
 const bool Hand=Slot>=A::Body,Local=F.Practice||F.Proof.Active,Edit=Pending(P);
 const auto Accent=Tier>=0?D::Color(Tier):Gold;
 const auto& Live=G.Current;
 const auto Show=Compare?Live:G.Preview(Slot,Unworn?-1:Item,Draft);
 auto Box=[&](float X,float Y,float W,float Height,FLinearColor Col){
  H.DrawRect(Col,(MX+X)*U,(MY+Y)*U,W*U,Height*U);
 };
 auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor Col,bool Center=false){
  FluxText(&C,S,(MX+X)*U,(MY+Y)*U,U*Size,Col,Center);
 };
 auto Name=[](const char* Value){return FString(ANSI_TO_TCHAR(Value));};
 auto Button=[&](int X,int Y,int W,int Height,const FString& S,FLinearColor Col,bool Chosen=false){
  const bool Over=Prompt==EPrompt::None&&F.Pointer.Over(X,Y,W,Height);
  Box(X,Y,W,Height,Over?FMath::Lerp(Row,Col,.24f):Chosen?FMath::Lerp(Sheet,Col,.115f):Sheet);
  if(Over||Chosen)Box(X,Y+Height-3,W,3,Col);
  Label(S,X+W*.5f,Y+(Height-20)*.5f,17,Col,true);
 };
 auto Percent=[](int Value){return FString::Printf(TEXT("%.1f%%"),Value*.1f);};
 // Leave a true perspective aperture through the canvas. The stage model
 // is a separate rig attached to the camera and never touches combat.
 Box(-MX,-MY,1280+2*MX,87+MY,Ink);Box(-MX,87,329+MX,525,Ink);
 Box(797,87,483+MX,525,Ink);Box(-MX,612,1280+2*MX,108+MY,Ink);
 Box(34,23,5,50,Gold);Label(Mantles.Active?TEXT("VICTORY MANTLES"):TEXT("ARMOR SHOP"),52,17,Mantles.Active?25:32,Text);
 Label(FString::Printf(TEXT("%d / %d    COLLECTION"),G.Count(),A::Count),54,56,14,Gold);
 Label(Crew::Name(P.Hero),339,20,24,Text);
 Label(FString::Printf(TEXT("LEVEL %d     /     %d OF 24 WORN"),P.Level,G.Current.Worn),340,51,15,Soft);
 Label(Local?FString(TEXT("RANGE   /   UNSAVED")):FString::Printf(TEXT("%d ALLOY"),P.Alloy),637,25,20,Local?Mint:Gold);
 Label(Edit?TEXT("UNSAVED PREVIEW"):TEXT("RIGHT STICK OR DRAG TO TURN"),637,53,14,Soft);
 Button(895,25,193,48,Compare?TEXT("LT / U    Preview"):TEXT("LT / U    Compare"),Compare?Gold:Mint,Compare);
 Button(1100,24,145,49,TEXT("B / Esc   Back"),Soft);
 for(int I=0;I<4;++I){
  const int X=I&1?796:329,Y=I&2?610:87;
  Box(X-(I&1?23:0),Y,24,2,Accent);Box(X,Y-(I&2?21:0),2,23,Accent);
 }
 Box(342,90,Mantles.Active?201:Compare?197:177,25,FLinearColor(.004f,.012f,.02f,.9f));
 Label(Compare?TEXT("EQUIPPED   /   LIVE"):Mantles.Active?(Mantles.Sample?TEXT("PREVIEW   /   SAMPLE"):TEXT("PREVIEW   /   WORN")):Unworn?TEXT("REMOVED"):TEXT("FITTING   /   3D"),355,94,15,Compare?Gold:Mint);
 Button(337,568,144,37,Zoom?TEXT("R3 / Z   Full"):TEXT("R3 / Z   Zoom"),Zoom?Mint:Text);
 Button(489,568,144,37,Auto?TEXT("View   Pause"):TEXT("View   Spin"),Auto?Mint:Text);
 Button(641,568,144,37,TEXT("Home   Reset"),Soft);
 Button(35,94,74,41,TEXT("BODY"),!Mantles.Active&&!Hand?Mint:Soft,!Mantles.Active&&!Hand);
 Button(113,94,87,41,TEXT("RINGS"),!Mantles.Active&&Hand?Mint:Soft,!Mantles.Active&&Hand);
 Button(204,94,105,41,TEXT("MANTLES"),Mantles.Active?Mint:Training?Dim:Gold,Mantles.Active);
 if(Mantles.Active){Mantles.Draw(*this,H,F,C);return;}
 for(int J=0;J<(Hand?A::Fingers:A::Body);++J){
  const int I=J+(Hand?A::Body:0),K=G.At(I),Rank=G.Tier(K),Y=141+J*(Hand?43:31),Ht=Hand?41:30;
  const bool Selected=I==Slot,Hover=!Training&&F.Pointer.Over(35,Y,275,Ht);
  const auto Hue=D::Color(Rank);
  Box(35,Y,275,Ht,Selected?FMath::Lerp(Row,Mint,.145f):Hover?Line:J%2?Sheet:Ink);
  Box(35,Y,Selected?5:2,Ht,Selected?Mint:Hue);
  Label(I==A::Cloak?FString(TEXT("Cloak / Cape")):Name(A::Location[I]),44,Y+(Ht-19)*.5f,I==A::Cloak?14:16,Selected?Text:Soft);
  const auto Display=D::Short(K);
  Label(Display,163,Y+(Ht-18)*.5f,FMath::Min(Hand?14.f:15.f,15.f*105.f/FMath::Max(1.f,FluxTextWidth(Display,15.f))),Hue);
  if(K>=0)Label(FString::FromInt(A::Level(G.Experience(K))),283,Y+(Ht-17)*.5f,14,Text);
 }
 Label(TEXT("LB / RB    Q / E   Pages     V   Mantles"),37,580,14,Soft);
 Box(813,93,423,515,Sheet);Box(813,93,423,3,Accent);
 const auto Title=D::Name(Item);
 const float TitlePt=FMath::Min(24.f,24.f*(Training?387.f:263.f)/FMath::Max(1.f,FluxTextWidth(Title,24.f)));
 Label(Title,828,103,TitlePt,Text);
 if(!Training)Button(1100,102,120,30,FString::Printf(TEXT("P   %d / 3   >"),1+Choice/A::PerPage(Slot)),Gold);
 Label(Tier>=0?Name(A::Grade[Tier]).ToUpper():FString(TEXT("UNOWNED")),1100,137,14,Accent);
 // Tier and XP stay visible while drafting a three-branch upgrade.
 const int Next=Lv<A::MaxLevel?A::XP[Lv]:A::XP[A::MaxLevel-1];
 const float Fill=Lv>=A::MaxLevel?1.f:float(XP-A::XP[Lv-1])/(Next-A::XP[Lv-1]);
 Label(Tier<0?TEXT("Find in battle or forge here"):FString::Printf(TEXT("Lv %d     %d / %d XP    %s"),Lv,XP,Next,
    Worn==Item?TEXT("WORN"):G.Where(Item)>=0?TEXT("OTHER HAND"):TEXT("")),829,137,15,Soft);
 if(Tier>=0){
  Box(829,164,390,4,Line);Box(829,164,Fill*390,4,Accent);
 }
 if(!Training){
  const int Ht=Hand?35:70;
  const int Per=A::PageSize(Slot,Choice),First=A::PageStart(Slot,Choice);
  for(int K=0;K<Per;++K){
   const int Idx=A::Item(Slot,K+First),X=824+K%4*100,Y=190+K/4*Ht;
   const bool Selected=Choice==K+First,Over=F.Pointer.Over(X,Y,96,Ht-3);
   const bool Have=G.Tier(Idx)>=0;
   const auto Hue=D::Color(G.Tier(Idx));
   Box(X,Y,96,Ht-3,Selected?FMath::Lerp(Row,Accent,.17f):Over?Line:Ink);
   if(Selected)Box(X,Y+Ht-6,96,3,Accent);
   if(Idx==Worn)Box(X,Y,3,Ht-3,Mint);
   auto Lab=D::Short(Idx);
   const float Pts=FMath::Min(Hand?14.f:15.f,15.f*88.f/FMath::Max(1.f,FluxTextWidth(Lab,15.f)));
   Label(Lab,X+48,Y+(Hand?6:10),Pts,Selected?Text:Have?Hue:Dim,true);
   if(!Hand){
    const FString Mark=Idx==Worn?TEXT("Worn"):!Have?TEXT("Forge"):ANSI_TO_TCHAR(A::Grade[G.Tier(Idx)]);
    Label(Mark,X+48,Y+35,14,Idx==Worn?Mint:Have?Hue:Soft,true);
   }
  }
  if(First>=A::PerPage(Slot)*2){
   const int Y=Hand?271:270;
   Label(TEXT("BREAKSHORE    /    COLLECTION 3"),830,Y,15,Gold);
   Label(Hand?TEXT("Two rings per set. Each can move to any finger."):
         TEXT("Complete a set or mix in a new cape."),830,Y+24,15,Soft);
  }
  const int Pieces=Show.Pieces[Set];
  Label(FString::Printf(TEXT("%s   /   %d worn"),*Name(A::Sets[Set]),Pieces),828,337,17,Accent);
  Label(FString::Printf(TEXT("3 / 6    %s"),ANSI_TO_TCHAR(A::SetAmount[Set])),1048,338,14,Soft);
  Label(Name(A::Bonuses[Set]),828,361,15,Pieces>=3?Mint:Soft);
  Box(827,388,392,1,Line);
  Label(TEXT("EQUIPPED   /   PREVIEW"),828,396,14,Soft);
  Label(FString::Printf(TEXT("%d PTS FREE"),Budget-Spent),1115,396,14,Gold);
  for(int J=0;J<A::Stats;++J){
   const int X=828+J/4*198,Y=418+J%4*28;
   const int Old=Live.Get(J),New=Show.Get(J);
   Box(X,Y,192,26,Ink);Label(Name(A::StatNames[J]),X+4,Y+4,14,Soft);
   Label(Percent(Old),X+111,Y+4,13,Dim);
   Label(Percent(New),X+151,Y+4,13,Old<New?Mint:Old>New?Red:Text);
  }
  for(int J=0;J<A::Dyes;++J){
   const int X=826+44*J;
   Box(X,548,40,37,J==Dye?Text:Line);
   Box(X+3,551,34,31,J?D::Dye(J):Ink);
   if(!J)Label(TEXT("0"),X+20,554,16,Text,true);
  }
  Label(Name(A::Finish[Dye]),827,588,14,Soft);
  Label(TEXT("DYE     /     L3 or G"),1092,588,14,Soft);
 }else{
  Label(TEXT("PIECE UPGRADES"),828,185,19,Text);
  Label(FString::Printf(TEXT("%d / %d FREE"),Budget-Spent,Budget),1110,187,15,Gold);
  Label(TEXT("One point every two levels. Refund freely."),828,212,16,Soft);
  for(int J=0;J<3;++J){
   const int X=825+132*J,Rank=A::Ranks(Draft,J);
   const auto Tint=J==0?Blue:J==1?Mint:Gold;
   Box(X,244,124,203,Track==J?FMath::Lerp(Row,Tint,.11f):Ink);
   if(Track==J)Box(X,244,124,3,Tint);
   Label(Name(A::TrackNames[J]),X+62,256,18,Tint,true);
   Box(X+61,306,2,102,Line);
   for(int K=0;K<3;++K){
    const int Y=286+K*51;
    Box(X+44,Y,36,36,Rank>K?Tint:Line);
    if(Rank<=K)Box(X+46,Y+2,32,32,Ink);
    Label(FString::FromInt(K+1),X+62,Y+6,18,Rank>K?Ink:Tint,true);
   }
  }
  Label(Name(A::TrackText[Track]),827,456,16,Text);
  const int Stat=Track==0?A::Guard:Track==1?A::Spell:A::Power;
  const int Extra=Track==0?A::Health:Track==1?A::Focus:A::Reload;
  for(int I=0;I<2;++I){
   const int N=I?Extra:Stat,Y=493+I*33;
   Label(Name(A::StatNames[N]),831,Y,17,Soft);
   Label(Percent(Live.Get(N)),1033,Y,17,Soft);
   Label(Percent(Show.Get(N)),1132,Y,17,Show.Get(N)>=Live.Get(N)?Mint:Red);
  }
  Label(TEXT("A   Invest      X   Refund      F   Equip draft"),828,572,16,Gold);
 }
 Box(34,614,1211,1,Line);
 FString Help=Training?FString(TEXT("Left / Right   Branch      A / Enter   Invest       Y / T   Return to gear")):
   FString(TEXT("Up / Down   Slot      Left / Right   Piece       P   Page       WASD   Turn       Space   Spin"));
 if(!Notice.IsEmpty())Help=Notice;
 else if(Edit)Help=TEXT("Apply the preview to keep changes. B discards with confirmation.");
 else if(G.Where(Item)>=0&&G.Where(Item)!=Slot)Help=FString(TEXT("Worn on "))+Name(A::Location[G.Where(Item)])+TEXT(". Moving a ring frees that finger.");
 else if(Compare)Help=TEXT("Showing your equipped armor. LT / U returns to the preview.");
 else if(!Training&&A::Cape(Item)>=0){
  const int K=A::Cape(Item);
  Help=FString::Printf(TEXT("Hold B / Ctrl through a dash    /    %s    /    %s    /    %d s"),
    ANSI_TO_TCHAR(A::Arts[K]),ANSI_TO_TCHAR(A::Actions[K]),A::CapeRest[K]);
 }else if(!Training&&Slot==A::Cloak)Help=TEXT("Capes grant a dash technique. Use Left / Right or press P for pages 2 and 3.");
 Label(Help,39,618,FMath::Min(16.f,16.f*1190.f/FMath::Max(1.f,FluxTextWidth(Help,16.f))),Notice.IsEmpty()&&A::Cape(Item)<0?Soft:Gold);
 Button(34,642,218,51,Training?TEXT("RT / Del   Clear tree"):TEXT("RT / Del   Remove"),Training||Worn>=0?Soft:Dim);
 FString Offer=TEXT("Mythic");
 if(Tier+1<A::Tiers)Offer=Price?FString::Printf(TEXT("X   %s   %d Alloy"),Tier<0?TEXT("Forge"):TEXT("Raise"),Price):
   FString::Printf(TEXT("Opens at level %d"),A::Gates[Tier+1]);
 Button(261,642,218,51,Training?TEXT("X / R   Refund"):Local?TEXT("Practice only"):Offer,Training||(!Local&&Price)?Gold:Dim);
 Button(488,642,218,51,Training?TEXT("Y / T   Parts"):TEXT("Y / T   Training"),Tier>=0?Text:Dim);
 Button(715,642,218,51,Training?TEXT("A / Enter   Invest"):TEXT("L3 / G   Dye"),Tier>=0?Text:Dim);
 Button(942,642,303,51,Training?TEXT("Start / F    Equip & apply"):TEXT("A / Enter    Equip & apply"),Tier>=0?Mint:Dim,Tier>=0);
 if(Prompt==EPrompt::None)return;
 Box(-MX,-MY,1280+2*MX,720+2*MY,FLinearColor(.001f,.005f,.012f,.81f));
 Box(311,232,658,254,Sheet);Box(311,232,658,4,Gold);
 const bool Purchase=Prompt==EPrompt::Purchase,Move=Prompt==EPrompt::Move;
 Label(Purchase?(Tier<0?TEXT("Forge this piece?"):TEXT("Raise rarity by one tier?")):Move?TEXT("Move this ring?"):
  TEXT("Discard your preview?"),640,255,27,Text,true);
 Label(Title,640,301,21,Accent,true);
 FString Detail=Move?FString(TEXT("The old finger will be freed. Both rings stay in your collection.")):
  FString(TEXT("Your equipped gear, upgrades and Alloy are safe."));
 if(Purchase&&Tier+1<A::Tiers)Detail=FString::Printf(TEXT("%s    /    %d Alloy     /     %d left after purchase"),ANSI_TO_TCHAR(A::Grade[Tier+1]),Ask,P.Alloy-Ask);
 Label(Detail,640,347,18,Soft,true);
 Button(430,408,202,48,TEXT("A / Enter    Confirm"),Gold,true);
 Button(648,408,202,48,TEXT("B / Esc    Cancel"),Text);
}
