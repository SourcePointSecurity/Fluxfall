#pragma once

class AField;

namespace Skystep
{
struct FFlight;

// Called before inserting cover and again against the finished district.
bool KeepsLanes(AField& F,const FFlight& R);
}
