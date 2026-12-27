#include "Rendering/PrismVisualState.h"

bool FPrismVisualState::HasTransform() const
{
	return Scale != 1.f || !Translation.IsZero() || RotationDegrees != 0.f;
}

void FPrismVisualState::Lerp(const FPrismVisualState& A, const FPrismVisualState& B, float Alpha, FPrismVisualState& Out)
{
	// Colours and shapes stay between their end points. The transform is allowed to overshoot, which is what gives
	// a "back" easing its bounce.
	FPrismShapeDesc::Lerp(A.Shape, B.Shape, FMath::Clamp(Alpha, 0.f, 1.f), Out.Shape);

	Out.bHasContentColor = B.bHasContentColor;
	Out.ContentColor = (A.bHasContentColor && B.bHasContentColor)
		? FMath::Lerp(A.ContentColor, B.ContentColor, FMath::Clamp(Alpha, 0.f, 1.f))
		: B.ContentColor;

	Out.Scale = FMath::Lerp(A.Scale, B.Scale, Alpha);
	Out.Translation = FMath::Lerp(A.Translation, B.Translation, Alpha);
	Out.RotationDegrees = FMath::Lerp(A.RotationDegrees, B.RotationDegrees, Alpha);
}

bool FPrismVisualState::operator==(const FPrismVisualState& Other) const
{
	return bHasContentColor == Other.bHasContentColor
		&& (!bHasContentColor || ContentColor == Other.ContentColor)
		&& Scale == Other.Scale
		&& Translation == Other.Translation
		&& RotationDegrees == Other.RotationDegrees
		&& Shape == Other.Shape;
}

void FPrismVisualTransition::Start(const FPrismVisualState& InFrom, const FPrismVisualState& InTo, const FPrismResolvedTransition& InTransition)
{
	From = InFrom;
	To = InTo;
	Transition = InTransition;
	Elapsed = 0.f;
	bActive = true;
}

bool FPrismVisualTransition::Advance(float DeltaTime, FPrismVisualState& OutState)
{
	if (!bActive)
	{
		OutState = To;
		return false;
	}

	Elapsed += FMath::Max(DeltaTime, 0.f);
	if (Transition.IsFinished(Elapsed))
	{
		OutState = To;
		bActive = false;
		return false;
	}

	FPrismVisualState::Lerp(From, To, Transition.Evaluate(Elapsed), OutState);
	return true;
}
