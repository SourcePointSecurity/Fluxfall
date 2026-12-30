#include "IsleTargets.h"
#include "IsleRun.h"
#include "Field.h"
#include "AudioFX.h"
#include "GameFramework/PlayerController.h"

namespace FluxArmory
{
 int32 Group(int32 Model);
 const TCHAR* FilterName(int32 Index);
}

namespace BrassIsles
{
 namespace Lists
 {
  static int ClassOf(const UFluxSave& P,int Id){
   if(Id<0||Id>=P.GunCount())return 0;
   const int Model=P.Gun(Id).Model;
   return Model>=0&&Model<Highwater::ModelCount?FluxArmory::Group(Model):0;
  }
  static FString Clean(FStringView Text){
   FString Key;
   for(TCHAR Letter:Text)if(FChar::IsAlnum(Letter))Key.AppendChar(FChar::ToUpper(Letter));
   return Key;
  }
  static bool Fits(const UFluxSave& P,int Item,int Group,const FString& Query){
   if(Query.IsEmpty())return true;
   return Clean(P.Gun(Item).Name).Contains(Query)||Clean(FluxArmory::FilterName(Group)).Contains(Query);
  }
  static bool Before(const UFluxSave& P,int A,int B){
   const auto& First=P.Gun(A);
   const auto& Second=P.Gun(B);
   if(First.Unlock!=Second.Unlock)return First.Unlock<Second.Unlock;
   const int Order=FCString::Stricmp(First.Name,Second.Name);
   return Order?Order<0:A<B;
  }
 }
 void FTargetList::Show(const UFluxSave& P,int Id)
 {
  *this=FTargetList{};
  Open=true;
  Find(P,Id);
 }
 void FTargetList::Find(const UFluxSave& P,int Id)
 {
  Query.Reset();Family=0;
  View(P,Id>=0&&Id<P.GunCount()&&!Ready(P,Gun,Id)?Locked:ReadyNow,Id);
 }
 void FTargetList::BeginSearch()
 {
  if(Typing||Picking)return;
  Backup=Query;
  Typing=true;Held=0;Repeat=0;
 }
 void FTargetList::View(const UFluxSave& P,int Mode,int Want)
 {
  if(Mode<0||Mode>=Count)return;
  Lens=Mode;Still=0;Held=0;Repeat=0;
  List(P,Want);
 }
 void FTargetList::List(const UFluxSave& P,int Want)
 {
  Results.Reset();
  Families.Reset();Families.Add(0);
  FMemory::Memzero(Totals);
  // The list is derived only on an explicit filter edit. Never index an
  // array with a save-supplied model, nor pack the new families in 64 bits.
  const FString Needle=Lists::Clean(Query);
  TArray<int> Found;
  TMap<int,int> Modes;
  for(int Id=0;Id<P.GunCount();++Id){
   const int Label=Lists::ClassOf(P,Id);
   if(!Label||!Lists::Fits(P,Id,Label,Needle))continue;
   const bool Have=P.Owned.Contains(Id),Live=Ready(P,Gun,Id);
   const bool Yes[]={Live,Live&&!Have,Live&&FluxMastery::Gun(P.Calling(),P.Gun(Id).Model),
       Live&&Have,Live&&Have&&P.Rolls[Id].Favorite,Live&&Archipelago::Gun(Id),!Live};
   static_assert(UE_ARRAY_COUNT(Yes)==Count);
   if(Yes[Lens]){
    Found.Add(Id);
    if(!Modes.Contains(Label))Families.Add(Label);
    ++Modes.FindOrAdd(Label);
   }
   if(!Family||Label==Family)for(int T=0;T<Count;++T)Totals[T]+=Yes[T];
  }
  // Keep the family selection even if a filter is empty. The heading makes
  // the recovery action explicit and "All" stays available at cell zero.
  if(Family>0&&!Modes.Contains(Family))Families.Add(Family);
  Families.Sort([](int A,int B){
   if(!A||!B)return A<B;
   return FCString::Stricmp(FluxArmory::FilterName(A),FluxArmory::FilterName(B))<0;
  });
  Counts.Reset();
  for(int K:Families)Counts.Add(K?Modes.FindRef(K):Found.Num());
  for(int Id:Found)if(!Family||Lists::ClassOf(P,Id)==Family)Results.Add(Id);
  Results.Sort([&](int A,int B){return Lists::Before(P,A,B);});
  Index=FMath::Max(0,Results.Find(Want));
  Cell=FMath::Max(0,Families.Find(Family));
  Held=0;Still=0;
 }
 void FTargetList::Scroll(int By)
 {
  const int N=Picking?Families.Num():Results.Num();
  if(N<=1||!By)return;
  int& Cursor=Picking?Cell:Index;
  Cursor=(Cursor+N+By%N)%N;
  Still=0;
 }
 void FTargetList::Jump(int Direction)
 {
  const int N=Picking?Families.Num():Results.Num();
  const int Size=Picking?Grid:Rows;
  if(N<=Size||!Direction)return;
  const int Pages=FMath::DivideAndRoundUp(N,Size);
  int& Cursor=Picking?Cell:Index;
  Cursor=(Cursor/Size+Pages+(Direction<0?-1:1))%Pages*Size;
  Still=0;
 }
 void FTargetList::Read(AField& F,APlayerController& PC,float Dt)
 {
  if(!Open||!F.P)return;
  auto& P=*F.P;
  const auto& M=F.Pointer;
  auto Key=[&](FKey K){return PC.WasInputKeyJustPressed(K);};
  auto HeldKey=[&](FKey K){return PC.IsInputKeyDown(K);};
  auto Either=[&](FKey K,FKey Alternate){return Key(K)||Key(Alternate);};
  auto Sound=[&](int Id=13){FluxSoundAtGain(F.GetWorld(),Id,.46f);};
  if(!Neutral){
   if(M.Pressed||HeldKey(EKeys::LeftMouseButton))return;
   for(FKey K:{EKeys::Gamepad_LeftThumbstick,EKeys::G,EKeys::Enter,EKeys::Escape,
       EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,
       EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top})if(HeldKey(K))return;
   Neutral=true;return;
  }
  Still+=Dt;
  auto Leave=[&](){
   Open=false;F.IsleRun.Neutral=false;F.IsleRun.Held=0;
   F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);Sound();
  };
  const bool Cancel=Either(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||M.Hit(1014,630,213,58);
  const bool Apply=Either(EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter)||M.Hit(53,630,365,58);
  const bool Face=Key(EKeys::Gamepad_FaceButton_Top)||M.Hit(724,630,276,58);
  const bool Search=M.Hit(813,38,414,54)||Key(EKeys::Slash);
  const bool Clear=M.Hit(1159,38,68,54)||Key(EKeys::Delete);
  const int Old=Current();
  if(Typing){
   if(Cancel||Apply||Search||Key(EKeys::Gamepad_FaceButton_Left)||Face){
    if(Cancel)Query=Backup;
    if(Clear)Query.Reset();
    Typing=false;Neutral=false;List(P,Old);Sound();return;
   }
   FString Text=Query;
   if(Clear)Text.Reset();
   else if(Key(EKeys::BackSpace))Text.LeftChopInline(FMath::Min(1,Text.Len()));
   else if(Text.Len()<22){
    // Alphanumeric search ignores punctuation and spaces on both sides.
    static const FKey Letters[]={
      EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,EKeys::J,
      EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,EKeys::S,EKeys::T,
      EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z};
    static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
                                EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    for(int I=0;I<26;++I)if(Key(Letters[I])){Text.AppendChar(TCHAR('A'+I));break;}
    for(int I=0;I<10&&Text.Len()<22;++I)if(Key(Digits[I])){Text.AppendChar(TCHAR('0'+I));break;}
   }
   if(Text!=Query){Query=Text;List(P,Old);}
   return;
  }
  auto Move=[&](int Value){
   if(!Value){Held=0;return;}
   Repeat-=Dt;
   if(Held!=Value||Repeat<=0){
    Repeat=Held!=Value?.31f:.099f;Held=Value;Scroll(Value);
   }
  };
  int Vertical=int(HeldKey(EKeys::Gamepad_DPad_Down)||HeldKey(EKeys::Down))-
               int(HeldKey(EKeys::Gamepad_DPad_Up)||HeldKey(EKeys::Up));
  const int Horizontal=int(Either(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Either(EKeys::Gamepad_DPad_Left,EKeys::Left));
  const int Next=int(Either(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Either(EKeys::Gamepad_LeftShoulder,EKeys::Q));
  const int Wheel=int(Key(EKeys::MouseScrollDown))-int(Key(EKeys::MouseScrollUp));
  const int Page=int(M.Hit(510,559,122,50)||Key(EKeys::PageDown))-int(M.Hit(53,559,122,50)||Key(EKeys::PageUp));
  if(Picking){
   if(Cancel||Face||Key(EKeys::Y)){Picking=false;Neutral=false;Held=0;Sound();return;}
   bool Touch=false;
   for(int A=0;A<Grid;++A)if(M.Hit(53+(A%Columns)*296,173+(A/Columns)*61,287,53)){
    const int Dest=Cell/Grid*Grid+A;
    if(Families.IsValidIndex(Dest)){Cell=Dest;Touch=true;}break;
   }
   if(Apply||Touch){
    if(Families.IsValidIndex(Cell)){Family=Families[Cell];List(P,Old);}
    Picking=false;Neutral=false;Sound();return;
   }
   if(Page||Next||Wheel){Jump(Page?Page:Next?Next:Wheel);return;}
   if(Horizontal){Scroll(Horizontal);Held=0;return;}
   if(Vertical){
    // In a short last row move to its last tile. A further press wraps.
    if(Held!=Vertical||Repeat<=Dt){
     const int Row=Cell/Columns;
     const int Num=FMath::DivideAndRoundUp(Families.Num(),Columns);
     Cell=FMath::Min(Families.Num()-1,((Row+Vertical+Num)%Num)*Columns+Cell%Columns);
     Repeat=Held==Vertical?.10f:.34f;Held=Vertical;
    }else Repeat-=Dt;
   }else Held=0;
   return;
  }
  if(Cancel){Leave();return;}
  if(Clear){Query.Reset();List(P,Old);return;}
  if(Search){BeginSearch();Sound();return;}
  if(Key(EKeys::Y)||Face){Picking=true;Neutral=false;Held=0;Sound();return;}
  if(Either(EKeys::Gamepad_RightThumbstick,EKeys::P)||M.Hit(458,38,337,54)){
   const int Pin=P.Isles.Pin;
   Find(P,Pin>=0&&Pin<P.GunCount()?Pin:P.Equipped);Sound();return;
  }
  if(Apply){
   if(Ready(P,Gun,Old)&&F.IsleRun.Arsenal.Contains(Old)){
    F.IsleRun.PickTrack=Gun;F.IsleRun.PickTarget=Old;Leave();
   }else Sound(1438);
   return;
  }
  if(Either(EKeys::Gamepad_FaceButton_Left,EKeys::X)||M.Hit(432,630,278,58)){
   if(Old<0||Old>=P.GunCount()||P.ReadOnly()){Sound(1438);return;}
   P.Isles.Pin=P.Isles.Pin==Old?-1:Old;
   F.Store();Sound();return;
  }
  int Mode=Next?(Lens+Count+Next)%Count:Lens;
  for(int I=0;I<Count;++I)if(M.Hit(53+I*169,112,162,46)){Mode=I;break;}
  if(Mode!=Lens){View(P,Mode,Old);Sound();return;}
  for(int I=0;I<Rows;++I)if(M.Hit(53,180+I*53,580,49)&&Results.IsValidIndex(Start()+I)){
   Index=Start()+I;Still=0;Held=0;return;
  }
  if(Horizontal||Page){Jump(Page?Page:Horizontal);Held=0;return;}
  if(Wheel){Scroll(Wheel);Held=0;return;}
  Move(Vertical);
 }
}
