#pragma once

class AField;
struct FHostile;

namespace ProofDummy
{
// The caller owns the hostile, actor lifetime, floor position and Flash timer.
// Create uses an empty hostile. Core remains null for the training hit tests.
void Create(AField& F,FHostile& B);
void Pose(FHostile& B,float Dt);
}
