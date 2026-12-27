#include "Core/PrismMotion.h"

#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "HAL/IConsoleManager.h"
#include "PrismUIModule.h"

namespace PrismMotionPrivate
{
	/** Loops turn this many times slower while motion is reduced. */
	constexpr float ReducedLoopFactor = 3.f;

	bool bLastReduced = false;

	void HandleReducedMotionChanged(IConsoleVariable* Variable)
	{
		const bool bReduced = Variable->GetBool();
		if (bLastReduced != bReduced)
		{
			bLastReduced = bReduced;
			UE_LOG(LogPrismUI, Log, TEXT("[Motion] Reduced=%d"), bReduced ? 1 : 0);
			// Widgets keep the times they resolved; this makes them resolve again.
			FPrismThemeRegistry::BroadcastThemeChanged();
		}
	}

	TAutoConsoleVariable<bool> CVarReducedMotion(
		TEXT("Prism.ReducedMotion"),
		false,
		TEXT("Reduced motion for Prism UI: changes happen at once, spinners turn slowly and skeletons stand still.\n")
		TEXT("Meant for an accessibility setting of the player."),
		FConsoleVariableDelegate::CreateStatic(&HandleReducedMotionChanged),
		ECVF_Default);

	float SolveCubicBezier(float X, float X1, float Y1, float X2, float Y2)
	{
		// Find the curve parameter whose x equals X (Newton's method; x(t) is monotonic for valid control points),
		// then return y at that parameter.
		const auto Bezier = [](float T, float P1, float P2)
		{
			const float Inv = 1.f - T;
			return 3.f * Inv * Inv * T * P1 + 3.f * Inv * T * T * P2 + T * T * T;
		};
		const auto Derivative = [](float T, float P1, float P2)
		{
			const float Inv = 1.f - T;
			return 3.f * Inv * Inv * P1 + 6.f * Inv * T * (P2 - P1) + 3.f * T * T * (1.f - P2);
		};

		float T = X;
		for (int32 Iteration = 0; Iteration < 8; ++Iteration)
		{
			const float Error = Bezier(T, X1, X2) - X;
			if (FMath::Abs(Error) < 1.e-4f)
			{
				break;
			}
			const float Slope = Derivative(T, X1, X2);
			if (FMath::Abs(Slope) < 1.e-5f)
			{
				break;
			}
			T = FMath::Clamp(T - Error / Slope, 0.f, 1.f);
		}
		return Bezier(T, Y1, Y2);
	}
}

bool PrismMotion::IsReduced()
{
	return PrismMotionPrivate::CVarReducedMotion.GetValueOnGameThread();
}

void PrismMotion::SetReduced(bool bReduced)
{
	PrismMotionPrivate::CVarReducedMotion->Set(bReduced, ECVF_SetByGameSetting);
}

float PrismMotion::GetChangeTime(float Seconds)
{
	return IsReduced() ? 0.f : Seconds;
}

float PrismMotion::GetLoopTime(float Seconds)
{
	return IsReduced() ? Seconds * PrismMotionPrivate::ReducedLoopFactor : Seconds;
}

float FPrismEasingCurve::Evaluate(float Alpha) const
{
	Alpha = FMath::Clamp(Alpha, 0.f, 1.f);
	const float Inv = 1.f - Alpha;
	switch (Type)
	{
	case EPrismEasing::EaseIn:
		return Alpha * Alpha;
	case EPrismEasing::EaseOut:
		return 1.f - Inv * Inv;
	case EPrismEasing::EaseInOut:
		return Alpha < 0.5f ? 2.f * Alpha * Alpha : 1.f - 2.f * Inv * Inv;
	case EPrismEasing::EaseOutCubic:
		return 1.f - Inv * Inv * Inv;
	case EPrismEasing::EaseInOutCubic:
		return Alpha < 0.5f ? 4.f * Alpha * Alpha * Alpha : 1.f - 4.f * Inv * Inv * Inv;
	case EPrismEasing::EaseOutBack:
	{
		const float Overshoot = 1.70158f;
		return 1.f + (Overshoot + 1.f) * FMath::Pow(Alpha - 1.f, 3.f) + Overshoot * FMath::Pow(Alpha - 1.f, 2.f);
	}
	case EPrismEasing::CubicBezier:
		return PrismMotionPrivate::SolveCubicBezier(Alpha, static_cast<float>(Bezier.X), static_cast<float>(Bezier.Y), static_cast<float>(Bezier.Z), static_cast<float>(Bezier.W));
	default:
		return Alpha;
	}
}

float FPrismResolvedTransition::Evaluate(float Elapsed) const
{
	if (Duration <= 0.f)
	{
		return Elapsed >= Delay ? 1.f : 0.f;
	}
	return Curve.Evaluate((Elapsed - Delay) / Duration);
}

void FPrismTransition::Resolve(const UPrismTheme* Theme, FPrismResolvedTransition& OutTransition) const
{
	OutTransition.Duration = PrismMotion::GetChangeTime(FMath::Max(Duration.Resolve(Theme), 0.f));
	OutTransition.Delay = PrismMotion::GetChangeTime(FMath::Max(Delay, 0.f));
	OutTransition.Curve = Curve;
	if (!Easing.IsNone() && Theme)
	{
		if (const FPrismEasingCurve* Found = Theme->FindEasing(Easing))
		{
			OutTransition.Curve = *Found;
		}
	}
}
