#include "Widgets/PrismScreenStack.h"

#include "Slate/SCommonAnimatedSwitcher.h"

#define LOCTEXT_NAMESPACE "PrismUI"

ETransitionCurve UPrismScreenStack::FindNearestCurve(const FPrismEasingCurve& Easing)
{
	const auto Evaluate = [](ETransitionCurve Curve, float X)
	{
		switch (Curve)
		{
		case ETransitionCurve::QuadIn: return FPrismEasingCurve(EPrismEasing::EaseIn).Evaluate(X);
		case ETransitionCurve::QuadOut: return FPrismEasingCurve(EPrismEasing::EaseOut).Evaluate(X);
		case ETransitionCurve::QuadInOut: return FPrismEasingCurve(EPrismEasing::EaseInOut).Evaluate(X);
		case ETransitionCurve::CubicIn: return X * X * X;
		case ETransitionCurve::CubicOut: return FPrismEasingCurve(EPrismEasing::EaseOutCubic).Evaluate(X);
		case ETransitionCurve::CubicInOut: return FPrismEasingCurve(EPrismEasing::EaseInOutCubic).Evaluate(X);
		default: return X;
		}
	};
	ETransitionCurve Nearest = ETransitionCurve::Linear;
	float NearestError = UE_BIG_NUMBER;
	for (const ETransitionCurve Curve : { ETransitionCurve::Linear, ETransitionCurve::QuadIn, ETransitionCurve::QuadOut, ETransitionCurve::QuadInOut,
		ETransitionCurve::CubicIn, ETransitionCurve::CubicOut, ETransitionCurve::CubicInOut })
	{
		constexpr int32 NumSamples = 16;
		float Error = 0.f;
		for (int32 Sample = 1; Sample < NumSamples; ++Sample)
		{
			const float X = static_cast<float>(Sample) / static_cast<float>(NumSamples);
			Error += FMath::Square(Evaluate(Curve, X) - Easing.Evaluate(X));
		}
		if (Error < NearestError)
		{
			Nearest = Curve;
			NearestError = Error;
		}
	}
	return Nearest;
}

TSharedRef<SWidget> UPrismScreenStack::RebuildWidget()
{
	// Before the engine builds its switcher, which takes the two values as they are then.
	ApplyTransition();
	ThemeBinding.Bind(this);
	return Super::RebuildWidget();
}

void UPrismScreenStack::SynchronizeProperties()
{
	ApplyTransition();
	Super::SynchronizeProperties();
}

void UPrismScreenStack::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

void UPrismScreenStack::HandleThemeChanged()
{
	ApplyTransition();
}

void UPrismScreenStack::SetTransition(const FPrismTransition& InTransition)
{
	Transition = InTransition;
	ApplyTransition();
}

void UPrismScreenStack::ApplyTransition()
{
	FPrismResolvedTransition Resolved;
	Transition.Resolve(FPrismThemeRegistry::ResolveTheme(this), Resolved);
	const ETransitionCurve Curve = FindNearestCurve(Resolved.Curve);
	// The switcher starts a new sequence when it is told, so a change under way is only cut short for a real difference.
	if (TransitionDuration != Resolved.Duration || TransitionCurveType != Curve)
	{
		TransitionCurveType = Curve;
		SetTransitionDuration(Resolved.Duration);
	}
}

#if WITH_EDITOR
const FText UPrismScreenStack::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
