#pragma once

namespace Wildhunt
{
inline constexpr int Prism=27, Weevil=28, Sentry=29, Count=30;
constexpr bool New(int Type) { return Type>=Prism && Type<Count; }
constexpr float HP(int T) { return T==Prism?136:T==Weevil?72:T==Sentry?82:0; }
constexpr float Speed(int T) { return T==Prism?265:T==Weevil?440:T==Sentry?342:0; }
constexpr float Reach(int T) { return T==Prism?1650:T==Weevil?1600:T==Sentry?2300:0; }
constexpr float Tell(int T) { return T==Prism?.70f:T==Weevil?.78f:T==Sentry?1.15f:0; }
constexpr float RestLift(int T) { return T==Prism?21:T==Weevil?-43:T==Sentry?77:0; }
constexpr float Recovery(int T) { return T==Prism?3.8f:T==Weevil?4.4f:T==Sentry?2.65f:0; }
constexpr float AimFreeze=.40f;
constexpr float PulseRadius=212.f;
}
