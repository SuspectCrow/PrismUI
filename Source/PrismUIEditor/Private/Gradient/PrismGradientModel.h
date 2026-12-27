#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Rendering/PrismShapeDesc.h"

class UPrismTheme;

/** Gradient stops as the editor's strips and lists show them: with the theme's colours, blended as the shapes blend them. */
class FPrismGradientModel
{
public:
	void SetGradient(const TArray<FPrismGradientStop>& InStops, bool bInBlendInSrgb, const UPrismTheme* InTheme);

	const TArray<FPrismGradientStop>& GetStops() const { return Stops; }
	bool GetBlendInSrgb() const { return bBlendInSrgb; }

	/** The gradient's colour at T, blended as the shapes blend it. */
	FLinearColor Evaluate(float T) const { return Paint.EvaluateStops(T); }

	/** A stop's colour without its opacity: what its handle and its row show. */
	FLinearColor ResolveBase(const FPrismColor& Color) const;

	/** Some of it can be seen through. */
	bool HasAlpha() const;

	/**
	 * A fixed colour for a stop: opaque, with the colour's alpha moved into Opacity. The stop list shows Opacity and no
	 * colour alpha, so every colour made in the editor keeps its transparency where the list shows it.
	 */
	static FPrismColor MakeStopColor(const FLinearColor& Color, float Opacity = 1.f);

	static bool SameStops(const TArray<FPrismGradientStop>& A, const TArray<FPrismGradientStop>& B);

private:
	TArray<FPrismGradientStop> Stops;
	bool bBlendInSrgb = true;
	TWeakObjectPtr<const UPrismTheme> Theme;
	/** The stops resolved, in the order of their positions. */
	FPrismPaint Paint;
};
