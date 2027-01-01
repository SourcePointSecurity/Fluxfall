  // A linked map and a quiet background layer, both built in the same
  // 1280 x 720 coordinates as controller focus and pointer hit testing.
  namespace Evo=FluxEvolution;
  const bool Forms=FormPick>=0;
  const auto Projected=Prompt==EPrompt::Discard?Original:Proposal;
  const auto Changes=FluxRoutes::Diff(Draft,Pins,Projected);
  const int NextPins=Prompt==EPrompt::Discard?OriginalPins:Changes.Forms;
  const auto SelectedBranch=Index%3;
  const auto Trace=[&](float X,float Y,float A,float B,FLinearColor Color,float Width=1.f){
   H.DrawLine(X0+X*U,Y0+Y*U,X0+A*U,Y0+B*U,Color,FMath::Max(.9f,U*Width));
  };
  const auto Fade=[&](FLinearColor Color,float Weight){return FMath::Lerp(Ink,Color,Weight);};
  const auto ToneColor=[&](int Col,int Mode){
   constexpr uint32 Inks[]={0x8edfff,0xff985c,0x72eeff,0xb1a1ff,0xffd17d,0xe0a0ff,0x7dedab,0x73d7fc,0x47caff};
   const uint32 V=Inks[int(Evo::Read(Id,Col,Mode).Tone)];
   return FLinearColor::FromSRGBColor(FColor((V>>16)&255,(V>>8)&255,V&255));
  };
  auto Gem=[&](float X,float Y,float Width,FLinearColor Color,float Weight){
   Trace(X-Width,Y,X,Y-Width,Color,Weight);Trace(X,Y-Width,X+Width,Y,Color,Weight);
   Trace(X+Width,Y,X,Y+Width,Color,Weight);Trace(X,Y+Width,X-Width,Y,Color,Weight);
  };
  auto Seal=[&](int Col,float X,float Y,float Size){
   const int K=VA::Icon(Id,Col);
   const bool Sea=FluxSeas::Path(K);
   const int Cell=Sea?K-FluxSeas::FirstPath:K,Rows=Sea?4:16;
   auto* Atlas=Sea?SeaGlyphs.Get():Glyphs.Get();
   if(Atlas)H.DrawTexture(Atlas,X0+X*U,Y0+Y*U,Size*U,Size*U,(Cell%18)/18.f,(Cell/18)/float(Rows),1/18.f,1.f/Rows);
   else Icon(Id,X,Y,Size);
  };
  const auto Badge=[&](int N,float X,float Y,float Size,bool Muted=false){
   const int Sign=N>=C::Nodes?int(FluxEncore::Skill(Id,N%3,N/3-C::Rows).First.Action):int(VA::Focus(Id,N).Action);
   const FLinearColor Shade=Muted?FLinearColor(.51f,.62f,.71f,.79f):White;
   if(Actions.IsValid()&&Sign>0)
    H.DrawTexture(Actions.Get(),X0+(X-Size*.5f)*U,Y0+(Y-Size*.5f)*U,Size*U,Size*U,
      (Sign%6)/6.f,(Sign/6)/5.f,1/6.f,.2f,Shade);
   else Gem(X,Y,Size*.26f,Muted?Dull:Accent,2);
  };
  const float Pulse=F.Tune[6]<=.5f?0.f:.5f+.5f*FMath::Sin(3.2f*F.Clock);
  auto Hub=[](int Col,int Row){
   constexpr int Weave[6]={0,26,4,26,5,21};
   return 79+Col*254+Weave[Row];
  };
  // Cross-branch circuit. The middle of the bridge lights as soon as a
  // second row on any other path can supply the selected fifth step.
  for(int Col=0;Col<C::Cols;++Col){
   const int Mode=C::Shape(Pins,Col);
   const auto A=ToneColor(Col,Mode);
   const int X=48+Col*254;
   const bool Here=Col==SelectedBranch;
   const int Depth=C::FocusNode(Draft,Pins,Col);
   const bool Open=Depth>=0||P.Bench.Loan;
   const bool Watch=!Modal&&!Forms&&F.Pointer.Over(X,99,240,46);
   const auto& Power=Evo::Read(Id,Col,Mode);
   Box(X,99,240,46,Fade(A,Watch?.15f:Here?.097f:.031f));
   Box(X+1,142,239,2,Here?A:Fade(A,.24f));
   Seal(Col,X+5,99,42);
   const bool Reveal=Watch||WatchHeld;
   Text(Reveal?FString(TEXT("WATCH ACTION")):Name(T::Branch(Id,Col)).ToUpper(),X+51,100,14,Reveal?Mint:Here?A:Soft);
   Text(FString::Printf(TEXT("%s    %s"),Col==0?TEXT("LB"):Col==1?TEXT("X"):TEXT("RB"),*Name(Power.Label)),
     X+51,119,Name(Power.Label).Len()>15?14:16,Open?White:Soft);
   Box(X+191,102,43,17,Reveal?Mint:Sheet);
   const auto PlayColor=Reveal?Ink:Mint;
   for(int I=0;I<5;++I)Box(X+196+2*I,105+I,2,11-2*I,PlayColor);
   Text(FString::FromInt(Col+4),X+219,102,14,PlayColor,true);
   for(int Row=0;Row<C::Rows;++Row){
    const float Y=180+79*Row;
    const int K=(Extended?15:0)+Row*3+Col;
    const bool Parent=Row&&(Extended&&Row==1?C::Gate(Draft,Col):C::Trained(Draft,K-3)>0),Trained=C::Trained(Draft,K)>0;
    const float NX=Hub(Col,Row),Prev=Row?Hub(Col,Row-1):NX;
    const float PY=Row?Y-79:144;
    const auto Color=(Extended?Row==0:Row==5)?Gold:A;
    const auto Cable=Trained?Fade(Color,.84f):Parent?Fade(Color,.38f):Line;
    Trace(Prev,PY,NX,Y,Fade(Color,Trained?.092f:.019f),8);
    Trace(Prev,PY,NX,Y,Cable,Trained?2.35f:1.5f);
    if(Row)Gem((Prev+NX)*.5f,Y-39.5f,2.9f,Cable,1.45f);
   }
   if(!Extended&&Col<C::Cols-1){
    const bool Both=C::Rank(Draft,3+Col)&&C::Rank(Draft,4+Col);
    Trace(X+38,456.5f,X+291,456.5f,Both?Fade(Accent,.46f):Line,Both?1.9f:1.f);
    Gem(X+247,456.5f,4.1f,Both?Mint:Dull,1.5f);
   }
  }
  for(int Col=0;Col<C::Cols;++Col){
   const int Mode=C::Shape(Pins,Col),X=48+Col*254;
   const int ActiveN=C::FocusNode(Draft,Pins,Col);
   const auto Tint=ToneColor(Col,Mode);
   for(int Row=0;Row<C::Rows;++Row){
    const int N=(Extended?15:0)+Row*3+Col,Y=180+79*Row,Rank=C::Trained(Draft,N),Max=N<C::Nodes?C::Caps[N/3]:1;
    const bool Bonus=N>=C::Nodes;
    const bool Here=N==Index,Hover=!Modal&&!Forms&&F.Pointer.Over(X,Y-30,240,60);
    const bool Available=Bonus?C::Grow(Draft,N,Capacity)!=Draft:C::Check(Draft,N,Points)==C::EBlock::None;
    const bool Manual=Bonus?C::Chosen(Draft,Col)>0:C::Pin(Pins,Col)>0;
    const int Alternative=Extended?0:Row==2?1:Row==4?2:0;
    const bool Selected=Alternative&&Mode==Alternative;
    const int Mark=Hub(Col,Row);
    const bool Preview=Modal&&C::Trained(Projected,N)!=Rank;
    const auto A=Preview?(C::Trained(Projected,N)>Rank?Mint:Red):N/3==5?Gold:Tint;
    const auto Light=Here?A:Rank?Fade(A,.75f):Available?Fade(A,.64f):Dull;
    const int Right=X+239;
    // A dark angled tag follows each floating emblem. The rank pips
    // stay in the same column across turns in the path.
    const auto Strip=Here?Fade(A,.151f):Hover?Fade(A,.094f):Rank?Fade(A,.051f):Base;
    Box(Mark+2,Y-24,Right-Mark-2,48,Strip);
    if(Here||Preview){
     Box(Mark+14,Y-25,Right-Mark-14,2,A);Box(Mark+14,Y+23,Right-Mark-14,2,A);
     Box(Right-2,Y-25,2,50,A);
    }else if(Hover)Box(Right-3,Y-24,3,48,A);
    Gem(Mark,Y,16,Ink,24);
    Gem(Mark,Y,24,Fade(A,Here?.31f:Rank?.193f:.042f),6);
    Gem(Mark,Y,28,Light,Here?2.85f:1.68f);
    if(Here){
     Gem(Mark,Y,31+1.6f*Pulse,Fade(A,.37f+.32f*Pulse),1.42f);
     Trace(Mark-26,Y-6,Mark-26,Y+6,A,2);
    }
    Badge(N,Mark,Y,Here?30.f:27.f,!Rank&&!Available&&!Here);
    const auto Title=Bonus?Name(FluxEncore::Skill(Id,Col,Row-1).Name):Name(T::Node(Id,N).Name);
    const float Room=float(Right-Mark-40);
    Text(Title,Mark+34,Y-21,FMath::Min(17.f,Room/FMath::Max(1.f,Title.Len()*.54f)),Here||Rank||Available?White:Soft);
    if(Bonus){
     const bool Equipped=C::Echo(Draft,Col)==Row-1;
     Text(FString::Printf(TEXT("%02d   /   %s"),Row+6,Equipped?(Manual?TEXT("PINNED"):TEXT("ACTIVE")):Rank?
       TEXT("LEARNED"):TEXT("MASTERY")),Mark+34,Y+2,14,Equipped?Mint:Rank||Here?A:Soft);
    }else if(Alternative){
     const auto& Style=Evo::Read(Id,Col,Alternative);
     const auto Footer=FString(Selected?TEXT("USE  "):TEXT("+  "))+Name(Style.Label);
     Text(Footer,Mark+34,Y+2,14,Selected?Gold:Rank||Here?A:Soft);
    }else Text(Name(T::Tag(Id,N)),Mark+34,Y+2,14,Rank||Here?A:Soft);
    if(ActiveN==N){
     const int PinX=Mark-(Row%2?35:2);
     const int PinY=Row%2?Y-3:Y+25;
     Box(PinX-16,PinY-8,32,16,Ink);
     Text(Manual?TEXT("PIN"):TEXT("AUTO"),PinX,PinY-8,12,Manual?Gold:Mint,true);
    }
    for(int I=0;I<Max;++I){
     const int PX=Right-13-I*13;
     Gem(PX,Y+11,4,I<Rank?A:Available?Soft:Line,I<Rank?4.f:1.5f);
    }
    if(C::Trained(Original,N)!=Rank)Box(Right-6,Y-17,3,9,Rank>C::Trained(Original,N)?Mint:Red);
   }
  }
  const int Col=SelectedBranch;
  const int Mode=C::Shape(Pins,Col);
  const auto& Cast=Evo::Read(Id,Col,Mode);
  const auto Hot=ToneColor(Col,Mode);
  const auto KeyName=Col==0?TEXT("LB"):Col==1?TEXT("X"):TEXT("RB");
  const int Foc=C::FocusNode(Draft,Pins,Col);
  const bool Manual=C::Pin(Pins,Col)>0;
  const bool Pinned=Foc==Index&&Manual;
  if(Forms){
   // The preview has a separate selection. Browsing a locked form, backing
   // out or replaying its footage cannot modify the operator or even a draft.
   H.DrawRect(FLinearColor(.001f,.005f,.015f,.91f),0,0,Canvas.SizeX,Canvas.SizeY);
   Box(129,46,1022,640,Base);
   Box(129,46,1022,3,Accent);
   Seal(Col,161,68,59);
   Text(Name(T::Branch(Id,Col)).ToUpper()+TEXT("    /    CAST FORMS"),239,64,29,White);
   const bool ThreePress=FluxSeas::Active(Id);
   Text(FString::Printf(TEXT("%s    /    Y + %s or %d    /    %s"),*ActiveName,KeyName,Col+4,
    ThreePress?TEXT("Press again twice during the active time. Your pin stays."):TEXT("Changing form keeps your pinned skill.")),239,104,17,Accent);
   for(int N=0;N<3;++N){
    const auto& V=Evo::Read(Id,Col,N);
    const auto A=ToneColor(Col,N);
    const int Top=156+117*N;
    const bool Picked=N==FormPick,On=N==Mode,Unlocked=C::CanShape(Draft,Col,N);
    const bool Over=F.Pointer.Over(164,Top,290,105);
    Box(164,Top,290,105,Picked?Fade(A,.139f):Over?Fade(A,.09f):Sheet);
    Box(164,Top,Picked?5:2,105,Picked?A:Line);
    if(Picked){Box(164,Top,290,2,A);Box(164,Top+103,290,2,A);Box(452,Top,2,105,A);}
    Gem(191,Top+27,9,Unlocked?A:Dull,2.3f);
    if(On)Gem(191,Top+27,3,A,5);
    Text(Name(V.Label),213,Top+12,23,Picked?White:Soft);
    Text(Name(VA::ToneName(V.Tone))+TEXT("    /    ")+Name(VA::FormName(V.Form)),187,Top+44,16,A);
    const int Root=C::Root(Col,N);
    Text(!Unlocked?TEXT("Learn ")+Name(T::Node(Id,Root).Name):On?FString(TEXT("IN DRAFT")):FString(TEXT("AVAILABLE")),
         187,Top+73,15,!Unlocked?Soft:On?Gold:Mint);
   }
   const auto& Chosen=Evo::Read(Id,Col,FormPick);
   const auto Hue=ToneColor(Col,FormPick);
   const bool Unlocked=C::CanShape(Draft,Col,FormPick);
   const auto ReelKey=FormPick?FReel::Form(Id,Col,FormPick):FReel::Path(Id,Col);
   Box(475,141,641,363,Fade(Hue,.36f));
   if(!F.Reel.Draw(H,Canvas,F,ReelKey,X0+478*U,Y0+144*U,635*U)){
    Box(478,144,635,357,Ink);Seal(Col,710,225,172);
   }
   Box(489,457,195,32,Base);
   Text(TEXT("L3 / J   Full preview"),501,462,18,Mint);
   Text(FString::Printf(TEXT("%.1fs active   /   %.1fs cooldown"),Chosen.Span,Chosen.CD),478,516,19,Hue);
   Text(FString::Printf(TEXT("%d pulses    /    %.1f m"),Chosen.Count,Chosen.Reach*.01f),933,516,17,White);
   if(ThreePress){
    const auto& Chain=FluxSeas::Read(Id*3+Col);
    const auto FirstLine=FString::Printf(TEXT("1    %s"),ANSI_TO_TCHAR(Chosen.Guide));
    Text(FirstLine,478,539,FMath::Min(16.f,623.f*16.f/FMath::Max(1.f,FluxTextWidth(FirstLine,16.f))),White);
    Text(FString::Printf(TEXT("2    %s     /     %s"),ANSI_TO_TCHAR(Chain.Second),ANSI_TO_TCHAR(FluxSeas::Effect(Chain.Action))),478,560,16,White);
    Text(FString::Printf(TEXT("3    %s     /     %s"),ANSI_TO_TCHAR(Chain.Third),ANSI_TO_TCHAR(FluxSeas::Effect(Chain.End))),478,581,16,Hot);
   }else Wrap(Name(Chosen.Guide),478,549,17,White,72);
   Text(TEXT("D-PAD    /    Browse forms"),168,526,17,Soft);
   Text(FString::Printf(TEXT("Draft    /    %s"),*Name(Cast.Label)),168,557,17,Hot);
   Text(TEXT("Focus"),169,605,14,Soft);
   Text(Foc<0?FString(TEXT("Learn the root first")):Name(T::Node(Id,Foc).Name),169,628,18,White);
   Button(459,605,355,49,TEXT("B / Esc    Back to skills"),Soft);
   Button(829,605,284,49,Unlocked?TEXT("A / Enter    Set form"):TEXT("A / Enter    Find unlock"),Unlocked?Hue:Gold,true);
   return;
  }
  const bool PageHover=F.Pointer.Over(48,607,754,24);
  Box(48,608,754,22,PageHover?Wash(Accent,.2f):Sheet);
  Text(Extended?FString::Printf(TEXT("VIEW / H     ^     Skills  1 - 6       /       %d base point%s free"),Points-Spent,Points-Spent==1?TEXT(""):TEXT("s")):
   FString::Printf(TEXT("VIEW / H     v     Skills  7 - 11       /       %d mastery free"),C::EchoPoints(Grade)-C::Used(Draft)),425,609,15,Extended?Accent:Gold,true);
  if(Extended){
#include "VocationEncore.inl"
  }else{
  const int Row=Index/3,Owned=C::Rank(Draft,Index),Max=C::Caps[Row];
  const bool Increase=Owned&&Owned<Max&&!Compare;
  const int Seen=SeenRank(Index);
  const auto Detail=T::Description(Id,Index,Seen);
  const auto FocusText=VA::FocusText(Id,Index,Seen);
  const auto Word=Name(T::Node(Id,Index).Name);
  const bool Live=F.Reel.Draw(H,Canvas,F,FReel::Skill(Id,Index),X0+841*U,Y0+127*U,219*U);
  if(!Live)Seal(Col,890,130,100);
  Box(844,217,Mode?208:147,27,Base);
  Text(Mode?TEXT("L3 / J   Base effect"):TEXT("L3 / J   Expand"),854,221,15,Mint);
  Wrap(Name(Cast.Label),1072,128,18,White,15);
  Text(FString::Printf(TEXT("Y + %s    /    %d"),KeyName,Col+4),1072,173,17,Hot);
  Text(FString::Printf(TEXT("%.1fs active"),Cast.Span),1072,198,15,Soft);
  Text(FString::Printf(TEXT("%.1fs cooldown"),Cast.CD),1072,217,15,Soft);
  Text(FluxSeas::Active(Id)?TEXT("R3 / P   All 3 steps"):TEXT("R3 / P   See path"),1072,236,15,Mint);
  Box(846,259,368,1,Line);
  Text(Word,847,269,Word.Len()>14?21:23,White);
  Text(FString::Printf(TEXT("%d / %d"),Owned,Max),1163,274,16,Gold);
  Text(Increase?TEXT("NEXT RANK    /    Hold LT or Shift for current"):Owned?TEXT("CURRENT RANK"):TEXT("FIRST RANK"),847,297,14,Increase?Gold:Hot);
  Wrap(Name(Detail.c_str()),847,317,16,Soft,46);
  Box(846,388,368,1,Line);
  Text(Increase?TEXT("NEXT RANK   /   CAST EFFECT"):!Owned?TEXT("LEARN TO UNLOCK CAST EFFECT"):Pinned?TEXT("PINNED CAST EFFECT"):
    Foc==Index?TEXT("ACTIVE CAST EFFECT    /    AUTO"):TEXT("CAST EFFECT PREVIEW"),847,394,15,Hot);
  Badge(Index,870,448,43);
  Wrap(Name(FocusText.c_str()),901,420,16,White,37);
  Button(850,489,360,43,!Owned?TEXT("RB / V    Pin after learning"):Pinned?TEXT("RB / V   Return to auto"):TEXT("RB / V   Pin this effect"),
    !Owned?Dull:Pinned?Gold:Mint,Owned>0);
  const int FormsOpen=1+int(C::CanShape(Draft,Col,1))+int(C::CanShape(Draft,Col,2));
  Button(850,536,360,37,FString::Printf(TEXT("RT / C    Cast forms    %d / 3"),FormsOpen),Hot);
  const auto Route=FluxRoutes::Extend(Draft,Index);
  const int Extra=C::Spent(Route)-Spent;
  const auto Msg=Extra>1&&Extra<=Points-Spent?
    FString::Printf(TEXT("Train %d ranks for %d points"),Extra,Extra):Cost(F);
  Box(844,577,372,32,Base);
  Text(Notice.IsEmpty()?Msg:Notice,851,582,16,Notice.IsEmpty()?Soft:Gold);
  const auto Primary=Extra>1?TEXT("A / Enter   Route"):Owned>=Max?TEXT("Max rank"):TEXT("A / Enter   Learn");
  Button(48,634,185,50,Primary,Owned>=Max?Dull:White);
  Button(241,634,180,50,TEXT("X / R   Refund"),Owned?Soft:Dull);
  }
  Button(429,634,209,50,WatchHeld?TEXT("LB / X / RB   Watch"):TEXT("Tap Y / T   Suggest"),WatchHeld?Mint:Gold);
  Button(646,634,156,50,TEXT("LB / Z   Clear"),Soft);
  // Keep the linked nodes and their red/mint forecast visible behind the
  // prompt. Capture the resulting focus of each branch, including Auto.
  if(Modal){
   H.DrawRect(FLinearColor(.001f,.005f,.015f,.63f),0,0,Canvas.SizeX,Canvas.SizeY);
   Box(272,105,736,368,Base);Box(272,105,736,4,Gold);
   Text(Prompt==EPrompt::Discard?TEXT("Discard unsaved training?"):Prompt==EPrompt::Clear?TEXT("Clear all training?"):
    Prompt==EPrompt::Path?TEXT("Use the suggested path?"):Prompt==EPrompt::Extend?TEXT("Train the missing skills?"):
    TEXT("Refund linked skills?"),640,126,28,White,true);
   const auto Diff=FString::Printf(TEXT("+%d     /     -%d       /       %d points free       /       %d mastery free"),Changes.Gained,Changes.Lost,Points-C::Spent(Projected),C::EchoPoints(Grade)-C::Used(Projected));
   Text(Prompt==EPrompt::Discard?FString(TEXT("Return to your saved training, forms and pinned effects.")):Diff,640,170,18,Soft,true);
   Text(TEXT("CAST AFTER CHANGE"),312,212,14,Soft);
   Text(Extended?TEXT("SECOND PRESS"):TEXT("FOLLOW-UP EFFECT"),591,212,14,Soft);
   Text(TEXT("RANKS"),897,212,14,Soft);
   for(int J=0;J<3;++J){
    const int Before=C::FocusNode(Draft,Pins,J),After=C::FocusNode(Projected,NextPins,J);
    const auto& NewForm=Evo::Read(Id,J,C::Shape(NextPins,J));
    const int Top=237+J*39;
    int Lost=0,Gained=0;
    for(int N=J;N<C::AllNodes;N+=3){
     const int D=C::Trained(Projected,N)-C::Trained(Draft,N);
     if(D>0)Gained+=D;else Lost-=D;
    }
    Box(304,Top,668,35,J%2==0?Sheet:Ink);
    Seal(J,311,Top+1,32);
    Text(Name(NewForm.Label),355,Top+7,17,After<0?Dull:C::Shape(Pins,J)!=C::Shape(NextPins,J)?Gold:White);
    const int AfterExtra=C::Echo(Projected,J);
    const auto Result=Extended?(AfterExtra>=0?Name(FluxEncore::Skill(Id,J,AfterExtra).Name):FString(TEXT("Unassigned"))):After<0?FString(TEXT("Closed")):Name(T::Node(Id,After).Name)+(C::Pin(NextPins,J)?TEXT("   /   Pin"):TEXT("   /   Auto"));
    Text(Result,591,Top+7,17,After<0?Before<0?Dull:Red:Before!=After?Gold:White);
    Text(FString::Printf(TEXT("+%d"),Gained),885,Top+7,17,Gained?Mint:Dull);
    Text(FString::Printf(TEXT("-%d"),Lost),930,Top+7,17,Lost?Red:Dull);
   }
   Button(418,388,214,48,TEXT("A / Enter   Confirm"),Gold,true);
   Button(648,388,214,48,TEXT("B / Esc   Cancel"),White);
   return;
  }

