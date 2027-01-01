// Inside the paused chart input path. No training input can fall through
// to travel, orders or class powers. Mouse and pad both require confirmation.
const bool Pad=!PadInterrupted(F);
if(Tap(EKeys::Escape)||Tap(EKeys::H)||Tap(EKeys::M)||Tap(EKeys::RightMouseButton)||
    (Pad&&(Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Gamepad_Special_Left)||
           Tap(EKeys::Gamepad_Special_Right)))||Mouse.Hit(87,598,258,50))
{
    S.Training=false;
    S.PadX=S.PadY=0;
    S.ShoreLatch=true;
    Cue();
    return true;
}
int32 Step=int32(Tap(EKeys::Right)||Tap(EKeys::D)||(Pad&&
    (Tap(EKeys::Gamepad_DPad_Right)||Tap(EKeys::Gamepad_RightShoulder))))-
    int32(Tap(EKeys::Left)||Tap(EKeys::A)||(Pad&&
    (Tap(EKeys::Gamepad_DPad_Left)||Tap(EKeys::Gamepad_LeftShoulder))));
const float Tilt=Pad?PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX):0.f;
const int32 Stick=Tilt>.64f?1:Tilt<-.64f?-1:0;
S.Repeat=FMath::Max(0.f,S.Repeat-Dt);
if(!Step&&Stick&&(S.PadX!=Stick||S.Repeat<=0.f))
{
    Step=Stick;
    S.Repeat=S.PadX==0?.38f:.24f;
}
S.PadX=Stick;
if(Step)
{
    S.TrainingPick=(S.TrainingPick+Dockcraft::Branches+Step)%Dockcraft::Branches;
    Cue();
}
for(int32 K=0;K<Dockcraft::Branches;++K)
    if(Mouse.Hit(86.f+K*374.f,176,359,388))
    {
        S.TrainingPick=K;
        Cue();
        return true;
    }
if((Pad&&Tap(EKeys::Gamepad_FaceButton_Bottom))||Tap(EKeys::Enter)||
    Tap(EKeys::SpaceBar)||Mouse.Hit(880,598,309,50))
{
    if(F.P->DockPath!=S.TrainingPick)
    {
        F.P->DockPath=S.TrainingPick;
        F.SavePending=true;
        F.Store();
    }
    S.Training=false;
    S.ShoreLatch=true;
    S.PadX=S.PadY=0;
    Cue(FarSound::Hidden);
}
