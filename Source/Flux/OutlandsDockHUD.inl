// The chart is paused. The selection outline previews one technique.
// The check in the card header belongs to the active save.
const FLinearColor Deep(.009f,.020f,.033f,1.f);
const FLinearColor LineInk(.11f,.21f,.26f,1.f);
Box(-OX,-OY,W,Height,FLinearColor(0,0,0,.84f));
Box(55,47,1170,631,Deep);
Box(55,47,1170,3,Jade);
Text(TEXT("OUTLANDS    /    FIELD SCHOOL"),88,69,15,Jade);
Text(TEXT("Dockcraft"),87,93,32,White);
Text(TEXT("Equip one path. Complete orders, waves and deliveries to train it. Switching keeps every rank."),
     88,137,17,Gray,false,1095);
Text(S.SkillWait>0.f?FString::Printf(TEXT("Shared recovery    %.1f s"),S.SkillWait):FString(TEXT("Ability ready")),
     1042,95,18,S.SkillWait>0.f?Amber:Jade,true,278);
#include "OutlandsLesson.inl"
constexpr const TCHAR* Activation[]={
    TEXT("B + move    /    Ctrl + move"),
    TEXT("A at cover    /    let go of LT and RT"),
    TEXT("LT + Y    /    any class path action")};
constexpr const TCHAR* Perks[3][6]={
    {TEXT("Dodge to reload 20% of a magazine."),TEXT("Blind nearby raiders with a flash."),
     TEXT("Restore 8% shield on the move."),TEXT("Clean rolls trigger a shockwave."),
     TEXT("Two seconds faster recovery."),TEXT("Dodging readies a second dash.")},
    {TEXT("Block frontal fire to send a shockwave."),TEXT("Recover 8% health on a block."),
     TEXT("Recharge your dodge."),TEXT("Reload your weapon."),
     TEXT("Two seconds faster recovery."),TEXT("Release a larger, stronger wave.")},
    {TEXT("Cast to arc at the closest visible foe."),TEXT("Return 12% mana after the cast."),
     TEXT("Arc through two extra foes."),TEXT("Mark the targets for follow-up fire."),
     TEXT("Two seconds faster recovery."),TEXT("Fire a second pulse at your feet.")}
};
for(int32 K=0;K<Dockcraft::Branches;++K)
{
    const float LeftEdge=86.f+K*374.f;
    const int32 Points=P.DockXP.IsValidIndex(K)?P.DockXP[K]:0;
    const int32 LevelNow=Dockcraft::Rank(Points);
    const bool Pick=S.TrainingPick==K;
    const bool InUse=P.DockPath==K;
    const FLinearColor Ink=K==0?Jade:K==1?Amber:FLinearColor(.55f,.66f,1.f);
    Box(LeftEdge,176,359,388,Pick?Ink:LineInk);
    Box(LeftEdge+2,178,355,384,Pick?FLinearColor(.025f,.062f,.078f):Deep);
    Box(LeftEdge+2,178,355,Pick?5:2,Ink);
    Text(DockName(K),LeftEdge+18,197,24,Pick?White:Ink,false,205);
    Text(InUse?TEXT("ACTIVE"):TEXT(""),LeftEdge+295,201,15,Jade,true,81);
    Text(Activation[K],LeftEdge+18,235,16,White,false,321);
    const bool Maxed=LevelNow==Dockcraft::Levels;
    Text(FString::Printf(TEXT("Rank %d    /    %.0fs"),LevelNow,Dockcraft::Cooldown(K,LevelNow)),
         LeftEdge+18,267,16,Ink);
    Text(Maxed?FString(TEXT("Mastered")):FString::Printf(TEXT("%d / %d XP"),Points,Dockcraft::Threshold(LevelNow+1)),
         LeftEdge+257,267,15,Gray,true,151);
    const int32 FromLevel=Dockcraft::Threshold(LevelNow);
    Bar(LeftEdge+18,294,322,5,Maxed?1.f:float(Points-FromLevel)/(Dockcraft::Threshold(LevelNow+1)-FromLevel),Ink);
    Box(LeftEdge+28,327,2,190,LineInk);
    for(int32 J=0;J<Dockcraft::Levels;++J)
    {
        const float RowY=319.f+J*38.f;
        const bool Got=LevelNow>J;
        Box(LeftEdge+18,RowY,22,22,Got?Ink:LineInk);
        Text(FString::FromInt(J+1),LeftEdge+29,RowY+2,15,Got?Deep:White,true,19);
        Text(Perks[K][J],LeftEdge+50,RowY+2,15,Got?White:Gray,false,293);
    }
}
Button(87,598,258,50,TEXT("B / ESC    Back"));
Text(TEXT("LB    /    RB       Select path       Left    /    Right"),608,611,17,White,true,480);
Button(880,598,309,50,P.DockPath==S.TrainingPick?TEXT("A / ENTER    Keep active"):TEXT("A / ENTER    Equip path"),true);
