   const int SelectedStep=Index/3-C::Rows;
   const int Now=C::Echo(Draft,Col);
   const int Seen=SeenNode()/3-C::Rows;
   const auto& Extra=FluxEncore::Skill(Id,Col,Seen);
   const bool Owned=C::Trained(Draft,Index)>0;
   const bool Locked=C::Chosen(Draft,Col)==SelectedStep+1;
   const bool On=Now==SelectedStep;
   const bool Live=F.Reel.Draw(H,Canvas,F,FReel::Echo(Id,Col,Seen),X0+841*U,Y0+127*U,219*U);
   if(!Live)Seal(Col,890,130,100);
   Box(844,217,204,27,Base);
   Text(TEXT("L3 / J   See second cast"),854,221,15,Mint);
   const bool WithReply=FluxSeas::Active(Id);
   Text(WithReply?TEXT("PRESS 2 OF 3"):TEXT("CAST TWICE"),1072,128,17,Gold);
   Text(FString::Printf(TEXT("Y + %s   /   %d"),KeyName,Col+4),1072,153,17,White);
   Text(FString::Printf(TEXT("%.1fs window"),Cast.Span),1072,179,16,Hot);
   Text(FString::Printf(TEXT("%.1fs cooldown"),Cast.CD),1072,203,15,Soft);
   Text(TEXT("R3 / P   See path"),1072,229,15,Mint);
   Box(846,259,368,1,Line);
   Text(Name(Extra.Name),847,268,22,White);
   Text(FString::Printf(TEXT("%02d / 11"),Seen+7),1152,272,15,Gold);
   Wrap(Name(Extra.Guide),847,297,16,Soft,43);
   const bool Recall=Cast.Form==VA::EForm::Recall;
   Text(Seen!=SelectedStep?TEXT("COMPARING EQUIPPED"):Recall?TEXT("ACTIVATES ON A SUCCESSFUL RETURN"):
     WithReply?(On?TEXT("ACTIVE     /     FIRES WITH YOUR REPLY"):TEXT("FIRES WITH YOUR REPLY     /     LT TO COMPARE")):
     On?TEXT("ACTIVE     /     PRESS AGAIN DURING THE CAST"):TEXT("PRESS AGAIN WHILE ACTIVE     /     LT TO COMPARE"),
     847,345,14,Seen!=SelectedStep?Gold:Hot);
   // Both applied events are shown with their actual live quantities and
   // origins. Beat names from a timed trigger don't apply to a manual cast.
   auto Event=[&](VA::FEvent E,int Top){
    auto S=Name(VA::EventText(E).c_str());
    int32 I;
    if(S.FindChar(',',I))S.RightChopInline(I+2);
    if(!S.IsEmpty())S[0]=FChar::ToUpper(S[0]);
    const int N=int(E.Action);
    if(Actions.IsValid())H.DrawTexture(Actions.Get(),X0+846*U,Y0+(Top+4)*U,34*U,34*U,
      (N%6)/6.f,(N/6)/5.f,1/6.f,.2f);
    Wrap(S,892,Top+3,15,White,39);
   };
   Box(846,369,368,1,Line);Event(Extra.First,374);Event(Extra.Second,427);
   Button(850,489,360,43,!Owned?TEXT("RB / V   Pin after training"):Locked?TEXT("RB / V   Follow deepest"):
    TEXT("RB / V   Pin second cast"),!Owned?Dull:Locked?Gold:Hot);
   Button(850,536,360,37,FString::Printf(TEXT("RT / C   %s"),*Name(Cast.Label)),Hot);
   Box(844,577,372,32,Base);
   Text(Notice.IsEmpty()?Cost(F):Notice,851,581,16,Notice.IsEmpty()?Soft:Gold);
   const bool Route=C::Depth(Draft,Col)<SelectedStep;
   Button(48,634,185,50,Owned?TEXT("Trained"):Route?TEXT("A / Enter   Route"):TEXT("A / Enter   Learn"),Owned?Dull:White);
   Button(241,634,180,50,TEXT("X / R   Refund"),Owned?Soft:Dull);
