#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismTypes.h"
#include "PrismMotion.generated.h"

class UPrismTheme;

/**
 * Reduced motion: a choice of the player for whom moving screens are tiring or make them ill.
 *
 * It is one switch for the whole game, the console variable Prism.ReducedMotion, so a settings screen can set it without
 * knowing Prism UI. A change is told to every Prism widget the way a theme switch is.
 */
namespace PrismMotion
{
	PRISMUI_API bool IsReduced();
	PRISMUI_API void SetReduced(bool bReduced);

	/** How long a change from one look or place to another takes: 0 while motion is reduced. */
	PRISMUI_API float GetChangeTime(float Seconds);

	/** How long one round of something that moves without end takes: longer while motion is reduced. It says "still working", so it does not stop. */
	PRISMUI_API float GetLoopTime(float Seconds);
}

/** An easing curve for interaction animations. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismEasingCurve
{
	GENERATED_BODY()

	FPrismEasingCurve() = default;
	FPrismEasingCurve(EPrismEasing InType)
		: Type(InType)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Easing")
	EPrismEasing Type = EPrismEasing::EaseOutCubic;

	/** Control points x1, y1, x2, y2, as in CSS cubic-bezier(). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Easing", meta = (EditCondition = "Type == EPrismEasing::CubicBezier"))
	FVector4 Bezier = FVector4(0.2, 0.0, 0.0, 1.0);

	/** Maps linear progress (0..1) to eased progress. */
	float Evaluate(float Alpha) const;
};

/** A transition resolved against a theme: plain values the Slate layer can run without looking anything up. */
struct PRISMUI_API FPrismResolvedTransition
{
	/** Seconds. */
	float Duration = 0.f;
	float Delay = 0.f;
	FPrismEasingCurve Curve;

	bool IsInstant() const { return Duration + Delay <= 0.f; }
	bool IsFinished(float Elapsed) const { return Elapsed >= Duration + Delay; }

	/** Eased progress (0..1) after Elapsed seconds. */
	float Evaluate(float Elapsed) const;
};

/**
 * How a widget moves from one look to the next: hover in, press, select, theme switch.
 * The same struct is used by every Prism widget, so motion is tuned in one place (usually the theme's Duration.* and
 * Easing.* tokens).
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismTransition
{
	GENERATED_BODY()

	FPrismTransition() = default;
	FPrismTransition(FName DurationToken, float FallbackSeconds, FName EasingToken)
		: Duration(DurationToken, FallbackSeconds)
		, Easing(EasingToken)
	{
	}

	/** How long the change takes, in seconds. Usually a Duration.* token. 0 switches at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition")
	FPrismScalar Duration = FPrismScalar(FName(TEXT("Duration.Fast")), 0.1f);

	/** Easing token of the theme (Easing.Standard...). None uses the Curve below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetEasingTokenOptions"))
	FName Easing = TEXT("Easing.Standard");

	/** Used when no easing token is set, or when the theme does not define the token. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition", AdvancedDisplay)
	FPrismEasingCurve Curve;

	/** Seconds to wait before the change starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition", AdvancedDisplay, meta = (ClampMin = "0"))
	float Delay = 0.f;

	void Resolve(const UPrismTheme* Theme, FPrismResolvedTransition& OutTransition) const;
};
